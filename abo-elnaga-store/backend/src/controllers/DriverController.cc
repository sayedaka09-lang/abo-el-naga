#include "DriverController.h"
#include <drogon/drogon.h>
#include <plugins/DatabasePlugin.h>
#include <plugins/RedisPlugin.h>
#include <plugins/JWTPlugin.h>
#include <services/AuthService.h>
#include <services/DriverService.h>
#include <services/OrderService.h>
#include <services/PricingService.h>

using namespace drogon;
using namespace plugins;
using namespace services;

DriverController::DriverController() {
    auto dbPlugin = app().getPlugin<DatabasePlugin>();
    auto redisPlugin = app().getPlugin<RedisPlugin>();
    auto jwtPlugin = app().getPlugin<JWTPlugin>();

    if (dbPlugin && jwtPlugin) {
        authService_ = std::make_unique<AuthService>(dbPlugin->getDbClient(), jwtPlugin, redisPlugin);
        pricingService_ = std::make_unique<PricingService>(dbPlugin->getDbClient());
        orderService_ = std::make_unique<OrderService>(dbPlugin->getDbClient(), pricingService_.get());
        driverService_ = std::make_unique<DriverService>(dbPlugin->getDbClient());
    }
}

void DriverController::getDashboard(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string userId = req->getAttribute<std::string>("user_id");
    std::string driverId = req->getAttribute<std::string>("merchant_id"); // driverId stored in merchant_id attr for driver role

    if (userId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto dashboard = driverService_->getDashboard(driverId);

    Json::Value response;
    response["driver_id"] = dashboard.driverId;
    response["driver_name"] = dashboard.driverName;
    response["today_orders_count"] = dashboard.todayOrdersCount;
    response["completed_count"] = dashboard.completedCount;
    response["pending_count"] = dashboard.pendingCount;
    response["cash_to_collect"] = dashboard.cashToCollect;
    response["cash_collected"] = dashboard.cashCollected;
    response["cash_on_hand"] = dashboard.cashOnHand;
    response["float_amount"] = dashboard.floatAmount;

    Json::Value ordersJson(Json::arrayValue);
    for (const auto& order : dashboard.todayOrders) {
        ordersJson.append(order.toJson());
    }
    response["today_orders"] = ordersJson;

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void DriverController::getTodayOrders(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto orders = driverService_->getTodayOrders(driverId);

    Json::Value response;
    Json::Value ordersJson(Json::arrayValue);
    for (const auto& order : orders) {
        ordersJson.append(order.toJson());
    }
    response["orders"] = ordersJson;
    response["total"] = orders.size();

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void DriverController::getAssignedOrders(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");
    std::string status = req->getParameter("status");

    if (driverId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto orders = driverService_->getAssignedOrders(driverId, status);

    Json::Value response;
    Json::Value ordersJson(Json::arrayValue);
    for (const auto& order : orders) {
        ordersJson.append(order.toJson());
    }
    response["orders"] = ordersJson;
    response["total"] = orders.size();

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void DriverController::getOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto order = orderService_->getOrderById(id);
    if (!order || order->getValueOfDriverId() != driverId) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    Json::Value response;
    response["order"] = order->toJson();

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void DriverController::optimizeRoute(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("order_ids") || !(*json)["order_ids"].isArray()) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "order_ids array required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::vector<std::string> orderIds;
    for (const auto& id : (*json)["order_ids"]) {
        orderIds.push_back(id.asString());
    }

    auto route = driverService_->optimizeRoute(driverId, orderIds);

    Json::Value response;
    response["total_distance_km"] = route.totalDistanceKm;
    response["total_duration_minutes"] = route.totalDurationMinutes;
    response["polyline"] = route.polyline;

    Json::Value stopsJson(Json::arrayValue);
    for (const auto& stop : route.stops) {
        Json::Value s;
        s["order_id"] = stop.orderId;
        s["merchant_name"] = stop.merchantName;
        s["address"] = stop.address;
        s["latitude"] = stop.latitude;
        s["longitude"] = stop.longitude;
        s["sequence"] = stop.sequence;
        s["estimated_duration"] = stop.estimatedDuration;
        stopsJson.append(s);
    }
    response["stops"] = stopsJson;

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void DriverController::markOutForDelivery(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    bool success = orderService_->markOutForDelivery(id, driverId);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Marked as out for delivery" : "Failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void DriverController::deliverOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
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

    std::vector<OrderService::DeliveredItem> items;
    if ((*json).isMember("items") && (*json)["items"].isArray()) {
        for (const auto& item : (*json)["items"]) {
            OrderService::DeliveredItem di;
            di.orderItemId = item["order_item_id"].asString();
            di.deliveredQuantity = item["delivered_quantity"].asInt();
            items.push_back(di);
        }
    }

    std::string proofType = (*json)["proof_type"].asString();
    std::string proofData = (*json)["proof_data"].asString();
    std::string proofImageUrl = (*json)["proof_image_url"].asString();
    double latitude = (*json)["latitude"].asDouble();
    double longitude = (*json)["longitude"].asDouble();

    bool success = orderService_->deliverOrder(id, driverId, items, proofType, proofData, proofImageUrl, latitude, longitude);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Delivery recorded" : "Failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void DriverController::returnItems(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("items") || !(*json)["items"].isArray()) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "items array required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::vector<OrderService::ReturnedItem> items;
    for (const auto& item : (*json)["items"]) {
        OrderService::ReturnedItem ri;
        ri.orderItemId = item["order_item_id"].asString();
        ri.returnedQuantity = item["returned_quantity"].asInt();
        ri.reason = item["reason"].asString();
        items.push_back(ri);
    }

    bool success = orderService_->returnItems(id, driverId, items, "returned_by_driver");

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Return recorded" : "Failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void DriverController::recordCollection(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("amount")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "Amount required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    int amount = (*json)["amount"].asInt();
    std::string paymentMethod = (*json)["payment_method"].asString();
    std::string notes = (*json)["notes"].asString();

    bool success = driverService_->recordCollection(id, driverId, amount, paymentMethod, notes);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Collection recorded" : "Failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void DriverController::getCollections(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");
    std::string date = req->getParameter("date");

    if (driverId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    if (date.empty()) {
        auto now = std::chrono::system_clock::now();
        auto timeT = std::chrono::system_clock::to_time_t(now);
        std::tm tm = *std::localtime(&timeT);
        char buffer[11];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &tm);
        date = buffer;
    }

    auto summary = driverService_->getCollectionsSummary(driverId, date);

    auto resp = HttpResponse::newHttpJsonResponse(summary);
    callback(resp);
}

void DriverController::submitExpense(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("type") || !(*json).isMember("amount")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "Type and amount required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string type = (*json)["type"].asString();
    int amount = (*json)["amount"].asInt();
    std::string description = (*json)["description"].asString();
    std::string receiptUrl = (*json)["receipt_url"].asString();
    std::chrono::system_clock::time_point expenseDate = std::chrono::system_clock::now();

    if ((*json).isMember("expense_date")) {
        expenseDate = std::chrono::system_clock::time_point(std::chrono::nanoseconds((*json)["expense_date"].asInt64()));
    }

    bool success = driverService_->submitExpense(driverId, type, amount, description, receiptUrl, expenseDate);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Expense submitted" : "Failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void DriverController::getExpenses(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");
    std::string status = req->getParameter("status");
    int limit = std::stoi(req->getParameter("limit", "50"));

    if (driverId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto expenses = driverService_->getExpenses(driverId, status, limit);

    Json::Value response;
    Json::Value expensesJson(Json::arrayValue);
    for (const auto& exp : expenses) {
        expensesJson.append(exp.toJson());
    }
    response["expenses"] = expensesJson;
    response["total"] = expenses.size();

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void DriverController::getSettlement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& date) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto settlement = driverService_->calculateSettlement(driverId, date);

    auto resp = HttpResponse::newHttpJsonResponse(settlement);
    callback(resp);
}

void DriverController::submitSettlement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("date") || !(*json).isMember("actual_cash")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "Date and actual_cash required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string date = (*json)["date"].asString();
    int actualCash = (*json)["actual_cash"].asInt();
    std::string notes = (*json)["notes"].asString();

    bool success = driverService_->submitSettlement(driverId, date, actualCash, notes);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Settlement submitted" : "Failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void DriverController::updateLocation(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("latitude") || !(*json).isMember("longitude")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "Latitude and longitude required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    double lat = (*json)["latitude"].asDouble();
    double lng = (*json)["longitude"].asDouble();

    bool success = driverService_->updateLocation(driverId, lat, lng);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Location updated" : "Failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void DriverController::startShift(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    bool success = driverService_->startShift(driverId);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Shift started" : "Failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void DriverController::endShift(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string driverId = req->getAttribute<std::string>("merchant_id");

    if (driverId.empty() || !driverService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    bool success = driverService_->endShift(driverId);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Shift ended" : "Failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}