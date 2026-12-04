#include "ReportController.h"
#include <drogon/drogon.h>
#include <plugins/DatabasePlugin.h>
#include <plugins/RedisPlugin.h>
#include <plugins/JWTPlugin.h>
#include <services/ReportService.h>

using namespace drogon;
using namespace plugins;
using namespace services;

ReportController::ReportController() {
    auto dbPlugin = app().getPlugin<DatabasePlugin>();
    auto redisPlugin = app().getPlugin<RedisPlugin>();
    auto jwtPlugin = app().getPlugin<JWTPlugin>();

    if (dbPlugin) {
        reportService_ = std::make_unique<ReportService>(dbPlugin->getDbClient());
    }
}

void ReportController::getSalesReport(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");
    std::string groupBy = req->getParameter("group_by", "day");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getSalesReport(from, to, groupBy);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void ReportController::getTopProducts(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");
    int limit = std::stoi(req->getParameter("limit", "20"));
    std::string sortBy = req->getParameter("sort_by", "quantity");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getTopProductsReport(from, to, limit, sortBy);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void ReportController::getCategoryPerformance(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getCategoryPerformanceReport(from, to);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void ReportController::getDriverPerformance(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getDriverPerformanceReport(from, to);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void ReportController::getDriverEfficiency(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& id) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getDriverEfficiencyReport(id, from, to);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void ReportController::getInventory(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string warehouseId = req->getParameter("warehouse_id");
    auto report = reportService_->getInventoryReport(warehouseId);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void ReportController::getLowStock(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string warehouseId = req->getParameter("warehouse_id");
    auto report = reportService_->getLowStockReport(warehouseId);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void ReportController::getExpiry(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    int days = std::stoi(req->getParameter("days", "30"));
    auto report = reportService_->getExpiryReport(days);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void ReportController::getStockMovements(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getStockMovementReport(from, to);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void ReportController::getProfitLoss(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getProfitLossReport(from, to);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void ReportController::getTaxReport(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getTaxReport(from, to);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void ReportController::getMerchantRanking(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    std::string fromStr = req->getParameter("from");
    std::string toStr = req->getParameter("to");
    int limit = std::stoi(req->getParameter("limit", "50"));

    std::chrono::system_clock::time_point from, to;
    if (!fromStr.empty()) {
        from = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(fromStr)));
    } else {
        from = std::chrono::system_clock::now() - std::chrono::hours(24 * 30);
    }
    if (!toStr.empty()) {
        to = std::chrono::system_clock::time_point(std::chrono::nanoseconds(std::stoll(toStr)));
    } else {
        to = std::chrono::system_clock::now();
    }

    auto report = reportService_->getMerchantRankingReport(from, to, limit);
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}

void ReportController::getRealtimeDashboard(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (!reportService_) {
        auto resp = HttpResponse::newHttpJsonResponse(Json::Value{{"error", "Service unavailable"}});
        resp->setStatusCode(k503ServiceUnavailable);
        callback(resp);
        return;
    }

    auto report = reportService_->getRealtimeDashboard();
    auto resp = HttpResponse::newHttpJsonResponse(report);
    callback(resp);
}