#pragma once

#include <drogon/orm/Mapper.h>
#include <drogon/orm/Model.h>
#include <string>
#include <chrono>

namespace models {

class Driver : public drogon::orm::Model<Driver> {
public:
    static constexpr const char* tableName = "drivers";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, userId);            // FK to users
    MODEL_COLUMN(std::string, employeeNumber);    // رقم الموظف
    MODEL_COLUMN(std::string, fullName);
    MODEL_COLUMN(std::string, phone);
    MODEL_COLUMN(std::string, nationalId);        // الرقم القومي
    MODEL_COLUMN(std::string, licenseNumber);     // رقم رخصة القيادة
    MODEL_COLUMN(std::chrono::system_clock::time_point, licenseExpiry);
    MODEL_COLUMN(std::string, vehicleType);       // motorcycle, van, truck
    MODEL_COLUMN(std::string, vehiclePlate);
    MODEL_COLUMN(std::string, vehicleModel);
    MODEL_COLUMN(int, capacityKg);                // سعة التحميل بالكيلو
    MODEL_COLUMN(int, capacityVolume);            // سعة التحميل بالمتر المكعب
    MODEL_COLUMN(std::string, status);            // active, inactive, on_leave, suspended
    MODEL_COLUMN(std::string, regionId);          // المنطقة المخصصة
    MODEL_COLUMN(double, currentLatitude);
    MODEL_COLUMN(double, currentLongitude);
    MODEL_COLUMN(std::chrono::system_clock::time_point, lastLocationUpdate);
    MODEL_COLUMN(int, cashOnHand);                // العهدة النقدية الحالية
    MODEL_COLUMN(int, floatAmount);               // المبلغ الأساسي للعهدة
    MODEL_COLUMN(std::chrono::system_clock::time_point, shiftStartAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, shiftEndAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<Driver> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<Driver>(db);
    }

    Json::Value toJson() const;
    static Driver createFromJson(const Json::Value& json);
};

// Driver Settlement (إقفال يومي)
class DriverSettlement : public drogon::orm::Model<DriverSettlement> {
public:
    static constexpr const char* tableName = "driver_settlements";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, driverId);
    MODEL_COLUMN(std::string, date);              // YYYY-MM-DD
    MODEL_COLUMN(int, openingFloat);              // العهدة الافتتاحية
    MODEL_COLUMN(int, totalSales);                // إجمالي المبيعات (كاش + آجل)
    MODEL_COLUMN(int, cashCollections);           // التحصيلات النقدية
    MODEL_COLUMN(int, creditCollections);         // تحصيل آجل
    MODEL_COLUMN(int, returnsValue);              // قيمة المرتجعات
    MODEL_COLUMN(int, expenses);                  // المصروفات المعتمدة
    MODEL_COLUMN(int, expectedCash);              // المتوقع في الصندوق
    MODEL_COLUMN(int, actualCash);                // الفعلي في الصندوق
    MODEL_COLUMN(int, discrepancy);               // الفرق (عجز/فائض)
    MODEL_COLUMN(std::string, status);            // pending, approved, disputed
    MODEL_COLUMN(std::string, notes);
    MODEL_COLUMN(std::chrono::system_clock::time_point, settledAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, approvedAt);
    MODEL_COLUMN(std::string, approvedBy);        // admin user id
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<DriverSettlement> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<DriverSettlement>(db);
    }

    Json::Value toJson() const;
};

// Driver Expenses
class DriverExpense : public drogon::orm::Model<DriverExpense> {
public:
    static constexpr const char* tableName = "driver_expenses";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, driverId);
    MODEL_COLUMN(std::string, settlementId);      // FK to driver_settlements
    MODEL_COLUMN(std::string, type);              // fuel, parking, toll, food, other
    MODEL_COLUMN(int, amount);
    MODEL_COLUMN(std::string, description);
    MODEL_COLUMN(std::string, receiptUrl);        // صورة الإيصال
    MODEL_COLUMN(std::string, status);            // pending, approved, rejected
    MODEL_COLUMN(std::chrono::system_clock::time_point, expenseDate);
    MODEL_COLUMN(std::chrono::system_clock::time_point, approvedAt);
    MODEL_COLUMN(std::string, approvedBy);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<DriverExpense> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<DriverExpense>(db);
    }

    Json::Value toJson() const;
};

// Delivery Proof (إثبات التسليم)
class DeliveryProof : public drogon::orm::Model<DeliveryProof> {
public:
    static constexpr const char* tableName = "delivery_proofs";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, orderId);
    MODEL_COLUMN(std::string, driverId);
    MODEL_COLUMN(std::string, type);              // signature, otp, photo, barcode
    MODEL_COLUMN(std::string, data);              // بيانات الإثبات (JSON)
    MODEL_COLUMN(std::string, imageUrl);          // صورة التوقيع/المنتجات
    MODEL_COLUMN(double, latitude);
    MODEL_COLUMN(double, longitude);
    MODEL_COLUMN(std::chrono::system_clock::time_point, capturedAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);

    static drogon::orm::Mapper<DeliveryProof> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<DeliveryProof>(db);
    }

    Json::Value toJson() const;
};

} // namespace models