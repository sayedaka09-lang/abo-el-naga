#include "AuthFilter.h"
#include <plugins/JWTPlugin.h>
#include <drogon/drogon.h>
#include <algorithm>

using namespace drogon;
using namespace plugins;

namespace filters {

std::vector<std::string> AuthFilter::excludedPaths = {
    "/api/v1/auth/login",
    "/api/v1/auth/register",
    "/api/v1/auth/refresh",
    "/api/v1/auth/forgot-password",
    "/api/v1/auth/reset-password",
    "/health",
    "/ready"
};

void AuthFilter::doFilter(const HttpRequestPtr& req,
                          std::function<void(const HttpResponsePtr&)>&& fcb,
                          std::function<void()>&& fccb) {
    // Check if path is excluded
    if (isExcludedPath(req->path())) {
        fccb();
        return;
    }

    // Extract token
    auto token = extractToken(req);
    if (!token) {
        Json::Value json;
        json["error"] = "Unauthorized";
        json["message"] = "Missing or invalid authorization header";
        auto resp = HttpResponse::newHttpJsonResponse(json);
        resp->setStatusCode(k401Unauthorized);
        fcb(resp);
        return;
    }

    // Validate token
    auto jwtPlugin = app().getPlugin<JWTPlugin>();
    if (!jwtPlugin) {
        LOG_ERROR << "JWT Plugin not available";
        Json::Value json;
        json["error"] = "Internal Server Error";
        json["message"] = "Authentication service unavailable";
        auto resp = HttpResponse::newHttpJsonResponse(json);
        resp->setStatusCode(k500InternalServerError);
        fcb(resp);
        return;
    }

    auto payload = jwtPlugin->validateToken(*token, "access");
    if (!payload) {
        Json::Value json;
        json["error"] = "Unauthorized";
        json["message"] = "Invalid or expired token";
        auto resp = HttpResponse::newHttpJsonResponse(json);
        resp->setStatusCode(k401Unauthorized);
        fcb(resp);
        return;
    }

    // Attach user info to request attributes
    req->setAttribute("user_id", payload->sub);
    req->setAttribute("user_email", payload->email);
    req->setAttribute("user_role", payload->role);
    req->setAttribute("merchant_id", payload->merchantId);
    req->setAttribute("permissions", payload->permissions);
    req->setAttribute("token_jti", payload->jti);

    // Check rate limit
    auto redisPlugin = app().getPlugin<RedisPlugin>();
    if (redisPlugin) {
        std::string rateLimitKey = "user:" + payload->sub;
        if (!redisPlugin->checkRateLimit(rateLimitKey, 60, 60)) {
            Json::Value json;
            json["error"] = "Too Many Requests";
            json["message"] = "Rate limit exceeded";
            auto resp = HttpResponse::newHttpJsonResponse(json);
            resp->setStatusCode(k429TooManyRequests);
            fcb(resp);
            return;
        }
    }

    fccb();
}

bool AuthFilter::isExcludedPath(const std::string& path) {
    for (const auto& excluded : excludedPaths) {
        if (path == excluded || (excluded.back() == '*' && path.rfind(excluded.substr(0, excluded.size() - 1), 0) == 0)) {
            return true;
        }
    }
    return false;
}

std::optional<std::string> AuthFilter::extractToken(const HttpRequestPtr& req) {
    std::string authHeader = req->getHeader("Authorization");
    if (authHeader.empty()) return std::nullopt;

    const std::string prefix = "Bearer ";
    if (authHeader.rfind(prefix, 0) == 0) {
        std::string token = authHeader.substr(prefix.size());
        if (!token.empty()) return token;
    }
    return std::nullopt;
}

} // namespace filters