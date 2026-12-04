#include "Driver.h"
#include <drogon/drogon.h>

using namespace drogon;
using namespace models;

// Driver
Json::Value Driver::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["user_id"] = getValueOfUserId();
    json["employee_number"] = getValueOfEmployeeNumber();
    json["full_name"] = getValueOfFullName();
    json["phone"] = getValueOfPhone();
    json["national_id"] = getValueOfNationalId();
    json["license_number"] = getValueOfLicenseNumber();
    json["license_expiry"] = getValueOfLicenseExpiry().time_since_epoch().count();
    json["vehicle_type"] = getValueOfVehicleType();
    json["vehicle_plate"] = getValueOfVehiclePlate();
    json["vehicle_model"] = getValueOfVehicleModel();
    json["capacity_kg"] = getValueOfCapacityKg();
    json["capacity_volume"] = getValueOfCapacityVolume();
    json["status"] = getValueOfStatus();
    json["region_id"] = getValueOfRegionId();
    json["current_latitude"] = getValueOfCurrentLatitude();
    json["current_longitude"] = getValueOfCurrentLongitude();
    json["last_location_update"] = getValueOfLastLocationUpdate().time_since_epoch().count();
    json["cash_on_hand"] = getValueOfCashOnHand();
    json["float_amount"] = getValueOfFloatAmount();
    json["shift_start_at"] = getValueOfShiftStartAt().time_since_epoch().count();
    json["shift_end_at"] = getValueOfShiftEndAt().time_since_epoch().count();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

Driver Driver::createFromJson(const Json::Value& json) {
    Driver driver;
    if (json.isMember("id")) driver.setId(json["id"].asString());
    if (json.isMember("user_id")) driver.setUserId(json["user_id"].asString());
    if (json.isMember("employee_number")) driver.setEmployeeNumber(json["employee_number"].asString());
    if (json.isMember("full_name")) driver.setFullName(json["full_name"].asString());
    if (json.isMember("phone")) driver.setPhone(json["phone"].asString());
    if (json.isMember("national_id")) driver.setNationalId(json["national_id"].asString());
    if (json.isMember("license_number")) driver.setLicenseNumber(json["license_number"].asString());
    if (json.isMember("license_expiry")) driver.setLicenseExpiry(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["license_expiry"].asInt64())));
    if (json.isMember("vehicle_type")) driver.setVehicleType(json["vehicle_type"].asString());
    if (json.isMember("vehicle_plate")) driver.setVehiclePlate(json["vehicle_plate"].asString());
    if (json.isMember("vehicle_model")) driver.setVehicleModel(json["vehicle_model"].asString());
    if (json.isMember("capacity_kg")) driver.setCapacityKg(json["capacity_kg"].asInt());
    if (json.isMember("capacity_volume")) driver.setCapacityVolume(json["capacity_volume"].asInt());
    if (json.isMember("status")) driver.setStatus(json["status"].asString());
    if (json.isMember("region_id")) driver.setRegionId(json["region_id"].asString());
    if (json.isMember("current_latitude")) driver.setCurrentLatitude(json["current_latitude"].asDouble());
    if (json.isMember("current_longitude")) driver.setCurrentLongitude(json["current_longitude"].asDouble());
    if (json.isMember("last_location_update")) driver.setLastLocationUpdate(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["last_location_update"].asInt64())));
    if (json.isMember("cash_on_hand")) driver.setCashOnHand(json["cash_on_hand"].asInt());
    if (json.isMember("float_amount")) driver.setFloatAmount(json["float_amount"].asInt());
    if (json.isMember("shift_start_at")) driver.setShiftStartAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["shift_start_at"].asInt64())));
    if (json.isMember("shift_end_at")) driver.setShiftEndAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["shift_end_at"].asInt64())));
    if (json.isMember("created_at")) driver.setCreatedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["created_at"].asInt64())));
    if (json.isMember("updated_at")) driver.setUpdatedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["updated_at"].asInt64())));
    return driver;
}

// DriverSettlement
Json::Value DriverSettlement::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["driver_id"] = getValueOfDriverId();
    json["date"] = getValueOfDate();
    json["opening_float"] = getValueOfOpeningFloat();
    json["total_sales"] = getValueOfTotalSales();
    json["cash_collections"] = getValueOfCashCollections();
    json["credit_collections"] = getValueOfCreditCollections();
    json["returns_value"] = getValueOfReturnsValue();
    json["expenses"] = getValueOfExpenses();
    json["expected_cash"] = getValueOfExpectedCash();
    json["actual_cash"] = getValueOfActualCash();
    json["discrepancy"] = getValueOfDiscrepancy();
    json["status"] = getValueOfStatus();
    json["notes"] = getValueOfNotes();
    json["settled_at"] = getValueOfSettledAt().time_since_epoch().count();
    json["approved_at"] = getValueOfApprovedAt().time_since_epoch().count();
    json["approved_by"] = getValueOfApprovedBy();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// DriverExpense
Json::Value DriverExpense::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["driver_id"] = getValueOfDriverId();
    json["settlement_id"] = getValueOfSettlementId();
    json["type"] = getValueOfType();
    json["amount"] = getValueOfAmount();
    json["description"] = getValueOfDescription();
    json["receipt_url"] = getValueOfReceiptUrl();
    json["status"] = getValueOfStatus();
    json["expense_date"] = getValueOfExpenseDate().time_since_epoch().count();
    json["approved_at"] = getValueOfApprovedAt().time_since_epoch().count();
    json["approved_by"] = getValueOfApprovedBy();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// DeliveryProof
Json::Value DeliveryProof::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["order_id"] = getValueOfOrderId();
    json["driver_id"] = getValueOfDriverId();
    json["type"] = getValueOfType();
    json["data"] = getValueOfData();
    json["image_url"] = getValueOfImageUrl();
    json["latitude"] = getValueOfLatitude();
    json["longitude"] = getValueOfLongitude();
    json["captured_at"] = getValueOfCapturedAt().time_since_epoch().count();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    return json;
}