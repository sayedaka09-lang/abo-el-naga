#include "Merchant.h"
#include <drogon/drogon.h>

using namespace drogon;
using namespace models;

Json::Value Merchant::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["user_id"] = getValueOfUserId();
    json["shop_name"] = getValueOfShopName();
    json["shop_name_en"] = getValueOfShopNameEn();
    json["commercial_register"] = getValueOfCommercialRegister();
    json["tax_number"] = getValueOfTaxNumber();
    json["address"] = getValueOfAddress();
    json["area"] = getValueOfArea();
    json["city"] = getValueOfCity();
    json["latitude"] = getValueOfLatitude();
    json["longitude"] = getValueOfLongitude();
    json["region_id"] = getValueOfRegionId();
    json["contact_person"] = getValueOfContactPerson();
    json["contact_phone"] = getValueOfContactPhone();
    json["contact_email"] = getValueOfContactEmail();
    json["credit_limit"] = getValueOfCreditLimit();
    json["payment_terms_days"] = getValueOfPaymentTermsDays();
    json["current_balance"] = getValueOfCurrentBalance();
    json["status"] = getValueOfStatus();
    json["min_order_value"] = getValueOfMinOrderValue();
    json["notes"] = getValueOfNotes();
    json["verified_at"] = getValueOfVerifiedAt().time_since_epoch().count();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

Merchant Merchant::createFromJson(const Json::Value& json) {
    Merchant merchant;
    if (json.isMember("id")) merchant.setId(json["id"].asString());
    if (json.isMember("user_id")) merchant.setUserId(json["user_id"].asString());
    if (json.isMember("shop_name")) merchant.setShopName(json["shop_name"].asString());
    if (json.isMember("shop_name_en")) merchant.setShopNameEn(json["shop_name_en"].asString());
    if (json.isMember("commercial_register")) merchant.setCommercialRegister(json["commercial_register"].asString());
    if (json.isMember("tax_number")) merchant.setTaxNumber(json["tax_number"].asString());
    if (json.isMember("address")) merchant.setAddress(json["address"].asString());
    if (json.isMember("area")) merchant.setArea(json["area"].asString());
    if (json.isMember("city")) merchant.setCity(json["city"].asString());
    if (json.isMember("latitude")) merchant.setLatitude(json["latitude"].asDouble());
    if (json.isMember("longitude")) merchant.setLongitude(json["longitude"].asDouble());
    if (json.isMember("region_id")) merchant.setRegionId(json["region_id"].asString());
    if (json.isMember("contact_person")) merchant.setContactPerson(json["contact_person"].asString());
    if (json.isMember("contact_phone")) merchant.setContactPhone(json["contact_phone"].asString());
    if (json.isMember("contact_email")) merchant.setContactEmail(json["contact_email"].asString());
    if (json.isMember("credit_limit")) merchant.setCreditLimit(json["credit_limit"].asInt());
    if (json.isMember("payment_terms_days")) merchant.setPaymentTermsDays(json["payment_terms_days"].asInt());
    if (json.isMember("current_balance")) merchant.setCurrentBalance(json["current_balance"].asInt());
    if (json.isMember("status")) merchant.setStatus(json["status"].asString());
    if (json.isMember("min_order_value")) merchant.setMinOrderValue(json["min_order_value"].asInt());
    if (json.isMember("notes")) merchant.setNotes(json["notes"].asString());
    if (json.isMember("verified_at")) merchant.setVerifiedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["verified_at"].asInt64())));
    if (json.isMember("created_at")) merchant.setCreatedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["created_at"].asInt64())));
    if (json.isMember("updated_at")) merchant.setUpdatedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["updated_at"].asInt64())));
    return merchant;
}