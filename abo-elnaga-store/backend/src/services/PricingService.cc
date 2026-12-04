#include "PricingService.h"
#include <drogon/drogon.h>
#include <drogon/orm/Mapper.h>
#include <drogon/orm/Criteria.h>
#include <models/Product.h>
#include <models/Merchant.h>
#include <algorithm>
#include <cmath>

using namespace drogon;
using namespace drogon::orm;
using namespace models;
using namespace services;

PricingService::PricingService(orm::DbClientPtr db) : db_(db) {}

PricingResult PricingService::calculateProductPrice(const std::string& productId,
                                                    const std::string& unitId,
                                                    int quantity,
                                                    const std::string& merchantId) {
    PricingResult result;
    result.subtotal = 0;
    result.totalDiscount = 0;
    result.taxAmount = 0;
    result.total = 0;
    result.cashbackEarned = 0;
    result.loyaltyPointsEarned = 0;

    try {
        // Get product
        Mapper<Product> productMapper(db_);
        auto product = productMapper.findByPrimaryKey(productId);
        if (!product) return result;

        // Get price tier
        auto tier = getPriceTier(productId, unitId, quantity);
        if (!tier) return result;

        int unitPrice = tier->pricePerUnit;
        int lineSubtotal = unitPrice * quantity;

        // Get active offers
        auto offers = getActiveOffers(productId, quantity, unitId);
        AppliedOffer bestOffer;
        int maxDiscount = 0;

        for (const auto& offer : offers) {
            auto applied = applyOffer(offer, quantity, unitPrice, lineSubtotal);
            if (applied.discountAmount + applied.cashbackAmount > maxDiscount) {
                maxDiscount = applied.discountAmount + applied.cashbackAmount;
                bestOffer = applied;
            }
        }

        result.subtotal = lineSubtotal;
        result.totalDiscount = bestOffer.discountAmount;
        int taxableAmount = lineSubtotal - bestOffer.discountAmount;
        result.taxAmount = calculateTax(taxableAmount, product.getValueOfTaxRate());
        result.total = taxableAmount + result.taxAmount;
        result.cashbackEarned = bestOffer.cashbackAmount;
        result.loyaltyPointsEarned = calculateLoyaltyPoints(taxableAmount, merchantId);

        if (bestOffer.discountAmount > 0 || bestOffer.cashbackAmount > 0) {
            result.appliedOffers.push_back(bestOffer);
        }

        // Price breakdown
        PriceTier breakdown;
        breakdown.unitId = tier->unitId;
        breakdown.unitName = tier->unitName;
        breakdown.unitNameEn = tier->unitNameEn;
        breakdown.piecesPerUnit = tier->piecesPerUnit;
        breakdown.minQuantity = tier->minQuantity;
        breakdown.maxQuantity = tier->maxQuantity;
        breakdown.pricePerUnit = tier->pricePerUnit;
        breakdown.basePrice = tier->basePrice;
        result.priceBreakdown.push_back(breakdown);

    } catch (const std::exception& e) {
        LOG_ERROR << "Pricing error: " << e.what();
    }

    return result;
}

PricingResult PricingService::calculateCartPrice(const std::vector<CartItemPricing>& items,
                                                 const std::string& merchantId) {
    PricingResult result;
    result.subtotal = 0;
    result.totalDiscount = 0;
    result.taxAmount = 0;
    result.total = 0;
    result.cashbackEarned = 0;
    result.loyaltyPointsEarned = 0;

    for (const auto& item : items) {
        auto itemResult = calculateProductPrice(item.productId, item.unitId, item.quantity, merchantId);
        result.subtotal += itemResult.subtotal;
        result.totalDiscount += itemResult.totalDiscount;
        result.taxAmount += itemResult.taxAmount;
        result.total += itemResult.total;
        result.cashbackEarned += itemResult.cashbackEarned;
        result.loyaltyPointsEarned += itemResult.loyaltyPointsEarned;
        result.appliedOffers.insert(result.appliedOffers.end(),
                                    itemResult.appliedOffers.begin(),
                                    itemResult.appliedOffers.end());
        result.priceBreakdown.insert(result.priceBreakdown.end(),
                                     itemResult.priceBreakdown.begin(),
                                     itemResult.priceBreakdown.end());
    }

    return result;
}

std::optional<PriceTier> PricingService::getPriceTier(const std::string& productId,
                                                      const std::string& unitId,
                                                      int quantity) {
    try {
        Mapper<ProductPriceTier> tierMapper(db_);
        auto tiers = tierMapper.findBy(Criteria(ProductPriceTier::Cols::productId, CompareOperator::EQ, productId) &&
                                       Criteria(ProductPriceTier::Cols::unitId, CompareOperator::EQ, unitId) &&
                                       Criteria(ProductPriceTier::Cols::isActive, CompareOperator::EQ, true));

        // Also get unit info
        Mapper<ProductUnit> unitMapper(db_);
        auto unit = unitMapper.findByPrimaryKey(unitId);
        if (!unit) return std::nullopt;

        // Find matching tier (highest minQuantity that <= quantity)
        std::optional<PriceTier> bestTier;
        int bestMinQty = -1;

        for (const auto& tier : tiers) {
            int minQty = tier.getValueOfMinQuantity();
            int maxQty = tier.getValueOfMaxQuantity();

            if (quantity >= minQty && (maxQty == 0 || quantity <= maxQty)) {
                if (minQty > bestMinQty) {
                    bestMinQty = minQty;
                    PriceTier pt;
                    pt.unitId = unitId;
                    pt.unitName = unit.getValueOfName();
                    pt.unitNameEn = unit.getValueOfNameEn();
                    pt.piecesPerUnit = unit.getValueOfPiecesPerUnit();
                    pt.minQuantity = minQty;
                    pt.maxQuantity = maxQty;
                    pt.pricePerUnit = tier.getValueOfPricePerUnit();
                    pt.basePrice = unit.getValueOfBasePrice();
                    bestTier = pt;
                }
            }
        }

        // If no tier found, use base price
        if (!bestTier) {
            PriceTier pt;
            pt.unitId = unitId;
            pt.unitName = unit.getValueOfName();
            pt.unitNameEn = unit.getValueOfNameEn();
            pt.piecesPerUnit = unit.getValueOfPiecesPerUnit();
            pt.minQuantity = 1;
            pt.maxQuantity = 0;
            pt.pricePerUnit = unit.getValueOfBasePrice();
            pt.basePrice = unit.getValueOfBasePrice();
            bestTier = pt;
        }

        return bestTier;

    } catch (const std::exception& e) {
        LOG_ERROR << "Get price tier error: " << e.what();
        return std::nullopt;
    }
}

std::vector<models::ProductOffer> PricingService::getActiveOffers(const std::string& productId,
                                                                   int quantity,
                                                                   const std::string& unitId) {
    std::vector<models::ProductOffer> offers;
    try {
        auto now = std::chrono::system_clock::now();
        Mapper<ProductOffer> offerMapper(db_);
        auto allOffers = offerMapper.findBy(Criteria(ProductOffer::Cols::productId, CompareOperator::EQ, productId) &&
                                            Criteria(ProductOffer::Cols::isActive, CompareOperator::EQ, true));

        for (const auto& offer : allOffers) {
            auto validFrom = offer.getValueOfValidFrom();
            auto validTo = offer.getValueOfValidTo();

            if (now >= validFrom && now <= validTo) {
                // Check quantity requirement for buy_x_get_y
                if (offer.getValueOfType() == "buy_x_get_y") {
                    int buyQty = offer.getValueOfBuyQuantity();
                    if (quantity >= buyQty) {
                        offers.push_back(offer);
                    }
                } else {
                    offers.push_back(offer);
                }
            }
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Get active offers error: " << e.what();
    }
    return offers;
}

AppliedOffer PricingService::applyOffer(const models::ProductOffer& offer,
                                        int quantity,
                                        int unitPrice,
                                        int lineTotal) {
    AppliedOffer result;
    result.offerId = offer.getValueOfId();
    result.name = offer.getValueOfName();
    result.type = offer.getValueOfType();
    result.buyQuantity = offer.getValueOfBuyQuantity();
    result.getQuantity = offer.getValueOfGetQuantity();
    result.discountValue = offer.getValueOfDiscountValue();
    result.freeItemsGiven = 0;
    result.discountAmount = 0;
    result.cashbackAmount = 0;

    try {
        if (offer.getValueOfType() == "buy_x_get_y") {
            int buyQty = offer.getValueOfBuyQuantity();
            int getQty = offer.getValueOfGetQuantity();
            int sets = quantity / buyQty;
            result.freeItemsGiven = sets * getQty;
            result.discountAmount = result.freeItemsGiven * unitPrice;
        }
        else if (offer.getValueOfType() == "discount_percent") {
            result.discountAmount = (lineTotal * offer.getValueOfDiscountValue()) / 100;
        }
        else if (offer.getValueOfType() == "discount_fixed") {
            result.discountAmount = std::min(offer.getValueOfDiscountValue(), lineTotal);
        }
        else if (offer.getValueOfType() == "cashback") {
            result.cashbackAmount = (lineTotal * offer.getValueOfDiscountValue()) / 100;
        }

        // Apply max usage per order limit
        int maxUsage = offer.getValueOfMaxUsagePerOrder();
        if (maxUsage > 0) {
            int maxDiscount = maxUsage * unitPrice;
            if (result.discountAmount > maxDiscount) {
                result.discountAmount = maxDiscount;
            }
        }

    } catch (const std::exception& e) {
        LOG_ERROR << "Apply offer error: " << e.what();
    }

    return result;
}

bool PricingService::hasSpecialPricing(const std::string& merchantId, const std::string& productId) {
    // TODO: Implement merchant-specific pricing table
    return false;
}

std::optional<int> PricingService::getMerchantPrice(const std::string& merchantId,
                                                    const std::string& productId,
                                                    const std::string& unitId) {
    // TODO: Implement merchant-specific pricing
    return std::nullopt;
}

int PricingService::calculateTax(int amount, int taxRate) {
    return (amount * taxRate) / 100;
}

int PricingService::calculateLoyaltyPoints(int amount, const std::string& merchantId) {
    // Default: 1 point per 10 EGP
    return amount / 10;
}

int PricingService::calculateCashback(int amount, const std::string& merchantId) {
    // Default: no cashback unless offer applies
    return 0;
}