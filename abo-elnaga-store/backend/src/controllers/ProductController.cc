#include "ProductController.h"
#include <drogon/drogon.h>
#include <drogon/orm/Mapper.h>
#include <drogon/orm/Criteria.h>
#include <plugins/DatabasePlugin.h>
#include <plugins/RedisPlugin.h>
#include <plugins/JWTPlugin.h>
#include <services/AuthService.h>
#include <services/PricingService.h>
#include <models/Product.h>
#include <models/Category.h>

using namespace drogon;
using namespace drogon::orm;
using namespace plugins;
using namespace services;
using namespace models;

ProductController::ProductController() {
    auto dbPlugin = app().getPlugin<DatabasePlugin>();
    auto redisPlugin = app().getPlugin<RedisPlugin>();
    auto jwtPlugin = app().getPlugin<JWTPlugin>();

    if (dbPlugin) {
        db_ = dbPlugin->getDbClient();
        if (jwtPlugin) {
            authService_ = std::make_unique<AuthService>(db_, jwtPlugin, redisPlugin);
            pricingService_ = std::make_unique<PricingService>(db_);
        }
    }
}

void ProductController::getCategories(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!db_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    bool onlyActive = req->getParameter("active", "true") == "true";
    bool includeChildren = req->getParameter("include_children", "false") == "true";

    try {
        Mapper<Category> categoryMapper(db_);
        Criteria criteria;
        if (onlyActive) {
            criteria = Criteria(Category::Cols::isActive, CompareOperator::EQ, true);
        }
        if (!includeChildren) {
            criteria = criteria && Criteria(Category::Cols::parentId, CompareOperator::EQ, "");
        }

        auto categories = categoryMapper.findBy(criteria, SortBy(Category::Cols::sortOrder, true));

        Json::Value response;
        Json::Value categoriesJson(Json::arrayValue);
        for (const auto& cat : categories) {
            categoriesJson.append(cat.toJson());
        }
        response["categories"] = categoriesJson;
        response["total"] = categories.size();

        auto resp = HttpResponse::newHttpJsonResponse(response);
        callback(resp);
    } catch (const std::exception& e) {
        LOG_ERROR << "Get categories error: " << e.what();
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Internal server error"}});
        resp->setStatusCode(k500InternalServerError);
        callback(resp);
    }
}

void ProductController::getCategory(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!db_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    try {
        Mapper<Category> categoryMapper(db_);
        auto category = categoryMapper.findByPrimaryKey(id);
        if (!category) {
            auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
            resp->setStatusCode(k404NotFound);
            callback(resp);
            return;
        }

        Json::Value response;
        response["category"] = category->toJson();

        // Get child categories
        auto children = categoryMapper.findBy(Criteria(Category::Cols::parentId, CompareOperator::EQ, id));
        Json::Value childrenJson(Json::arrayValue);
        for (const auto& child : children) {
            childrenJson.append(child.toJson());
        }
        response["children"] = childrenJson;

        auto resp = HttpResponse::newHttpJsonResponse(response);
        callback(resp);
    } catch (const std::exception& e) {
        LOG_ERROR << "Get category error: " << e.what();
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Internal server error"}});
        resp->setStatusCode(k500InternalServerError);
        callback(resp);
    }
}

void ProductController::getProducts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!db_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string categoryId = req->getParameter("category_id");
    std::string search = req->getParameter("search");
    std::string status = req->getParameter("status", "active");
    int limit = std::stoi(req->getParameter("limit", "50"));
    int offset = std::stoi(req->getParameter("offset", "0"));
    std::string sortBy = req->getParameter("sort_by", "sort_order");
    std::string sortOrder = req->getParameter("sort_order", "asc");

    try {
        Mapper<Product> productMapper(db_);
        Criteria criteria = Criteria(Product::Cols::status, CompareOperator::EQ, status);

        if (!categoryId.empty()) {
            criteria = criteria && Criteria(Product::Cols::categoryId, CompareOperator::EQ, categoryId);
        }
        if (!search.empty()) {
            // Simple search - in production use full-text search
            criteria = criteria && (Criteria(Product::Cols::name, CompareOperator::LIKE, "%" + search + "%") ||
                                   Criteria(Product::Cols::sku, CompareOperator::LIKE, "%" + search + "%") ||
                                   Criteria(Product::Cols::barcode, CompareOperator::LIKE, "%" + search + "%"));
        }

        SortBy sort;
        if (sortOrder == "desc") {
            sort = SortBy(sortBy, false);
        } else {
            sort = SortBy(sortBy, true);
        }

        auto products = productMapper.findBy(criteria, sort, limit, offset);

        Json::Value response;
        Json::Value productsJson(Json::arrayValue);
        for (const auto& product : products) {
            productsJson.append(product.toJson(true));
        }
        response["products"] = productsJson;
        response["total"] = products.size();
        response["limit"] = limit;
        response["offset"] = offset;

        auto resp = HttpResponse::newHttpJsonResponse(response);
        callback(resp);
    } catch (const std::exception& e) {
        LOG_ERROR << "Get products error: " << e.what();
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Internal server error"}});
        resp->setStatusCode(k500InternalServerError);
        callback(resp);
    }
}

void ProductController::getProduct(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!db_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    try {
        Mapper<Product> productMapper(db_);
        auto product = productMapper.findByPrimaryKey(id);
        if (!product) {
            auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Not Found"}});
            resp->setStatusCode(k404NotFound);
            callback(resp);
            return;
        }

        Json::Value response;
        response["product"] = product->toJson(true);

        // Get units
        Mapper<ProductUnit> unitMapper(db_);
        auto units = unitMapper.findBy(Criteria(ProductUnit::Cols::productId, CompareOperator::EQ, id) &&
                                       Criteria(ProductUnit::Cols::isActive, CompareOperator::EQ, true),
                                       SortBy(ProductUnit::Cols::sortOrder, true));
        Json::Value unitsJson(Json::arrayValue);
        for (const auto& unit : units) {
            unitsJson.append(unit.toJson());
        }
        response["units"] = unitsJson;

        // Get price tiers
        Mapper<ProductPriceTier> tierMapper(db_);
        auto tiers = tierMapper.findBy(Criteria(ProductPriceTier::Cols::productId, CompareOperator::EQ, id) &&
                                       Criteria(ProductPriceTier::Cols::isActive, CompareOperator::EQ, true),
                                       SortBy(ProductPriceTier::Cols::minQuantity, true));
        Json::Value tiersJson(Json::arrayValue);
        for (const auto& tier : tiers) {
            tiersJson.append(tier.toJson());
        }
        response["price_tiers"] = tiersJson;

        // Get active offers
        Mapper<ProductOffer> offerMapper(db_);
        auto now = std::chrono::system_clock::now();
        auto offers = offerMapper.findBy(Criteria(ProductOffer::Cols::productId, CompareOperator::EQ, id) &&
                                         Criteria(ProductOffer::Cols::isActive, CompareOperator::EQ, true) &&
                                         Criteria(ProductOffer::Cols::validFrom, CompareOperator::LE, now) &&
                                         Criteria(ProductOffer::Cols::validTo, CompareOperator::GE, now));
        Json::Value offersJson(Json::arrayValue);
        for (const auto& offer : offers) {
            offersJson.append(offer.toJson());
        }
        response["offers"] = offersJson;

        auto resp = HttpResponse::newHttpJsonResponse(response);
        callback(resp);
    } catch (const std::exception& e) {
        LOG_ERROR << "Get product error: " << e.what();
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Internal server error"}});
        resp->setStatusCode(k500InternalServerError);
        callback(resp);
    }
}

void ProductController::searchProducts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    // Same as getProducts but with search emphasis
    getProducts(req, std::move(callback));
}

void ProductController::getProductUnits(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!db_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    try {
        Mapper<ProductUnit> unitMapper(db_);
        auto units = unitMapper.findBy(Criteria(ProductUnit::Cols::productId, CompareOperator::EQ, id) &&
                                       Criteria(ProductUnit::Cols::isActive, CompareOperator::EQ, true),
                                       SortBy(ProductUnit::Cols::sortOrder, true));

        Json::Value response;
        Json::Value unitsJson(Json::arrayValue);
        for (const auto& unit : units) {
            unitsJson.append(unit.toJson());
        }
        response["units"] = unitsJson;

        auto resp = HttpResponse::newHttpJsonResponse(response);
        callback(resp);
    } catch (const std::exception& e) {
        LOG_ERROR << "Get product units error: " << e.what();
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Internal server error"}});
        resp->setStatusCode(k500InternalServerError);
        callback(resp);
    }
}

void ProductController::getProductPriceTiers(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!db_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    try {
        Mapper<ProductPriceTier> tierMapper(db_);
        auto tiers = tierMapper.findBy(Criteria(ProductPriceTier::Cols::productId, CompareOperator::EQ, id) &&
                                       Criteria(ProductPriceTier::Cols::isActive, CompareOperator::EQ, true),
                                       SortBy(ProductPriceTier::Cols::minQuantity, true));

        Json::Value response;
        Json::Value tiersJson(Json::arrayValue);
        for (const auto& tier : tiers) {
            tiersJson.append(tier.toJson());
        }
        response["price_tiers"] = tiersJson;

        auto resp = HttpResponse::newHttpJsonResponse(response);
        callback(resp);
    } catch (const std::exception& e) {
        LOG_ERROR << "Get product price tiers error: " << e.what();
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Internal server error"}});
        resp->setStatusCode(k500InternalServerError);
        callback(resp);
    }
}

void ProductController::getProductOffers(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!db_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    try {
        Mapper<ProductOffer> offerMapper(db_);
        auto now = std::chrono::system_clock::now();
        auto offers = offerMapper.findBy(Criteria(ProductOffer::Cols::productId, CompareOperator::EQ, id) &&
                                         Criteria(ProductOffer::Cols::isActive, CompareOperator::EQ, true) &&
                                         Criteria(ProductOffer::Cols::validFrom, CompareOperator::LE, now) &&
                                         Criteria(ProductOffer::Cols::validTo, CompareOperator::GE, now));

        Json::Value response;
        Json::Value offersJson(Json::arrayValue);
        for (const auto& offer : offers) {
            offersJson.append(offer.toJson());
        }
        response["offers"] = offersJson;

        auto resp = HttpResponse::newHttpJsonResponse(response);
        callback(resp);
    } catch (const std::exception& e) {
        LOG_ERROR << "Get product offers error: " << e.what();
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Internal server error"}});
        resp->setStatusCode(k500InternalServerError);
        callback(resp);
    }
}

void ProductController::calculatePrice(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!pricingService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("unit_id") || !(*json).isMember("quantity")) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Bad Request"}, {"message", "unit_id and quantity required"}});
        resp->setStatusCode(k400BadRequest);
        callback(resp);
        return;
    }

    std::string unitId = (*json)["unit_id"].asString();
    int quantity = (*json)["quantity"].asInt();
    std::string merchantId = req->getAttribute<std::string>("merchant_id");

    auto result = pricingService_->calculateProductPrice(id, unitId, quantity, merchantId);

    Json::Value response;
    response["subtotal"] = result.subtotal;
    response["discount"] = result.totalDiscount;
    response["tax"] = result.taxAmount;
    response["total"] = result.total;
    response["cashback"] = result.cashbackEarned;
    response["loyalty_points"] = result.loyaltyPointsEarned;
    response["price_breakdown"] = Json::Value(Json::arrayValue);
    for (const auto& tier : result.priceBreakdown) {
        Json::Value t;
        t["unit_id"] = tier.unitId;
        t["unit_name"] = tier.unitName;
        t["unit_name_en"] = tier.unitNameEn;
        t["pieces_per_unit"] = tier.piecesPerUnit;
        t["min_quantity"] = tier.minQuantity;
        t["max_quantity"] = tier.maxQuantity;
        t["price_per_unit"] = tier.pricePerUnit;
        t["base_price"] = tier.basePrice;
        response["price_breakdown"].append(t);
    }
    response["applied_offers"] = Json::Value(Json::arrayValue);
    for (const auto& offer : result.appliedOffers) {
        Json::Value o;
        o["offer_id"] = offer.offerId;
        o["name"] = offer.name;
        o["type"] = offer.type;
        o["discount_amount"] = offer.discountAmount;
        o["cashback_amount"] = offer.cashbackAmount;
        o["free_items"] = offer.freeItemsGiven;
        response["applied_offers"].append(o);
    }

    auto resp = HttpResponse::newHttpJsonResponse(response);
    callback(resp);
}