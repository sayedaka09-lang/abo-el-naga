#include "SettlementService.h"
#include <drogon/drogon.h>
#include <drogon/orm/Mapper.h>
#include <drogon/orm/Criteria.h>
#include <models/Driver.h>
#include <models/Merchant.h>
#include <models/Order.h>
#include <models/DriverSettlement.h>
#include <chrono>
#include <algorithm>

using namespace drogon;
using namespace drogon::orm;
using namespace models;
using namespace services;

SettlementService::SettlementService(orm::DbClientPtr db) : db_(db) {}

DailySettlementSummary SettlementService::getDailySettlementSummary(const std::string& date) {
    DailySettlementSummary summary;
    summary.date = date;

    try {
        Mapper<DriverSettlement> settlementMapper(db_);
        auto settlements = settlementMapper.findBy(Criteria(DriverSettlement::Cols::date, CompareOperator::EQ, date));

        summary.totalDrivers = settlements.size();
        for (const auto& s : settlements) {
            summary.totalOpeningFloat += s.getValueOfOpeningFloat();
            summary.totalExpectedCash += s.getValueOfExpectedCash();
            summary.totalActualCash += s.getValueOfActualCash();
            summary.totalDiscrepancy += s.getValueOfDiscrepancy();
            summary.totalSales += s.getValueOfTotalSales();
            summary.totalCollections += s.getValueOfCashCollections();
            summary.totalReturns += s.getValueOfReturnsValue();
            summary.totalExpenses += s.getValueOfExpenses();

            Json::Value ds;
            ds["settlement_id"] = s.getValueOfId();
            ds["driver_id"] = s.getValueOfDriverId();
            ds["opening_float"] = s.getValueOfOpeningFloat();
            ds["expected_cash"] = s.getValueOfExpectedCash();
            ds["actual_cash"] = s.getValueOfActualCash();
            ds["discrepancy"] = s.getValueOfDiscrepancy();
            ds["status"] = s.getValueOfStatus();
            summary.driverSettlements.push_back(ds);
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Daily settlement summary error: " << e.what();
    }

    return summary;
}

bool SettlementService::approveSettlement(const std::string& settlementId, const std::string& adminId) {
    try {
        Mapper<DriverSettlement> settlementMapper(db_);
        auto settlement = settlementMapper.findByPrimaryKey(settlementId);
        if (!settlement) return false;

        if (settlement.getValueOfStatus() != "pending") return false;

        settlement.setStatus("approved");
        settlement.setApprovedAt(std::chrono::system_clock::now());
        settlement.setApprovedBy(adminId);
        settlement.setUpdatedAt(std::chrono::system_clock::now());
        settlementMapper.update(*settlement);

        return true;
    } catch (...) {
        return false;
    }
}

bool SettlementService::rejectSettlement(const std::string& settlementId, const std::string& adminId, const std::string& reason) {
    try {
        Mapper<DriverSettlement> settlementMapper(db_);
        auto settlement = settlementMapper.findByPrimaryKey(settlementId);
        if (!settlement) return false;

        settlement.setStatus("disputed");
        settlement.setNotes(settlement.getValueOfNotes() + " | Rejected: " + reason);
        settlement.setApprovedBy(adminId);
        settlement.setUpdatedAt(std::chrono::system_clock::now());
        settlementMapper.update(*settlement);

        return true;
    } catch (...) {
        return false;
    }
}

std::vector<DriverSettlement> SettlementService::getPendingSettlements(int limit) {
    try {
        Mapper<DriverSettlement> settlementMapper(db_);
        return settlementMapper.findBy(
            Criteria(DriverSettlement::Cols::status, CompareOperator::EQ, "pending"),
            SortBy(DriverSettlement::Cols::createdAt, true), limit);
    } catch (...) {
        return {};
    }
}

std::vector<MerchantAgingReport> SettlementService::getAgingReport() {
    std::vector<MerchantAgingReport> reports;

    try {
        Mapper<Merchant> merchantMapper(db_);
        auto merchants = merchantMapper.findBy(Criteria(Merchant::Cols::status, CompareOperator::EQ, "active"));

        Mapper<Order> orderMapper(db_);

        for (const auto& merchant : merchants) {
            MerchantAgingReport report;
            report.merchantId = merchant.getValueOfId();
            report.shopName = merchant.getValueOfShopName();
            report.currentBalance = merchant.getValueOfCurrentBalance();
            report.creditLimit = merchant.getValueOfCreditLimit();

            // Get unpaid credit orders
            auto orders = orderMapper.findBy(
                Criteria(Order::Cols::merchantId, CompareOperator::EQ, merchant.getValueOfId()) &&
                Criteria(Order::Cols::paymentType, CompareOperator::EQ, "credit") &&
                (Criteria(Order::Cols::paymentStatus, CompareOperator::EQ, "pending") ||
                 Criteria(Order::Cols::paymentStatus, CompareOperator::EQ, "partial"))
            );

            auto now = std::chrono::system_clock::now();

            for (const auto& order : orders) {
                int due = order.getValueOfDueAmount();
                if (due <= 0) continue;

                // Calculate days overdue based on payment terms
                auto promisedDate = order.getValueOfPromisedDeliveryAt();
                auto dueDate = promisedDate + std::chrono::hours(24 * merchant.getValueOfPaymentTermsDays());
                int daysOverdue = calculateDaysOverdue(dueDate);

                if (daysOverdue <= 30) {
                    report.overdue1_30 += due;
                } else if (daysOverdue <= 60) {
                    report.overdue31_60 += due;
                } else if (daysOverdue <= 90) {
                    report.overdue61_90 += due;
                } else {
                    report.overdue90plus += due;
                }
            }

            // Determine status
            if (report.overdue90plus > 0 || report.currentBalance >= report.creditLimit) {
                report.status = "blocked";
            } else if (report.overdue1_30 > 0 || report.overdue31_60 > 0 || report.overdue61_90 > 0) {
                report.status = "overdue";
            } else {
                report.status = "current";
            }

            reports.push_back(report);
        }

    } catch (const std::exception& e) {
        LOG_ERROR << "Aging report error: " << e.what();
    }

    return reports;
}

bool SettlementService::blockOverdueMerchants() {
    try {
        auto reports = getAgingReport();
        Mapper<Merchant> merchantMapper(db_);

        for (const auto& report : reports) {
            if (report.status == "blocked") {
                auto merchant = merchantMapper.findByPrimaryKey(report.merchantId);
                if (merchant && merchant.getValueOfStatus() != "blocked") {
                    merchant.setStatus("blocked");
                    merchant.setUpdatedAt(std::chrono::system_clock::now());
                    merchantMapper.update(*merchant);
                }
            }
        }
        return true;
    } catch (...) {
        return false;
    }
}

bool SettlementService::updateCreditLimit(const std::string& merchantId, int newLimit, const std::string& adminId) {
    try {
        Mapper<Merchant> merchantMapper(db_);
        auto merchant = merchantMapper.findByPrimaryKey(merchantId);
        if (!merchant) return false;

        merchant.setCreditLimit(newLimit);
        merchant.setUpdatedAt(std::chrono::system_clock::now());
        merchantMapper.update(*merchant);

        // TODO: Log credit limit change
        return true;
    } catch (...) {
        return false;
    }
}

bool SettlementService::updatePaymentTerms(const std::string& merchantId, int days, const std::string& adminId) {
    try {
        Mapper<Merchant> merchantMapper(db_);
        auto merchant = merchantMapper.findByPrimaryKey(merchantId);
        if (!merchant) return false;

        merchant.setPaymentTermsDays(days);
        merchant.setUpdatedAt(std::chrono::system_clock::now());
        merchantMapper.update(*merchant);

        return true;
    } catch (...) {
        return false;
    }
}

Json::Value SettlementService::getMerchantCreditSummary(const std::string& merchantId) {
    Json::Value summary;

    try {
        Mapper<Merchant> merchantMapper(db_);
        auto merchant = merchantMapper.findByPrimaryKey(merchantId);
        if (!merchant) return summary;

        summary["merchant_id"] = merchantId;
        summary["shop_name"] = merchant.getValueOfShopName();
        summary["credit_limit"] = merchant.getValueOfCreditLimit();
        summary["current_balance"] = merchant.getValueOfCurrentBalance();
        summary["available_credit"] = merchant.getValueOfCreditLimit() - merchant.getValueOfCurrentBalance();
        summary["payment_terms_days"] = merchant.getValueOfPaymentTermsDays();
        summary["status"] = merchant.getValueOfStatus();

        // Get recent orders
        Mapper<Order> orderMapper(db_);
        auto orders = orderMapper.findBy(
            Criteria(Order::Cols::merchantId, CompareOperator::EQ, merchantId) &&
            Criteria(Order::Cols::paymentType, CompareOperator::EQ, "credit"),
            SortBy(Order::Cols::createdAt, false), 20);

        Json::Value ordersJson(Json::arrayValue);
        for (const auto& order : orders) {
            Json::Value o;
            o["order_number"] = order.getValueOfOrderNumber();
            o["date"] = std::chrono::duration_cast<std::chrono::nanoseconds>(order.getValueOfCreatedAt().time_since_epoch()).count();
            o["total"] = order.getValueOfTotalAmount();
            o["paid"] = order.getValueOfPaidAmount();
            o["due"] = order.getValueOfDueAmount();
            o["status"] = order.getValueOfPaymentStatus();
            ordersJson.append(o);
        }
        summary["recent_orders"] = ordersJson;

    } catch (const std::exception& e) {
        LOG_ERROR << "Merchant credit summary error: " << e.what();
    }

    return summary;
}

Json::Value SettlementService::getCashFlowReport(const std::chrono::system_clock::time_point& from,
                                                  const std::chrono::system_clock::time_point& to) {
    Json::Value report;
    report["period_from"] = std::chrono::duration_cast<std::chrono::nanoseconds>(from.time_since_epoch()).count();
    report["period_to"] = std::chrono::duration_cast<std::chrono::nanoseconds>(to.time_since_epoch()).count();

    try {
        Mapper<Order> orderMapper(db_);
        Mapper<DriverSettlement> settlementMapper(db_);

        // Incoming: cash sales + collections
        // Outgoing: expenses + refunds

        Json::Value daily(Json::arrayValue);
        // Would need date-range queries

        report["incoming"]["cash_sales"] = 0;
        report["incoming"]["collections"] = 0;
        report["incoming"]["total"] = 0;
        report["outgoing"]["expenses"] = 0;
        report["outgoing"]["refunds"] = 0;
        report["outgoing"]["total"] = 0;
        report["net_cash_flow"] = 0;
        report["daily_breakdown"] = daily;

    } catch (const std::exception& e) {
        LOG_ERROR << "Cash flow report error: " << e.what();
    }

    return report;
}

Json::Value SettlementService::getCollectionReport(const std::chrono::system_clock::time_point& from,
                                                    const std::chrono::system_clock::time_point& to) {
    Json::Value report;
    report["period_from"] = std::chrono::duration_cast<std::chrono::nanoseconds>(from.time_since_epoch()).count();
    report["period_to"] = std::chrono::duration_cast<std::chrono::nanoseconds>(to.time_since_epoch()).count();

    // TODO: Implement collection report by driver, merchant, payment method
    report["by_driver"] = Json::Value(Json::arrayValue);
    report["by_merchant"] = Json::Value(Json::arrayValue);
    report["by_method"] = Json::Value(Json::arrayValue);

    return report;
}

Json::Value SettlementService::getDiscrepancyReport(const std::string& date) {
    Json::Value report;
    report["date"] = date;

    auto summary = getDailySettlementSummary(date);

    Json::Value discrepancies(Json::arrayValue);
    for (const auto& ds : summary.driverSettlements) {
        int discrepancy = ds["discrepancy"].asInt();
        if (discrepancy != 0) {
            discrepancies.append(ds);
        }
    }

    report["total_discrepancy"] = summary.totalDiscrepancy;
    report["discrepancies"] = discrepancies;

    return report;
}

bool SettlementService::resolveDiscrepancy(const std::string& settlementId, int adjustedAmount, const std::string& adminId, const std::string& notes) {
    try {
        Mapper<DriverSettlement> settlementMapper(db_);
        auto settlement = settlementMapper.findByPrimaryKey(settlementId);
        if (!settlement) return false;

        int oldDiscrepancy = settlement.getValueOfDiscrepancy();
        int newDiscrepancy = oldDiscrepancy - adjustedAmount;

        settlement.setDiscrepancy(newDiscrepancy);
        settlement.setActualCash(settlement.getValueOfActualCash() + adjustedAmount);
        settlement.setNotes(settlement.getValueOfNotes() + " | Adjusted: " + std::to_string(adjustedAmount) + " by " + adminId + ": " + notes);
        settlement.setUpdatedAt(std::chrono::system_clock::now());
        settlementMapper.update(*settlement);

        return true;
    } catch (...) {
        return false;
    }
}

int SettlementService::calculateDaysOverdue(const std::chrono::system_clock::time_point& dueDate) {
    auto now = std::chrono::system_clock::now();
    if (now <= dueDate) return 0;

    auto diff = now - dueDate;
    auto days = std::chrono::duration_cast<std::chrono::hours>(diff).count() / 24;
    return static_cast<int>(days);
}