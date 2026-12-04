#include "Inventory.h"
#include <drogon/drogon.h>

using namespace drogon;
using namespace models;

// Warehouse
Json::Value Warehouse::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["name"] = getValueOfName();
    json["name_en"] = getValueOfNameEn();
    json["address"] = getValueOfAddress();
    json["manager_id"] = getValueOfManagerId();
    json["phone"] = getValueOfPhone();
    json["is_main"] = getValueOfIsMain();
    json["is_active"] = getValueOfIsActive();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// InventoryStock
Json::Value InventoryStock::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["warehouse_id"] = getValueOfWarehouseId();
    json["product_id"] = getValueOfProductId();
    json["unit_id"] = getValueOfUnitId();
    json["quantity_on_hand"] = getValueOfQuantityOnHand();
    json["quantity_reserved"] = getValueOfQuantityReserved();
    json["quantity_incoming"] = getValueOfQuantityIncoming();
    json["quantity_damaged"] = getValueOfQuantityDamaged();
    json["available_quantity"] = getValueOfQuantityOnHand() - getValueOfQuantityReserved();
    json["reorder_level"] = getValueOfReorderLevel();
    json["max_level"] = getValueOfMaxLevel();
    json["last_counted_at"] = getValueOfLastCountedAt().time_since_epoch().count();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// StockMovement
Json::Value StockMovement::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["warehouse_id"] = getValueOfWarehouseId();
    json["product_id"] = getValueOfProductId();
    json["unit_id"] = getValueOfUnitId();
    json["type"] = getValueOfType();
    json["quantity"] = getValueOfQuantity();
    json["unit_cost"] = getValueOfUnitCost();
    json["reference_type"] = getValueOfReferenceType();
    json["reference_id"] = getValueOfReferenceId();
    json["batch_number"] = getValueOfBatchNumber();
    json["expiry_date"] = getValueOfExpiryDate().time_since_epoch().count();
    json["notes"] = getValueOfNotes();
    json["created_by"] = getValueOfCreatedBy();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    return json;
}

// PurchaseOrder
Json::Value PurchaseOrder::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["po_number"] = getValueOfPoNumber();
    json["vendor_id"] = getValueOfVendorId();
    json["warehouse_id"] = getValueOfWarehouseId();
    json["status"] = getValueOfStatus();
    json["subtotal"] = getValueOfSubtotal();
    json["tax_amount"] = getValueOfTaxAmount();
    json["total_amount"] = getValueOfTotalAmount();
    json["expected_date"] = getValueOfExpectedDate().time_since_epoch().count();
    json["ordered_at"] = getValueOfOrderedAt().time_since_epoch().count();
    json["received_at"] = getValueOfReceivedAt().time_since_epoch().count();
    json["notes"] = getValueOfNotes();
    json["created_by"] = getValueOfCreatedBy();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// PurchaseOrderItem
Json::Value PurchaseOrderItem::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["purchase_order_id"] = getValueOfPurchaseOrderId();
    json["product_id"] = getValueOfProductId();
    json["unit_id"] = getValueOfUnitId();
    json["quantity_ordered"] = getValueOfQuantityOrdered();
    json["quantity_received"] = getValueOfQuantityReceived();
    json["unit_cost"] = getValueOfUnitCost();
    json["line_total"] = getValueOfLineTotal();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// DispatchNote
Json::Value DispatchNote::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["dispatch_number"] = getValueOfDispatchNumber();
    json["warehouse_id"] = getValueOfWarehouseId();
    json["driver_id"] = getValueOfDriverId();
    json["order_id"] = getValueOfOrderId();
    json["status"] = getValueOfStatus();
    json["dispatched_at"] = getValueOfDispatchedAt().time_since_epoch().count();
    json["completed_at"] = getValueOfCompletedAt().time_since_epoch().count();
    json["notes"] = getValueOfNotes();
    json["created_by"] = getValueOfCreatedBy();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// DispatchNoteItem
Json::Value DispatchNoteItem::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["dispatch_note_id"] = getValueOfDispatchNoteId();
    json["product_id"] = getValueOfProductId();
    json["unit_id"] = getValueOfUnitId();
    json["quantity_dispatched"] = getValueOfQuantityDispatched();
    json["quantity_delivered"] = getValueOfQuantityDelivered();
    json["quantity_returned"] = getValueOfQuantityReturned();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}