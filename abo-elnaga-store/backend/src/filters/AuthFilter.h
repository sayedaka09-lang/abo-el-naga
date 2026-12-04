#pragma once

#include <drogon/HttpFilter.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <string>
#include <vector>

namespace filters {

class AuthFilter : public drogon::HttpFilter<AuthFilter> {
public:
    void doFilter(const drogon::HttpRequestPtr& req,
                  std::function<void(const drogon::HttpResponsePtr&)>&& fcb,
                  std::function<void()>&& fccb) override;

    static std::vector<std::string> excludedPaths;

private:
    bool isExcludedPath(const std::string& path);
    std::optional<std::string> extractToken(const drogon::HttpRequestPtr& req);
};

} // namespace filters