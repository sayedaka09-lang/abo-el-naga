#pragma once

#include <drogon/orm/Mapper.h>
#include <drogon/orm/Model.h>
#include <string>
#include <chrono>

namespace models {

class Order : public drogon::orm::Model<Order> {
public:
    static constexpr const char* tableName = "orders";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, orderNumber);       // رقم الطلب التسلسلي (ORD-2024-001234)
    MODEL_COLUMN(std::string, merchantId);        // FK to merchants
    MODEL_COLUMN(std::string, driverId);          // FK to drivers (nullable)
    MODEL_COLUMN(std::string, status);            // pending, confirmed, preparing, assigned, out_for_delivery, delivered, partially_delivered, cancelled, returned
    MODEL_COLUMN(std::string, paymentType);       // cash, credit, wallet, mixed
    MODEL_COLUMN(std::string, paymentStatus);     // pending, paid, partial, refunded, failed
    MODEL_COLUMN(int, subtotal);                  // المجموع قبل الضريبة والخصم
    MODEL_COLUMN(int, taxAmount);                 // مبلغ الضريبة
    MODEL_COLUMN(int, discountAmount);            // إجمالي الخصومات
    MODEL_COLUMN(int, totalAmount);               // المجموع النهائي
    MODEL_COLUMN(int, paidAmount);                // المبلغ المدفوع
    MODEL_COLUMN(int, dueAmount);                 // المبلغ المستحق
    MODEL_COLUMN(int, walletUsed);                // المستخدم من المحفظة
    MODEL_COLUMN(int, cashbackEarned);            // الكاش باك المكتسب
    MODEL_COLUMN(int, loyaltyPointsEarned);       // نقاط الولاء المكتسبة
    MODEL_COLUMN(std::string, deliveryAddress);
    MODEL_COLUMN(double, deliveryLatitude);
    MODEL_COLUMN(double, deliveryLongitude);
    MODEL_COLUMN(std::string, deliveryNotes);
    MODEL_COLUMN(std::chrono::system_clock::time_point, promisedDeliveryAt); // موعد التسليم الموعود
    MODEL_COLUMN(std::chrono::system_clock::time_point, confirmedAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, assignedAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, outForDeliveryAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, deliveredAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, cancelledAt);
    MODEL_COLUMN(std::string, cancellationReason);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<Order> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<Order>(db);
    }

    Json::Value toJson() const;
    static Order createFromJson(const Json::Value& json);
};

// Order Items
class OrderItem : public drogon::orm::Model<OrderItem> {
public:
    static constexpr const char* tableName = "order_items";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, orderId);
    MODEL_COLUMN(std::string, productId);
    MODEL_COLUMN(std::string, unitId);            // الوحدة المستخدمة في الطلب
    MODEL_COLUMN(int, quantity);                  // الكمية بالوحدة المختارة
    MODEL_COLUMN(int, piecesQuantity);            // الكمية بالقطع (للمخزون)
    MODEL_COLUMN(int, unitPrice);                 // سعر الوحدة لحظة الطلب
    MODEL_COLUMN(int, lineTotal);                 // المجموع للسطر
    MODEL_COLUMN(int, taxAmount);                 // ضريبة السطر
    MODEL_COLUMN(int, discountAmount);            // خصم السطر
    MODEL_COLUMN(std::string, appliedOfferId);    // العرض المطبق (nullable)
    MODEL_COLUMN(int, deliveredQuantity);         // الكمية المسلمة فعلياً
    MODEL_COLUMN(int, returnedQuantity);          // الكمية المرتجعة
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<OrderItem> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<OrderItem>(db);
    }

    Json::Value toJson() const;
};

// Invoice (E-invoice compliant)
class Invoice : public drogon::orm::Model<Invoice> {
public:
    static constexpr const char* tableName = "invoices";

    MODEL_COLUMN(std::string, id);
    MODEL_COLUMN(std::string, orderId);
    MODEL_COLUMN(std::string, invoiceNumber);     // رقم الفاتورة الضريبية
    MODEL_COLUMN(std::string, uuid);              // UUID للفاتورة الإلكترونية
    MODEL_COLUMN(std::string, status);            // draft, issued, cancelled, rejected
    MODEL_COLUMN(int, totalAmount);
    MODEL_COLUMN(int, taxAmount);
    MODEL_COLUMN(std::string, einvoiceStatus);    // submitted, accepted, rejected, cancelled
    MODEL_COLUMN(std::string, einvoiceResponse);  // رد منظومة الفاتورة الإلكترونية
    MODEL_COLUMN(std::chrono::system_clock::time_point, issuedAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, submittedAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    static drogon::orm::Mapper<Invoice> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<Invoice>(db);
    }

    Json::Value toJson() const;
};

} // namespace models