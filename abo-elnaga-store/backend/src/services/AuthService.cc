#include "AuthService.h"
#include <drogon/drogon.h>
#include <drogon/orm/Mapper.h>
#include <drogon/orm/Criteria.h>
#include <bcrypt/BCrypt.h>
#include <uuid/uuid.h>
#include <random>
#include <chrono>

using namespace drogon;
using namespace drogon::orm;
using namespace models;
using namespace plugins;
using namespace services;

AuthService::AuthService(orm::DbClientPtr db, JWTPlugin* jwtPlugin, RedisPlugin* redisPlugin)
    : db_(db), jwtPlugin_(jwtPlugin), redisPlugin_(redisPlugin) {}

std::string AuthService::hashPassword(const std::string& password) {
    return BCrypt::generateHash(password, 12);
}

bool AuthService::verifyPassword(const std::string& password, const std::string& hash) {
    return BCrypt::validatePassword(password, hash);
}

std::string AuthService::generateUUID() {
    uuid_t uuid;
    uuid_generate_random(uuid);
    char uuidStr[37];
    uuid_unparse_lower(uuid, uuidStr);
    return std::string(uuidStr);
}

std::string AuthService::generateOrderNumber() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&timeT);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1000, 9999);

    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "ORD-%04d%02d%02d-%04d",
                  tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, dis(gen));
    return std::string(buffer);
}

std::string AuthService::generateInvoiceNumber() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&timeT);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(100000, 999999);

    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "INV-%04d%02d%02d-%06d",
                  tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, dis(gen));
    return std::string(buffer);
}

int64_t AuthService::currentTimestamp() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string AuthService::generateVerificationCode() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(100000, 999999);
    return std::to_string(dis(gen));
}

bool AuthService::storeVerificationCode(const std::string& email, const std::string& code, int expiryMinutes) {
    if (!redisPlugin_) return false;
    return redisPlugin_->setCache("verify:" + email, code, expiryMinutes * 60);
}

std::optional<std::string> AuthService::getVerificationCode(const std::string& email) {
    if (!redisPlugin_) return std::nullopt;
    std::string code = redisPlugin_->getCache("verify:" + email);
    if (code.empty()) return std::nullopt;
    return code;
}

void AuthService::deleteVerificationCode(const std::string& email) {
    if (redisPlugin_) {
        redisPlugin_->deleteCache("verify:" + email);
    }
}

LoginResult AuthService::login(const std::string& email, const std::string& password) {
    LoginResult result;
    result.success = false;

    try {
        Mapper<User> userMapper(db_);
        auto user = userMapper.findOne(Criteria(User::Cols::email, CompareOperator::EQ, email));

        if (!user) {
            result.message = "Invalid credentials";
            return result;
        }

        if (!verifyPassword(password, user.getValueOfPasswordHash())) {
            result.message = "Invalid credentials";
            return result;
        }

        if (!user.getValueOfIsActive()) {
            result.message = "Account is deactivated";
            return result;
        }

        // Update last login
        user.setLastLoginAt(std::chrono::system_clock::now());
        userMapper.update(user);

        // Get merchant or driver info
        std::optional<Merchant> merchant;
        std::optional<Driver> driver;

        if (user.getValueOfRole() == "merchant") {
            Mapper<Merchant> merchantMapper(db_);
            auto m = merchantMapper.findOne(Criteria(Merchant::Cols::userId, CompareOperator::EQ, user.getValueOfId()));
            if (m) merchant = *m;
        } else if (user.getValueOfRole() == "driver") {
            Mapper<Driver> driverMapper(db_);
            auto d = driverMapper.findOne(Criteria(Driver::Cols::userId, CompareOperator::EQ, user.getValueOfId()));
            if (d) driver = *d;
        }

        // Generate tokens
        JWTPlugin::TokenPayload payload;
        payload.sub = user.getValueOfId();
        payload.email = user.getValueOfEmail();
        payload.role = user.getValueOfRole();
        payload.merchantId = merchant ? merchant->getValueOfId() : (driver ? driver->getValueOfId() : "");
        payload.permissions = {}; // Could be loaded from role_permissions table

        result.accessToken = jwtPlugin_->generateAccessToken(payload);
        result.refreshToken = jwtPlugin_->generateRefreshToken(payload);
        result.payload = payload;
        result.user = user;
        result.merchant = merchant;
        result.driver = driver;
        result.success = true;
        result.message = "Login successful";

    } catch (const std::exception& e) {
        LOG_ERROR << "Login error: " << e.what();
        result.message = "Internal server error";
    }

    return result;
}

LoginResult AuthService::registerMerchant(const RegisterMerchantData& data) {
    LoginResult result;
    result.success = false;

    try {
        // Check if email exists
        Mapper<User> userMapper(db_);
        auto existingUser = userMapper.findOne(Criteria(User::Cols::email, CompareOperator::EQ, data.email));
        if (existingUser) {
            result.message = "Email already registered";
            return result;
        }

        // Check commercial register
        Mapper<Merchant> merchantMapper(db_);
        auto existingMerchant = merchantMapper.findOne(Criteria(Merchant::Cols::commercialRegister, CompareOperator::EQ, data.commercialRegister));
        if (existingMerchant) {
            result.message = "Commercial register already registered";
            return result;
        }

        // Create user
        User user;
        user.setId(generateUUID());
        user.setEmail(data.email);
        user.setPasswordHash(hashPassword(data.password));
        user.setRole("merchant");
        user.setFullName(data.contactPerson);
        user.setPhone(data.contactPhone);
        user.setIsActive(true);
        user.setIsVerified(false); // Require email verification
        auto now = std::chrono::system_clock::now();
        user.setCreatedAt(now);
        user.setUpdatedAt(now);

        userMapper.insert(user);

        // Create merchant
        Merchant merchant;
        merchant.setId(generateUUID());
        merchant.setUserId(user.getValueOfId());
        merchant.setShopName(data.shopName);
        merchant.setShopNameEn(data.shopNameEn);
        merchant.setCommercialRegister(data.commercialRegister);
        merchant.setTaxNumber(data.taxNumber);
        merchant.setAddress(data.address);
        merchant.setArea(data.area);
        merchant.setCity(data.city);
        merchant.setLatitude(data.latitude);
        merchant.setLongitude(data.longitude);
        merchant.setRegionId(data.regionId);
        merchant.setContactPerson(data.contactPerson);
        merchant.setContactPhone(data.contactPhone);
        merchant.setContactEmail(data.contactEmail);
        merchant.setCreditLimit(0);
        merchant.setPaymentTermsDays(14);
        merchant.setCurrentBalance(0);
        merchant.setStatus("pending_verification");
        merchant.setMinOrderValue(0);
        merchant.setCreatedAt(now);
        merchant.setUpdatedAt(now);

        merchantMapper.insert(merchant);

        // Generate tokens
        JWTPlugin::TokenPayload payload;
        payload.sub = user.getValueOfId();
        payload.email = user.getValueOfEmail();
        payload.role = "merchant";
        payload.merchantId = merchant.getValueOfId();
        payload.permissions = {};

        result.accessToken = jwtPlugin_->generateAccessToken(payload);
        result.refreshToken = jwtPlugin_->generateRefreshToken(payload);
        result.payload = payload;
        result.user = user;
        result.merchant = merchant;
        result.success = true;
        result.message = "Registration successful. Please verify your email.";

    } catch (const std::exception& e) {
        LOG_ERROR << "Registration error: " << e.what();
        result.message = "Internal server error";
    }

    return result;
}

std::optional<JWTPlugin::TokenPayload> AuthService::refreshToken(const std::string& refreshToken) {
    if (!jwtPlugin_) return std::nullopt;
    return jwtPlugin_->refreshAccessToken(refreshToken);
}

bool AuthService::logout(const std::string& accessToken) {
    if (!jwtPlugin_) return false;
    return jwtPlugin_->blacklistToken(accessToken);
}

bool AuthService::changePassword(const std::string& userId, const std::string& oldPassword, const std::string& newPassword) {
    try {
        Mapper<User> userMapper(db_);
        auto user = userMapper.findByPrimaryKey(userId);
        if (!user) return false;

        if (!verifyPassword(oldPassword, user.getValueOfPasswordHash())) {
            return false;
        }

        user.setPasswordHash(hashPassword(newPassword));
        user.setUpdatedAt(std::chrono::system_clock::now());
        userMapper.update(user);

        // Invalidate all sessions
        if (redisPlugin_) {
            // Could implement session invalidation here
        }

        return true;
    } catch (const std::exception& e) {
        LOG_ERROR << "Change password error: " << e.what();
        return false;
    }
}

bool AuthService::resetPassword(const std::string& email) {
    try {
        Mapper<User> userMapper(db_);
        auto user = userMapper.findOne(Criteria(User::Cols::email, CompareOperator::EQ, email));
        if (!user) return true; // Don't reveal if email exists

        std::string code = generateVerificationCode();
        storeVerificationCode(email, code, 15);

        // TODO: Send email/SMS with code
        LOG_INFO << "Password reset code for " << email << ": " << code;

        return true;
    } catch (const std::exception& e) {
        LOG_ERROR << "Reset password error: " << e.what();
        return false;
    }
}

bool AuthService::confirmResetPassword(const std::string& email, const std::string& code, const std::string& newPassword) {
    try {
        auto storedCode = getVerificationCode(email);
        if (!storedCode || *storedCode != code) {
            return false;
        }

        Mapper<User> userMapper(db_);
        auto user = userMapper.findOne(Criteria(User::Cols::email, CompareOperator::EQ, email));
        if (!user) return false;

        user.setPasswordHash(hashPassword(newPassword));
        user.setUpdatedAt(std::chrono::system_clock::now());
        userMapper.update(user);

        deleteVerificationCode(email);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR << "Confirm reset password error: " << e.what();
        return false;
    }
}

std::optional<User> AuthService::getUserById(const std::string& userId) {
    try {
        Mapper<User> userMapper(db_);
        return userMapper.findByPrimaryKey(userId);
    } catch (...) {
        return std::nullopt;
    }
}

std::optional<User> AuthService::getUserByEmail(const std::string& email) {
    try {
        Mapper<User> userMapper(db_);
        return userMapper.findOne(Criteria(User::Cols::email, CompareOperator::EQ, email));
    } catch (...) {
        return std::nullopt;
    }
}

bool AuthService::updateUserProfile(const std::string& userId, const Json::Value& data) {
    try {
        Mapper<User> userMapper(db_);
        auto user = userMapper.findByPrimaryKey(userId);
        if (!user) return false;

        if (data.isMember("full_name")) user.setFullName(data["full_name"].asString());
        if (data.isMember("phone")) user.setPhone(data["phone"].asString());
        if (data.isMember("avatar_url")) user.setAvatarUrl(data["avatar_url"].asString());
        user.setUpdatedAt(std::chrono::system_clock::now());
        userMapper.update(user);
        return true;
    } catch (...) {
        return false;
    }
}

bool AuthService::verifyEmail(const std::string& userId, const std::string& code) {
    try {
        Mapper<User> userMapper(db_);
        auto user = userMapper.findByPrimaryKey(userId);
        if (!user) return false;

        auto storedCode = getVerificationCode(user.getValueOfEmail());
        if (!storedCode || *storedCode != code) return false;

        user.setIsVerified(true);
        user.setUpdatedAt(std::chrono::system_clock::now());
        userMapper.update(user);

        // Update merchant status if merchant
        if (user.getValueOfRole() == "merchant") {
            Mapper<Merchant> merchantMapper(db_);
            auto merchant = merchantMapper.findOne(Criteria(Merchant::Cols::userId, CompareOperator::EQ, userId));
            if (merchant) {
                merchant.setStatus("active");
                merchant.setVerifiedAt(std::chrono::system_clock::now());
                merchant.setUpdatedAt(std::chrono::system_clock::now());
                merchantMapper.update(*merchant);
            }
        }

        deleteVerificationCode(user.getValueOfEmail());
        return true;
    } catch (...) {
        return false;
    }
}

bool AuthService::sendVerificationCode(const std::string& email, const std::string& type) {
    std::string code = generateVerificationCode();
    storeVerificationCode(email, code, 15);

    // TODO: Send via email/SMS based on type
    LOG_INFO << "Verification code (" << type << ") for " << email << ": " << code;
    return true;
}

std::optional<Merchant> AuthService::getMerchantById(const std::string& merchantId) {
    try {
        Mapper<Merchant> merchantMapper(db_);
        return merchantMapper.findByPrimaryKey(merchantId);
    } catch (...) {
        return std::nullopt;
    }
}

std::optional<Merchant> AuthService::getMerchantByUserId(const std::string& userId) {
    try {
        Mapper<Merchant> merchantMapper(db_);
        return merchantMapper.findOne(Criteria(Merchant::Cols::userId, CompareOperator::EQ, userId));
    } catch (...) {
        return std::nullopt;
    }
}

bool AuthService::updateMerchantProfile(const std::string& merchantId, const Json::Value& data) {
    try {
        Mapper<Merchant> merchantMapper(db_);
        auto merchant = merchantMapper.findByPrimaryKey(merchantId);
        if (!merchant) return false;

        if (data.isMember("shop_name")) merchant.setShopName(data["shop_name"].asString());
        if (data.isMember("shop_name_en")) merchant.setShopNameEn(data["shop_name_en"].asString());
        if (data.isMember("address")) merchant.setAddress(data["address"].asString());
        if (data.isMember("area")) merchant.setArea(data["area"].asString());
        if (data.isMember("city")) merchant.setCity(data["city"].asString());
        if (data.isMember("latitude")) merchant.setLatitude(data["latitude"].asDouble());
        if (data.isMember("longitude")) merchant.setLongitude(data["longitude"].asDouble());
        if (data.isMember("contact_person")) merchant.setContactPerson(data["contact_person"].asString());
        if (data.isMember("contact_phone")) merchant.setContactPhone(data["contact_phone"].asString());
        if (data.isMember("contact_email")) merchant.setContactEmail(data["contact_email"].asString());
        if (data.isMember("notes")) merchant.setNotes(data["notes"].asString());
        merchant.setUpdatedAt(std::chrono::system_clock::now());
        merchantMapper.update(merchant);
        return true;
    } catch (...) {
        return false;
    }
}

bool AuthService::updateMerchantStatus(const std::string& merchantId, const std::string& status) {
    try {
        Mapper<Merchant> merchantMapper(db_);
        auto merchant = merchantMapper.findByPrimaryKey(merchantId);
        if (!merchant) return false;

        merchant.setStatus(status);
        merchant.setUpdatedAt(std::chrono::system_clock::now());
        merchantMapper.update(merchant);
        return true;
    } catch (...) {
        return false;
    }
}

std::optional<Driver> AuthService::getDriverById(const std::string& driverId) {
    try {
        Mapper<Driver> driverMapper(db_);
        return driverMapper.findByPrimaryKey(driverId);
    } catch (...) {
        return std::nullopt;
    }
}

std::optional<Driver> AuthService::getDriverByUserId(const std::string& userId) {
    try {
        Mapper<Driver> driverMapper(db_);
        return driverMapper.findOne(Criteria(Driver::Cols::userId, CompareOperator::EQ, userId));
    } catch (...) {
        return std::nullopt;
    }
}

bool AuthService::updateDriverProfile(const std::string& driverId, const Json::Value& data) {
    try {
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (!driver) return false;

        if (data.isMember("full_name")) driver.setFullName(data["full_name"].asString());
        if (data.isMember("phone")) driver.setPhone(data["phone"].asString());
        if (data.isMember("vehicle_type")) driver.setVehicleType(data["vehicle_type"].asString());
        if (data.isMember("vehicle_plate")) driver.setVehiclePlate(data["vehicle_plate"].asString());
        if (data.isMember("vehicle_model")) driver.setVehicleModel(data["vehicle_model"].asString());
        driver.setUpdatedAt(std::chrono::system_clock::now());
        driverMapper.update(driver);
        return true;
    } catch (...) {
        return false;
    }
}

bool AuthService::updateDriverStatus(const std::string& driverId, const std::string& status) {
    try {
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (!driver) return false;

        driver.setStatus(status);
        driver.setUpdatedAt(std::chrono::system_clock::now());
        driverMapper.update(driver);
        return true;
    } catch (...) {
        return false;
    }
}

bool AuthService::updateDriverLocation(const std::string& driverId, double lat, double lng) {
    try {
        Mapper<Driver> driverMapper(db_);
        auto driver = driverMapper.findByPrimaryKey(driverId);
        if (!driver) return false;

        driver.setCurrentLatitude(lat);
        driver.setCurrentLongitude(lng);
        driver.setLastLocationUpdate(std::chrono::system_clock::now());
        driverMapper.update(driver);
        return true;
    } catch (...) {
        return false;
    }
}