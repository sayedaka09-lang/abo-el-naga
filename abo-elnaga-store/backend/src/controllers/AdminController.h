#pragma once

#include <drogon/HttpController.h>
#include <services/AuthService.h>
#include <services/OrderService.h>
#include <services/SettlementService.h>
#include <services/ReportService.h>

using namespace drogon;

class AdminController : public HttpController<AdminController> {
public:
    AdminController();

    METHOD_LIST_BEGIN
    // Dashboard
    ADD_METHOD_TO(AdminController::getDashboard, "/dashboard", Get);

    // Merchant management
    ADD_METHOD_TO(AdminController::getMerchants, "/merchants", Get);
    ADD_METHOD_TO(AdminController::getMerchant, "/merchants/{id}", Get);
    ADD_METHOD_TO(AdminController::updateMerchant, "/merchants/{id}", Put);
    ADD_METHOD_TO(AdminController::updateMerchantStatus, "/merchants/{id}/status", Patch);
    ADD_METHOD_TO(AdminController::updateCreditLimit, "/merchants/{id}/credit-limit", Patch);
    ADD_METHOD_TO(AdminController::updatePaymentTerms, "/merchants/{id}/payment-terms", Patch);
    ADD_METHOD_TO(AdminController::getMerchantCredit, "/merchants/{id}/credit", Get);

    // Order management
    ADD_METHOD_TO(AdminController::getOrders, "/orders", Get);
    ADD_METHOD_TO(AdminController::getOrder, "/orders/{id}", Get);
    ADD_METHOD_TO(AdminController::updateOrderStatus, "/orders/{id}/status", Patch);
    ADD_METHOD_TO(AdminController::assignDriver, "/orders/{id}/assign-driver", Post);
    ADD_METHOD_TO(AdminController::printOrder, "/orders/{id}/print", Get);

    // Driver management
    ADD_METHOD_TO(AdminController::getDrivers, "/drivers", Get);
    ADD_METHOD_TO(AdminController::getDriver, "/drivers/{id}", Get);
    ADD_METHOD_TO(AdminController::updateDriver, "/drivers/{id}", Put);
    ADD_METHOD_TO(AdminController::updateDriverStatus, "/drivers/{id}/status", Patch);

    // Product/Inventory management
    ADD_METHOD_TO(AdminController::getProducts, "/products", Get);
    ADD_METHOD_TO(AdminController::getProduct, "/products/{id}", Get);
    ADD_METHOD_TO(AdminController::createProduct, "/products", Post);
    ADD_METHOD_TO(AdminController::updateProduct, "/products/{id}", Put);
    ADD_METHOD_TO(AdminController::deleteProduct, "/products/{id}", Delete);
    ADD_METHOD_TO(AdminController::uploadPrices, "/products/upload-prices", Post);
    ADD_METHOD_TO(AdminController::getInventory, "/inventory", Get);
    ADD_METHOD_TO(AdminController::getLowStock, "/inventory/low-stock", Get);
    ADD_METHOD_TO(AdminController::getExpiry, "/inventory/expiry", Get);
    ADD_METHOD_TO(AdminController::createDispatchNote, "/dispatch-notes", Post);
    ADD_METHOD_TO(AdminController::getDispatchNotes, "/dispatch-notes", Get);

    // Settlement
    ADD_METHOD_TO(AdminController::getSettlements, "/settlements", Get);
    ADD_METHOD_TO(AdminController::getSettlement, "/settlements/{id}", Get);
    ADD_METHOD_TO(AdminController::approveSettlement, "/settlements/{id}/approve", Post);
    ADD_METHOD_TO(AdminController::rejectSettlement, "/settlements/{id}/reject", Post);
    ADD_METHOD_TO(AdminController::getDailySettlement, "/settlements/daily/{date}", Get);
    ADD_METHOD_TO(AdminController::getDiscrepancies, "/settlements/discrepancies", Get);

    // Reports
    ADD_METHOD_TO(AdminController::getSalesReport, "/reports/sales", Get);
    ADD_METHOD_TO(AdminController::getTopProducts, "/reports/top-products", Get);
    ADD_METHOD_TO(AdminController::getDriverPerformance, "/reports/driver-performance", Get);
    ADD_METHOD_TO(AdminController::getAgingReport, "/reports/aging", Get);
    ADD_METHOD_TO(AdminController::getCashFlow, "/reports/cash-flow", Get);
    ADD_METHOD_TO(AdminController::getTaxReport, "/reports/tax", Get);

    // Regions
    ADD_METHOD_TO(AdminController::getRegions, "/regions", Get);
    ADD_METHOD_TO(AdminController::createRegion, "/regions", Post);
    ADD_METHOD_TO(AdminController::updateRegion, "/regions/{id}", Put);

    METHOD_LIST_END

    void getDashboard(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getMerchants(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getMerchant(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void updateMerchant(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void updateMerchantStatus(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void updateCreditLimit(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void updatePaymentTerms(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getMerchantCredit(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getOrders(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void updateOrderStatus(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void assignDriver(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void printOrder(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getDrivers(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getDriver(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void updateDriver(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void updateDriverStatus(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getProducts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getProduct(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void createProduct(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void updateProduct(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void deleteProduct(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void uploadPrices(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getInventory(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getLowStock(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getExpiry(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void createDispatchNote(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getDispatchNotes(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getSettlements(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getSettlement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void approveSettlement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void rejectSettlement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);
    void getDailySettlement(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& date);
    void getDiscrepancies(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getSalesReport(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getTopProducts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getDriverPerformance(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getAgingReport(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getCashFlow(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getTaxReport(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getRegions(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void createRegion(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void updateRegion(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id);

private:
    std::unique_ptr<services::AuthService> authService_;
    std::unique_ptr<services::OrderService> orderService_;
    std::unique_ptr<services::SettlementService> settlementService_;
    std::unique_ptr<services::ReportService> reportService_;
    std::unique_ptr<services::PricingService> pricingService_;
};