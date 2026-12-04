#include "OrderService.h"
#include <drogon/drogon.h>
#include <drogon/orm/Mapper.h>
#include <drogon/orm/Criteria.h>
#include <models/Order.h>
#include <models/Merchant.h>
#include <models/Product.h>
#include <models/Inventory.h>
#include <models/Wallet.h>
#include <services/PricingService.h>
#include <uuid/uuid.h>
#include <chrono>

using namespace drogon;
using namespace drogon::orm;
using namespace models;
using namespace services;

OrderService::OrderService(orm::DbClientPtr db, PricingService* pricingService)
    : db_(db), pricingService_(pricingService) {}

OrderResponse OrderService::createOrder(const CreateOrderRequest& request) {
    OrderResponse response;
    response.success = false;

    try {
        // Validate merchant
        Mapper<Merchant> merchantMapper(db_);
        auto merchant = merchantMapper.findByPrimaryKey(request.merchantId);
        if (!merchant) {
            response.message = "Merchant not found";
            return response;
        }

        if (merchant.getValueOfStatus() != "active") {
            response.message = "Merchant account is not active";
            return response;
        }

        // Check credit limit for credit orders
        if (request.paymentType == "credit" || request.paymentType == "mixed") {
            int currentBalance = merchant.getValueOfCurrentBalance();
            int creditLimit = merchant.getValueOfCreditLimit();
            // Calculate order total first
        }

        // Calculate pricing
        PricingResult pricing = pricingService_->calculateCartPrice(request.items, request.merchantId);

        // Check minimum order value for region
        Mapper<Region> regionMapper(db_);
        auto region = regionMapper.findByPrimaryKey(merchant.getValueOfRegionId());
        if (region && pricing.subtotal < region.getValueOfMinOrderValue()) {
            response.message = "Order value below minimum for this region: " + std::to_string(region.getValueOfMinOrderValue());
            return response;
        }

        // Check credit limit
        int creditLimit = merchant.getValueOfCreditLimit();
        int currentBalance = merchant.getValueOfCurrentBalance();
        int dueAmount = pricing.total - request.walletAmount;

        if (request.paymentType == "credit" || request.paymentType == "mixed") {
            if (currentBalance + dueAmount > creditLimit && creditLimit > 0) {
                response.message = "Credit limit exceeded. Available: " + std::to_string(creditLimit - currentBalance);
                return response;
            }
        }

        // Create order
        Mapper<Order> orderMapper(db_);
        Mapper<OrderItem> orderItemMapper(db_);

        Order order;
        order.setId(Services::AuthService::generateUUID());
        order.setOrderNumber(Services::AuthService::generateOrderNumber());
        order.setMerchantId(request.merchantId);
        order.setStatus("pending");
        order.setPaymentType(request.paymentType);
        order.setPaymentStatus("pending");
        order.setSubtotal(pricing.subtotal);
        order.setTaxAmount(pricing.taxAmount);
        order.setDiscountAmount(pricing.totalDiscount);
        order.setTotalAmount(pricing.total);
        order.setPaidAmount(request.walletAmount);
        order.setDueAmount(dueAmount);
        order.setWalletUsed(request.walletAmount);
        order.setCashbackEarned(pricing.cashbackEarned);
        order.setLoyaltyPointsEarned(pricing.loyaltyPointsEarned);
        order.setDeliveryAddress(request.deliveryAddress);
        order.setDeliveryLatitude(request.deliveryLatitude);
        order.setDeliveryLongitude(request.deliveryLongitude);
        order.setDeliveryNotes(request.deliveryNotes);
        order.setPromisedDeliveryAt(request.promisedDeliveryAt);
        auto now = std::chrono::system_clock::now();
        order.setCreatedAt(now);
        order.setUpdatedAt(now);

        orderMapper.insert(order);

        // Create order items and reserve stock
        for (const auto& item : request.items) {
            // Get product for tax rate
            Mapper<Product> productMapper(db_);
            auto product = productMapper.findByPrimaryKey(item.productId);
            if (!product) continue;

            int itemTax = (item.lineTotal * product.getValueOfTaxRate()) / 100;

            OrderItem orderItem;
            orderItem.setId(Services::AuthService::generateUUID());
            orderItem.setOrderId(order.getValueOfId());
            orderItem.setProductId(item.productId);
            orderItem.setUnitId(item.unitId);
            orderItem.setQuantity(item.quantity);
            orderItem.setPiecesQuantity(item.piecesQuantity);
            orderItem.setUnitPrice(item.unitPrice);
            orderItem.setLineTotal(item.lineTotal);
            orderItem.setTaxAmount(itemTax);
            orderItem.setDiscountAmount(item.discountAmount);
            orderItem.setAppliedOfferId(item.appliedOffer.offerId);
            orderItem.setDeliveredQuantity(0);
            orderItem.setReturnedQuantity(0);
            orderItem.setCreatedAt(now);
            orderItem.setUpdatedAt(now);

            orderItemMapper.insert(orderItem);
        }

        // Reserve stock
        reserveStock(order.getValueOfId());

        // Handle wallet payment
        if (request.walletAmount > 0) {
            // Deduct from wallet
            Mapper<Wallet> walletMapper(db_);
            auto wallet = walletMapper.findOne(Criteria(Wallet::Cols::merchantId, CompareOperator::EQ, request.merchantId));
            if (wallet) {
                if (wallet.getValueOfBalance() >= request.walletAmount) {
                    wallet.setBalance(wallet.getValueOfBalance() - request.walletAmount);
                    wallet.setLastTransactionAt(now);
                    wallet.setUpdatedAt(now);
                    walletMapper.update(*wallet);

                    createWalletTransaction(request.merchantId, "debit", request.walletAmount,
                                           "order", order.getValueOfId(),
                                           "Payment for order " + order.getValueOfOrderNumber());
                }
            }
        }

        // Update merchant balance for credit
        if (dueAmount > 0) {
            updateMerchantBalance(request.merchantId, dueAmount, true); // credit = increase debt
        }

        // Award cashback and loyalty points
        if (pricing.cashbackEarned > 0) {
            createWalletTransaction(request.merchantId, "credit", pricing.cashbackEarned,
                                   "cashback", order.getValueOfId(),
                                   "Cashback for order " + order.getValueOfOrderNumber());
        }

        response.success = true;
        response.message = "Order created successfully";
        response.order = order;
        response.pricing = pricing;

    } catch (const std::exception& e) {
        LOG_ERROR << "Create order error: " << e.what();
        response.message = "Internal server error";
    }

    return response;
}

std::optional<Order> OrderService::getOrderById(const std::string& orderId) {
    try {
        Mapper<Order> orderMapper(db_);
        return orderMapper.findByPrimaryKey(orderId);
    } catch (...) {
        return std::nullopt;
    }
}

std::vector<Order> OrderService::getOrdersByMerchant(const std::string& merchantId,
                                                      const std::string& status,
                                                      int limit,
                                                      int offset) {
    std::vector<Order> orders;
    try {
        Mapper<Order> orderMapper(db_);
        Criteria criteria = Criteria(Order::Cols::merchantId, CompareOperator::EQ, merchantId);
        if (!status.empty()) {
            criteria = criteria && Criteria(Order::Cols::status, CompareOperator::EQ, status);
        }
        orders = orderMapper.findBy(criteria, SortBy(Order::Cols::createdAt, false), limit, offset);
    } catch (...) {
        // Return empty
    }
    return orders;
}

std::vector<Order> OrderService::getOrdersByDriver(const std::string& driverId,
                                                    const std::string& status,
                                                    int limit,
                                                    int offset) {
    std::vector<Order> orders;
    try {
        Mapper<Order> orderMapper(db_);
        Criteria criteria = Criteria(Order::Cols::driverId, CompareOperator::EQ, driverId);
        if (!status.empty()) {
            criteria = criteria && Criteria(Order::Cols::status, CompareOperator::EQ, status);
        }
        orders = orderMapper.findBy(criteria, SortBy(Order::Cols::createdAt, false), limit, offset);
    } catch (...) {
        // Return empty
    }
    return orders;
}

std::vector<Order> OrderService::getPendingOrders(const std::string& regionId, int limit) {
    std::vector<Order> orders;
    try {
        Mapper<Order> orderMapper(db_);
        Criteria criteria = Criteria(Order::Cols::status, CompareOperator::EQ, "confirmed") ||
                           Criteria(Order::Cols::status, CompareOperator::EQ, "preparing");

        // If regionId provided, join with merchants to filter by region
        if (!regionId.empty()) {
            // This would need a custom query or view
            // For now, get all and filter in memory (not ideal for production)
            orders = orderMapper.findBy(criteria, SortBy(Order::Cols::createdAt, true), limit);
            // Filter by region would require join
        } else {
            orders = orderMapper.findBy(criteria, SortBy(Order::Cols::createdAt, true), limit);
        }
    } catch (...) {
        // Return empty
    }
    return orders;
}

bool OrderService::confirmOrder(const std::string& orderId, const std::string& userId) {
    try {
        Mapper<Order> orderMapper(db_);
        auto order = orderMapper.findByPrimaryKey(orderId);
        if (!order) return false;

        if (order.getValueOfStatus() != "pending") return false;

        order.setStatus("confirmed");
        order.setConfirmedAt(std::chrono::system_clock::now());
        order.setUpdatedAt(std::chrono::system_clock::now());
        orderMapper.update(order);

        return true;
    } catch (...) {
        return false;
    }
}

bool OrderService::cancelOrder(const std::string& orderId, const std::string& userId, const std::string& reason) {
    try {
        Mapper<Order> orderMapper(db_);
        auto order = orderMapper.findByPrimaryKey(orderId);
        if (!order) return false;

        std::string status = order.getValueOfStatus();
        if (status == "delivered" || status == "cancelled") return false;

        // Release reserved stock
        releaseStock(orderId);

        // Refund wallet if used
        if (order.getValueOfWalletUsed() > 0) {
            Mapper<Wallet> walletMapper(db_);
            auto wallet = walletMapper.findOne(Criteria(Wallet::Cols::merchantId, CompareOperator::EQ, order.getValueOfMerchantId()));
            if (wallet) {
                wallet.setBalance(wallet.getValueOfBalance() + order.getValueOfWalletUsed());
                wallet.setLastTransactionAt(std::chrono::system_clock::now());
                wallet.setUpdatedAt(std::chrono::system_clock::now());
                walletMapper.update(*wallet);

                createWalletTransaction(order.getValueOfMerchantId(), "credit", order.getValueOfWalletUsed(),
                                       "refund", orderId, "Refund for cancelled order " + order.getValueOfOrderNumber());
            }
        }

        // Adjust merchant balance
        if (order.getValueOfDueAmount() > 0) {
            updateMerchantBalance(order.getValueOfMerchantId(), order.getValueOfDueAmount(), false);
        }

        order.setStatus("cancelled");
        order.setCancellationReason(reason);
        order.setCancelledAt(std::chrono::system_clock::now());
        order.setUpdatedAt(std::chrono::system_clock::now());
        orderMapper.update(order);

        return true;
    } catch (...) {
        return false;
    }
}

bool OrderService::assignDriver(const std::string& orderId, const std::string& driverId) {
    try {
        Mapper<Order> orderMapper(db_);
        auto order = orderMapper.findByPrimaryKey(orderId);
        if (!order) return false;

        if (order.getValueOfStatus() != "confirmed" && order.getValueOfStatus() != "preparing") return false;

        // Verify driver exists and is active
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (!driver || driver.getValueOfStatus() != "active") return false;

        order.setDriverId(driverId);
        order.setStatus("assigned");
        order.setAssignedAt(std::chrono::system_clock::now());
        order.setUpdatedAt(std::chrono::system_clock::now());
        orderMapper.update(order);

        return true;
    } catch (...) {
        return false;
    }
}

bool OrderService::updateOrderStatus(const std::string& orderId, const std::string& status) {
    try {
        Mapper<Order> orderMapper(db_);
        auto order = orderMapper.findByPrimaryKey(orderId);
        if (!order) return false;

        order.setStatus(status);
        order.setUpdatedAt(std::chrono::system_clock::now());

        if (status == "out_for_delivery") {
            order.setOutForDeliveryAt(std::chrono::system_clock::now());
        } else if (status == "delivered") {
            order.setDeliveredAt(std::chrono::system_clock::now());
        }

        orderMapper.update(order);
        return true;
    } catch (...) {
        return false;
    }
}

bool OrderService::markOutForDelivery(const std::string& orderId, const std::string& driverId) {
    try {
        Mapper<Order> orderMapper(db_);
        auto order = orderMapper.findByPrimaryKey(orderId);
        if (!order) return false;

        if (order.getValueOfDriverId() != driverId) return false;
        if (order.getValueOfStatus() != "assigned" && order.getValueOfStatus() != "preparing") return false;

        order.setStatus("out_for_delivery");
        order.setOutForDeliveryAt(std::chrono::system_clock::now());
        order.setUpdatedAt(std::chrono::system_clock::now());
        orderMapper.update(order);

        return true;
    } catch (...) {
        return false;
    }
}

bool OrderService::deliverOrder(const std::string& orderId,
                                 const std::string& driverId,
                                 const std::vector<DeliveredItem>& items,
                                 const std::string& proofType,
                                 const std::string& proofData,
                                 const std::string& proofImageUrl,
                                 double latitude,
                                 double longitude) {
    try {
        Mapper<Order> orderMapper(db_);
        auto order = orderMapper.findByPrimaryKey(orderId);
        if (!order) return false;

        if (order.getValueOfDriverId() != driverId) return false;
        if (order.getValueOfStatus() != "out_for_delivery") return false;

        Mapper<OrderItem> itemMapper(db_);

        bool allDelivered = true;
        int totalDeliveredValue = 0;

        for (const auto& item : items) {
            auto orderItem = itemMapper.findByPrimaryKey(item.orderItemId);
            if (!orderItem) continue;

            int prevDelivered = orderItem.getValueOfDeliveredQuantity();
            int newDelivered = prevDelivered + item.deliveredQuantity;
            orderItem.setDeliveredQuantity(newDelivered);
            orderItem.setUpdatedAt(std::chrono::system_clock::now());
            itemMapper.update(*orderItem);

            if (newDelivered < orderItem.getValueOfQuantity()) {
                allDelivered = false;
            }

            totalDeliveredValue += item.deliveredQuantity * orderItem.getValueOfUnitPrice();
        }

        // Deduct stock for delivered items
        deductStock(orderId, items);

        // Create delivery proof
        Mapper<DeliveryProof> proofMapper(db_);
        DeliveryProof proof;
        proof.setId(Services::AuthService::generateUUID());
        proof.setOrderId(orderId);
        proof.setDriverId(driverId);
        proof.setType(proofType);
        proof.setData(proofData);
        proof.setImageUrl(proofImageUrl);
        proof.setLatitude(latitude);
        proof.setLongitude(longitude);
        proof.setCapturedAt(std::chrono::system_clock::now());
        proof.setCreatedAt(std::chrono::system_clock::now());
        proofMapper.insert(proof);

        // Update order status
        if (allDelivered) {
            order.setStatus("delivered");
            order.setDeliveredAt(std::chrono::system_clock::now());
        } else {
            order.setStatus("partially_delivered");
        }
        order.setUpdatedAt(std::chrono::system_clock::now());
        orderMapper.update(order);

        // Update merchant balance - reduce due amount by delivered value
        if (totalDeliveredValue > 0) {
            updateMerchantBalance(order.getValueOfMerchantId(), totalDeliveredValue, false);
        }

        return true;
    } catch (const std::exception& e) {
        LOG_ERROR << "Deliver order error: " << e.what();
        return false;
    }
}

bool OrderService::returnItems(const std::string& orderId,
                                const std::string& driverId,
                                const std::vector<ReturnedItem>& items,
                                const std::string& reason) {
    try {
        Mapper<Order> orderMapper(db_);
        auto order = orderMapper.findByPrimaryKey(orderId);
        if (!order) return false;

        if (order.getValueOfDriverId() != driverId) return false;

        Mapper<OrderItem> itemMapper(db_);

        int totalReturnedValue = 0;

        for (const auto& item : items) {
            auto orderItem = itemMapper.findByPrimaryKey(item.orderItemId);
            if (!orderItem) continue;

            int prevReturned = orderItem.getValueOfReturnedQuantity();
            int newReturned = prevReturned + item.returnedQuantity;
            orderItem.setReturnedQuantity(newReturned);
            orderItem.setUpdatedAt(std::chrono::system_clock::now());
            itemMapper.update(*orderItem);

            totalReturnedValue += item.returnedQuantity * orderItem.getValueOfUnitPrice();
        }

        // Return stock
        returnStock(orderId, items);

        // Adjust merchant balance
        if (totalReturnedValue > 0) {
            updateMerchantBalance(order.getValueOfMerchantId(), totalReturnedValue, false);
        }

        // Update order status if all items returned
        bool allReturned = true;
        auto orderItems = itemMapper.findBy(Criteria(OrderItem::Cols::orderId, CompareOperator::EQ, orderId));
        for (const auto& item : orderItems) {
            if (item.getValueOfReturnedQuantity() < item.getValueOfQuantity() - item.getValueOfDeliveredQuantity()) {
                allReturned = false;
                break;
            }
        }

        if (allReturned) {
            order.setStatus("returned");
        } else {
            order.setStatus("partially_returned");
        }
        order.setUpdatedAt(std::chrono::system_clock::now());
        orderMapper.update(order);

        return true;
    } catch (...) {
        return false;
    }
}

bool OrderService::recordPayment(const std::string& orderId,
                                  const std::string& driverId,
                                  int amount,
                                  const std::string& paymentMethod,
                                  const std::string& reference) {
    try {
        Mapper<Order> orderMapper(db_);
        auto order = orderMapper.findByPrimaryKey(orderId);
        if (!order) return false;

        if (order.getValueOfDriverId() != driverId) return false;

        int newPaid = order.getValueOfPaidAmount() + amount;
        int newDue = order.getValueOfTotalAmount() - newPaid;

        order.setPaidAmount(newPaid);
        order.setDueAmount(std::max(0, newDue));
        order.setPaymentStatus(newDue <= 0 ? "paid" : "partial");
        order.setUpdatedAt(std::chrono::system_clock::now());
        orderMapper.update(order);

        // Update merchant balance
        updateMerchantBalance(order.getValueOfMerchantId(), amount, false);

        // TODO: Create payment record

        return true;
    } catch (...) {
        return false;
    }
}

std::optional<Invoice> OrderService::generateInvoice(const std::string& orderId) {
    try {
        Mapper<Order> orderMapper(db_);
        auto order = orderMapper.findByPrimaryKey(orderId);
        if (!order) return std::nullopt;

        if (order.getValueOfStatus() != "delivered" && order.getValueOfStatus() != "partially_delivered") {
            return std::nullopt;
        }

        Mapper<Invoice> invoiceMapper(db_);
        // Check if invoice already exists
        auto existing = invoiceMapper.findOne(Criteria(Invoice::Cols::orderId, CompareOperator::EQ, orderId));
        if (existing) return *existing;

        Invoice invoice;
        invoice.setId(Services::AuthService::generateUUID());
        invoice.setOrderId(orderId);
        invoice.setInvoiceNumber(Services::AuthService::generateInvoiceNumber());
        invoice.setUuid(Services::AuthService::generateUUID());
        invoice.setStatus("issued");
        invoice.setTotalAmount(order.getValueOfTotalAmount());
        invoice.setTaxAmount(order.getValueOfTaxAmount());
        invoice.setEinvoiceStatus("pending");
        auto now = std::chrono::system_clock::now();
        invoice.setIssuedAt(now);
        invoice.setCreatedAt(now);
        invoice.setUpdatedAt(now);

        invoiceMapper.insert(invoice);

        return invoice;
    } catch (...) {
        return std::nullopt;
    }
}

std::optional<Invoice> OrderService::getInvoiceByOrder(const std::string& orderId) {
    try {
        Mapper<Invoice> invoiceMapper(db_);
        return invoiceMapper.findOne(Criteria(Invoice::Cols::orderId, CompareOperator::EQ, orderId));
    } catch (...) {
        return std::nullopt;
    }
}

Json::Value OrderService::getMerchantStatement(const std::string& merchantId,
                                                const std::chrono::system_clock::time_point& from,
                                                const std::chrono::system_clock::time_point& to) {
    Json::Value statement;
    statement["merchant_id"] = merchantId;
    statement["period_from"] = std::chrono::duration_cast<std::chrono::nanoseconds>(from.time_since_epoch()).count();
    statement["period_to"] = std::chrono::duration_cast<std::chrono::nanoseconds>(to.time_since_epoch()).count();

    try {
        Mapper<Order> orderMapper(db_);
        Mapper<WalletTransaction> walletTxMapper(db_);
        Mapper<Invoice> invoiceMapper(db_);

        // Get orders in period
        auto orders = orderMapper.findBy(
            Criteria(Order::Cols::merchantId, CompareOperator::EQ, merchantId) &&
            Criteria(Order::Cols::createdAt, CompareOperator::GE, from) &&
            Criteria(Order::Cols::createdAt, CompareOperator::LE, to)
        );

        int totalSales = 0;
        int totalCash = 0;
        int totalCredit = 0;
        int totalReturns = 0;
        int totalPayments = 0;
        int cashbackEarned = 0;
        int loyaltyPointsEarned = 0;

        Json::Value ordersJson(Json::arrayValue);
        for (const auto& order : orders) {
            Json::Value o;
            o["order_number"] = order.getValueOfOrderNumber();
            o["date"] = std::chrono::duration_cast<std::chrono::nanoseconds>(order.getValueOfCreatedAt().time_since_epoch()).count();
            o["status"] = order.getValueOfStatus();
            o["payment_type"] = order.getValueOfPaymentType();
            o["total_amount"] = order.getValueOfTotalAmount();
            o["paid_amount"] = order.getValueOfPaidAmount();
            o["due_amount"] = order.getValueOfDueAmount();
            o["cashback"] = order.getValueOfCashbackEarned();
            o["loyalty_points"] = order.getValueOfLoyaltyPointsEarned();
            ordersJson.append(o);

            totalSales += order.getValueOfTotalAmount();
            totalCash += (order.getValueOfPaymentType() == "cash") ? order.getValueOfTotalAmount() : 0;
            totalCredit += (order.getValueOfPaymentType() == "credit") ? order.getValueOfTotalAmount() : 0;
            cashbackEarned += order.getValueOfCashbackEarned();
            loyaltyPointsEarned += order.getValueOfLoyaltyPointsEarned();
        }

        // Get payments in period
        // Get wallet transactions
        auto walletTxs = walletTxMapper.findBy(
            Criteria(WalletTransaction::Cols::merchantId, CompareOperator::EQ, merchantId) &&
            Criteria(WalletTransaction::Cols::createdAt, CompareOperator::GE, from) &&
            Criteria(WalletTransaction::Cols::createdAt, CompareOperator::LE, to)
        );

        for (const auto& tx : walletTxs) {
            if (tx.getValueOfType() == "debit" || tx.getValueOfType() == "payment") {
                totalPayments += tx.getValueOfAmount();
            }
        }

        // Get returns
        // Would need return orders query

        // Current balance
        Mapper<Merchant> merchantMapper(db_);
        auto merchant = merchantMapper.findByPrimaryKey(merchantId);
        int currentBalance = merchant ? merchant.getValueOfCurrentBalance() : 0;

        statement["summary"]["total_sales"] = totalSales;
        statement["summary"]["total_cash_sales"] = totalCash;
        statement["summary"]["total_credit_sales"] = totalCredit;
        statement["summary"]["total_returns"] = totalReturns;
        statement["summary"]["total_payments_received"] = totalPayments;
        statement["summary"]["cashback_earned"] = cashbackEarned;
        statement["summary"]["loyalty_points_earned"] = loyaltyPointsEarned;
        statement["summary"]["current_balance"] = currentBalance;
        statement["summary"]["outstanding_balance"] = currentBalance;
        statement["orders"] = ordersJson;

    } catch (const std::exception& e) {
        LOG_ERROR << "Get merchant statement error: " << e.what();
    }

    return statement;
}

void OrderService::reserveStock(const std::string& orderId) {
    // Implementation would update inventory_stock.quantity_reserved
    // For each order item, increment reserved quantity
}

void OrderService::releaseStock(const std::string& orderId) {
    // Decrement reserved quantity
}

void OrderService::deductStock(const std::string& orderId, const std::vector<DeliveredItem>& items) {
    // Decrement on_hand, increment reserved (already reserved, so just decrement on_hand)
}

void OrderService::returnStock(const std::string& orderId, const std::vector<ReturnedItem>& items) {
    // Increment on_hand for returned items
}

void OrderService::updateMerchantBalance(const std::string& merchantId, int amount, bool isCredit) {
    try {
        Mapper<Merchant> merchantMapper(db_);
        auto merchant = merchantMapper.findByPrimaryKey(merchantId);
        if (!merchant) return;

        int currentBalance = merchant.getValueOfCurrentBalance();
        if (isCredit) {
            currentBalance += amount; // Increase debt
        } else {
            currentBalance -= amount; // Decrease debt
        }
        merchant.setCurrentBalance(std::max(0, currentBalance));
        merchant.setUpdatedAt(std::chrono::system_clock::now());
        merchantMapper.update(merchant);
    } catch (...) {
        // Log error
    }
}

void OrderService::createWalletTransaction(const std::string& merchantId,
                                            const std::string& type,
                                            int amount,
                                            const std::string& referenceType,
                                            const std::string& referenceId,
                                            const std::string& description) {
    try {
        Mapper<Wallet> walletMapper(db_);
        auto wallet = walletMapper.findOne(Criteria(Wallet::Cols::merchantId, CompareOperator::EQ, merchantId));
        if (!wallet) return;

        Mapper<WalletTransaction> txMapper(db_);
        WalletTransaction tx;
        tx.setId(Services::AuthService::generateUUID());
        tx.setWalletId(wallet.getValueOfId());
        tx.setType(type);
        tx.setAmount(amount);
        tx.setBalanceAfter(wallet.getValueOfBalance());
        tx.setReferenceType(referenceType);
        tx.setReferenceId(referenceId);
        tx.setDescription(description);
        tx.setStatus("completed");
        tx.setProcessedAt(std::chrono::system_clock::now());
        tx.setCreatedAt(std::chrono::system_clock::now());
        txMapper.insert(tx);
    } catch (...) {
        // Log error
    }
}