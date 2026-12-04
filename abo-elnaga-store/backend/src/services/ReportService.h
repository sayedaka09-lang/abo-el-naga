#pragma once

#include <drogon/drogon.h>
#include <string>
#include <chrono>
#include <vector>

namespace services {

class ReportService {
public:
    explicit ReportService(drogon::orm::DbClientPtr db);

    // Sales Reports
    Json::Value getSalesReport(const std::chrono::system_clock::time_point& from,
                                const std::chrono::system_clock::time_point& to,
                                const std::string& groupBy = "day"); // day, week, month, product, category, merchant, driver

    Json::Value getTopProductsReport(const std::chrono::system_clock::time_point& from,
                                      const std::chrono::system_clock::time_point& to,
                                      int limit = 20,
                                      const std::string& sortBy = "quantity"); // quantity, revenue, margin

    Json::Value getCategoryPerformanceReport(const std::chrono::system_clock::time_point& from,
                                              const std::chrono::system_clock::time_point& to);

    // Driver Performance
    Json::Value getDriverPerformanceReport(const std::chrono::system_clock::time_point& from,
                                            const std::chrono::system_clock::time_point& to);

    Json::Value getDriverEfficiencyReport(const std::string& driverId,
                                           const std::chrono::system_clock::time_point& from,
                                           const std::chrono::system_clock::time_point& to);

    // Inventory Reports
    Json::Value getInventoryReport(const std::string& warehouseId = "");
    Json::Value getLowStockReport(const std::string& warehouseId = "");
    Json::Value getExpiryReport(int daysAhead = 30);
    Json::Value getStockMovementReport(const std::chrono::system_clock::time_point& from,
                                        const std::chrono::system_clock::time_point& to);

    // Financial Reports
    Json::Value getProfitLossReport(const std::chrono::system_clock::time_point& from,
                                     const std::chrono::system_clock::time_point& to);
    Json::Value getTaxReport(const std::chrono::system_clock::time_point& from,
                              const std::chrono::system_clock::time_point& to);

    // Merchant Reports
    Json::Value getMerchantRankingReport(const std::chrono::system_clock::time_point& from,
                                          const std::chrono::system_clock::time_point& to,
                                          int limit = 50);

    // Real-time Dashboard
    Json::Value getRealtimeDashboard();

private:
    drogon::orm::DbClientPtr db_;

    Json::Value executeAggregationQuery(const std::string& query, const std::vector<std::string>& params);
};

} // namespace services