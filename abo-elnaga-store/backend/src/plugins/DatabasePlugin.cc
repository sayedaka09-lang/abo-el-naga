#include "DatabasePlugin.h"
#include <drogon/drogon.h>
#include <drogon/orm/DbClient.h>
#include <drogon/orm/Mapper.h>
#include <drogon/orm/Exception.h>

using namespace drogon;
using namespace drogon::orm;

namespace plugins {

void DatabasePlugin::initAndStart(const Json::Value& config) {
    const auto& dbConfig = config["database"];

    host_ = dbConfig["host"].asString();
    port_ = dbConfig["port"].asInt();
    dbname_ = dbConfig["dbname"].asString();
    user_ = dbConfig["user"].asString();
    password_ = dbConfig["password"].asString();
    poolSize_ = dbConfig["connection_pool_size"].asInt();
    connectionTimeout_ = dbConfig["connection_timeout"].asInt();
    idleTimeout_ = dbConfig["idle_timeout"].asInt();
    maxLifetime_ = dbConfig["max_lifetime"].asInt();

    LOG_INFO << "Initializing database connection pool: " << host_ << ":" << port_ << "/" << dbname_;

    try {
        dbClient_ = DbClient::newPgClient(
            "host=" + host_ +
            " port=" + std::to_string(port_) +
            " dbname=" + dbname_ +
            " user=" + user_ +
            " password=" + password_ +
            " connect_timeout=" + std::to_string(connectionTimeout_) +
            " client_encoding=UTF8",
            poolSize_
        );

        // Test connection
        auto future = dbClient_->execSqlAsyncFuture("SELECT 1");
        auto result = future.get();

        LOG_INFO << "Database connected successfully. Pool size: " << poolSize_;

        // Configure connection pool
        dbClient_->setIdleTimeout(idleTimeout_);
        dbClient_->setMaxLifetime(maxLifetime_);

    } catch (const DrogonDbException& e) {
        LOG_FATAL << "Database connection failed: " << e.base().what();
        throw;
    } catch (const std::exception& e) {
        LOG_FATAL << "Database initialization failed: " << e.what();
        throw;
    }
}

void DatabasePlugin::shutdown() {
    if (dbClient_) {
        LOG_INFO << "Closing database connections...";
        dbClient_.reset();
    }
}

} // namespace plugins