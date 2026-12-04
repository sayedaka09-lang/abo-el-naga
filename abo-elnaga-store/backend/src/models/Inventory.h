#pragma once

#include <drogon/orm/Mapper.h>
#include <drogon/orm/Model.h>
#include <string>
#include <chrono>

namespace models {

// Warehouse/Store
class Warehouse : public drogon::orm::Model<Warehouse> {
public:
    static constexpr const char* tableName = "warehouses";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, name);
    MODEL_COLUMN(std::string, nameEn);
    MODEL_COLUMN(std::string, address);
    MODEL_COLUMN(std::string, managerId);         // FK to users
    MODEL_COLUMN(std::string, phone);
    MODEL_COLUMN(bool, isMain);                   // المخزن الرئيسي
    MODEL_COLUMN(bool, isActive);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<Warehouse> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<Warehouse>(db);
    }

    Json::Value toJson() const;
};

// Inventory Stock (per warehouse per product per unit)
class InventoryStock : public drogon::orm::Model<InventoryStock> {
public:
    static constexpr const char* tableName = "inventory_stock";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, warehouseId);
    MODEL_COLUMN(std::string, productId);
    MODEL_COLUMN(std::string, unitId);
    MODEL_COLUMN(int, quantityOnHand);            // الكمية المتاحة
    MODEL_COLUMN(int, quantityReserved);          // الكمية المحجوزة
    MODEL_COLUMN(int, quantityIncoming);          // الكمية قيد الوصول
    MODEL_COLUMN(int, quantityDamaged);           // الكمية التالفة
    MODEL_COLUMN(int, reorderLevel);              // مستوى إعادة الطلب
    MODEL_COLUMN(int, maxLevel);                  // الحد الأقصى
    MODEL_COLUMN(std::chrono::system_clock::time_point, lastCountedAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<InventoryStock> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<InventoryStock>(db);
    }

    Json::Value toJson() const;
};

// Stock Movement (حركة المخزون)
class StockMovement : public drogon::orm::Model<StockMovement> {
public:
    static constexpr const char* tableName = "stock_movements";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, warehouseId);
    MODEL_COLUMN(std::string, productId);
    MODEL_COLUMN(std::string, unitId);
    MODEL_COLUMN(std::string, type);              // in, out, transfer, adjustment, return, damage, expiry
    MODEL_COLUMN(int, quantity);                  // الكمية (موجبة للدخول، سالبة للخروج)
    MODEL_COLUMN(int, unitCost);                  // تكلفة الوحدة
    MODEL_COLUMN(std::string, referenceType);     // purchase_order, sales_order, transfer, adjustment, return
    MODEL_COLUMN(std::string, referenceId);       // ID المرجع
    MODEL_COLUMN(std::string, batchNumber);       // رقم الدفعة
    MODEL_COLUMN(std::chrono::system_clock::time_point, expiryDate); // تاريخ الصلاحية
    MODEL_COLUMN(std::string, notes);
    MODEL_COLUMN(std::string, createdBy);         // user ID
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);

    static drogon::orm::Mapper<StockMovement> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<StockMovement>(db);
    }

    Json::Value toJson() const;
};

// Purchase Order (أمر شراء)
class PurchaseOrder : public drogon::orm::Model<PurchaseOrder> {
public:
    static constexpr const char* tableName = "purchase_orders";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, poNumber);
    MODEL_COLUMN(std::string, vendorId);
    MODEL_COLUMN(std::string, warehouseId);
    MODEL_COLUMN(std::string, status);            // draft, sent, confirmed, partial_received, received, cancelled
    MODEL_COLUMN(int, subtotal);
    MODEL_COLUMN(int, taxAmount);
    MODEL_COLUMN(int, totalAmount);
    MODEL_COLUMN(std::chrono::system_clock::time_point, expectedDate);
    MODEL_COLUMN(std::chrono::system_clock::time_point, orderedAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, receivedAt);
    MODEL_COLUMN(std::string, notes);
    MODEL_COLUMN(std::string, createdBy);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<PurchaseOrder> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<PurchaseOrder>(db);
    }

    Json::Value toJson() const;
};

// Purchase Order Item
class PurchaseOrderItem : public drogon::orm::Model<PurchaseOrderItem> {
public:
    static constexpr const char* tableName = "purchase_order_items";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, purchaseOrderId);
    MODEL_COLUMN(std::string, productId);
    MODEL_COLUMN(std::string, unitId);
    MODEL_COLUMN(int, quantityOrdered);
    MODEL_COLUMN(int, quantityReceived);
    MODEL_COLUMN(int, unitCost);
    MODEL_COLUMN(int, lineTotal);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<PurchaseOrderItem> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<PurchaseOrderItem>(db);
    }

    Json::Value toJson() const;
};

// Dispatch Note (إذن صرف)
class DispatchNote : public drogon::orm::Model<DispatchNote> {
public:
    static constexpr const char* tableName = "dispatch_notes";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, dispatchNumber);
    MODEL_COLUMN(std::string, warehouseId);
    MODEL_COLUMN(std::string, driverId);
    MODEL_COLUMN(std::string, orderId);           // طلب البيع المرتبط
    MODEL_COLUMN(std::string, status);            // draft, confirmed, dispatched, completed, cancelled
    MODEL_COLUMN(std::chrono::system_clock::time_point, dispatchedAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, completedAt);
    MODEL_COLUMN(std::string, notes);
    MODEL_COLUMN(std::string, createdBy);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<DispatchNote> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<DispatchNote>(db);
    }

    Json::Value toJson() const;
};

// Dispatch Note Item
class DispatchNoteItem : public drogon::orm::Model<DispatchNoteItem> {
public:
    static constexpr const char* tableName = "dispatch_note_items";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, dispatchNoteId);
    MODEL_COLUMN(std::string, productId);
    MODEL_COLUMN(std::string, unitId);
    MODEL_COLUMN(int, quantityDispatched);
    MODEL_COLUMN(int, quantityDelivered);
    MODEL_COLUMN(int, quantityReturned);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<DispatchNoteItem> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<DispatchNoteItem>(db);
    }

    Json::Value toJson() const;
};

} // namespace models