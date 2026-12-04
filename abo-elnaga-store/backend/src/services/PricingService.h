#pragma once

#include <drogon/drogon.h>
#include <models/Product.h>
#include <models/Merchant.h>
#include <string>
#include <vector>
#include <optional>

namespace services {

struct PriceTier {
    std::string unitId;
    std::string unitName;
    std::string unitNameEn;
    int piecesPerUnit;
    int minQuantity;
    int maxQuantity;  // 0 = unlimited
    int pricePerUnit;
    int basePrice;    // original price without tier discount
};

struct AppliedOffer {
    std::string offerId;
    std::string name;
    std::string type;           // buy_x_get_y, cashback, discount_percent, discount_fixed
    int buyQuantity;
    int getQuantity;
    int discountValue;
    int freeItemsGiven;         // for buy_x_get_y
    int discountAmount;         // calculated discount
    int cashbackAmount;         // for cashback offers
};

struct PricingResult {
    int subtotal;               // قبل الخصومات
    int totalDiscount;          // إجمالي الخصومات
    int taxAmount;              // الضريبة
    int total;                  // المجموع النهائي
    int cashbackEarned;         // كاش باك مكتسب
    int loyaltyPointsEarned;    // نقاط ولاء مكتسبة
    std::vector<AppliedOffer> appliedOffers;
    std::vector<PriceTier> priceBreakdown;
};

struct CartItemPricing {
    std::string productId;
    std::string unitId;
    int quantity;
    int piecesQuantity;
    int unitPrice;
    int lineTotal;
    int taxAmount;
    int discountAmount;
    AppliedOffer appliedOffer;
};

class PricingService {
public:
    explicit PricingService(drogon::orm::DbClientPtr db);

    // Calculate price for a single product with quantity and unit
    PricingResult calculateProductPrice(const std::string& productId,
                                        const std::string& unitId,
                                        int quantity,
                                        const std::string& merchantId = "");

    // Calculate price for entire cart
    PricingResult calculateCartPrice(const std::vector<CartItemPricing>& items,
                                     const std::string& merchantId = "");

    // Get applicable price tier for quantity
    std::optional<PriceTier> getPriceTier(const std::string& productId,
                                          const std::string& unitId,
                                          int quantity);

    // Get active offers for product
    std::vector<models::ProductOffer> getActiveOffers(const std::string& productId,
                                                      int quantity,
                                                      const std::string& unitId);

    // Apply offer to line item
    AppliedOffer applyOffer(const models::ProductOffer& offer,
                            int quantity,
                            int unitPrice,
                            int lineTotal);

    // Check if merchant qualifies for special pricing
    bool hasSpecialPricing(const std::string& merchantId, const std::string& productId);

    // Get merchant-specific price (if any)
    std::optional<int> getMerchantPrice(const std::string& merchantId,
                                        const std::string& productId,
                                        const std::string& unitId);

private:
    drogon::orm::DbClientPtr db_;

    int calculateTax(int amount, int taxRate);
    int calculateLoyaltyPoints(int amount, const std::string& merchantId);
    int calculateCashback(int amount, const std::string& merchantId);
};

} // namespace services