#include "AuthController.h"
#include <drogon/drogon.h>
#include <plugins/DatabasePlugin.h>
#include <plugins/RedisPlugin.h>
#include <plugins/JWTPlugin.h>
#include <services/AuthService.h>
#include <services/PricingService.h>
#include <services/OrderService.h>
#include <services/DriverService.h>
#include <services/SettlementService.h>
#include <services/ReportService.h>

using namespace drogon;
using namespace plugins;
using namespace services;

AuthController::AuthController() {
    auto dbPlugin = app().getPlugin<DatabasePlugin>();
    auto redisPlugin = app().getPlugin<RedisPlugin>();
    auto jwtPlugin = app().getPlugin<JWTPlugin>();

    if (dbPlugin && jwtPlugin) {
        authService_ = std::make_unique<AuthService>(dbPlugin->getDbClient(), jwtPlugin, redisPlugin);
    }
}

void AuthController::login(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Service unavailable"},
            {"message", "Auth service not initialized"}
        });
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !json->isMember("email") || !json->isMember("password")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Bad Request"},
            {"message", "Email and password are required"}
        });
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string email = (*json)["email"].asString();
    std::string password = (*json)["password"].asString();

    auto result = authService_->login(email, password);

    Json::Value response;
    response["success"] = result.success;
    response["message"] = result.message;

    if (result.success) {
        response["access_token"] = result.accessToken;
        response["refresh_token"] = result.refreshToken;
        response["user"] = result.user.toJson();
        response["token_type"] = "Bearer";
        response["expires_in"] = 24 * 3600;

        if (result.merchant) {
            response["merchant"] = result.merchant->toJson();
        }
        if (result.driver) {
            response["driver"] = result.driver->toJson();
        }
    }

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!result.success) {
        resp->setStatusCode(k401Unauthorized);
    }
    callback(resp);
}

void AuthController::registerMerchant(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Service unavailable"},
            {"message", "Auth service not initialized"}
        });
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Bad Request"},
            {"message", "Invalid JSON"}
        });
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    AuthService::RegisterMerchantData data;
    data.email = (*json)["email"].asString();
    data.password = (*json)["password"].asString();
    data.shopName = (*json)["shop_name"].asString();
    data.shopNameEn = (*json)["shop_name_en"].asString();
    data.commercialRegister = (*json)["commercial_register"].asString();
    data.taxNumber = (*json)["tax_number"].asString();
    data.address = (*json)["address"].asString();
    data.area = (*json)["area"].asString();
    data.city = (*json)["city"].asString();
    data.latitude = (*json)["latitude"].asDouble();
    data.longitude = (*json)["longitude"].asDouble();
    data.regionId = (*json)["region_id"].asString();
    data.contactPerson = (*json)["contact_person"].asString();
    data.contactPhone = (*json)["contact_phone"].asString();
    data.contactEmail = (*json)["contact_email"].asString();

    // Validate required fields
    if (data.email.empty() || data.password.empty() || data.shopName.empty() ||
        data.commercialRegister.empty() || data.taxNumber.empty()) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Bad Request"},
            {"message", "Missing required fields"}
        });
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    auto result = authService_->registerMerchant(data);

    Json::Value response;
    response["success"] = result.success;
    response["message"] = result.message;

    if (result.success) {
        response["access_token"] = result.accessToken;
        response["refresh_token"] = result.refreshToken;
        response["user"] = result.user.toJson();
        response["merchant"] = result.merchant->toJson();
        response["token_type"] = "Bearer";
        response["expires_in"] = 24 * 3600;
    }

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!result.success) {
        resp->setStatusCode(k400BadRequest);
    }
    callback(resp);
}

void AuthController::refresh(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Service unavailable"},
            {"message", "Auth service not initialized"}
        });
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !json->isMember("refresh_token")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Bad Request"},
            {"message", "Refresh token required"}
        });
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string refreshToken = (*json)["refresh_token"].asString();
    auto payload = authService_->refreshToken(refreshToken);

    Json::Value response;
    if (payload) {
        response["success"] = true;
        response["access_token"] = authService_->getJwtPlugin()->generateAccessToken(*payload);
        response["token_type"] = "Bearer";
        response["expires_in"] = 24 * 3600;
    } else {
        response["success"] = false;
        response["message"] = "Invalid or expired refresh token";
    }

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!payload) {
        resp->setStatusCode(k401Unauthorized);
    }
    callback(resp);
}

void AuthController::logout(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Service unavailable"},
            {"message", "Auth service not initialized"}
        });
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string authHeader = req->getHeader("Authorization");
    std::string token;
    if (authHeader.rfind("Bearer ", 0) == 0) {
        token = authHeader.substr(7);
    }

    bool success = false;
    if (!token.empty()) {
        success = authService_->logout(token);
    }

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Logged out successfully" : "Logout failed";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AuthController::changePassword(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Service unavailable"},
            {"message", "Auth service not initialized"}
        });
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty()) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Unauthorized"},
            {"message", "User not authenticated"}
        });
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !json->isMember("old_password") || !json->isMember("new_password")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Bad Request"},
            {"message", "Old and new password required"}
        });
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string oldPassword = (*json)["old_password"].asString();
    std::string newPassword = (*json)["new_password"].asString();

    if (newPassword.length() < 8) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Bad Request"},
            {"message", "New password must be at least 8 characters"}
        });
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    bool success = authService_->changePassword(userId, oldPassword, newPassword);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Password changed successfully" : "Invalid current password";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) {
        resp->setStatusCode(k400BadRequest);
    }
    callback(resp);
}

void AuthController::forgotPassword(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Service unavailable"},
            {"message", "Auth service not initialized"}
        });
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !json->isMember("email")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Bad Request"},
            {"message", "Email required"}
        });
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string email = (*json)["email"].asString();
    authService_->resetPassword(email);

    // Always return success to prevent email enumeration
    Json::Value response;
    response["success"] = true;
    response["message"] = "If the email exists, a reset code has been sent";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AuthController::resetPassword(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Service unavailable"},
            {"message", "Auth service not initialized"}
        });
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !json->isMember("email") || !json->isMember("code") || !json->isMember("new_password")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Bad Request"},
            {"message", "Email, code, and new password required"}
        });
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string email = (*json)["email"].asString();
    std::string code = (*json)["code"].asString();
    std::string newPassword = (*json)["new_password"].asString();

    if (newPassword.length() < 8) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Bad Request"},
            {"message", "New password must be at least 8 characters"}
        });
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    bool success = authService_->confirmResetPassword(email, code, newPassword);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Password reset successfully" : "Invalid or expired code";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) {
        resp->setStatusCode(k400BadRequest);
    }
    callback(resp);
}

void AuthController::verifyEmail(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Service unavailable"},
            {"message", "Auth service not initialized"}
        });
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty()) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Unauthorized"},
            {"message", "User not authenticated"}
        });
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !json->isMember("code")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Bad Request"},
            {"message", "Verification code required"}
        });
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string code = (*json)["code"].asString();
    bool success = authService_->verifyEmail(userId, code);

    Json::Value response;
    response["success"] = success;
    response["message"] = success ? "Email verified successfully" : "Invalid or expired code";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    if (!success) {
        resp->setStatusCode(k400BadRequest);
    }
    callback(resp);
}

void AuthController::resendVerification(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Service unavailable"},
            {"message", "Auth service not initialized"}
        });
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty()) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Unauthorized"},
            {"message", "User not authenticated"}
        });
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto user = authService_->getUserById(userId);
    if (!user) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Not Found"},
            {"message", "User not found"}
        });
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    authService_->sendVerificationCode(user->getValueOfEmail(), "register");

    Json::Value response;
    response["success"] = true;
    response["message"] = "Verification code sent";

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}

void AuthController::me(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!authService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Service unavailable"},
            {"message", "Auth service not initialized"}
        });
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string userId = req->getAttribute<std::string>("user_id");
    if (userId.empty()) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Unauthorized"},
            {"message", "User not authenticated"}
        });
        resp->setStatusCode(k401Unauthorized);
        callback(resp);
        return;
    }

    auto user = authService_->getUserById(userId);
    if (!user) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{
            {"error", "Not Found"},
            {"message", "User not found"}
        });
        resp->setStatusCode(k404NotFound);
        callback(resp);
        return;
    }

    Json::Value response;
    response["user"] = user->toJson();

    std::string role = req->getAttribute<std::string>("user_role");
    if (role == "merchant") {
        auto merchant = authService_->getMerchantByUserId(userId);
        if (merchant) {
            response["merchant"] = merchant->toJson();
        }
    } else if (role == "driver") {
        auto driver = authService_->getDriverByUserId(userId);
        if (driver) {
            response["driver"] = driver->toJson();
        }
    }

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}