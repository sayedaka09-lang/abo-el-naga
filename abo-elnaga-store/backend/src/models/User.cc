#include "User.h"
#include <drogon/drogon.h>
#include <bcrypt/BCrypt.h>

using namespace drogon;
using namespace models;

Json::Value User::toJson(bool includeSensitive) const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["email"] = getValueOfEmail();
    json["role"] = getValueOfRole();
    json["merchant_id"] = getValueOfMerchantId();
    json["full_name"] = getValueOfFullName();
    json["phone"] = getValueOfPhone();
    json["is_active"] = getValueOfIsActive();
    json["is_verified"] = getValueOfIsVerified();
    json["avatar_url"] = getValueOfAvatarUrl();
    json["last_login_at"] = getValueOfLastLoginAt().time_since_epoch().count();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();

    if (includeSensitive) {
        json["password_hash"] = getValueOfPasswordHash();
    }

    return json;
}

User User::createFromJson(const Json::Value& json) {
    User user;
    if (json.isMember("id")) user.setId(json["id"].asString());
    if (json.isMember("email")) user.setEmail(json["email"].asString());
    if (json.isMember("password_hash")) user.setPasswordHash(json["password_hash"].asString());
    if (json.isMember("role")) user.setRole(json["role"].asString());
    if (json.isMember("merchant_id")) user.setMerchantId(json["merchant_id"].asString());
    if (json.isMember("full_name")) user.setFullName(json["full_name"].asString());
    if (json.isMember("phone")) user.setPhone(json["phone"].asString());
    if (json.isMember("is_active")) user.setIsActive(json["is_active"].asBool());
    if (json.isMember("is_verified")) user.setIsVerified(json["is_verified"].asBool());
    if (json.isMember("avatar_url")) user.setAvatarUrl(json["avatar_url"].asString());
    if (json.isMember("last_login_at")) user.setLastLoginAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["last_login_at"].asInt64())));
    if (json.isMember("created_at")) user.setCreatedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["created_at"].asInt64())));
    if (json.isMember("updated_at")) user.setUpdatedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["updated_at"].asInt64())));
    return user;
}

// Password hashing utilities
namespace utils {
    std::string hashPassword(const std::string& password) {
        return BCrypt::generateHash(password, 12);
    }

    bool verifyPassword(const std::string& password, const std::string& hash) {
        return BCrypt::validatePassword(password, hash);
    }
}