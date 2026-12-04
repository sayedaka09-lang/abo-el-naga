#pragma once

#include <drogon/orm/Mapper.h>
#include <drogon/orm/Model.h>
#include <string>
#include <chrono>

namespace models {

class User : public drogon::orm::Model<User> {
public:
    // Table name
    static constexpr const char* tableName = "users";

    // Columns
    MODEL_COLUMN(std::string, id);           // UUID
    MODEL_COLUMN(std::string, email);        // Unique
    MODEL_COLUMN(std::string, passwordHash); // bcrypt
    MODEL_COLUMN(std::string, role);         // admin, merchant, driver
    MODEL_COLUMN(std::string, merchantId);   // Nullable FK to merchants
    MODEL_COLUMN(std::string, fullName);
    MODEL_COLUMN(std::string, phone);
    MODEL_COLUMN(bool, isActive);
    MODEL_COLUMN(bool, isVerified);
    MODEL_COLUMN(std::string, avatarUrl);
    MODEL_COLUMN(std::chrono::system_clock::time_point, lastLoginAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, createdAt);
    MODEL_COLUMN(std::chrono::system_clock::time_point, updatedAt);

    // Relations
    static drogon::orm::Mapper<User> mapper(drogon::orm::DbClientPtr db) {
        return drogon::orm::Mapper<User>(db);
    }

    // Helper methods
    Json::Value toJson(bool includeSensitive = false) const;
    static User createFromJson(const Json::Value& json);
};

} // namespace models