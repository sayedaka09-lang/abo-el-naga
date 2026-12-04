#include "Order.h"
#include <drogon/drogon.h>

using namespace drogon;
using namespace models;

// Order
Json::Value Order::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["order_number"] = getValueOfOrderNumber();
    json["merchant_id"] = getValueOfMerchantId();
    json["driver_id"] = getValueOfDriverId();
    json["status"] = getValueOfStatus();
    json["payment_type"] = getValueOfPaymentType();
    json["payment_status"] = getValueOfPaymentStatus();
    json["subtotal"] = getValueOfSubtotal();
    json["tax_amount"] = getValueOfTaxAmount();
    json["discount_amount"] = getValueOfDiscountAmount();
    json["total_amount"] = getValueOfTotalAmount();
    json["paid_amount"] = getValueOfPaidAmount();
    json["due_amount"] = getValueOfDueAmount();
    json["wallet_used"] = getValueOfWalletUsed();
    json["cashback_earned"] = getValueOfCashbackEarned();
    json["loyalty_points_earned"] = getValueOfLoyaltyPointsEarned();
    json["delivery_address"] = getValueOfDeliveryAddress();
    json["delivery_latitude"] = getValueOfDeliveryLatitude();
    json["delivery_longitude"] = getValueOfDeliveryLongitude();
    json["delivery_notes"] = getValueOfDeliveryNotes();
    json["promised_delivery_at"] = getValueOfPromisedDeliveryAt().time_since_epoch().count();
    json["confirmed_at"] = getValueOfConfirmedAt().time_since_epoch().count();
    json["assigned_at"] = getValueOfAssignedAt().time_since_epoch().count();
    json["out_for_delivery_at"] = getValueOfOutForDeliveryAt().time_since_epoch().count();
    json["delivered_at"] = getValueOfDeliveredAt().time_since_epoch().count();
    json["cancelled_at"] = getValueOfCancelledAt().time_since_epoch().count();
    json["cancellation_reason"] = getValueOfCancellationReason();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

Order Order::createFromJson(const Json::Value& json) {
    Order order;
    if (json.isMember("id")) order.setId(json["id"].asString());
    if (json.isMember("order_number")) order.setOrderNumber(json["order_number"].asString());
    if (json.isMember("merchant_id")) order.setMerchantId(json["merchant_id"].asString());
    if (json.isMember("driver_id")) order.setDriverId(json["driver_id"].asString());
    if (json.isMember("status")) order.setStatus(json["status"].asString());
    if (json.isMember("payment_type")) order.setPaymentType(json["payment_type"].asString());
    if (json.isMember("payment_status")) order.setPaymentStatus(json["payment_status"].asString());
    if (json.isMember("subtotal")) order.setSubtotal(json["subtotal"].asInt());
    if (json.isMember("tax_amount")) order.setTaxAmount(json["tax_amount"].asInt());
    if (json.isMember("discount_amount")) order.setDiscountAmount(json["discount_amount"].asInt());
    if (json.isMember("total_amount")) order.setTotalAmount(json["total_amount"].asInt());
    if (json.isMember("paid_amount")) order.setPaidAmount(json["paid_amount"].asInt());
    if (json.isMember("due_amount")) order.setDueAmount(json["due_amount"].asInt());
    if (json.isMember("wallet_used")) order.setWalletUsed(json["wallet_used"].asInt());
    if (json.isMember("cashback_earned")) order.setCashbackEarned(json["cashback_earned"].asInt());
    if (json.isMember("loyalty_points_earned")) order.setLoyaltyPointsEarned(json["loyalty_points_earned"].asInt());
    if (json.isMember("delivery_address")) order.setDeliveryAddress(json["delivery_address"].asString());
    if (json.isMember("delivery_latitude")) order.setDeliveryLatitude(json["delivery_latitude"].asDouble());
    if (json.isMember("delivery_longitude")) order.setDeliveryLongitude(json["delivery_longitude"].asDouble());
    if (json.isMember("delivery_notes")) order.setDeliveryNotes(json["delivery_notes"].asString());
    if (json.isMember("promised_delivery_at")) order.setPromisedDeliveryAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["promised_delivery_at"].asInt64())));
    if (json.isMember("confirmed_at")) order.setConfirmedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["confirmed_at"].asInt64())));
    if (json.isMember("assigned_at")) order.setAssignedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["assigned_at"].asInt64())));
    if (json.isMember("out_for_delivery_at")) order.setOutForDeliveryAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["out_for_delivery_at"].asInt64())));
    if (json.isMember("delivered_at")) order.setDeliveredAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["delivered_at"].asInt64())));
    if (json.isMember("cancelled_at")) order.setCancelledAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["cancelled_at"].asInt64())));
    if (json.isMember("cancellation_reason")) order.setCancellationReason(json["cancellation_reason"].asString());
    if (json.isMember("created_at")) order.setCreatedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["created_at"].asInt64())));
    if (json.isMember("updated_at")) order.setUpdatedAt(std::chrono::system_clock::time_point(std::chrono::nanoseconds(json["updated_at"].asInt64())));
    return order;
}

// OrderItem
Json::Value OrderItem::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["order_id"] = getValueOfOrderId();
    json["product_id"] = getValueOfProductId();
    json["unit_id"] = getValueOfUnitId();
    json["quantity"] = getValueOfQuantity();
    json["pieces_quantity"] = getValueOfPiecesQuantity();
    json["unit_price"] = getValueOfUnitPrice();
    json["line_total"] = getValueOfLineTotal();
    json["tax_amount"] = getValueOfTaxAmount();
    json["discount_amount"] = getValueOfDiscountAmount();
    json["applied_offer_id"] = getValueOfAppliedOfferId();
    json["delivered_quantity"] = getValueOfDeliveredQuantity();
    json["returned_quantity"] = getValueOfReturnedQuantity();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// Invoice
Json::Value Invoice::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["order_id"] = getValueOfOrderId();
    json["invoice_number"] = getValueOfInvoiceNumber();
    json["uuid"] = getValueOfUuid();
    json["status"] = getValueOfStatus();
    json["total_amount"] = getValueOfTotalAmount();
    json["tax_amount"] = getValueOfTaxAmount();
    json["einvoice_status"] = getValueOfEinvoiceStatus();
    json["einvoice_response"] = getValueOfEinvoiceResponse();
    json["issued_at"] = getValueOfIssuedAt().time_since_epoch().count();
    json["submitted_at"] = getValueOfSubmittedAt().time_since_epoch().count();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}