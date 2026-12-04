#include "RedisPlugin.h"
#include <drogon/drogon.h>
#include <drogon/RedisClient.h>

using namespace drogon;

namespace plugins {

void RedisPlugin::initAndStart(const Json::Value& config) {
    const auto& redisConfig = config["redis"];

    host_ = redisConfig["host"].asString();
    port_ = redisConfig["port"].asInt();
    password_ = redisConfig["password"].asString();
    db_ = redisConfig["db"].asInt();
    poolSize_ = redisConfig["connection_pool_size"].asInt();
    timeoutMs_ = redisConfig["timeout_ms"].asInt();

    LOG_INFO << "Initializing Redis connection: " << host_ << ":" << port_;

    try {
        redisClient_ = RedisClient::newRedisClient(
            "redis://" + (password_.empty() ? "" : ":" + password_ + "@") + host_ + ":" + std::to_string(port_) + "/" + std::to_string(db_),
            poolSize_
        );

        // Test connection
        auto future = redisClient_->execCommandAsyncFuture({"PING"});
        auto result = future.get();

        if (result.isString() && result.asString() == "PONG") {
            LOG_INFO << "Redis connected successfully. Pool size: " << poolSize_;
        } else {
            LOG_WARN << "Redis PING returned unexpected result";
        }

    } catch (const std::exception& e) {
        LOG_FATAL << "Redis connection failed: " << e.what();
        throw;
    }
}

void RedisPlugin::shutdown() {
    if (redisClient_) {
        LOG_INFO << "Closing Redis connections...";
        redisClient_.reset();
    }
}

bool RedisPlugin::setSession(const std::string& key, const std::string& value, int expirySeconds) {
    try {
        auto future = redisClient_->execCommandAsyncFuture({"SETEX", "session:" + key, std::to_string(expirySeconds), value});
        auto result = future.get();
        return result.isString() && result.asString() == "OK";
    } catch (const std::exception& e) {
        LOG_ERROR << "Redis setSession error: " << e.what();
        return false;
    }
}

std::string RedisPlugin::getSession(const std::string& key) {
    try {
        auto future = redisClient_->execCommandAsyncFuture({"GET", "session:" + key});
        auto result = future.get();
        if (result.isString()) {
            return result.asString();
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Redis getSession error: " << e.what();
    }
    return "";
}

bool RedisPlugin::deleteSession(const std::string& key) {
    try {
        auto future = redisClient_->execCommandAsyncFuture({"DEL", "session:" + key});
        auto result = future.get();
        return result.isInteger() && result.asInt64() > 0;
    } catch (const std::exception& e) {
        LOG_ERROR << "Redis deleteSession error: " << e.what();
        return false;
    }
}

bool RedisPlugin::extendSession(const std::string& key, int expirySeconds) {
    try {
        auto future = redisClient_->execCommandAsyncFuture({"EXPIRE", "session:" + key, std::to_string(expirySeconds)});
        auto result = future.get();
        return result.isInteger() && result.asInt64() > 0;
    } catch (const std::exception& e) {
        LOG_ERROR << "Redis extendSession error: " << e.what();
        return false;
    }
}

bool RedisPlugin::checkRateLimit(const std::string& key, int limit, int windowSeconds) {
    try {
        std::string rlKey = "ratelimit:" + key;
        auto future = redisClient_->execCommandAsyncFuture({"INCR", rlKey});
        auto result = future.get();

        if (result.isInteger()) {
            int64_t count = result.asInt64();
            if (count == 1) {
                // First request, set expiry
                redisClient_->execCommandAsyncFuture({"EXPIRE", rlKey, std::to_string(windowSeconds)});
            }
            return count <= limit;
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Redis checkRateLimit error: " << e.what();
    }
    return true; // Allow on error (fail-open)
}

int RedisPlugin::getRateLimitRemaining(const std::string& key, int limit, int windowSeconds) {
    try {
        std::string rlKey = "ratelimit:" + key;
        auto future = redisClient_->execCommandAsyncFuture({"GET", rlKey});
        auto result = future.get();
        if (result.isString()) {
            int used = std::stoi(result.asString());
            return std::max(0, limit - used);
        } else if (result.isNull()) {
            return limit;
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Redis getRateLimitRemaining error: " << e.what();
    }
    return limit;
}

bool RedisPlugin::setCache(const std::string& key, const std::string& value, int expirySeconds) {
    try {
        auto future = redisClient_->execCommandAsyncFuture({"SETEX", "cache:" + key, std::to_string(expirySeconds), value});
        auto result = future.get();
        return result.isString() && result.asString() == "OK";
    } catch (const std::exception& e) {
        LOG_ERROR << "Redis setCache error: " << e.what();
        return false;
    }
}

std::string RedisPlugin::getCache(const std::string& key) {
    try {
        auto future = redisClient_->execCommandAsyncFuture({"GET", "cache:" + key});
        auto result = future.get();
        if (result.isString()) {
            return result.asString();
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Redis getCache error: " << e.what();
    }
    return "";
}

bool RedisPlugin::deleteCache(const std::string& key) {
    try {
        auto future = redisClient_->execCommandAsyncFuture({"DEL", "cache:" + key});
        auto result = future.get();
        return result.isInteger() && result.asInt64() > 0;
    } catch (const std::exception& e) {
        LOG_ERROR << "Redis deleteCache error: " << e.what();
        return false;
    }
}

} // namespace plugins