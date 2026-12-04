#pragma once

#include <drogon/drogon.h>
#include <models/Order.h>
#include <models/Merchant.h>
#include <services/PricingService.h>
#include <string>
#include <vector>
#include <optional>
#include <chrono>

namespace services {

struct CreateOrderRequest {
    std::string merchantId;
    std::string paymentType;          // cash, credit, wallet, mixed
    std::vector<services::CartItemPricing> items;
    std::string deliveryAddress;
    double deliveryLatitude;
    double deliveryLongitude;
    std::string deliveryNotes;
    std::chrono::system_clock::time_point promisedDeliveryAt;
    int walletAmount;                 // amount to pay from wallet
};

struct OrderResponse {
    bool success;
    std::string message;
    std::optional<models::Order> order;
    std::optional<services::PricingResult> pricing;
};

class OrderService {
public:
    explicit OrderService(drogon::orm::DbClientPtr db, PricingService* pricingService);

    // Order lifecycle
    OrderResponse createOrder(const CreateOrderRequest& request);
    std::optional<models::Order> getOrderById(const std::string& orderId);
    std::vector<models::Order> getOrdersByMerchant(const std::string& merchantId,
                                                    const std::string& status = "",
                                                    int limit = 50,
                                                    int offset = 0);
    std::vector<models::Order> getOrdersByDriver(const std::string& driverId,
                                                  const std::string& status = "",
                                                  int limit = 50,
                                                  int offset = 0);
    std::vector<models::Order> getPendingOrders(const std::string& regionId = "",
                                                 int limit = 100);

    // Admin/Merchant actions
    bool confirmOrder(const std::string& orderId, const std::string& userId);
    bool cancelOrder(const std::string& orderId, const std::string& userId, const std::string& reason);
    bool assignDriver(const std::string& orderId, const std::string& driverId);
    bool updateOrderStatus(const std::string& orderId, const std::string& status);

    // Driver actions
    bool markOutForDelivery(const std::string& orderId, const std::string& driverId);
    bool deliverOrder(const std::string& orderId,
                       const std::string& driverId,
                       const std::vector<DeliveredItem>& items,
                       const std::string& proofType,
                       const std::string& proofData,
                       const std::string& proofImageUrl,
                       double latitude,
                       double longitude);
    bool returnItems(const std::string& orderId,
                      const std::string& driverId,
                      const std::vector<ReturnedItem>& items,
                      const std::string& reason);

    // Payment
    bool recordPayment(const std::string& orderId,
                        const std::string& driverId,
                        int amount,
                        const std::string& paymentMethod,
                        const std::string& reference);

    // Invoice
    std::optional<models::Invoice> generateInvoice(const std::string& orderId);
    std::optional<models::Invoice> getInvoiceByOrder(const std::string& orderId);

    // Merchant statement
    Json::Value getMerchantStatement(const std::string& merchantId,
                                      const std::chrono::system_clock::time_point& from,
                                      const std::chrono::system_clock::time_point& to);

private:
    drogon::orm::DbClientPtr db_;
    PricingService* pricingService_;

    struct DeliveredItem {
        std::string orderItemId;
        int deliveredQuantity;
    };

    struct ReturnedItem {
        std::string orderItemId;
        int returnedQuantity;
        std::string reason;
    };

    void reserveStock(const std::string& orderId);
    void releaseStock(const std::string& orderId);
    void deductStock(const std::string& orderId, const std::vector<DeliveredItem>& items);
    void returnStock(const std::string& orderId, const std::vector<ReturnedItem>& items);
    void updateMerchantBalance(const std::string& merchantId, int amount, bool isCredit);
    void createWalletTransaction(const std::string& merchantId,
                                  const std::string& type,
                                  int amount,
                                  const std::string& referenceType,
                                  const std::string& referenceId,
                                  const std::string& description);
};

} // namespace services