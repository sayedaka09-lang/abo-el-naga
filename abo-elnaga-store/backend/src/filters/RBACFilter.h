#pragma once

#include <drogon/HttpFilter.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace filters {

class RBACFilter : public drogon::HttpFilter<RBACFilter> {
public:
    void doFilter(const drogon::HttpRequestPtr& req,
                  std::function<void(const drogon::HttpResponsePtr&)>&& fcb,
                  std::function<void()>&& fccb) override;

    static void initializePermissions();

private:
    bool hasPermission(const std::string& role, const std::string& path, const std::string& method);
    std::string normalizePath(const std::string& path);

    static std::unordered_map<std::string, std::vector<std::string>> rolePermissions;
};

} // namespace filters