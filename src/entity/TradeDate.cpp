//
// Created by admin、 on 2023/8/16.
//

#include <common/trade_context.h>
#include "TradeDate.h"
#include "sql_entity/t_trade_date.h"

void TradeDate::update_dump_to_db(const string &trade_date) {
    ENTER_FUNCTION;
    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(TradeDate::update, trade_date);
    EXIT_FUNCTION;
}

void TradeDate::update(const string &trade_date) {
    ENTER_FUNCTION;
    try {
        t_trade_date row(trade_date, trade_date);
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