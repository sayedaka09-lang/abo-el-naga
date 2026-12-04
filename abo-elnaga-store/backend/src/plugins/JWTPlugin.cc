#include "JWTPlugin.h"
#include <drogon/drogon.h>
#include <drogon/RedisClient.h>
#include <openssl/hmac.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <uuid/uuid.h>

using namespace drogon;
using json = nlohmann::json;

namespace plugins {

void JWTPlugin::initAndStart(const Json::Value& config) {
    const auto& jwtConfig = config["jwt"];

    secret_ = jwtConfig["secret"].asString();
    issuer_ = jwtConfig["issuer"].asString();
    audience_ = jwtConfig["audience"].asString();
    accessTokenExpiryHours_ = jwtConfig["access_token_expiry_hours"].asInt();
    refreshTokenExpiryDays_ = jwtConfig["refresh_token_expiry_days"].asInt();

    if (secret_.empty() || secret_.size() < 32) {
        LOG_FATAL << "JWT secret must be at least 32 characters";
        throw std::runtime_error("Invalid JWT secret");
    }

    LOG_INFO << "JWT Plugin initialized. Access token expiry: " << accessTokenExpiryHours_ << "h, Refresh token expiry: " << refreshTokenExpiryDays_ << "d";
}

void JWTPlugin::shutdown() {
    LOG_INFO << "JWT Plugin shutdown";
}

std::string JWTPlugin::generateAccessToken(const TokenPayload& payload) {
    TokenPayload p = payload;
    p.type = "access";
    p.iat = std::time(nullptr);
    p.exp = p.iat + (accessTokenExpiryHours_ * 3600);

    uuid_t uuid;
    uuid_generate_random(uuid);
    char uuidStr[37];
    uuid_unparse_lower(uuid, uuidStr);
    p.jti = uuidStr;

    return generateToken(p);
}

std::string JWTPlugin::generateRefreshToken(const TokenPayload& payload) {
    TokenPayload p = payload;
    p.type = "refresh";
    p.iat = std::time(nullptr);
    p.exp = p.iat + (refreshTokenExpiryDays_ * 86400);

    uuid_t uuid;
    uuid_generate_random(uuid);
    char uuidStr[37];
    uuid_unparse_lower(uuid, uuidStr);
    p.jti = uuidStr;

    return generateToken(p);
}

std::string JWTPlugin::generateToken(const TokenPayload& payload) {
    json header = {
        {"alg", "HS256"},
        {"typ", "JWT"}
    };

    json payloadJson = payloadToJson(payload);

    std::string headerEncoded = base64UrlEncode(header.dump());
    std::string payloadEncoded = base64UrlEncode(payloadJson.dump());
    std::string unsignedToken = headerEncoded + "." + payloadEncoded;
    std::string signature = hmacSha256(unsignedToken, secret_);
    std::string signatureEncoded = base64UrlEncode(signature);

    return unsignedToken + "." + signatureEncoded;
}

std::optional<TokenPayload> JWTPlugin::validateToken(const std::string& token, const std::string& expectedType) {
    try {
        // Check blacklist
        if (isTokenBlacklisted(token)) {
            LOG_WARN << "Token is blacklisted";
            return std::nullopt;
        }

        // Split token
        size_t firstDot = token.find('.');
        size_t secondDot = token.find('.', firstDot + 1);
        if (firstDot == std::string::npos || secondDot == std::string::npos) {
            return std::nullopt;
        }

        std::string headerEncoded = token.substr(0, firstDot);
        std::string payloadEncoded = token.substr(firstDot + 1, secondDot - firstDot - 1);
        std::string signatureEncoded = token.substr(secondDot + 1);

        // Verify signature
        std::string unsignedToken = headerEncoded + "." + payloadEncoded;
        std::string signature = base64UrlDecode(signatureEncoded);
        std::string expectedSignature = hmacSha256(unsignedToken, secret_);

        if (signature != expectedSignature) {
            LOG_WARN << "Invalid token signature";
            return std::nullopt;
        }

        // Decode payload
        auto payloadJson = decodePayload(payloadEncoded);
        if (!payloadJson) return std::nullopt;

        TokenPayload payload = jsonToPayload(*payloadJson);

        // Check expiry
        int64_t now = std::time(nullptr);
        if (payload.exp < now) {
            LOG_WARN << "Token expired";
            return std::nullopt;
        }

        // Check issuer and audience
        if (payloadJson->contains("iss") && (*payloadJson)["iss"].get<std::string>() != issuer_) {
            LOG_WARN << "Invalid issuer";
            return std::nullopt;
        }
        if (payloadJson->contains("aud") && (*payloadJson)["aud"].get<std::string>() != audience_) {
            LOG_WARN << "Invalid audience";
            return std::nullopt;
        }

        // Check token type
        if (payload.type != expectedType) {
            LOG_WARN << "Token type mismatch: expected " << expectedType << ", got " << payload.type;
            return std::nullopt;
        }

        return payload;

    } catch (const std::exception& e) {
        LOG_ERROR << "Token validation error: " << e.what();
        return std::nullopt;
    }
}

std::optional<TokenPayload> JWTPlugin::refreshAccessToken(const std::string& refreshToken) {
    auto payload = validateToken(refreshToken, "refresh");
    if (!payload) return std::nullopt;

    // Blacklist the used refresh token
    blacklistToken(refreshToken);

    // Generate new access token with same payload but new expiry
    TokenPayload newPayload = *payload;
    newPayload.type = "access";
    newPayload.iat = std::time(nullptr);
    newPayload.exp = newPayload.iat + (accessTokenExpiryHours_ * 3600);

    uuid_t uuid;
    uuid_generate_random(uuid);
    char uuidStr[37];
    uuid_unparse_lower(uuid, uuidStr);
    newPayload.jti = uuidStr;

    return newPayload;
}

bool JWTPlugin::blacklistToken(const std::string& token) {
    try {
        // Extract JTI from token
        size_t firstDot = token.find('.');
        size_t secondDot = token.find('.', firstDot + 1);
        if (firstDot == std::string::npos || secondDot == std::string::npos) return false;

        std::string payloadEncoded = token.substr(firstDot + 1, secondDot - firstDot - 1);
        auto payloadJson = decodePayload(payloadEncoded);
        if (!payloadJson || !payloadJson->contains("jti")) return false;

        std::string jti = (*payloadJson)["jti"].get<std::string>();
        int64_t exp = (*payloadJson)["exp"].get<int64_t>();
        int64_t now = std::time(nullptr);
        int ttl = static_cast<int>(exp - now);

        if (ttl <= 0) return true; // Already expired

        // Store in Redis blacklist
        auto redisPlugin = app().getPlugin<plugins::RedisPlugin>();
        if (redisPlugin) {
            return redisPlugin->setCache("blacklist:" + jti, "1", ttl);
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Blacklist token error: " << e.what();
    }
    return false;
}

bool JWTPlugin::isTokenBlacklisted(const std::string& token) {
    try {
        size_t firstDot = token.find('.');
        size_t secondDot = token.find('.', firstDot + 1);
        if (firstDot == std::string::npos || secondDot == std::string::npos) return false;

        std::string payloadEncoded = token.substr(firstDot + 1, secondDot - firstDot - 1);
        auto payloadJson = decodePayload(payloadEncoded);
        if (!payloadJson || !payloadJson->contains("jti")) return false;

        std::string jti = (*payloadJson)["jti"].get<std::string>();

        auto redisPlugin = app().getPlugin<plugins::RedisPlugin>();
        if (redisPlugin) {
            std::string result = redisPlugin->getCache("blacklist:" + jti);
            return !result.empty();
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Check blacklist error: " << e.what();
    }
    return false;
}

std::string JWTPlugin::base64UrlEncode(const std::string& input) {
    std::string encoded;
    encoded.resize(4 * ((input.size() + 2) / 3));
    int len = EVP_EncodeBlock(reinterpret_cast<unsigned char*>(const_cast<char*>(encoded.data())),
                              reinterpret_cast<const unsigned char*>(input.data()), input.size());
    encoded.resize(len);

    // Replace + with -, / with _, remove =
    for (char& c : encoded) {
        if (c == '+') c = '-';
        else if (c == '/') c = '_';
    }
    encoded.erase(std::remove(encoded.begin(), encoded.end(), '='), encoded.end());

    return encoded;
}

std::string JWTPlugin::base64UrlDecode(const std::string& input) {
    std::string padded = input;
    // Add padding
    while (padded.size() % 4 != 0) padded += '=';

    // Replace - with +, _ with /
    for (char& c : padded) {
        if (c == '-') c = '+';
        else if (c == '_') c = '/';
    }

    std::string decoded;
    decoded.resize(3 * padded.size() / 4);
    int len = EVP_DecodeBlock(reinterpret_cast<unsigned char*>(const_cast<char*>(decoded.data())),
                              reinterpret_cast<const unsigned char*>(padded.data()), padded.size());
    decoded.resize(len);
    return decoded;
}

std::string JWTPlugin::hmacSha256(const std::string& data, const std::string& key) {
    unsigned char* digest = HMAC(EVP_sha256(),
                                 key.data(), key.size(),
                                 reinterpret_cast<const unsigned char*>(data.data()), data.size(),
                                 nullptr, nullptr);

    std::string result;
    result.resize(32);
    HMAC(EVP_sha256(),
         key.data(), key.size(),
         reinterpret_cast<const unsigned char*>(data.data()), data.size(),
         reinterpret_cast<unsigned char*>(const_cast<char*>(result.data())), nullptr);
    return result;
}

std::optional<json> JWTPlugin::decodePayload(const std::string& payloadEncoded) {
    try {
        std::string decoded = base64UrlDecode(payloadEncoded);
        return json::parse(decoded);
    } catch (const std::exception& e) {
        LOG_ERROR << "Payload decode error: " << e.what();
        return std::nullopt;
    }
}

TokenPayload JWTPlugin::jsonToPayload(const json& j) {
    TokenPayload payload;
    payload.sub = j.value("sub", "");
    payload.email = j.value("email", "");
    payload.role = j.value("role", "");
    payload.merchantId = j.value("merchant_id", "");
    payload.permissions = j.value("permissions", std::vector<std::string>{});
    payload.iat = j.value("iat", 0);
    payload.exp = j.value("exp", 0);
    payload.jti = j.value("jti", "");
    payload.type = j.value("type", "access");
    return payload;
}

json JWTPlugin::payloadToJson(const TokenPayload& payload) {
    json j;
    j["sub"] = payload.sub;
    j["email"] = payload.email;
    j["role"] = payload.role;
    j["merchant_id"] = payload.merchantId;
    j["permissions"] = payload.permissions;
    j["iat"] = payload.iat;
    j["exp"] = payload.exp;
    j["jti"] = payload.jti;
    j["type"] = payload.type;
    j["iss"] = issuer_;
    j["aud"] = audience_;
    return j;
}

} // namespace plugins