#include "MerchantController.h"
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

MerchantController::MerchantController() {
    auto dbPlugin = app().getPlugin<DatabasePlugin>();
    auto redisPlugin = app().getPlugin<RedisPlugin>();
    auto jwtPlugin = app().getPlugin<JWTPlugin>();

    if (dbPlugin && jwtPlugin) {
        authService_ = std::make_unique<AuthService>(dbPlugin->getDbClient(), jwtPlugin, redisPlugin);
        pricingService_ = std::make_unique<PricingService>(dbPlugin->getDbClient());
        orderService_ = std::make_unique<OrderService>(dbPlugin->getDbClient(), pricingService_.get());
    }
}

void MerchantController::getProfile(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty() || !authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto user = authService_->getUserById(userId);
    if (!user) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    Json::Value response;
    response["user"] = user->toJson();

    auto merchant = authService_->getMerchantByUserId(userId);
    if (merchant) {
        response["merchant"] = merchant->toJson();
    }

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void MerchantController::updateProfile(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty() || !authService_) {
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

    bool success = authService_->updateUserProfile(userId, *json);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Profile updated" : "Update failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void MerchantController::getShop(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty() || !authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto merchant = authService_->getMerchantByUserId(userId);
    if (!merchant) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    Json::Value response;
    response["shop"] = merchant->toJson();

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void MerchantController::updateShop(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty() || !authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto merchant = authService_->getMerchantByUserId(userId);
    if (!merchant) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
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

    bool success = authService_->updateMerchantProfile(merchant->getValueOfId(), *json);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Shop updated" : "Update failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void MerchantController::getOrders(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty() || !authService_ || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto merchant = authService_->getMerchantByUserId(userId);
    if (!merchant) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    std::string status = req->getParameter("status");
    int limit = std::stoi(req->getParameter("limit", "50"));
    int offset = std::stoi(req->getParameter("offset", "0"));

    auto orders = orderService_->getOrdersByMerchant(merchant->getValueOfId(), status, limit, offset);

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

void MerchantController::getOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty() || !authService_ || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto merchant = authService_->getMerchantByUserId(userId);
    if (!merchant) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    auto order = orderService_->getOrderById(id);
    if (!order || order->getValueOfMerchantId() != merchant->getValueOfId()) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    Json::Value response;
    response["order"] = order->toJson();

    // Get order items
    // TODO: Fetch order items

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void MerchantController::createOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty() || !authService_ || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto merchant = authService_->getMerchantByUserId(userId);
    if (!merchant) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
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

    OrderService::CreateOrderRequest request;
    request.merchantId = merchant->getValueOfId();
    request.paymentType = (*json)["payment_type"].asString();
    request.deliveryAddress = (*json)["delivery_address"].asString();
    request.deliveryLatitude = (*json)["delivery_latitude"].asDouble();
    request.deliveryLongitude = (*json)["delivery_longitude"].asDouble();
    request.deliveryNotes = (*json)["delivery_notes"].asString();
    request.walletAmount = (*json)["wallet_amount"].asInt();

    // Parse promised delivery time
    if ((*json).isMember("promised_delivery_at")) {
        int64_t timestamp = (*json)["promised_delivery_at"].asInt64();
        request.promisedDeliveryAt = std::chrono::system_clock::time_point(std::chrono::nanoseconds(timestamp));
    } else {
        request.promisedDeliveryAt = std::chrono::system_clock::now() + std::chrono::hours(24);
    }

    // Parse items
    if ((*json).isMember("items") && (*json)["items"].isArray()) {
        for (const auto& item : (*json)["items"]) {
            CartItemPricing ci;
            ci.productId = item["product_id"].asString();
            ci.unitId = item["unit_id"].asString();
            ci.quantity = item["quantity"].asInt();
            ci.piecesQuantity = item["pieces_quantity"].asInt();
            ci.unitPrice = item["unit_price"].asInt();
            ci.lineTotal = item["line_total"].asInt();
            ci.taxAmount = item["tax_amount"].asInt();
            ci.discountAmount = item["discount_amount"].asInt();
            // Parse applied offer if present
            request.items.push_back(ci);
        }
    }

    auto result = orderService_->createOrder(request);

    Json::Value response;
    response["success"] = result.success;
    response["message"] = result.message;
    if (result.order) {
        response["order"] = result.order->toJson();
    }
    if (result.pricing) {
        response["pricing"]["subtotal"] = result.pricing->subtotal;
        response["pricing"]["discount"] = result.pricing->totalDiscount;
        response["pricing"]["tax"] = result.pricing->taxAmount;
        response["pricing"]["total"] = result.pricing->total;
        response["pricing"]["cashback"] = result.pricing->cashbackEarned;
        response["pricing"]["loyalty_points"] = result.pricing->loyaltyPointsEarned;
    }

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!result.success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void MerchantController::cancelOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty() || !authService_ || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    std::string reason = json ? (*json)["reason"].asString() : "Cancelled by merchant";

    bool success = orderService_->cancelOrder(id, userId, reason);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Order cancelled" : "Cancellation failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) resp->setStatusCode(k400BadRequest);
    callback(resp);
}

void MerchantController::reorder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    // Get original order and create new one with same items
    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty() || !authService_ || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto merchant = authService_->getMerchantByUserId(userId);
    if (!merchant) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    auto order = orderService_->getOrderById(id);
    if (!order || order->getValueOfMerchantId() != merchant->getValueOfId()) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    // TODO: Fetch order items and create new order
    Json::Value response;
    response["success"] = false;
    response["message"] = "Reorder not yet implemented";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void MerchantController::getInvoices(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Implement
    Json::Value response;
    response["invoices"] = Json::Value(Json::arrayValue);
    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void MerchantController::getInvoice(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    // TODO: Implement
    Json::Value response;
    response["error"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void MerchantController::downloadInvoice(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    // TODO: Implement PDF generation
    Json::Value response;
    response["error"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void MerchantController::getStatement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty() || !authService_ || !orderService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto merchant = authService_->getMerchantByUserId(userId);
    if (!merchant) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30); // last 30 days
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto statement = orderService_->getMerchantStatement(merchant->getValueOfId(), from, to);

    auto resp = HttpResponse::newHttpJsonResponse(statement);
    callback(resp);
}

void MerchantController::getWallet(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty() || !authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto merchant = authService_->getMerchantByUserId(userId);
    if (!merchant) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    // TODO: Fetch wallet
    Json::Value response;
    response["wallet"]["balance"] = 0;
    response["wallet"]["pending_balance"] = 0;
    response["wallet"]["available_balance"] = 0;
    response["wallet"]["currency"] = "EGP";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void MerchantController::getWalletTransactions(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Implement
    Json::Value response;
    response["transactions"] = Json::Value(Json::arrayValue);
    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void MerchantController::getLoyalty(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Implement
    Json::Value response;
    response["loyalty"]["current_points"] = 0;
    response["loyalty"]["lifetime_earned"] = 0;
    response["loyalty"]["lifetime_redeemed"] = 0;
    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void MerchantController::getLoyaltyTransactions(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Implement
    Json::Value response;
    response["transactions"] = Json::Value(Json::arrayValue);
    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void MerchantController::redeemLoyalty(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // TODO: Implement
    Json::Value response;
    response["success"] = false;
    response["message"] = "Not implemented";
    auto resp = HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(k501NotImplemented);
    callback(resp);
}

void MerchantController::calculateCart(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty() || !authService_ || !pricingService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Unauthorized"}});
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto merchant = authService_->getMerchantByUserId(userId);
    if (!merchant) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("items")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::vector<CartItemPricing> items;
    if ((*json)["items"].isArray()) {
        for (const auto& item : (*json)["items"]) {
            CartItemPricing ci;
            ci.productId = item["product_id"].asString();
            ci.unitId = item["unit_id"].asString();
            ci.quantity = item["quantity"].asInt();
            items.push_back(ci);
        }
    }

    auto result = pricingService_->calculateCartPrice(items, merchant->getValueOfId());

    Json::Value response;
    response["subtotal"] = result.subtotal;
    response["discount"] = result.totalDiscount;
    response["tax"] = result.taxAmount;
    response["total"] = result.total;
    response["cashback"] = result.cashbackEarned;
    response["loyalty_points"] = result.loyaltyPointsEarned;

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}