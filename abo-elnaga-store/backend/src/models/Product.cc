#include "Product.h"
#include <drogon/drogon.h>

using namespace drogon;
using namespace models;

// ProductUnit
Json::Value ProductUnit::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["product_id"] = getValueOfProductId();
    json["name"] = getValueOfName();
    json["name_en"] = getValueOfNameEn();
    json["pieces_per_unit"] = getValueOfPiecesPerUnit();
    json["base_price"] = getValueOfBasePrice();
    json["sort_order"] = getValueOfSortOrder();
    json["is_active"] = getValueOfIsActive();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// ProductPriceTier
Json::Value ProductPriceTier::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["product_id"] = getValueOfProductId();
    json["unit_id"] = getValueOfUnitId();
    json["min_quantity"] = getValueOfMinQuantity();
    json["max_quantity"] = getValueOfMaxQuantity();
    json["price_per_unit"] = getValueOfPricePerUnit();
    json["is_active"] = getValueOfIsActive();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// ProductOffer
Json::Value ProductOffer::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["product_id"] = getValueOfProductId();
    json["name"] = getValueOfName();
    json["type"] = getValueOfType();
    json["buy_quantity"] = getValueOfBuyQuantity();
    json["get_quantity"] = getValueOfGetQuantity();
    json["discount_value"] = getValueOfDiscountValue();
    json["max_usage_per_order"] = getValueOfMaxUsagePerOrder();
    json["valid_from"] = getValueOfValidFrom().time_since_epoch().count();
    json["valid_to"] = getValueOfValidTo().time_since_epoch().count();
    json["is_active"] = getValueOfIsActive();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// Product
Json::Value Product::toJson(bool includeRelations) const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["category_id"] = getValueOfCategoryId();
    json["sku"] = getValueOfSku();
    json["barcode"] = getValueOfBarcode();
    json["name"] = getValueOfName();
    json["name_en"] = getValueOfNameEn();
    json["description"] = getValueOfDescription();
    json["image_url"] = getValueOfImageUrl();
    json["brand"] = getValueOfBrand();
    json["tax_rate"] = getValueOfTaxRate();
    json["base_unit_id"] = getValueOfBaseUnitId();
    json["current_stock"] = getValueOfCurrentStock();
    json["reserved_stock"] = getValueOfReservedStock();
    json["available_stock"] = getValueOfCurrentStock() - getValueOfReservedStock();
    json["min_stock_level"] = getValueOfMinStockLevel();
    json["max_stock_level"] = getValueOfMaxStockLevel();
    json["status"] = getValueOfStatus();
    json["track_expiry"] = getValueOfTrackExpiry();
    json["sort_order"] = getValueOfSortOrder();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

Product Product::createFromJson(const Json::Value& json) {
    Product product;
    if (json.isMember("id")) product.setId(json["id"].asString());
    if (json.isMember("category_id")) product.setCategoryId(json["category_id"].asString());
    if (json.isMember("sku")) product.setSku(json["sku"].asString());
    if (json.isMember("barcode")) product.setBarcode(json["barcode"].asString());
    if (json.isMember("name")) product.setName(json["name"].asString());
    if (json.isMember("name_en")) product.setNameEn(json["name_en"].asString());
    if (json.isMember("description")) product.setDescription(json["description"].asString());
    if (json.isMember("image_url")) product.setImageUrl(json["image_url"].asString());
    if (json.isMember("brand")) product.setBrand(json["brand"].asString());
    if (json.isMember("tax_rate")) product.setTaxRate(json["tax_rate"].asInt());
    if (json.isMember("base_unit_id")) product.setBaseUnitId(json["base_unit_id"].asInt());
    if (json.isMember("current_stock")) product.setCurrentStock(json["current_stock"].asInt());
    if (json.isMember("reserved_stock")) product.setReservedStock(json["reserved_stock"].asInt());
    if (json.isMember("min_stock_level")) product.setMinStockLevel(json["min_stock_level"].asInt());
    if (json.isMember("max_stock_level")) product.setMaxStockLevel(json["max_stock_level"].asInt());
    if (json.isMember("status")) product.setStatus(json["status"].asString());
    if (json.isMember("track_expiry")) product.setTrackExpiry(json["track_expiry"].asBool());
    if (json.isMember("sort_order")) product.setSortOrder(json["sort_order"].asInt());
    if (json.isMember("created_at")) product.setCreatedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["created_at"].asInt64())));
    if (json.isMember("updated_at")) product.setUpdatedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["updated_at"].asInt64())));
    return product;
}

// Category
Json::Value Category::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["parent_id"] = getValueOfParentId();
    json["name"] = getValueOfName();
    json["name_en"] = getValueOfNameEn();
    json["description"] = getValueOfDescription();
    json["image_url"] = getValueOfImageUrl();
    json["icon_name"] = getValueOfIconName();
    json["sort_order"] = getValueOfSortOrder();
    json["is_active"] = getValueOfIsActive();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}