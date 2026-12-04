#pragma once

#include <drogon/HttpController.h>
#include <services/AuthService.h>
#include <services/OrderService.h>
#include <services/PricingService.h>

using namespace drogon;

class MerchantController : public HttpController<MerchantController> {
public:
    MerchantController();

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(MerchantController::getProfile, "/profile", Get);
    ADD_METHOD_TO(MerchantController::updateProfile, "/profile", Put);
    ADD_METHOD_TO(MerchantController::getShop, "/shop", Get);
    ADD_METHOD_TO(MerchantController::updateShop, "/shop", Put);
    ADD_METHOD_TO(MerchantController::getOrders, "/orders", Get);
    ADD_METHOD_TO(MerchantController::getOrder, "/orders/{id}", Get);
    ADD_METHOD_TO(MerchantController::createOrder, "/orders", Post);
    ADD_METHOD_TO(MerchantController::cancelOrder, "/orders/{id}/cancel", Post);
    ADD_METHOD_TO(MerchantController::reorder, "/orders/{id}/reorder", Post);
    ADD_METHOD_TO(MerchantController::getInvoices, "/invoices", Get);
    ADD_METHOD_TO(MerchantController::getInvoice, "/invoices/{id}", Get);
    ADD_METHOD_TO(MerchantController::downloadInvoice, "/invoices/{id}/download", Get);
    ADD_METHOD_TO(MerchantController::getStatement, "/statement", Get);
    ADD_METHOD_TO(MerchantController::getWallet, "/wallet", Get);
    ADD_METHOD_TO(MerchantController::getWalletTransactions, "/wallet/transactions", Get);
    ADD_METHOD_TO(MerchantController::getLoyalty, "/loyalty", Get);
    ADD_METHOD_TO(MerchantController::getLoyaltyTransactions, "/loyalty/transactions", Get);
    ADD_METHOD_TO(MerchantController::redeemLoyalty, "/loyalty/redeem", Post);
    ADD_METHOD_TO(MerchantController::calculateCart, "/cart/calculate", Post);
    METHOD_LIST_END

    void getProfile(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void updateProfile(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getShop(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void updateShop(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getOrders(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void createOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void cancelOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void reorder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getInvoices(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getInvoice(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void downloadInvoice(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getStatement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getWallet(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getWalletTransactions(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getLoyalty(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getLoyaltyTransactions(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void redeemLoyalty(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void calculateCart(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);

private:
    std::unique_ptr<services::AuthService> authService_;
    std::unique_ptr<services::OrderService> orderService_;
    std::unique_ptr<services::PricingService> pricingService_;
};