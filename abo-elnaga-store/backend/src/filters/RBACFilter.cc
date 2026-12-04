#include "RBACFilter.h"
#include <drogon/drogon.h>
#include <algorithm>

using namespace drogon;

namespace filters {

std::unordered_map<std::string, std::vector<std::string>> RBACFilter::rolePermissions;

void RBACFilter::initializePermissions() {
    // Admin permissions - full access
    rolePermissions["admin"] = {
        "/api/v1/admin/*",
        "/api/v1/merchant/*",
        "/api/v1/products/*",
        "/api/v1/orders/*",
        "/api/v1/driver/*",
        "/api/v1/reports/*"
    };

    // Merchant permissions - own data only
    rolePermissions["merchant"] = {
        "/api/v1/merchant/profile",
        "/api/v1/merchant/shop",
        "/api/v1/merchant/orders",
        "/api/v1/merchant/orders/*",
        "/api/v1/merchant/invoices/*",
        "/api/v1/merchant/statement",
        "/api/v1/merchant/wallet",
        "/api/v1/merchant/loyalty",
        "/api/v1/products",
        "/api/v1/products/*",
        "/api/v1/orders",
        "/api/v1/orders/*"
    };

    // Driver permissions - assigned orders only
    rolePermissions["driver"] = {
        "/api/v1/driver/profile",
        "/api/v1/driver/orders",
        "/api/v1/driver/orders/*",
        "/api/v1/driver/deliveries",
        "/api/v1/driver/deliveries/*",
        "/api/v1/driver/collections",
        "/api/v1/driver/settlement",
        "/api/v1/driver/expenses",
        "/api/v1/products",
        "/api/v1/products/*"
    };
}

void RBACFilter::doFilter(const HttpRequestPtr& req,
                          std::function<void(const HttpResponsePtr&)>&& fcb,
                          std::function<void()>&& fccb) {
    // Get user role from request attributes (set by AuthFilter)
    std::string role = req->getAttribute<std::string>("user_role");
    if (role.empty()) {
        Json::Value json;
        json["error"] = "Forbidden";
        json["message"] = "Role not found in token";
        auto resp = HttpResponse::newHttpJsonResponse(json);
        resp->setStatusCode(k403Forbidden);
        fcb(resp);
        return;
    }

    std::string path = normalizePath(req->path());
    std::string method = req->methodString();

    if (!hasPermission(role, path, method)) {
        Json::Value json;
        json["error"] = "Forbidden";
        json["message"] = "Insufficient permissions for this resource";
        json["required_role"] = "admin, merchant, or driver";
        json["your_role"] = role;
        auto resp = HttpResponse::newHttpJsonResponse(json);
        resp->setStatusCode(k403Forbidden);
        fcb(resp);
        return;
    }

    fccb();
}

bool RBACFilter::hasPermission(const std::string& role, const std::string& path, const std::string& method) {
    auto it = rolePermissions.find(role);
    if (it == rolePermissions.end()) return false;

    for (const auto& perm : it->second) {
        if (matchesPattern(path, perm)) {
            return true;
        }
    }
    return false;
}

bool RBACFilter::matchesPattern(const std::string& path, const std::string& pattern) {
    if (pattern.back() == '*') {
        std::string prefix = pattern.substr(0, pattern.size() - 1);
        return path.rfind(prefix, 0) == 0;
    }
    return path == pattern;
}

std::string RBACFilter::normalizePath(const std::string& path) {
    // Remove trailing slash for consistency
    std::string normalized = path;
    if (normalized.size() > 1 && normalized.back() == '/') {
        normalized.pop_back();
    }
    return normalized;
}

} // namespace filters