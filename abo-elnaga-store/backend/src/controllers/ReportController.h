#pragma once

#include <drogon/HttpController.h>
#include <services/ReportService.h>

using namespace drogon;

class ReportController : public HttpController<ReportController> {
public:
    ReportController();

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(ReportController::getSalesReport, "/sales", Get);
    ADD_METHOD_TO(ReportController::getTopProducts, "/top-products", Get);
    ADD_METHOD_TO(ReportController::getCategoryPerformance, "/categories", Get);
    ADD_METHOD_TO(ReportController::getDriverPerformance, "/drivers", Get);
    ADD_METHOD_TO(ReportController::getDriverEfficiency, "/drivers/{id}/efficiency", Get);
    ADD_METHOD_TO(ReportController::getInventory, "/inventory", Get);
    ADD_METHOD_TO(ReportController::getLowStock, "/inventory/low-stock", Get);
    ADD_METHOD_TO(ReportController::getExpiry, "/inventory/expiry", Get);
    ADD_METHOD_TO(ReportController::getStockMovements, "/inventory/movements", Get);
    ADD_METHOD_TO(ReportController::getProfitLoss, "/financial/profit-loss", Get);
    ADD_METHOD_TO(ReportController::getTaxReport, "/financial/tax", Get);
    ADD_METHOD_TO(ReportController::getMerchantRanking, "/merchants/ranking", Get);
    ADD_METHOD_TO(ReportController::getRealtimeDashboard, "/realtime", Get);
    METHOD_LIST_END

    void getSalesReport(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getTopProducts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getCategoryPerformance(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getDriverPerformance(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getDriverEfficiency(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getInventory(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getLowStock(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getExpiry(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getStockMovements(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getProfitLoss(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getTaxReport(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getMerchantRanking(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getRealtimeDashboard(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);

private:
    std::unique_ptr<services::ReportService> reportService_;
};