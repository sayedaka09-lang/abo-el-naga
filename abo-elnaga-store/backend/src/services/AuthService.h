#pragma once

#include <drogon/drogon.h>
#include <plugins/JWTPlugin.h>
#include <models/User.h>
#include <models/Merchant.h>
#include <models/Driver.h>
#include <string>
#include <optional>
#include <chrono>

namespace services {

struct LoginResult {
    bool success;
    std::string message;
    std::string accessToken;
    std::string refreshToken;
    plugins::JWTPlugin::TokenPayload payload;
    models::User user;
    std::optional<models::Merchant> merchant;
    std::optional<models::Driver> driver;
};

struct RegisterMerchantData {
    std::string email;
    std::string password;
    std::string shopName;
    std::string shopNameEn;
    std::string commercialRegister;
    std::string taxNumber;
    std::string address;
    std::string area;
    std::string city;
    double latitude;
    double longitude;
    std::string regionId;
    std::string contactPerson;
    std::string contactPhone;
    std::string contactEmail;
};

class AuthService {
public:
    explicit AuthService(drogon::orm::DbClientPtr db, plugins::JWTPlugin* jwtPlugin, plugins::RedisPlugin* redisPlugin);

    // Authentication
    LoginResult login(const std::string& email, const std::string& password);
    LoginResult registerMerchant(const RegisterMerchantData& data);
    std::optional<plugins::JWTPlugin::TokenPayload> refreshToken(const std::string& refreshToken);
    bool logout(const std::string& accessToken);
    bool changePassword(const std::string& userId, const std::string& oldPassword, const std::string& newPassword);
    bool resetPassword(const std::string& email);
    bool confirmResetPassword(const std::string& token, const std::string& newPassword);

    // User management
    std::optional<models::User> getUserById(const std::string& userId);
    std::optional<models::User> getUserByEmail(const std::string& email);
    bool updateUserProfile(const std::string& userId, const Json::Value& data);
    bool verifyEmail(const std::string& userId, const std::string& code);
    bool sendVerificationCode(const std::string& email, const std::string& type); // register, reset_password

    // Merchant management
    std::optional<models::Merchant> getMerchantById(const std::string& merchantId);
    std::optional<models::Merchant> getMerchantByUserId(const std::string& userId);
    bool updateMerchantProfile(const std::string& merchantId, const Json::Value& data);
    bool updateMerchantStatus(const std::string& merchantId, const std::string& status);

    // Driver management
    std::optional<models::Driver> getDriverById(const std::string& driverId);
    std::optional<models::Driver> getDriverByUserId(const std::string& userId);
    bool updateDriverProfile(const std::string& driverId, const Json::Value& data);
    bool updateDriverStatus(const std::string& driverId, const std::string& status);
    bool updateDriverLocation(const std::string& driverId, double lat, double lng);

    // Utilities
    static std::string generateUUID();
    static std::string generateOrderNumber();
    static std::string generateInvoiceNumber();
    static int64_t currentTimestamp();

private:
    drogon::orm::DbClientPtr db_;
    plugins::JWTPlugin* jwtPlugin_;
    plugins::RedisPlugin* redisPlugin_;

    std::string hashPassword(const std::string& password);
    bool verifyPassword(const std::string& password, const std::string& hash);
    std::string generateVerificationCode();
    bool storeVerificationCode(const std::string& email, const std::string& code, int expiryMinutes);
    std::optional<std::string> getVerificationCode(const std::string& email);
    void deleteVerificationCode(const std::string& email);
};

} // namespace services