#pragma once

#include <drogon/drogon.h>
#include <models/Driver.h>
#include <models/Order.h>
#include <string>
#include <vector>
#include <optional>

namespace services {

struct RouteStop {
    std::string orderId;
    std::string merchantName;
    std::string address;
    double latitude;
    double longitude;
    int sequence;
    int estimatedDuration; // minutes
};

struct OptimizedRoute {
    std::vector<RouteStop> stops;
    double totalDistanceKm;
    int totalDurationMinutes;
    std::string polyline; // encoded polyline for map
};

struct DriverDashboard {
    std::string driverId;
    std::string driverName;
    int todayOrdersCount;
    int completedCount;
    int pendingCount;
    int cashToCollect;
    int cashCollected;
    int cashOnHand;
    int floatAmount;
    std::vector<models::Order> todayOrders;
};

class DriverService {
public:
    explicit DriverService(drogon::orm::DbClientPtr db);

    // Driver dashboard
    DriverDashboard getDashboard(const std::string& driverId);
    std::vector<models::Order> getTodayOrders(const std::string& driverId);
    std::vector<models::Order> getAssignedOrders(const std::string& driverId, const std::string& status = "");

    // Route optimization
    OptimizedRoute optimizeRoute(const std::string& driverId, const std::vector<std::string>& orderIds);
    OptimizedRoute reoptimizeRoute(const std::string& driverId, const std::vector<std::string>& remainingOrderIds);

    // Collections
    bool recordCollection(const std::string& orderId,
                          const std::string& driverId,
                          int amount,
                          const std::string& paymentMethod,
                          const std::string& notes);
    Json::Value getCollectionsSummary(const std::string& driverId, const std::string& date);

    // Expenses
    bool submitExpense(const std::string& driverId,
                        const std::string& type,
                        int amount,
                        const std::string& description,
                        const std::string& receiptUrl,
                        const std::chrono::system_clock::time_point& expenseDate);
    std::vector<models::DriverExpense> getExpenses(const std::string& driverId,
                                                    const std::string& status = "",
                                                    int limit = 50);

    // Settlement
    Json::Value calculateSettlement(const std::string& driverId, const std::string& date);
    bool submitSettlement(const std::string& driverId,
                           const std::string& date,
                           int actualCash,
                           const std::string& notes);

    // Location tracking
    bool updateLocation(const std::string& driverId, double lat, double lng);
    std::optional<std::pair<double, double>> getLastLocation(const std::string& driverId);

    // Shift management
    bool startShift(const std::string& driverId);
    bool endShift(const std::string& driverId);

private:
    drogon::orm::DbClientPtr db_;

    // Route optimization using nearest neighbor + 2-opt
    OptimizedRoute solveTSP(const std::vector<RouteStop>& stops,
                            double startLat, double startLng);
    double haversineDistance(double lat1, double lon1, double lat2, double lon2);
};

} // namespace services