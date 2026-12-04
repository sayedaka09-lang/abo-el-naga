#pragma once

#include <drogon/plugins/Plugin.h>
#include <drogon/utils/Utilities.h>
#include <string>
#include <chrono>
#include <optional>
#include <nlohmann/json.hpp>

namespace plugins {

struct TokenPayload {
    std::string sub;           // user ID
    std::string email;         // user email
    std::string role;          // merchant, admin, driver
    std::string merchantId;    // merchant ID (for merchant/driver)
    std::vector<std::string> permissions;
    int64_t iat;               // issued at
    int64_t exp;               // expires at
    std::string jti;           // JWT ID
    std::string type;          // access or refresh
};

class JWTPlugin : public drogon::Plugin<JWTPlugin> {
public:
    void initAndStart(const Json::Value& config) override;
    void shutdown() override;

    std::string generateAccessToken(const TokenPayload& payload);
    std::string generateRefreshToken(const TokenPayload& payload);
    std::optional<TokenPayload> validateToken(const std::string& token, const std::string& expectedType = "access");
    std::optional<TokenPayload> refreshAccessToken(const std::string& refreshToken);

    // Token blacklisting (logout)
    bool blacklistToken(const std::string& token);
    bool isTokenBlacklisted(const std::string& token);

    // Getters
    const std::string& getSecret() const { return secret_; }
    int getAccessTokenExpiryHours() const { return accessTokenExpiryHours_; }
    int getRefreshTokenExpiryDays() const { return refreshTokenExpiryDays_; }

private:
    std::string secret_;
    std::string issuer_;
    std::string audience_;
    int accessTokenExpiryHours_;
    int refreshTokenExpiryDays_;

    std::string base64UrlEncode(const std::string& input);
    std::string base64UrlDecode(const std::string& input);
    std::string hmacSha256(const std::string& data, const std::string& key);
    bool verifySignature(const std::string& token, const std::string& signature);
    std::optional<nlohmann::json> decodePayload(const std::string& token);
    TokenPayload jsonToPayload(const nlohmann::json& json);
    nlohmann::json payloadToJson(const TokenPayload& payload);
};

} // namespace plugins