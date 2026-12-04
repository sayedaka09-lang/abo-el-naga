#include "Wallet.h"
#include <drogon/drogon.h>

using namespace drogon;
using namespace models;

// Wallet
Json::Value Wallet::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["merchant_id"] = getValueOfMerchantId();
    json["balance"] = getValueOfBalance();
    json["pending_balance"] = getValueOfPendingBalance();
    json["available_balance"] = getValueOfBalance() - getValueOfPendingBalance();
    json["currency"] = getValueOfCurrency();
    json["last_transaction_at"] = getValueOfLastTransactionAt().time_since_epoch().count();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// WalletTransaction
Json::Value WalletTransaction::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["wallet_id"] = getValueOfWalletId();
    json["type"] = getValueOfType();
    json["amount"] = getValueOfAmount();
    json["balance_after"] = getValueOfBalanceAfter();
    json["reference_type"] = getValueOfReferenceType();
    json["reference_id"] = getValueOfReferenceId();
    json["description"] = getValueOfDescription();
    json["status"] = getValueOfStatus();
    json["processed_at"] = getValueOfProcessedAt().time_since_epoch().count();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    return json;
}

// LoyaltyProgram
Json::Value LoyaltyProgram::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["name"] = getValueOfName();
    json["name_en"] = getValueOfNameEn();
    json["description"] = getValueOfDescription();
    json["points_per_currency_unit"] = getValueOfPointsPerCurrencyUnit();
    json["min_points_to_redeem"] = getValueOfMinPointsToRedeem();
    json["points_expiry_months"] = getValueOfPointsExpiryMonths();
    json["status"] = getValueOfStatus();
    json["valid_from"] = getValueOfValidFrom().time_since_epoch().count();
    json["valid_to"] = getValueOfValidTo().time_since_epoch().count();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// MerchantLoyalty
Json::Value MerchantLoyalty::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["merchant_id"] = getValueOfMerchantId();
    json["program_id"] = getValueOfProgramId();
    json["current_points"] = getValueOfCurrentPoints();
    json["lifetime_points_earned"] = getValueOfLifetimePointsEarned();
    json["lifetime_points_redeemed"] = getValueOfLifetimePointsRedeemed();
    json["last_activity_at"] = getValueOfLastActivityAt().time_since_epoch().count();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}

// LoyaltyTransaction
Json::Value LoyaltyTransaction::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["merchant_id"] = getValueOfMerchantId();
    json["program_id"] = getValueOfProgramId();
    json["type"] = getValueOfType();
    json["points"] = getValueOfPoints();
    json["balance_after"] = getValueOfBalanceAfter();
    json["reference_type"] = getValueOfReferenceType();
    json["reference_id"] = getValueOfReferenceId();
    json["description"] = getValueOfDescription();
    json["expires_at"] = getValueOfExpiresAt().time_since_epoch().count();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    return json;
}

// Region
Json::Value Region::toJson() const {
    Json::Value json;
    json["id"] = getValueOfId();
    json["name"] = getValueOfName();
    json["name_en"] = getValueOfNameEn();
    json["description"] = getValueOfDescription();
    json["polygon_geojson"] = getValueOfPolygonGeoJson();
    json["min_order_value"] = getValueOfMinOrderValue();
    json["delivery_fee"] = getValueOfDeliveryFee();
    json["free_delivery_threshold"] = getValueOfFreeDeliveryThreshold();
    json["delivery_schedule"] = getValueOfDeliverySchedule();
    json["is_active"] = getValueOfIsActive();
    json["sort_order"] = getValueOfSortOrder();
    json["created_at"] = getValueOfCreatedAt().time_since_epoch().count();
    json["updated_at"] = getValueOfUpdatedAt().time_since_epoch().count();
    return json;
}