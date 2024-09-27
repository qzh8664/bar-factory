//
// Created by admin、 on 2023/2/27.
//

#include "QueueOrderLoader.h"
#include "common_header.h"
#include "trade_context.h"

vector<string> QueueOrderLoader::get_queue_order_account_list() {
    ENTER_FUNCTION_INFO;
    vector<string> account_list;
    auto trade_day = trade_context::GetInstance().get_trade_day();
    if (trade_day.empty()) {
        trade_day = ec::Date().format("%Y%m%d");
    }
    auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
    if (mysql_pool == nullptr) {
        SPDLOG_ERROR("get mysql_pool is nullptr");
        return account_list;
    }
    mysqlpp::ScopedConnection cp(*mysql_pool, true);
    try {
        auto sql_buf = fmt::format("SELECT DISTINCT(account_id) "
                                   "      FROM t_order t "
                                   "     WHERE trade_date = '{}' "
                                   "       AND order_status = 3",
                                   trade_context::GetInstance().get_trade_day());
        mysqlpp::Query query(cp->query(sql_buf));
        mysqlpp::StoreQueryResult res = query.store();
        SPDLOG_INFO("load sql_buf:{},res size:{}", sql_buf, res.num_rows());
        for (const mysqlpp::Row &row : res) {
            account_list.emplace_back(row[0]);
        }
        sql_buf = fmt::format("SELECT DISTINCT(account_id) "
                              "      FROM t_condition_order t "
                              "     WHERE trade_date = '{}' "
                              "       AND order_status in ({},{},{},{},{})",
                              trade_context::GetInstance().get_trade_day(),
                              ConditionOrderInfo::TAKE_PROFIT_QUEEN,
                              ConditionOrderInfo::STOP_AND_TAKE_PROFIT_QUEEN,
                              ConditionOrderInfo::STOP_QUEEN,
                              ConditionOrderInfo::OPEN_IN_QUEEN,
                              ConditionOrderInfo::OPEN_TRADE);
        mysqlpp::Query condition_query(cp->query(sql_buf));
        mysqlpp::StoreQueryResult condition_res = condition_query.store();
        SPDLOG_INFO("load sql_buf:{},res size:{}", sql_buf, condition_res.num_rows());
        for (const mysqlpp::Row &row : condition_res) {
            account_list.emplace_back(row[0]);
        }
    }
    catch (const mysqlpp::BadQuery &er) {
        CTP_ABORT("load error,err_num:{} msg:{}", er.errnum(), er.what());
    }
    catch (const mysqlpp::BadConversion &er) {
        CTP_ABORT("load  error,type_name:{} msg:{}", er.type_name, er.what());
    }
    catch (const mysqlpp::Exception &er) {
        CTP_ABORT("load error, msg:{}", er.what());
    }
    EXIT_FUNCTION_INFO;
    return account_list;
}

void QueueOrderLoader::queue_order_load() {
    ENTER_FUNCTION_INFO;
    vector<string> account_list = get_queue_order_account_list();
    for (const auto &account_id:account_list) {
        trade_context::GetInstance().get_trade().account_load(account_id);
    }
    EXIT_FUNCTION_INFO;
}