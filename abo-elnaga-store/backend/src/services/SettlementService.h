#pragma once

#include <drogon/drogon.h>
#include <models/Driver.h>
#include <models/Merchant.h>
#include <string>
#include <chrono>
#include <vector>

namespace services {

struct DailySettlementSummary {
    std::string date;
    int totalDrivers;
    int totalOpeningFloat;
    int totalExpectedCash;
    int totalActualCash;
    int totalDiscrepancy;
    int totalSales;
    int totalCollections;
    int totalReturns;
    int totalExpenses;
    std::vector<Json::Value> driverSettlements;
};

struct MerchantAgingReport {
    std::string merchantId;
    std::string shopName;
    int currentBalance;
    int creditLimit;
    int overdue1_30;
    int overdue31_60;
    int overdue61_90;
    int overdue90plus;
    std::string status; // current, overdue, blocked
};

class SettlementService {
public:
    explicit SettlementService(drogon::orm::DbClientPtr db);

    // Driver settlements
    DailySettlementSummary getDailySettlementSummary(const std::string& date);
    bool approveSettlement(const std::string& settlementId, const std::string& adminId);
    bool rejectSettlement(const std::string& settlementId, const std::string& adminId, const std::string& reason);
    std::vector<models::DriverSettlement> getPendingSettlements(int limit = 50);

    // Merchant credit management
    std::vector<MerchantAgingReport> getAgingReport();
    bool blockOverdueMerchants();
    bool updateCreditLimit(const std::string& merchantId, int newLimit, const std::string& adminId);
    bool updatePaymentTerms(const std::string& merchantId, int days, const std::string& adminId);
    Json::Value getMerchantCreditSummary(const std::string& merchantId);

    // Cash flow
    Json::Value getCashFlowReport(const std::chrono::system_clock::time_point& from,
                                   const std::chrono::system_clock::time_point& to);
    Json::Value getCollectionReport(const std::chrono::system_clock::time_point& from,
                                     const std::chrono::system_clock::time_point& to);

    // Discrepancy handling
    Json::Value getDiscrepancyReport(const std::string& date);
    bool resolveDiscrepancy(const std::string& settlementId, int adjustedAmount, const std::string& adminId, const std::string& notes);

private:
    drogon::orm::DbClientPtr db_;

    int calculateDaysOverdue(const std::chrono::system_clock::time_point& dueDate);
};

} // namespace services