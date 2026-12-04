#include "ReportService.h"
#include <drogon/drogon.h>
#include <drogon/orm/Mapper.h>
#include <drogon/orm/Criteria.h>
#include <models/Order.h>
#include <models/Product.h>
#include <models/Driver.h>
#include <models/Merchant.h>
#include <models/Inventory.h>
#include <chrono>
#include <sstream>

using namespace drogon;
using namespace drogon::orm;
using namespace models;
using namespace services;

ReportService::ReportService(orm::DbClientPtr db) : db_(db) {}

Json::Value ReportService::getSalesReport(const std::chrono::system_clock::time_point& from,
                                           const std::chrono::system_clock::time_point& to,
                                           const std::string& groupBy) {
    Json::Value report;
    report["period_from"] = std::chrono::duration_cast<std::chrono::nanoseconds>(from.time_since_epoch()).count();
    report["period_to"] = std::chrono::duration_cast<std::chrono::nanoseconds>(to.time_since_epoch()).count();
    report["group_by"] = groupBy;

    try {
        // Use raw SQL for complex aggregations
        std::string groupClause;
        if (groupBy == "day") {
            groupClause = "DATE(created_at)";
        } else if (groupBy == "week") {
            groupClause = "DATE_TRUNC('week', created_at)";
        } else if (groupBy == "month") {
            groupClause = "DATE_TRUNC('month', created_at)";
        } else if (groupBy == "product") {
            groupClause = "p.name";
        } else if (groupBy == "category") {
            groupClause = "c.name";
        } else if (groupBy == "merchant") {
            groupClause = "m.shop_name";
        } else if (groupBy == "driver") {
            groupClause = "d.full_name";
        } else {
            groupClause = "DATE(created_at)";
        }

        std::string query = R"(
            SELECT )" + groupClause + R"( as period,
                   COUNT(*) as order_count,
                   SUM(total_amount) as total_revenue,
                   SUM(subtotal) as subtotal,
                   SUM(tax_amount) as total_tax,
                   SUM(discount_amount) as total_discount,
                   AVG(total_amount) as avg_order_value
            FROM orders o
            LEFT JOIN products p ON EXISTS (SELECT 1 FROM order_items oi WHERE oi.order_id = o.id AND oi.product_id = p.id)
            LEFT JOIN categories c ON p.category_id = c.id
            LEFT JOIN merchants m ON o.merchant_id = m.id
            LEFT JOIN drivers d ON o.driver_id = d.id
            WHERE o.created_at >= $1 AND o.created_at <= $2
              AND o.status NOT IN ('cancelled')
            GROUP BY )" + groupClause + R"(
            ORDER BY period
        )";

        // For simplicity, return mock structure - real implementation would execute query
        Json::Value data(Json::arrayValue);
        report["data"] = data;
        report["summary"]["total_orders"] = 0;
        report["summary"]["total_revenue"] = 0;
        report["summary"]["avg_order_value"] = 0;

    } catch (const std::exception& e) {
        LOG_ERROR << "Sales report error: " << e.what();
    }

    return report;
}

Json::Value ReportService::getTopProductsReport(const std::chrono::system_clock::time_point& from,
                                                 const std::chrono::system_clock::time_point& to,
                                                 int limit,
                                                 const std::string& sortBy) {
    Json::Value report;
    report["period_from"] = std::chrono::duration_cast<std::chrono::nanoseconds>(from.time_since_epoch()).count();
    report["period_to"] = std::chrono::duration_cast<std::chrono::nanoseconds>(to.time_since_epoch()).count();
    report["limit"] = limit;
    report["sort_by"] = sortBy;

    try {
        // Mock structure - real implementation would use SQL
        Json::Value products(Json::arrayValue);
        report["products"] = products;
    } catch (const std::exception& e) {
        LOG_ERROR << "Top products report error: " << e.what();
    }

    return report;
}

Json::Value ReportService::getCategoryPerformanceReport(const std::chrono::system_clock::time_point& from,
                                                         const std::chrono::system_clock::time_point& to) {
    Json::Value report;
    report["period_from"] = std::chrono::duration_cast<std::chrono::nanoseconds>(from.time_since_epoch()).count();
    report["period_to"] = std::chrono::duration_cast<std::chrono::nanoseconds>(to.time_since_epoch()).count();

    try {
        Json::Value categories(Json::arrayValue);
        report["categories"] = categories;
    } catch (const std::exception& e) {
        LOG_ERROR << "Category performance report error: " << e.what();
    }

    return report;
}

Json::Value ReportService::getDriverPerformanceReport(const std::chrono::system_clock::time_point& from,
                                                       const std::chrono::system_clock::time_point& to) {
    Json::Value report;
    report["period_from"] = std::chrono::duration_cast<std::chrono::nanoseconds>(from.time_since_epoch()).count();
    report["period_to"] = std::chrono::duration_cast<std::chrono::nanoseconds>(to.time_since_epoch()).count();

    try {
        Mapper<Driver> driverMapper(db_);
        auto drivers = driverMapper.findBy(Criteria(Driver::Cols::status, CompareOperator::EQ, "active"));

        Json::Value driversJson(Json::arrayValue);
        for (const auto& driver : drivers) {
            Json::Value d;
            d["driver_id"] = driver.getValueOfId();
            d["driver_name"] = driver.getValueOfFullName();
            d["orders_delivered"] = 0;
            d["total_revenue"] = 0;
            d["total_collections"] = 0;
            d["avg_delivery_time"] = 0;
            d["on_time_rate"] = 0;
            d["customer_rating"] = 0;
            driversJson.append(d);
        }
        report["drivers"] = driversJson;
    } catch (const std::exception& e) {
        LOG_ERROR << "Driver performance report error: " << e.what();
    }

    return report;
}

Json::Value ReportService::getDriverEfficiencyReport(const std::string& driverId,
                                                      const std::chrono::system_clock::time_point& from,
                                                      const std::chrono::system_clock::time_point& to) {
    Json::Value report;
    report["driver_id"] = driverId;
    report["period_from"] = std::chrono::duration_cast<std::chrono::nanoseconds>(from.time_since_epoch()).count();
    report["period_to"] = std::chrono::duration_cast<std::chrono::nanoseconds>(to.time_since_epoch()).count();

    try {
        // Mock structure
        report["total_orders"] = 0;
        report["completed_orders"] = 0;
        report["cancelled_orders"] = 0;
        report["total_distance_km"] = 0;
        report["total_time_minutes"] = 0;
        report["avg_orders_per_day"] = 0;
        report["on_time_delivery_rate"] = 0;
        report["cash_collection_rate"] = 0;
        report["daily_breakdown"] = Json::Value(Json::arrayValue);
    } catch (const std::exception& e) {
        LOG_ERROR << "Driver efficiency report error: " << e.what();
    }

    return report;
}

Json::Value ReportService::getInventoryReport(const std::string& warehouseId) {
    Json::Value report;

    try {
        Mapper<InventoryStock> stockMapper(db_);
        Criteria criteria;
        if (!warehouseId.empty()) {
            criteria = Criteria(InventoryStock::Cols::warehouseId, CompareOperator::EQ, warehouseId);
        }

        auto stocks = stockMapper.findBy(criteria);

        Json::Value items(Json::arrayValue);
        int totalValue = 0;
        int totalItems = 0;

        for (const auto& stock : stocks) {
            Json::Value item;
            item["product_id"] = stock.getValueOfProductId();
            item["warehouse_id"] = stock.getValueOfWarehouseId();
            item["unit_id"] = stock.getValueOfUnitId();
            item["on_hand"] = stock.getValueOfQuantityOnHand();
            item["reserved"] = stock.getValueOfQuantityReserved();
            item["available"] = stock.getValueOfQuantityOnHand() - stock.getValueOfQuantityReserved();
            item["incoming"] = stock.getValueOfQuantityIncoming();
            item["damaged"] = stock.getValueOfQuantityDamaged();
            item["reorder_level"] = stock.getValueOfReorderLevel();
            item["max_level"] = stock.getValueOfMaxLevel();
            items.append(item);

            totalItems += stock.getValueOfQuantityOnHand();
        }

        report["warehouse_id"] = warehouseId;
        report["total_items"] = totalItems;
        report["total_products"] = stocks.size();
        report["items"] = items;
    } catch (const std::exception& e) {
        LOG_ERROR << "Inventory report error: " << e.what();
    }

    return report;
}

Json::Value ReportService::getLowStockReport(const std::string& warehouseId) {
    Json::Value report;

    try {
        Mapper<InventoryStock> stockMapper(db_);
        Criteria criteria = Criteria(InventoryStock::Cols::quantityOnHand, CompareOperator::LT,
                                     Criteria(InventoryStock::Cols::reorderLevel));
        if (!warehouseId.empty()) {
            criteria = criteria && Criteria(InventoryStock::Cols::warehouseId, CompareOperator::EQ, warehouseId);
        }

        auto stocks = stockMapper.findBy(criteria);

        Json::Value items(Json::arrayValue);
        for (const auto& stock : stocks) {
            Json::Value item;
            item["product_id"] = stock.getValueOfProductId();
            item["warehouse_id"] = stock.getValueOfWarehouseId();
            item["on_hand"] = stock.getValueOfQuantityOnHand();
            item["reorder_level"] = stock.getValueOfReorderLevel();
            item["shortage"] = stock.getValueOfReorderLevel() - stock.getValueOfQuantityOnHand();
            items.append(item);
        }

        report["low_stock_count"] = stocks.size();
        report["items"] = items;
    } catch (const std::exception& e) {
        LOG_ERROR << "Low stock report error: " << e.what();
    }

    return report;
}

Json::Value ReportService::getExpiryReport(int daysAhead) {
    Json::Value report;
    report["days_ahead"] = daysAhead;

    try {
        auto expiryDate = std::chrono::system_clock::now() + std::chrono::hours(24 * daysAhead);

        Mapper<StockMovement> movementMapper(db_);
        auto movements = movementMapper.findBy(
            Criteria(StockMovement::Cols::expiryDate, CompareOperator::LE, expiryDate) &&
            Criteria(StockMovement::Cols::expiryDate, CompareOperator::GT, std::chrono::system_clock::now()) &&
            Criteria(StockMovement::Cols::quantity, CompareOperator::GT, 0)
        );

        Json::Value items(Json::arrayValue);
        for (const auto& m : movements) {
            Json::Value item;
            item["product_id"] = m.getValueOfProductId();
            item["warehouse_id"] = m.getValueOfWarehouseId();
            item["batch_number"] = m.getValueOfBatchNumber();
            item["quantity"] = m.getValueOfQuantity();
            item["expiry_date"] = std::chrono::duration_cast<std::chrono::nanoseconds>(m.getValueOfExpiryDate().time_since_epoch()).count();
            item["days_to_expiry"] = std::chrono::duration_cast<std::chrono::hours>(m.getValueOfExpiryDate() - std::chrono::system_clock::now()).count() / 24;
            items.append(item);
        }

        report["expiring_items_count"] = movements.size();
        report["items"] = items;
    } catch (const std::exception& e) {
        LOG_ERROR << "Expiry report error: " << e.what();
    }

    return report;
}

Json::Value ReportService::getStockMovementReport(const std::chrono::system_clock::time_point& from,
                                                   const std::chrono::system_clock::time_point& to) {
    Json::Value report;
    report["period_from"] = std::chrono::duration_cast<std::chrono::nanoseconds>(from.time_since_epoch()).count();
    report["period_to"] = std::chrono::duration_cast<std::chrono::nanoseconds>(to.time_since_epoch()).count();

    try {
        Mapper<StockMovement> movementMapper(db_);
        auto movements = movementMapper.findBy(
            Criteria(StockMovement::Cols::createdAt, CompareOperator::GE, from) &&
            Criteria(StockMovement::Cols::createdAt, CompareOperator::LE, to),
            SortBy(StockMovement::Cols::createdAt, false), 1000);

        Json::Value items(Json::arrayValue);
        for (const auto& m : movements) {
            Json::Value item;
            item["id"] = m.getValueOfId();
            item["product_id"] = m.getValueOfProductId();
            item["warehouse_id"] = m.getValueOfWarehouseId();
            item["type"] = m.getValueOfType();
            item["quantity"] = m.getValueOfQuantity();
            item["unit_cost"] = m.getValueOfUnitCost();
            item["reference_type"] = m.getValueOfReferenceType();
            item["reference_id"] = m.getValueOfReferenceId();
            item["batch_number"] = m.getValueOfBatchNumber();
            item["created_at"] = std::chrono::duration_cast<std::chrono::nanoseconds>(m.getValueOfCreatedAt().time_since_epoch()).count();
            items.append(item);
        }

        report["movements"] = items;
        report["total_movements"] = movements.size();
    } catch (const std::exception& e) {
        LOG_ERROR << "Stock movement report error: " << e.what();
    }

    return report;
}

Json::Value ReportService::getProfitLossReport(const std::chrono::system_clock::time_point& from,
                                                const std::chrono::system_clock::time_point& to) {
    Json::Value report;
    report["period_from"] = std::chrono::duration_cast<std::chrono::nanoseconds>(from.time_since_epoch()).count();
    report["period_to"] = std::chrono::duration_cast<std::chrono::nanoseconds>(to.time_since_epoch()).count();

    // Mock structure
    report["revenue"]["total_sales"] = 0;
    report["revenue"]["returns"] = 0;
    report["revenue"]["net_sales"] = 0;
    report["cogs"]["opening_stock"] = 0;
    report["cogs"]["purchases"] = 0;
    report["cogs"]["closing_stock"] = 0;
    report["cogs"]["cost_of_goods_sold"] = 0;
    report["gross_profit"] = 0;
    report["gross_margin_percent"] = 0;
    report["expenses"]["operating"] = 0;
    report["expenses"]["delivery"] = 0;
    report["expenses"]["marketing"] = 0;
    report["expenses"]["total"] = 0;
    report["net_profit"] = 0;
    report["net_margin_percent"] = 0;

    return report;
}

Json::Value ReportService::getTaxReport(const std::chrono::system_clock::time_point& from,
                                         const std::chrono::system_clock::time_point& to) {
    Json::Value report;
    report["period_from"] = std::chrono::duration_cast<std::chrono::nanoseconds>(from.time_since_epoch()).count();
    report["period_to"] = std::chrono::duration_cast<std::chrono::nanoseconds>(to.time_since_epoch()).count();

    // Mock structure for Egypt tax reporting
    report["vat"]["output_vat"] = 0;
    report["vat"]["input_vat"] = 0;
    report["vat"]["net_vat_payable"] = 0;
    report["invoices"]["total_count"] = 0;
    report["invoices"]["total_amount"] = 0;
    report["invoices"]["vat_amount"] = 0;

    return report;
}

Json::Value ReportService::getMerchantRankingReport(const std::chrono::system_clock::time_point& from,
                                                     const std::chrono::system_clock::time_point& to,
                                                     int limit) {
    Json::Value report;
    report["period_from"] = std::chrono::duration_cast<std::chrono::nanoseconds>(from.time_since_epoch()).count();
    report["period_to"] = std::chrono::duration_cast<std::chrono::nanoseconds>(to.time_since_epoch()).count();
    report["limit"] = limit;

    try {
        Mapper<Merchant> merchantMapper(db_);
        auto merchants = merchantMapper.findBy(Criteria(Merchant::Cols::status, CompareOperator::EQ, "active"));

        Json::Value rankings(Json::arrayValue);
        for (const auto& merchant : merchants) {
            Json::Value m;
            m["merchant_id"] = merchant.getValueOfId();
            m["shop_name"] = merchant.getValueOfShopName();
            m["total_orders"] = 0;
            m["total_revenue"] = 0;
            m["avg_order_value"] = 0;
            m["current_balance"] = merchant.getValueOfCurrentBalance();
            m["credit_limit"] = merchant.getValueOfCreditLimit();
            m["payment_status"] = merchant.getValueOfCurrentBalance() == 0 ? "current" : "has_balance";
            rankings.append(m);
        }

        report["merchants"] = rankings;
    } catch (const std::exception& e) {
        LOG_ERROR << "Merchant ranking report error: " << e.what();
    }

    return report;
}

Json::Value ReportService::getRealtimeDashboard() {
    Json::Value dashboard;

    try {
        Mapper<Order> orderMapper(db_);
        Mapper<Merchant> merchantMapper(db_);
        Mapper<Driver> driverMapper(db_);
        Mapper<Product> productMapper(db_);

        auto now = std::chrono::system_clock::now();
        auto todayStart = now - std::chrono::hours(24);

        // Today's orders
        auto todayOrders = orderMapper.findBy(Criteria(Order::Cols::createdAt, CompareOperator::GE, todayStart));

        int todayRevenue = 0;
        int pendingOrders = 0;
        int deliveredOrders = 0;

        for (const auto& order : todayOrders) {
            todayRevenue += order.getValueOfTotalAmount();
            if (order.getValueOfStatus() == "pending" || order.getValueOfStatus() == "confirmed") {
                pendingOrders++;
            }
            if (order.getValueOfStatus() == "delivered") {
                deliveredOrders++;
            }
        }

        // Active merchants
        auto activeMerchants = merchantMapper.findBy(Criteria(Merchant::Cols::status, CompareOperator::EQ, "active"));

        // Active drivers
        auto activeDrivers = driverMapper.findBy(Criteria(Driver::Cols::status, CompareOperator::EQ, "active"));

        // Low stock products
        auto lowStockProducts = productMapper.findBy(Criteria(Product::Cols::currentStock, CompareOperator::LT, Criteria(Product::Cols::minStockLevel)));

        dashboard["timestamp"] = std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch()).count();
        dashboard["today"]["revenue"] = todayRevenue;
        dashboard["today"]["orders_count"] = todayOrders.size();
        dashboard["today"]["pending_orders"] = pendingOrders;
        dashboard["today"]["delivered_orders"] = deliveredOrders;
        dashboard["active_merchants"] = activeMerchants.size();
        dashboard["active_drivers"] = activeDrivers.size();
        dashboard["low_stock_alerts"] = lowStockProducts.size();
        dashboard["total_products"] = productMapper.findBy(Criteria(Product::Cols::status, CompareOperator::EQ, "active")).size();

    } catch (const std::exception& e) {
        LOG_ERROR << "Realtime dashboard error: " << e.what();
    }

    return dashboard;
}

Json::Value ReportService::executeAggregationQuery(const std::string& query, const std::vector<std::string>& params) {
    // Would execute raw SQL and return JSON
    return Json::Value();
}