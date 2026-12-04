#pragma once

#include <drogon/HttpController.h>
#include <services/AuthService.h>
#include <services/DriverService.h>
#include <services/OrderService.h>
#include <services/PricingService.h>

using namespace drogon;

class DriverController : public HttpController<DriverController> {
public:
    DriverController();

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(DriverController::getDashboard, "/dashboard", Get);
    ADD_METHOD_TO(DriverController::getTodayOrders, "/orders/today", Get);
    ADD_METHOD_TO(DriverController::getAssignedOrders, "/orders/assigned", Get);
    ADD_METHOD_TO(DriverController::getOrder, "/orders/{id}", Get);
    ADD_METHOD_TO(DriverController::optimizeRoute, "/route/optimize", Post);
    ADD_METHOD_TO(DriverController::markOutForDelivery, "/orders/{id}/out-for-delivery", Post);
    ADD_METHOD_TO(DriverController::deliverOrder, "/orders/{id}/deliver", Post);
    ADD_METHOD_TO(DriverController::returnItems, "/orders/{id}/return", Post);
    ADD_METHOD_TO(DriverController::recordCollection, "/orders/{id}/collect", Post);
    ADD_METHOD_TO(DriverController::getCollections, "/collections", Get);
    ADD_METHOD_TO(DriverController::submitExpense, "/expenses", Post);
    ADD_METHOD_TO(DriverController::getExpenses, "/expenses", Get);
    ADD_METHOD_TO(DriverController::getSettlement, "/settlement/{date}", Get);
    ADD_METHOD_TO(DriverController::submitSettlement, "/settlement", Post);
    ADD_METHOD_TO(DriverController::updateLocation, "/location", Post);
    ADD_METHOD_TO(DriverController::startShift, "/shift/start", Post);
    ADD_METHOD_TO(DriverController::endShift, "/shift/end", Post);
    METHOD_LIST_END

    void getDashboard(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getTodayOrders(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getAssignedOrders(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void optimizeRoute(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void markOutForDelivery(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void deliverOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void returnItems(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void recordCollection(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getCollections(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void submitExpense(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getExpenses(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getSettlement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& date);
    void submitSettlement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void updateLocation(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void startShift(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void endShift(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);

private:
    std::unique_ptr<services::AuthService> authService_;
    std::unique_ptr<services::DriverService> driverService_;
    std::unique_ptr<services::OrderService> orderService_;
    std::unique_ptr<services::PricingService> pricingService_;
};