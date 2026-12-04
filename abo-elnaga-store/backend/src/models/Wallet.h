#pragma once

#include <drogon/orm/Mapper.h>
#include <drogon/orm/Model.h>
#include <string>
#include <chrono>

namespace models {

// Wallet (محفظة التاجر - رصيد متجر فقط)
class Wallet : public drogon::orm::Model<Wallet> {
public:
    static constexpr const char* tableName = "wallets";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, merchantId);        // FK to merchants
    MODEL_COLUMN(int, balance);                   // الرصيد الحالي (بالقرش/الجنيه)
    MODEL_COLUMN(int, pendingBalance);            // رصيد معلق (طلبات قيد التسليم)
    MODEL_COLUMN(std::string, currency);          // EGP
    MODEL_COLUMN(std::chrono::system_clock::time_point, lastTransactionAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<Wallet> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<Wallet>(db);
    }

    Json::Value toJson() const;
};

// Wallet Transaction
class WalletTransaction : public drogon::orm::Model<WalletTransaction> {
public:
    static constexpr const char* tableName = "wallet_transactions";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, walletId);
    MODEL_COLUMN(std::string, type);              // credit, debit, hold, release, cashback, refund
    MODEL_COLUMN(int, amount);
    MODEL_COLUMN(int, balanceAfter);              // الرصيد بعد العملية
    MODEL_COLUMN(std::string, referenceType);     // order, return, cashback, manual_adjustment, loyalty_conversion
    MODEL_COLUMN(std::string, referenceId);
    MODEL_COLUMN(std::string, description);
    MODEL_COLUMN(std::string, status);            // pending, completed, failed, cancelled
    MODEL_COLUMN(std::chrono::system_clock::time_point, processedAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);

    static drogon::orm::Mapper<WalletTransaction> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<WalletTransaction>(db);
    }

    Json::Value toJson() const;
};

// Loyalty Program
class LoyaltyProgram : public drogon::orm::Model<LoyaltyProgram> {
public:
    static constexpr const char* tableName = "loyalty_programs";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, name);
    MODEL_COLUMN(std::string, nameEn);
    MODEL_COLUMN(std::string, description);
    MODEL_COLUMN(int, pointsPerCurrencyUnit);     // نقاط لكل جنيه (مثال: 1 نقطة لكل 10 جنيه)
    MODEL_COLUMN(int, minPointsToRedeem);         // حد أدنى للاستبدال
    MODEL_COLUMN(int, pointsExpiryMonths);        // صلاحية النقاط بالأشهر
    MODEL_COLUMN(std::string, status);            // active, inactive
    MODEL_COLUMN(std::chrono::system_clock::time_point, validFrom);
    MODEL_COLUMN(std::chrono::system_clock::time_point, validTo);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<LoyaltyProgram> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<LoyaltyProgram>(db);
    }

    Json::Value toJson() const;
};

// Merchant Loyalty Account
class MerchantLoyalty : public drogon::orm::Model<MerchantLoyalty> {
public:
    static constexpr const char* tableName = "merchant_loyalty";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, merchantId);
    MODEL_COLUMN(std::string, programId);
    MODEL_COLUMN(int, currentPoints);
    MODEL_COLUMN(int, lifetimePointsEarned);
    MODEL_COLUMN(int, lifetimePointsRedeemed);
    MODEL_COLUMN(std::chrono::system_clock::time_point, lastActivityAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<MerchantLoyalty> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<MerchantLoyalty>(db);
    }

    Json::Value toJson() const;
};

// Loyalty Transaction
class LoyaltyTransaction : public drogon::orm::Model<LoyaltyTransaction> {
public:
    static constexpr const char* tableName = "loyalty_transactions";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, merchantId);
    MODEL_COLUMN(std::string, programId);
    MODEL_COLUMN(std::string, type);              // earn, redeem, expire, adjust, bonus
    MODEL_COLUMN(int, points);
    MODEL_COLUMN(int, balanceAfter);
    MODEL_COLUMN(std::string, referenceType);     // order, manual, campaign, expiry
    MODEL_COLUMN(std::string, referenceId);
    MODEL_COLUMN(std::string, description);
    MODEL_COLUMN(std::chrono::system_clock::time_point, expiresAt); // for earned points
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);

    static drogon::orm::Mapper<LoyaltyTransaction> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<LoyaltyTransaction>(db);
    }

    Json::Value toJson() const;
};

// Region (منطقة التوصيل)
class Region : public drogon::orm::Model<Region> {
public:
    static constexpr const char* tableName = "regions";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, name);
    MODEL_COLUMN(std::string, nameEn);
    MODEL_COLUMN(std::string, description);
    MODEL_COLUMN(std::string, polygonGeoJson);    // حدود المنطقة
    MODEL_COLUMN(int, minOrderValue);             // الحد الأدنى للطلب
    MODEL_COLUMN(int, deliveryFee);               // رسوم التوصيل
    MODEL_COLUMN(int, freeDeliveryThreshold);     // حد التوصيل المجاني
    MODEL_COLUMN(std::string, deliverySchedule);  // JSON: أيام التوصيل وأوقات
    MODEL_COLUMN(bool, isActive);
    MODEL_COLUMN(int, sortOrder);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<Region> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<Region>(db);
    }

    Json::Value toJson() const;
};

} // namespace models