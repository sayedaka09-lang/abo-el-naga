#include <drogon/drogon.h>
#include <drogon/plugins/DatabasePlugin.h>
#include <drogon/plugins/RedisPlugin.h>
#include <drogon/plugins/JWTPlugin.h>
#include <controllers/AuthController.h>
#include <controllers/MerchantController.h>
#include <controllers/AdminController.h>
#include <controllers/ProductController.h>
#include <controllers/OrderController.h>
#include <controllers/DriverController.h>
#include <controllers/ReportController.h>
#include <filters/AuthFilter.h>
#include <filters/RBACFilter.h>
#include <plugins/DatabasePlugin.h>
#include <plugins/RedisPlugin.h>
#include <plugins/JWTPlugin.h>

using namespace drogon;

int main(int argc, char* argv[]) {
    // Load configuration
    app().loadConfigFile("config.json");

    // Register plugins
    app().registerPlugin<plugins::DatabasePlugin>();
    app().registerPlugin<plugins::RedisPlugin>();
    app().registerPlugin<plugins::JWTPlugin>();

    // Register controllers
    app().registerController<AuthController>("/api/v1/auth");
    app().registerController<MerchantController>("/api/v1/merchant");
    app().registerController<AdminController>("/api/v1/admin");
    app().registerController<ProductController>("/api/v1/products");
    app().registerController<OrderController>("/api/v1/orders");
    app().registerController<DriverController>("/api/v1/driver");
    app().registerController<ReportController>("/api/v1/reports");

    // Register global filters
    app().registerFilter<filters::AuthFilter>("/api/v1/*", {"/api/v1/auth/*"});
    app().registerFilter<filters::RBACFilter>("/api/v1/admin/*", {});
    app().registerFilter<filters::RBACFilter>("/api/v1/driver/*", {});

    // Custom 404 handler
    app().setCustom404Handler([](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
        Json::Value json;
        json["error"] = "Not Found";
        json["message"] = "Endpoint not found: " + req->path();
        json["path"] = req->path();
        json["method"] = req->methodString();
        auto resp = HttpResponse::newHttpJsonResponse(json);
        resp->setStatusCode(k404NotFound);
        callback(resp);
    });

    // Custom exception handler
    app().setExceptionHandler([](const HttpRequestPtr& req, std::exception_ptr eptr, std::function<void(const HttpResponsePtr&)>&& callback) {
        try {
            std::rethrow_exception(eptr);
        } catch (const std::exception& e) {
            LOG_ERROR << "Unhandled exception: " << e.what() << " for path: " << req->path();
            Json::Value json;
            json["error"] = "Internal Server Error";
            json["message"] = "An unexpected error occurred";
            json["request_id"] = req->getHeader("X-Request-ID");
            auto resp = HttpResponse::newHttpJsonResponse(json);
            resp->setStatusCode(k500InternalServerError);
            callback(resp);
        } catch (...) {
            LOG_ERROR << "Unknown exception for path: " << req->path();
            Json::Value json;
            json["error"] = "Internal Server Error";
            json["message"] = "An unknown error occurred";
            auto resp = HttpResponse::newHttpJsonResponse(json);
            resp->setStatusCode(k500InternalServerError);
            callback(resp);
        }
    });

    // Health check endpoint
    app().registerHandler("/health", [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
        Json::Value json;
        json["status"] = "healthy";
        json["timestamp"] = Date::now().toFormattedString(true);
        json["version"] = "1.0.0";
        auto resp = HttpResponse::newHttpJsonResponse(json);
        callback(resp);
    }, {Get});

    // Ready check endpoint
    app().registerHandler("/ready", [](const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
        auto dbPlugin = app().getPlugin<plugins::DatabasePlugin>();
        auto redisPlugin = app().getPlugin<plugins::RedisPlugin>();

        bool dbReady = dbPlugin && dbPlugin->isConnected();
        bool redisReady = redisPlugin && redisPlugin->isConnected();

        Json::Value json;
        json["ready"] = dbReady && redisReady;
        json["database"] = dbReady ? "connected" : "disconnected";
        json["redis"] = redisReady ? "connected" : "disconnected";

        auto resp = HttpResponse::newHttpJsonResponse(json);
        if (!dbReady || !redisReady) {
            resp->setStatusCode(k503ServiceUnavailable);
        }
        callback(resp);
    }, {Get});

    LOG_INFO << "Starting Abo Elnaga Store Backend v1.0.0";
    LOG_INFO << "Environment: " << app().getConfig()["app"]["environment"].asString();

    app().run();

    return 0;
}