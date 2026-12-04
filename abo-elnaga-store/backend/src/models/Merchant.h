#pragma once

#include <drogon/orm/Mapper.h>
#include <drogon/orm/Model.h>
#include <string>
#include <chrono>

namespace models {

class Merchant : public drogon::orm::Model<Merchant> {
public:
    static constexpr const char* tableName = "merchants";

    MODEL_COLUMN(std::string, id);                    // UUID
    MODEL_COLUMN(std::string, userId);                // FK to users
    MODEL_COLUMN(std::string, shopName);
    MODEL_COLUMN(std::string, shopNameEn);
    MODEL_COLUMN(std::string, commercialRegister);    // السجل التجاري
    MODEL_COLUMN(std::string, taxNumber);             // الرقم الضريبي
    MODEL_COLUMN(std::string, address);
    MODEL_COLUMN(std::string, area);                  // المنطقة
    MODEL_COLUMN(std::string, city);
    MODEL_COLUMN(double, latitude);
    MODEL_COLUMN(double, longitude);
    MODEL_COLUMN(std::string, regionId);              // FK to regions
    MODEL_COLUMN(std::string, contactPerson);
    MODEL_COLUMN(std::string, contactPhone);
    MODEL_COLUMN(std::string, contactEmail);
    MODEL_COLUMN(int, creditLimit);                   // حد الائتمان بالجنيه
    MODEL_COLUMN(int, paymentTermsDays);              // مهلة السداد (يوم)
    MODEL_COLUMN(int, currentBalance);                // الرصيد الحالي (مديونية)
    MODEL_COLUMN(std::string, status);                // active, suspended, blocked, pending_verification
    MODEL_COLUMN(int, minOrderValue);                 // الحد الأدنى للطلب
    MODEL_COLUMN(std::string, notes);
    MODEL_COLUMN(std::chrono::system_clock::time_point, verifiedAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<Merchant> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<Merchant>(db);
    }

    Json::Value toJson() const;
    static Merchant createFromJson(const Json::Value& json);
};

} // namespace models