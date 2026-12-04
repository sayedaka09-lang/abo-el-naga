#pragma once

#include <drogon/orm/Mapper.h>
#include <drogon/orm/Model.h>
#include <string>
#include <chrono>
#include <vector>

namespace models {

// Product unit (piece, box, carton, etc.)
class ProductUnit : public drogon::orm::Model<ProductUnit> {
public:
    static constexpr const char* tableName = "product_units";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, productId);     // FK to products
    MODEL_COLUMN(std::string, name);          // قطعة، علبة، كرتونة
    MODEL_COLUMN(std::string, nameEn);        // piece, box, carton
    MODEL_COLUMN(int, piecesPerUnit);         // عدد القطع في الوحدة (1 للقطعة، 12 للعلبة، 24 للكرتونة)
    MODEL_COLUMN(int, basePrice);             // السعر الأساسي بالجنيه للوحدة
    MODEL_COLUMN(int, sortOrder);             // ترتيب العرض
    MODEL_COLUMN(bool, isActive);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<ProductUnit> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<ProductUnit>(db);
    }

    Json::Value toJson() const;
};

// Tiered pricing: quantity breaks
class ProductPriceTier : public drogon::orm::Model<ProductPriceTier> {
public:
    static constexpr const char* tableName = "product_price_tiers";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, productId);     // FK to products
    MODEL_COLUMN(std::string, unitId);        // FK to product_units
    MODEL_COLUMN(int, minQuantity);           // الحد الأدنى للكمية
    MODEL_COLUMN(int, maxQuantity);           // الحد الأقصى للكمية (0 = لا حد أقصى)
    MODEL_COLUMN(int, pricePerUnit);          // السعر للوحدة في هذه الشريحة
    MODEL_COLUMN(bool, isActive);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<ProductPriceTier> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<ProductPriceTier>(db);
    }

    Json::Value toJson() const;
};

// Offers: Buy X Get Y, Cashback, etc.
class ProductOffer : public drogon::orm::Model<ProductOffer> {
public:
    static constexpr const char* tableName = "product_offers";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, productId);
    MODEL_COLUMN(std::string, name);
    MODEL_COLUMN(std::string, type);          // buy_x_get_y, cashback, discount_percent, discount_fixed
    MODEL_COLUMN(int, buyQuantity);           // اشتري X
    MODEL_COLUMN(int, getQuantity);           // خذ Y
    MODEL_COLUMN(int, discountValue);         // قيمة الخصم (نسبة أو ثابت)
    MODEL_COLUMN(int, maxUsagePerOrder);      // حد الاستخدام في الطلب الواحد
    MODEL_COLUMN(std::chrono::system_clock::time_point, validFrom);
    MODEL_COLUMN(std::chrono::system_clock::time_point, validTo);
    MODEL_COLUMN(bool, isActive);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<ProductOffer> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<ProductOffer>(db);
    }

    Json::Value toJson() const;
};

// Main Product
class Product : public drogon::orm::Model<Product> {
public:
    static constexpr const char* tableName = "products";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, categoryId);    // FK to categories
    MODEL_COLUMN(std::string, sku);           // رمز المنتج
    MODEL_COLUMN(std::string, barcode);       // الباركود
    MODEL_COLUMN(std::string, name);
    MODEL_COLUMN(std::string, nameEn);
    MODEL_COLUMN(std::string, description);
    MODEL_COLUMN(std::string, imageUrl);
    MODEL_COLUMN(std::string, brand);
    MODEL_COLUMN(int, taxRate);               // نسبة الضريبة (14% = 14)
    MODEL_COLUMN(int, baseUnitId);            // الوحدة الأساسية (FK to product_units)
    MODEL_COLUMN(int, currentStock);          // المخزون الحالي (بالوحدة الأساسية)
    MODEL_COLUMN(int, reservedStock);         // المخزون المحجوز
    MODEL_COLUMN(int, minStockLevel);         // حد إعادة الطلب
    MODEL_COLUMN(int, maxStockLevel);         // الحد الأقصى للمخزون
    MODEL_COLUMN(std::string, status);        // active, inactive, discontinued
    MODEL_COLUMN(bool, trackExpiry);          // تتبع تواريخ الصلاحية
    MODEL_COLUMN(int, sortOrder);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<Product> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<Product>(db);
    }

    Json::Value toJson(bool includeRelations = false) const;
    static Product createFromJson(const Json::Value& json);
};

// Category
class Category : public drogon::orm::Model<Category> {
public:
    static constexpr const char* tableName = "categories";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, parentId);      // FK to self (nullable)
    MODEL_COLUMN(std::string, name);
    MODEL_COLUMN(std::string, nameEn);
    MODEL_COLUMN(std::string, description);
    MODEL_COLUMN(std::string, imageUrl);
    MODEL_COLUMN(std::string, iconName);      // أيقونة للعرض
    MODEL_COLUMN(int, sortOrder);
    MODEL_COLUMN(bool, isActive);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<Category> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<Category>(db);
    }

    Json::Value toJson() const;
};

} // namespace models