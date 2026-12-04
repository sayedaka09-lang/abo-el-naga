#include "OrderController.h"
#include <drogon/drogon.h>
#include <plugins/DatabasePlugin.h>
#include <plugins/RedisPlugin.h>
#include <plugins/JWTPlugin.h>
#include <services/AuthService.h>
#include <services/OrderService.h>
#include <services/PricingService.h>

using namespace drogon;
using namespace plugins;
using namespace services;

OrderController::OrderController() {
    auto dbPlugin = app().getPlugin<DatabasePlugin>();
    auto redisPlugin = app().getPlugin<RedisPlugin>();
    auto jwtPlugin = app().getPlugin<JWTPlugin>();

    if (dbPlugin && jwtPlugin) {
        authService_ = std::make_unique<AuthService>(dbPlugin->getDbClient(), jwtPlugin, redisPlugin);
        pricingService_ = std::make_unique<PricingService>(dbPlugin->getDbClient());
        orderService_ = std::make_unique<OrderService>(dbPlugin->getDbClient(), pricingService_.get());
    }
}

void OrderController::getOrders(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string userId = req->getAttribute<std::string>("user_id");
    std::string role = req->getAttribute<std::string>("user_role");
    std::string merchantId = req->getAttribute<std::string>("merchant_id");

    if (userId.empty() || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    std::string status = req->getParameter("status");
    int limit = std::stoi(req->getParameter("limit", "50"));
    int offset = std::stoi(req->getParameter("offset", "0"));

    std::vector<models::Order> orders;

    if (role == "merchant") {
        orders = orderService_->getOrdersByMerchant(merchantId, status, limit, offset);
    } else if (role == "driver") {
        orders = orderService_->getOrdersByDriver(merchantId, status, limit, offset); // merchantId attr holds driverId for driver role
    } else if (role == "admin") {
        // Admin can see all - would need a different method
        orders = {};
    }

    Json::Value response;
    Json::Value ordersJson(Json::arrayValue);
    for (const auto& order : orders) {
        ordersJson.append(order.toJson());
    }
    response["orders"] = ordersJson;
    response["total"] = orders.size();
    response["limit"] = limit;
    response["offset"] = offset;

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void OrderController::getOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string userId = req->getAttribute<std::string>("user_id");
    std::string role = req->getAttribute<std::string>("user_role");
    std::string merchantId = req->getAttribute<std::string>("merchant_id");

    if (userId.empty() || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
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

    // Check permissions
    if (role == "merchant" && order->getValueOfMerchantId() != merchantId) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Forbidden"}});
        resp->setStatusCode(k403Forbidden);
        callback(resp);
        return;
    }
    if (role == "driver" && order->getValueOfDriverId() != merchantId) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Forbidden"}});
        resp->setStatusCode(k403Forbidden);
        callback(resp);
        return;
    }

    Json::Value response;
    response["order"] = order->toJson();

    // TODO: Add order items

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void OrderController::getOrderItems(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    // TODO: Implement
    Json::Value response;
    response["items"] = Json::Value(Json::arrayValue);
    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void OrderController::confirmOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string userId = req->getAttribute<std::string>("user_id");
    std::string role = req->getAttribute<std::string>("user_role");

    if (userId.empty() || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    if (role != "admin") {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Forbidden"}});
        resp->setStatusCode(k403Forbidden);
        callback(resp);
        return;
    }

    bool success = orderService_->confirmOrder(id, userId);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Order confirmed" : "Confirmation failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void OrderController::cancelOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string userId = req->getAttribute<std::string>("user_id");
    std::string role = req->getAttribute<std::string>("user_role");

    if (userId.empty() || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    std::string reason = json ? (*json)["reason"].asString() : "Cancelled";

    bool success = false;
    if (role == "admin" || role == "merchant") {
        success = orderService_->cancelOrder(id, userId, reason);
    }

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Order cancelled" : "Cancellation failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void OrderController::assignDriver(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string userId = req->getAttribute<std::string>("user_id");
    std::string role = req->getAttribute<std::string>("user_role");

    if (userId.empty() || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    if (role != "admin") {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Forbidden"}});
        resp->setStatusCode(k403Forbidden);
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

void OrderController::updateStatus(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string userId = req->getAttribute<std::string>("user_id");
    std::string role = req->getAttribute<std::string>("user_role");

    if (userId.empty() || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    if (role != "admin") {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Forbidden"}});
        resp->setStatusCode(k403Forbidden);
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

void OrderController::printOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    // TODO: Generate printable HTML
    Json::Value response;
    response["error"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void OrderController::generateInvoice(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string userId = req->getAttribute<std::string>("user_id");
    std::string role = req->getAttribute<std::string>("user_role");

    if (userId.empty() || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    if (role != "admin") {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Forbidden"}});
        resp->setStatusCode(k403Forbidden);
        callback(resp);
        return;
    }

    auto invoice = orderService_->generateInvoice(id);
    if (!invoice) {
        Json::Value response;
        response["error"] = "Cannot generate invoice for this order";
        auto resp = HttpResponse::newHttpJsonResponse(response);
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    Json::Value response;
    response["invoice"] = invoice->toJson();

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void OrderController::getInvoice(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string userId = req->getAttribute<std::string>("user_id");
    std::string role = req->getAttribute<std::string>("user_role");

    if (userId.empty() || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto invoice = orderService_->getInvoiceByOrder(id);
    if (!invoice) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    Json::Value response;
    response["invoice"] = invoice->toJson();

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}