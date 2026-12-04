#pragma once

#include <drogon/plugins/RedisPlugin.h>
#include <string>

namespace plugins {

class RedisPlugin : public drogon::Plugin<RedisPlugin> {
public:
    void initAndStart(const Json::Value& config) override;
    void shutdown() override;

    drogon::RedisClientPtr getRedisClient() const { return redisClient_; }
    bool isConnected() const { return redisClient_ && redisClient_->isConnected(); }

    // Session management
    bool setSession(const std::string& key, const std::string& value, int expirySeconds);
    std::string getSession(const std::string& key);
    bool deleteSession(const std::string& key);
    bool extendSession(const std::string& key, int expirySeconds);

    // Rate limiting
    bool checkRateLimit(const std::string& key, int limit, int windowSeconds);
    int getRateLimitRemaining(const std::string& key, int limit, int windowSeconds);

    // Cache
    bool setCache(const std::string& key, const std::string& value, int expirySeconds);
    std::string getCache(const std::string& key);
    bool deleteCache(const std::string& key);

private:
    drogon::RedisClientPtr redisClient_;
    std::string host_;
    int port_;
    std::string password_;
    int db_;
    int poolSize_;
    int timeoutMs_;
};

} // namespace plugins