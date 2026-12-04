#include "DriverService.h"
#include <drogon/drogon.h>
#include <drogon/orm/Mapper.h>
#include <drogon/orm/Criteria.h>
#include <models/Driver.h>
#include <models/Order.h>
#include <models/Merchant.h>
#include <models/Wallet.h>
#include <algorithm>
#include <cmath>
#include <limits>

using namespace drogon;
using namespace drogon::orm;
using namespace models;
using namespace services;

DriverService::DriverService(orm::DbClientPtr db) : db_(db) {}

DriverDashboard DriverService::getDashboard(const std::string& driverId) {
    DriverDashboard dashboard;
    dashboard.driverId = driverId;

    try {
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (driver) {
            dashboard.driverName = driver.getValueOfFullName();
            dashboard.cashOnHand = driver.getValueOfCashOnHand();
            dashboard.floatAmount = driver.getValueOfFloatAmount();
        }

        Mapper<Order> orderMapper(db_);
        auto today = std::chrono::system_clock::now();
        auto todayStart = today - std::chrono::hours(today.time_since_epoch().count() % 86400000000000);

        auto orders = orderMapper.findBy(
            Criteria(Order::Cols::driverId, CompareOperator::EQ, driverId) &&
            Criteria(Order::Cols::createdAt, CompareOperator::GE, todayStart)
        );

        dashboard.todayOrdersCount = orders.size();
        dashboard.todayOrders = orders;

        int cashToCollect = 0;
        int cashCollected = 0;

        for (const auto& order : orders) {
            if (order.getValueOfStatus() == "delivered" || order.getValueOfStatus() == "partially_delivered") {
                dashboard.completedCount++;
                cashCollected += order.getValueOfPaidAmount();
            } else {
                dashboard.pendingCount++;
                cashToCollect += order.getValueOfDueAmount();
            }
        }

        dashboard.cashToCollect = cashToCollect;
        dashboard.cashCollected = cashCollected;

    } catch (const std::exception& e) {
        LOG_ERROR << "Get dashboard error: " << e.what();
    }

    return dashboard;
}

std::vector<Order> DriverService::getTodayOrders(const std::string& driverId) {
    try {
        Mapper<Order> orderMapper(db_);
        auto today = std::chrono::system_clock::now();
        auto todayStart = today - std::chrono::hours(today.time_since_epoch().count() % 86400000000000);

        return orderMapper.findBy(
            Criteria(Order::Cols::driverId, CompareOperator::EQ, driverId) &&
            Criteria(Order::Cols::createdAt, CompareOperator::GE, todayStart),
            SortBy(Order::Cols::createdAt, true)
        );
    } catch (...) {
        return {};
    }
}

std::vector<Order> DriverService::getAssignedOrders(const std::string& driverId, const std::string& status) {
    try {
        Mapper<Order> orderMapper(db_);
        Criteria criteria = Criteria(Order::Cols::driverId, CompareOperator::EQ, driverId);
        if (!status.empty()) {
            criteria = criteria && Criteria(Order::Cols::status, CompareOperator::EQ, status);
        }
        return orderMapper.findBy(criteria, SortBy(Order::Cols::createdAt, true));
    } catch (...) {
        return {};
    }
}

OptimizedRoute DriverService::optimizeRoute(const std::string& driverId, const std::vector<std::string>& orderIds) {
    OptimizedRoute route;
    try {
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (!driver) return route;

        double startLat = driver.getValueOfCurrentLatitude();
        double startLng = driver.getValueOfCurrentLongitude();

        Mapper<Order> orderMapper(db_);
        Mapper<Merchant> merchantMapper(db_);

        std::vector<RouteStop> stops;
        for (size_t i = 0; i < orderIds.size(); ++i) {
            auto order = orderMapper.findByPrimaryKey(orderIds[i]);
            if (!order) continue;

            auto merchant = merchantMapper.findByPrimaryKey(order.getValueOfMerchantId());
            if (!merchant) continue;

            RouteStop stop;
            stop.orderId = order.getValueOfId();
            stop.merchantName = merchant.getValueOfShopName();
            stop.address = order.getValueOfDeliveryAddress();
            stop.latitude = order.getValueOfDeliveryLatitude();
            stop.longitude = order.getValueOfDeliveryLongitude();
            stop.sequence = i;
            stop.estimatedDuration = 15; // default 15 min per stop
            stops.push_back(stop);
        }

        if (stops.empty()) return route;

        route = solveTSP(stops, startLat, startLng);
        return route;

    } catch (const std::exception& e) {
        LOG_ERROR << "Optimize route error: " << e.what();
        return route;
    }
}

OptimizedRoute DriverService::reoptimizeRoute(const std::string& driverId, const std::vector<std::string>& remainingOrderIds) {
    return optimizeRoute(driverId, remainingOrderIds);
}

OptimizedRoute DriverService::solveTSP(const std::vector<RouteStop>& stops,
                                        double startLat, double startLng) {
    OptimizedRoute route;

    if (stops.empty()) return route;

    // Nearest neighbor heuristic
    std::vector<RouteStop> unvisited = stops;
    std::vector<RouteStop> path;
    double currentLat = startLat;
    double currentLng = startLng;
    double totalDistance = 0;

    while (!unvisited.empty()) {
        double minDist = std::numeric_limits<double>::max();
        size_t bestIdx = 0;

        for (size_t i = 0; i < unvisited.size(); ++i) {
            double dist = haversineDistance(currentLat, currentLng,
                                            unvisited[i].latitude, unvisited[i].longitude);
            if (dist < minDist) {
                minDist = dist;
                bestIdx = i;
            }
        }

        RouteStop next = unvisited[bestIdx];
        next.sequence = path.size();
        path.push_back(next);
        totalDistance += minDist;
        currentLat = next.latitude;
        currentLng = next.longitude;
        unvisited.erase(unvisited.begin() + bestIdx);
    }

    // 2-opt improvement
    bool improved = true;
    while (improved) {
        improved = false;
        for (size_t i = 1; i < path.size() - 1; ++i) {
            for (size_t j = i + 1; j < path.size(); ++j) {
                double dist1 = haversineDistance(path[i-1].latitude, path[i-1].longitude,
                                                 path[i].latitude, path[i].longitude);
                double dist2 = haversineDistance(path[j].latitude, path[j].longitude,
                                                 path[(j+1)%path.size()].latitude, path[(j+1)%path.size()].longitude);
                double dist3 = haversineDistance(path[i-1].latitude, path[i-1].longitude,
                                                 path[j].latitude, path[j].longitude);
                double dist4 = haversineDistance(path[i].latitude, path[i].longitude,
                                                 path[(j+1)%path.size()].latitude, path[(j+1)%path.size()].longitude);

                if (dist3 + dist4 < dist1 + dist2) {
                    std::reverse(path.begin() + i, path.begin() + j + 1);
                    improved = true;
                }
            }
        }
    }

    // Recalculate total distance
    totalDistance = 0;
    currentLat = startLat;
    currentLng = startLng;
    for (const auto& stop : path) {
        totalDistance += haversineDistance(currentLat, currentLng, stop.latitude, stop.longitude);
        currentLat = stop.latitude;
        currentLng = stop.longitude;
    }

    route.stops = path;
    route.totalDistanceKm = totalDistance;
    route.totalDurationMinutes = static_cast<int>(totalDistance * 2) + path.size() * 15; // rough estimate: 30 km/h + 15 min per stop

    return route;
}

double DriverService::haversineDistance(double lat1, double lon1, double lat2, double lon2) {
    const double R = 6371.0; // Earth radius in km
    double dLat = (lat2 - lat1) * M_PI / 180.0;
    double dLon = (lon2 - lon1) * M_PI / 180.0;
    double a = std::sin(dLat/2) * std::sin(dLat/2) +
               std::cos(lat1 * M_PI / 180.0) * std::cos(lat2 * M_PI / 180.0) *
               std::sin(dLon/2) * std::sin(dLon/2);
    double c = 2 * std::atan2(std::sqrt(a), std::sqrt(1-a));
    return R * c;
}

bool DriverService::recordCollection(const std::string& orderId,
                                      const std::string& driverId,
                                      int amount,
                                      const std::string& paymentMethod,
                                      const std::string& notes) {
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
        Mapper<Merchant> merchantMapper(db_);
        auto merchant = merchantMapper.findByPrimaryKey(order.getValueOfMerchantId());
        if (merchant) {
            int balance = merchant.getValueOfCurrentBalance() - amount;
            merchant.setCurrentBalance(std::max(0, balance));
            merchant.setUpdatedAt(std::chrono::system_clock::now());
            merchantMapper.update(merchant);
        }

        // Update driver cash on hand
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (driver) {
            driver.setCashOnHand(driver.getValueOfCashOnHand() + amount);
            driver.setUpdatedAt(std::chrono::system_clock::now());
            driverMapper.update(driver);
        }

        // TODO: Create collection record

        return true;
    } catch (...) {
        return false;
    }
}

Json::Value DriverService::getCollectionsSummary(const std::string& driverId, const std::string& date) {
    Json::Value summary;
    summary["driver_id"] = driverId;
    summary["date"] = date;

    // TODO: Implement collections query
    summary["total_collected"] = 0;
    summary["cash_collected"] = 0;
    summary["card_collected"] = 0;
    summary["wallet_collected"] = 0;
    summary["collections"] = Json::Value(Json::arrayValue);

    return summary;
}

bool DriverService::submitExpense(const std::string& driverId,
                                   const std::string& type,
                                   int amount,
                                   const std::string& description,
                                   const std::string& receiptUrl,
                                   const std::chrono::system_clock::time_point& expenseDate) {
    try {
        Mapper<DriverExpense> expenseMapper(db_);
        DriverExpense expense;
        expense.setId(Services::AuthService::generateUUID());
        expense.setDriverId(driverId);
        expense.setType(type);
        expense.setAmount(amount);
        expense.setDescription(description);
        expense.setReceiptUrl(receiptUrl);
        expense.setStatus("pending");
        expense.setExpenseDate(expenseDate);
        expense.setCreatedAt(std::chrono::system_clock::now());
        expense.setUpdatedAt(std::chrono::system_clock::now());
        expenseMapper.insert(expense);
        return true;
    } catch (...) {
        return false;
    }
}

std::vector<DriverExpense> DriverService::getExpenses(const std::string& driverId,
                                                       const std::string& status,
                                                       int limit) {
    try {
        Mapper<DriverExpense> expenseMapper(db_);
        Criteria criteria = Criteria(DriverExpense::Cols::driverId, CompareOperator::EQ, driverId);
        if (!status.empty()) {
            criteria = criteria && Criteria(DriverExpense::Cols::status, CompareOperator::EQ, status);
        }
        return expenseMapper.findBy(criteria, SortBy(DriverExpense::Cols::createdAt, false), limit);
    } catch (...) {
        return {};
    }
}

Json::Value DriverService::calculateSettlement(const std::string& driverId, const std::string& date) {
    Json::Value settlement;
    settlement["driver_id"] = driverId;
    settlement["date"] = date;

    try {
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (!driver) return settlement;

        int openingFloat = driver.getValueOfFloatAmount();
        settlement["opening_float"] = openingFloat;

        // Get today's orders
        auto dashboard = getDashboard(driverId);
        int totalSales = 0;
        int cashCollections = 0;
        int creditCollections = 0;
        int returnsValue = 0;

        for (const auto& order : dashboard.todayOrders) {
            totalSales += order.getValueOfTotalAmount();
            if (order.getValueOfPaymentType() == "cash") {
                cashCollections += order.getValueOfPaidAmount();
            }
            creditCollections += 0; // credit collections would be separate
        }

        // Get expenses
        auto expenses = getExpenses(driverId, "approved");
        int totalExpenses = 0;
        for (const auto& exp : expenses) {
            totalExpenses += exp.getValueOfAmount();
        }

        int expectedCash = openingFloat + cashCollections - returnsValue - totalExpenses;

        settlement["total_sales"] = totalSales;
        settlement["cash_collections"] = cashCollections;
        settlement["credit_collections"] = creditCollections;
        settlement["returns_value"] = returnsValue;
        settlement["expenses"] = totalExpenses;
        settlement["expected_cash"] = expectedCash;
        settlement["float_amount"] = openingFloat;

    } catch (const std::exception& e) {
        LOG_ERROR << "Calculate settlement error: " << e.what();
    }

    return settlement;
}

bool DriverService::submitSettlement(const std::string& driverId,
                                      const std::string& date,
                                      int actualCash,
                                      const std::string& notes) {
    try {
        auto settlementData = calculateSettlement(driverId, date);
        int expectedCash = settlementData["expected_cash"].asInt();
        int discrepancy = actualCash - expectedCash;

        Mapper<DriverSettlement> settlementMapper(db_);
        DriverSettlement settlement;
        settlement.setId(Services::AuthService::generateUUID());
        settlement.setDriverId(driverId);
        settlement.setDate(date);
        settlement.setOpeningFloat(settlementData["opening_float"].asInt());
        settlement.setTotalSales(settlementData["total_sales"].asInt());
        settlement.setCashCollections(settlementData["cash_collections"].asInt());
        settlement.setCreditCollections(settlementData["credit_collections"].asInt());
        settlement.setReturnsValue(settlementData["returns_value"].asInt());
        settlement.setExpenses(settlementData["expenses"].asInt());
        settlement.setExpectedCash(expectedCash);
        settlement.setActualCash(actualCash);
        settlement.setDiscrepancy(discrepancy);
        settlement.setStatus("pending");
        settlement.setNotes(notes);
        settlement.setSettledAt(std::chrono::system_clock::now());
        settlement.setCreatedAt(std::chrono::system_clock::now());
        settlement.setUpdatedAt(std::chrono::system_clock::now());
        settlementMapper.insert(settlement);

        // Update driver cash on hand
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (driver) {
            driver.setCashOnHand(actualCash);
            driver.setUpdatedAt(std::chrono::system_clock::now());
            driverMapper.update(driver);
        }

        return true;
    } catch (...) {
        return false;
    }
}

bool DriverService::updateLocation(const std::string& driverId, double lat, double lng) {
    try {
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (!driver) return false;

        driver.setCurrentLatitude(lat);
        driver.setCurrentLongitude(lng);
        driver.setLastLocationUpdate(std::chrono::system_clock::now());
        driver.setUpdatedAt(std::chrono::system_clock::now());
        driverMapper.update(driver);
        return true;
    } catch (...) {
        return false;
    }
}

std::optional<std::pair<double, double>> DriverService::getLastLocation(const std::string& driverId) {
    try {
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (!driver) return std::nullopt;

        return std::make_pair(driver.getValueOfCurrentLatitude(), driver.getValueOfCurrentLongitude());
    } catch (...) {
        return std::nullopt;
    }
}

bool DriverService::startShift(const std::string& driverId) {
    try {
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (!driver) return false;

        driver.setShiftStartAt(std::chrono::system_clock::now());
        driver.setStatus("active");
        driver.setUpdatedAt(std::chrono::system_clock::now());
        driverMapper.update(driver);
        return true;
    } catch (...) {
        return false;
    }
}

bool DriverService::endShift(const std::string& driverId) {
    try {
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (!driver) return false;

        driver.setShiftEndAt(std::chrono::system_clock::now());
        driver.setStatus("inactive");
        driver.setUpdatedAt(std::chrono::system_clock::now());
        driverMapper.update(driver);
        return true;
    } catch (...) {
        return false;
    }
}