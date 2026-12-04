#pragma once

#include <drogon/HttpController.h>
#include <services/AuthService.h>
#include <services/PricingService.h>

using namespace drogon;

class ProductController : public HttpController<ProductController> {
public:
    ProductController();

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(ProductController::getCategories, "/categories", Get);
    ADD_METHOD_TO(ProductController::getCategory, "/categories/{id}", Get);
    ADD_METHOD_TO(ProductController::getProducts, "", Get);
    ADD_METHOD_TO(ProductController::getProduct, "/{id}", Get);
    ADD_METHOD_TO(ProductController::searchProducts, "/search", Get);
    ADD_METHOD_TO(ProductController::getProductUnits, "/{id}/units", Get);
    ADD_METHOD_TO(ProductController::getProductPriceTiers, "/{id}/price-tiers", Get);
    ADD_METHOD_TO(ProductController::getProductOffers, "/{id}/offers", Get);
    ADD_METHOD_TO(ProductController::calculatePrice, "/{id}/price", Post);
    METHOD_LIST_END

    void getCategories(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getCategory(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getProducts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getProduct(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void searchProducts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getProductUnits(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getProductPriceTiers(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getProductOffers(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void calculatePrice(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);

private:
    std::unique_ptr<services::AuthService> authService_;
    std::unique_ptr<services::PricingService> pricingService_;
    drogon::orm::DbClientPtr db_;
};