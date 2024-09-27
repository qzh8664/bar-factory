//
// Created by admin、 on 2023/2/9.
//

#include <common/trade_context.h>
#include "AccountFundInfo.h"
#include "sql_entity/t_account_fund_info.h"
#include "trade_context.h"

void AccountFundInfo::load() {
    ENTER_FUNCTION;
    auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
    if (mysql_pool == nullptr) {
        SPDLOG_ERROR("get mysql_pool is nullptr");
        return;
    }
    mysqlpp::ScopedConnection cp(*mysql_pool, true);
    try {
        auto sql_buf = fmt::format("SELECT \n"
                                   "  account_id,\n"
                                   "  static_fund,\n"
                                   "  pre_balance,\n"
                                   "  variable_fund,\n"
                                   "  available_funds,\n"
                                   "  margin_occupancy,\n"
                                   "  frozen_margin_occupancy,\n"
                                   "  position_profit,\n"
                                   "  variable_profit,\n"
                                   "  close_profit,\n"
                                   "  commission \n"
                                   "FROM\n"
                                   "  t_account_fund_info \n"
                                   "WHERE account_id = {}", account_id);
        mysqlpp::Query query(cp->query(sql_buf));
        mysqlpp::StoreQueryResult res = query.store();
        if (res.empty()) {
            CTP_ABORT("账号:{} 未注册", account_id);
        }
        t_account_fund_info row = res[0];
        fill(row);
    }
    catch (const mysqlpp::BadQuery &er) {
        CTP_ABORT("load account:{} error,errnum:{} msg:{}", account_id, er.errnum(), er.what());
    }
    catch (const mysqlpp::BadConversion &er) {
        CTP_ABORT("load account:{} error,type_name:{} msg:{}", account_id, er.type_name, er.what());
    }
    catch (const mysqlpp::Exception &er) {
        CTP_ABORT("load account:{} error, msg:{}", account_id, er.what());
    }
    EXIT_FUNCTION;
}

void AccountFundInfo::insert_dump_to_db() {
    ENTER_FUNCTION;
    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(AccountFundInfo::insert, *this);
    EXIT_FUNCTION;
}

void AccountFundInfo::replace_dump_list_to_db(const list<AccountFundInfo> &account_info_list) {
    ENTER_FUNCTION;
    SPDLOG_INFO("AccountFundInfo replace_dump_list_to_db size:{}",account_info_list.size());
    if(account_info_list.empty())
        return;
    try {
        list<t_account_fund_info> account_fund_info_list;
        for (auto &info:account_info_list) {
            account_fund_info_list.emplace_back(info.account_id,
                                                info.static_fund,
                                                info.pre_balance,
                                                info.variable_fund,
                                                info.available_funds,
                                                info.margin_occupancy,
                                                info.frozen_margin_occupancy,
                                                info.position_profit,
                                                info.variable_profit,
                                                info.close_profit,
                                                info.commission);
        }
        auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
        if (mysql_pool == nullptr) {
            SPDLOG_ERROR("get mysql_pool is nullptr");
            return;
        }
        mysqlpp::ScopedConnection cp(*mysql_pool, true);

        mysqlpp::Query query(cp->query());
        query.replace(account_fund_info_list.begin(),account_fund_info_list.end());
        query.execute();
    }
    catch (const mysqlpp::BadQuery &er) {
        SPDLOG_ERROR("insert error: {}", er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("mysqlpp::Exception Error: {}", er.what());
    }
    catch (const std::exception &er) {
        SPDLOG_ERROR("  std::exception Error: {}", er.what());
    }
    EXIT_FUNCTION;
}

void AccountFundInfo::replace_dump_to_db() {
    ENTER_FUNCTION;
/*    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(AccountFundInfo::replace, *this);*/
    EXIT_FUNCTION;
}

void AccountFundInfo::insert(const AccountFundInfo &info) {
    ENTER_FUNCTION;
    try {
        t_account_fund_info row(info.account_id,
                                info.static_fund,
                                info.pre_balance,
                                info.variable_fund,
                                info.available_funds,
                                info.margin_occupancy,
                                info.frozen_margin_occupancy,
                                info.position_profit,
                                info.variable_profit,
                                info.close_profit,
                                info.commission);
        auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
        if (mysql_pool == nullptr) {
            SPDLOG_ERROR("get mysql_pool is nullptr");
            return;
        }
        mysqlpp::ScopedConnection cp(*mysql_pool, true);

        mysqlpp::Query query(cp->query());
        query.insert(row);
        query.execute();
    }
    catch (const mysqlpp::BadQuery &er) {
        SPDLOG_ERROR("insert error: {}", er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("mysqlpp::Exception Error: {}", er.what());
    }
    catch (const std::exception &er) {
        SPDLOG_ERROR("  std::exception Error: {}", er.what());
    }
    EXIT_FUNCTION;
}


void AccountFundInfo::replace(const AccountFundInfo &info) {
    ENTER_FUNCTION;
    try {
        t_account_fund_info row(info.account_id,
                                info.static_fund,
                                info.pre_balance,
                                info.variable_fund,
                                info.available_funds,
                                info.margin_occupancy,
                                info.frozen_margin_occupancy,
                                info.position_profit,
                                info.variable_profit,
                                info.close_profit,
                                info.commission);
        auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
        if (mysql_pool == nullptr) {
            SPDLOG_ERROR("get mysql_pool is nullptr");
            return;
        }
        mysqlpp::ScopedConnection cp(*mysql_pool, true);

        mysqlpp::Query query(cp->query());
        query.replace(row);
        query.execute();
    }
    catch (const mysqlpp::BadQuery &er) {
        SPDLOG_ERROR("insert error: {}", er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("mysqlpp::Exception Error: {}", er.what());
    }
    catch (const std::exception &er) {
        SPDLOG_ERROR("  std::exception Error: {}", er.what());
    }
    EXIT_FUNCTION;
}

void AccountFundInfo::fill(t_account_fund_info &info) {
    static_fund = info.static_fund;
    pre_balance = info.pre_balance;
    variable_fund = info.variable_fund;
    available_funds = info.available_funds;
    margin_occupancy = info.margin_occupancy;
    position_profit = info.position_profit;
    variable_profit = info.variable_profit;
    close_profit = info.close_profit;
    frozen_margin_occupancy = info.frozen_margin_occupancy;
    commission = info.commission;
}

nlohmann::json AccountFundInfo::to_json() {
    nlohmann::json j;
    j["account_id"] = account_id;
    j["static_fund"] = static_fund;
    j["pre_balance"] = pre_balance;
    j["variable_fund"] = variable_fund;
    j["available_funds"] = available_funds;
    j["position_profit"] = position_profit;
    j["variable_profit"] = variable_profit;
    j["close_profit"] = close_profit;
    j["commission"] = commission;
    j["margin_occupancy"] = margin_occupancy;
    return j;
}

void AccountFundInfo::add_close_profit(double profit) {
    ENTER_FUNCTION;
    close_profit += profit;
    static_fund += profit;
    available_funds = static_fund - margin_occupancy;
    EXIT_FUNCTION;
}

void AccountFundInfo::minus_commission(double fee) {
    ENTER_FUNCTION;
    commission += fee;
    static_fund -= fee;
    available_funds = static_fund - margin_occupancy - frozen_margin_occupancy;
    EXIT_FUNCTION;
}

void AccountFundInfo::add_frozen_margin_occupancy(double calc_margin_occupancy) {
    frozen_margin_occupancy += calc_margin_occupancy;
    available_funds = static_fund - margin_occupancy - frozen_margin_occupancy;
}

void AccountFundInfo::return_frozen_margin_occupancy(double calc_margin_occupancy) {
    frozen_margin_occupancy -= calc_margin_occupancy;
    SPDLOG_INFO("get frozen_margin_occupancy:{}", frozen_margin_occupancy);
    if (abs(frozen_margin_occupancy) < 0.0000001) {
        frozen_margin_occupancy = 0;
    }
    available_funds = static_fund - margin_occupancy - frozen_margin_occupancy;
}

void AccountFundInfo::add_margin_occupancy(double calc_margin_occupancy) {
    margin_occupancy += calc_margin_occupancy;
    available_funds = static_fund - margin_occupancy - frozen_margin_occupancy;
}

void AccountFundInfo::set_position_profit(double profit) {
    position_profit = profit;
    variable_fund = static_fund + profit;
}

void AccountFundInfo::return_margin_occupancy(double calc_margin_occupancy) {
    margin_occupancy -= calc_margin_occupancy;
    if (abs(margin_occupancy) < 0.0000001) {
        margin_occupancy = 0;
    }
    available_funds = static_fund - margin_occupancy - frozen_margin_occupancy;
}