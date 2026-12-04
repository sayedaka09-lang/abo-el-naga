#pragma once

#include <drogon/HttpController.h>
#include <services/AuthService.h>
#include <services/OrderService.h>
#include <services/PricingService.h>

using namespace drogon;

class OrderController : public HttpController<OrderController> {
public:
    OrderController();

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(OrderController::getOrders, "", Get);
    ADD_METHOD_TO(OrderController::getOrder, "/{id}", Get);
    ADD_METHOD_TO(OrderController::getOrderItems, "/{id}/items", Get);
    ADD_METHOD_TO(OrderController::confirmOrder, "/{id}/confirm", Post);
    ADD_METHOD_TO(OrderController::cancelOrder, "/{id}/cancel", Post);
    ADD_METHOD_TO(OrderController::assignDriver, "/{id}/assign-driver", Post);
    ADD_METHOD_TO(OrderController::updateStatus, "/{id}/status", Patch);
    ADD_METHOD_TO(OrderController::printOrder, "/{id}/print", Get);
    ADD_METHOD_TO(OrderController::generateInvoice, "/{id}/invoice", Post);
    ADD_METHOD_TO(OrderController::getInvoice, "/{id}/invoice", Get);
    METHOD_LIST_END

    void getOrders(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getOrderItems(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void confirmOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void cancelOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void assignDriver(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void updateStatus(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void printOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void generateInvoice(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getInvoice(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);

private:
    std::unique_ptr<services::AuthService> authService_;
    std::unique_ptr<services::OrderService> orderService_;
    std::unique_ptr<services::PricingService> pricingService_;
};