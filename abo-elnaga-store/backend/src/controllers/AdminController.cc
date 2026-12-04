#include "AdminController.h"
#include <drogon/drogon.h>
#include <plugins/DatabasePlugin.h>
#include <plugins/RedisPlugin.h>
#include <plugins/JWTPlugin.h>
#include <services/AuthService.h>
#include <services/OrderService.h>
#include <services/SettlementService.h>
#include <services/ReportService.h>
#include <services/PricingService.h>

using namespace drogon;
using namespace plugins;
using namespace services;

AdminController::AdminController() {
    auto dbPlugin = app().getPlugin<DatabasePlugin>();
    auto redisPlugin = app().getPlugin<RedisPlugin>();
    auto jwtPlugin = app().getPlugin<JWTPlugin>();

    if (dbPlugin && jwtPlugin) {
        authService_ = std::make_unique<AuthService>(dbPlugin->getDbClient(), jwtPlugin, redisPlugin);
        pricingService_ = std::make_unique<PricingService>(dbPlugin->getDbClient());
        orderService_ = std::make_unique<OrderService>(dbPlugin->getDbClient(), pricingService_.get());
        settlementService_ = std::make_unique<SettlementService>(dbPlugin->getDbClient());
        reportService_ = std::make_unique<ReportService>(dbPlugin->getDbClient());
    }
}

void AdminController::getDashboard(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto dashboard = reportService_->getRealtimeDashboard();
    auto resp = HttpResponse::newHttpJsonResponse(dashboard);
    callback(resp);
}

void AdminController::getMerchants(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string status = req->getParameter("status");
    int limit = std::stoi(req->getParameter("limit", "50"));
    int offset = std::stoi(req->getParameter("offset", "0"));

    // TODO: Implement merchant listing with filters
    Json::Value response;
    response["merchants"] = Json::Value(Json::arrayValue);
    response["total"] = 0;
    response["limit"] = limit;
    response["offset"] = offset;

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AdminController::getMerchant(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto merchant = authService_->getMerchantById(id);
    if (!merchant) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    Json::Value response;
    response["merchant"] = merchant->toJson();

    // Get credit summary
    if (settlementService_) {
        response["credit"] = settlementService_->getMerchantCreditSummary(id);
    }

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AdminController::updateMerchant(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    bool success = authService_->updateMerchantProfile(id, *json);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Merchant updated" : "Update failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void AdminController::updateMerchantStatus(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("status")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "Status required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string status = (*json)["status"].asString();
    bool success = authService_->updateMerchantStatus(id, status);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Status updated" : "Update failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void AdminController::updateCreditLimit(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!settlementService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("credit_limit")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "Credit limit required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    int limit = (*json)["credit_limit"].asInt();
    std::string adminId = req->getAttribute<std::string>("user_id");

    bool success = settlementService_->updateCreditLimit(id, limit, adminId);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Credit limit updated" : "Update failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void AdminController::updatePaymentTerms(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!settlementService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("payment_terms_days")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "Payment terms days required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    int days = (*json)["payment_terms_days"].asInt();
    std::string adminId = req->getAttribute<std::string>("user_id");

    bool success = settlementService_->updatePaymentTerms(id, days, adminId);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Payment terms updated" : "Update failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void AdminController::getMerchantCredit(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!settlementService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto summary = settlementService_->getMerchantCreditSummary(id);
    auto resp = HttpResponse::newHttpJsonResponse(summary);
    callback(resp);
}

void AdminController::getOrders(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string status = req->getParameter("status");
    std::string merchantId = req->getParameter("merchant_id");
    std::string driverId = req->getParameter("driver_id");
    int limit = std::stoi(req->getParameter("limit", "50"));
    int offset = std::stoi(req->getParameter("offset", "0"));

    // TODO: Implement admin order listing with filters
    Json::Value response;
    response["orders"] = Json::Value(Json::arrayValue);
    response["total"] = 0;
    response["limit"] = limit;
    response["offset"] = offset;

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AdminController::getOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto order = orderService_->getOrderById(id);
    if (!order) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    Json::Value response;
    response["order"] = order->toJson();

    // TODO: Add order items

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AdminController::updateOrderStatus(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("status")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "Status required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string status = (*json)["status"].asString();
    bool success = orderService_->updateOrderStatus(id, status);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Status updated" : "Update failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void AdminController::assignDriver(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("driver_id")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "Driver ID required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string driverId = (*json)["driver_id"].asString();
    bool success = orderService_->assignDriver(id, driverId);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Driver assigned" : "Assignment failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void AdminController::printOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    // TODO: Generate printable HTML/PDF
    Json::Value response;
    response["error"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void AdminController::getDrivers(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Implement driver listing
    Json::Value response;
    response["drivers"] = Json::Value(Json::arrayValue);
    response["total"] = 0;
    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AdminController::getDriver(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto driver = authService_->getDriverById(id);
    if (!driver) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    Json::Value response;
    response["driver"] = driver->toJson();

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AdminController::updateDriver(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    bool success = authService_->updateDriverProfile(id, *json);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Driver updated" : "Update failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void AdminController::updateDriverStatus(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("status")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "Status required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string status = (*json)["status"].asString();
    bool success = authService_->updateDriverStatus(id, status);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Status updated" : "Update failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void AdminController::getProducts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Implement product listing with filters
    Json::Value response;
    response["products"] = Json::Value(Json::arrayValue);
    response["total"] = 0;
    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AdminController::getProduct(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    // TODO: Implement
    Json::Value response;
    response["error"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void AdminController::createProduct(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Implement
    Json::Value response;
    response["error"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void AdminController::updateProduct(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    // TODO: Implement
    Json::Value response;
    response["error"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void AdminController::deleteProduct(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    // TODO: Implement
    Json::Value response;
    response["error"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void AdminController::uploadPrices(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Parse Excel/CSV and update price tiers
    Json::Value response;
    response["success"] = false;
    response["message"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void AdminController::getInventory(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string warehouseId = req->getParameter("warehouse_id");
    auto report = reportService_->getInventoryReport(warehouseId);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void AdminController::getLowStock(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string warehouseId = req->getParameter("warehouse_id");
    auto report = reportService_->getLowStockReport(warehouseId);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void AdminController::getExpiry(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    int days = std::stoi(req->getParameter("days", "30"));
    auto report = reportService_->getExpiryReport(days);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void AdminController::createDispatchNote(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Implement
    Json::Value response;
    response["error"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void AdminController::getDispatchNotes(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Implement
    Json::Value response;
    response["dispatch_notes"] = Json::Value(Json::arrayValue);
    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AdminController::getSettlements(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!settlementService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string status = req->getParameter("status", "pending");
    int limit = std::stoi(req->getParameter("limit", "50"));

    auto settlements = settlementService_->getPendingSettlements(limit);

    Json::Value response;
    Json::Value settlementsJson(Json::arrayValue);
    for (const auto& s : settlements) {
        settlementsJson.append(s.toJson());
    }
    response["settlements"] = settlementsJson;
    response["total"] = settlements.size();

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AdminController::getSettlement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    // TODO: Implement
    Json::Value response;
    response["error"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void AdminController::approveSettlement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!settlementService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string adminId = req->getAttribute<std::string>("user_id");
    bool success = settlementService_->approveSettlement(id, adminId);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Settlement approved" : "Approval failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void AdminController::rejectSettlement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!settlementService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    std::string reason = json ? (*json)["reason"].asString() : "Rejected by admin";
    std::string adminId = req->getAttribute<std::string>("user_id");

    bool success = settlementService_->rejectSettlement(id, adminId, reason);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Settlement rejected" : "Rejection failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void AdminController::getDailySettlement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& date) {
    if (!settlementService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto summary = settlementService_->getDailySettlementSummary(date);
    Json::Value response;
    response["date"] = summary.date;
    response["total_drivers"] = summary.totalDrivers;
    response["total_opening_float"] = summary.totalOpeningFloat;
    response["total_expected_cash"] = summary.totalExpectedCash;
    response["total_actual_cash"] = summary.totalActualCash;
    response["total_discrepancy"] = summary.totalDiscrepancy;
    response["total_sales"] = summary.totalSales;
    response["total_collections"] = summary.totalCollections;
    response["total_returns"] = summary.totalReturns;
    response["total_expenses"] = summary.totalExpenses;
    response["driver_settlements"] = summary.driverSettlements;

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AdminController::getDiscrepancies(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!settlementService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string date = req->getParameter("date");
    if (date.empty()) {
        // Today
        auto now = std::chrono::system_clock::now();
        auto timeT = std::chrono::system_clock::to_time_t(now);
        std::tm tm = *std::localtime(&timeT);
        char buffer[11];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &tm);
        date = buffer;
    }

    auto report = settlementService_->getDiscrepancyReport(date);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void AdminController::getSalesReport(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");
    std::string groupBy = req->getParameter("group_by", "day");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getSalesReport(from, to, groupBy);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void AdminController::getTopProducts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");
    int limit = std::stoi(req->getParameter("limit", "20"));
    std::string sortBy = req->getParameter("sort_by", "quantity");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getTopProductsReport(from, to, limit, sortBy);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void AdminController::getDriverPerformance(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getDriverPerformanceReport(from, to);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void AdminController::getAgingReport(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!settlementService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto reports = settlementService_->getAgingReport();

    Json::Value response;
    Json::Value reportsJson(Json::arrayValue);
    for (const auto& r : reports) {
        Json::Value item;
        item["merchant_id"] = r.merchantId;
        item["shop_name"] = r.shopName;
        item["current_balance"] = r.currentBalance;
        item["credit_limit"] = r.creditLimit;
        item["overdue_1_30"] = r.overdue1_30;
        item["overdue_31_60"] = r.overdue31_60;
        item["overdue_61_90"] = r.overdue61_90;
        item["overdue_90_plus"] = r.overdue90plus;
        item["status"] = r.status;
        reportsJson.append(item);
    }
    response["aging_report"] = reportsJson;
    response["total_merchants"] = reports.size();

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AdminController::getCashFlow(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!settlementService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = settlementService_->getCashFlowReport(from, to);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void AdminController::getTaxReport(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getTaxReport(from, to);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void AdminController::getRegions(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Implement
    Json::Value response;
    response["regions"] = Json::Value(Json::arrayValue);
    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AdminController::createRegion(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Implement
    Json::Value response;
    response["error"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void AdminController::updateRegion(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    // TODO: Implement
    Json::Value response;
    response["error"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}