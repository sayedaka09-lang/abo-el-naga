#pragma once

#include <drogon/plugins/DatabasePlugin.h>
#include <drogon/orm/DbClient.h>
#include <string>

namespace plugins {

class DatabasePlugin : public drogon::Plugin<DatabasePlugin> {
public:
    void initAndStart(const Json::Value& config) override;
    void shutdown() override;

    drogon::orm::DbClientPtr getDbClient() const { return dbClient_; }
    bool isConnected() const { return dbClient_ && dbClient_->isConnected(); }

private:
    drogon::orm::DbClientPtr dbClient_;
    std::string host_;
    int port_;
    std::string dbname_;
    std::string user_;
    std::string password_;
    int poolSize_;
    int connectionTimeout_;
    int idleTimeout_;
    int maxLifetime_;
};

} // namespace plugins