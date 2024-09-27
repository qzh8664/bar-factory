//
// Created by admin、 on 2023/2/9.
//

#include <common/trade_context.h>
#include "TradeInfo.h"
#include "sql_entity/t_trade.h"
#include "trade_context.h"

TradeInfo::TradeInfo(t_trade &info) {
    account_id = info.account_id;
    order_id = info.order_id;
    trade_id = info.trade_id;
    code = info.code;
    trade_date = info.trade_date;
    trade_time = info.trade_time;
    Direction = info.direction;
    offset_flag = info.offset_flag;
    Price = info.Price;
    Volume = info.volume;
    commission = info.commission;
    close_profit = info.close_profit;
    close_all_profit = info.close_all_profit;
}

void TradeInfo::insert_dump_to_db() {
    ENTER_FUNCTION;
/*    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(TradeInfo::insert, *this);*/
    EXIT_FUNCTION;
}

void TradeInfo::replace_dump_list_to_db(const list<TradeInfo> &trade_list) {
    ENTER_FUNCTION;
    SPDLOG_INFO("TradeInfo replace_dump_list_to_db size:{}",trade_list.size());
    if(trade_list.empty())
        return;
    try {
        list<t_trade> trade_db_list;
        for (auto &trade_info:trade_list) {
            trade_db_list.emplace_back(trade_info.account_id,
                                       trade_info.trade_id,
                                       trade_info.order_id,
                                       trade_info.code,
                                       trade_info.trade_date,
                                       trade_info.trade_time,
                                       trade_info.Direction,
                                       trade_info.offset_flag,
                                       trade_info.Price,
                                       trade_info.Volume,
                                       trade_info.commission,
                                       trade_info.close_profit,
                                       trade_info.close_all_profit);
        }
        auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
        if (mysql_pool == nullptr) {
            SPDLOG_ERROR("get mysql_pool is nullptr");
            return;
        }
        mysqlpp::ScopedConnection cp(*mysql_pool, true);

        mysqlpp::Query query(cp->query());
        query.replace(trade_db_list.begin(),trade_db_list.end());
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

void TradeInfo::insert(const TradeInfo &trade_info) {
    ENTER_FUNCTION;
    try {
        t_trade row(trade_info.account_id,
                    trade_info.trade_id,
                    trade_info.order_id,
                    trade_info.code,
                    trade_info.trade_date,
                    trade_info.trade_time,
                    trade_info.Direction,
                    trade_info.offset_flag,
                    trade_info.Price,
                    trade_info.Volume,
                    trade_info.commission,
                    trade_info.close_profit,
                    trade_info.close_all_profit);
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

void TradeInfo::load_trade(const string &AccountID, list<TradeInfo> &m_trade_list) {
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
                                   "  trade_id,\n"
                                   "  order_id,\n"
                                   "  CODE,\n"
                                   "  trade_date,\n"
                                   "  trade_time,\n"
                                   "  direction,\n"
                                   "  offset_flag,\n"
                                   "  Price,\n"
                                   "  volume,\n"
                                   "  commission,\n"
                                   "  close_profit,\n"
                                   "  close_all_profit \n"
                                   "FROM\n"
                                   "  t_trade \n"
                                   "WHERE account_id = '{}' \n"
                                   "  AND trade_date = '{}'",
                                   AccountID, trade_context::GetInstance().get_trade_day());
        mysqlpp::Query query(cp->query(sql_buf));
        mysqlpp::StoreQueryResult res = query.store();
        for (size_t i = 0; i < res.num_rows(); ++i) {
            t_trade row = res[i];
            m_trade_list.emplace_back(row);
        }
    }
    catch (const mysqlpp::BadQuery &er) {
        auto msg = fmt::format("load account:{} error,errnum:{} msg:{}", AccountID, er.errnum(), er.what());
        SPDLOG_ERROR(msg);
        CTP_ABORT(msg);
    }
    catch (const mysqlpp::BadConversion &er) {
        SPDLOG_ERROR("load account:{} error,type_name:{} msg:{}", AccountID, er.type_name, er.what());
        CTP_ABORT("load account:{} error,type_name:{} msg:{}", AccountID, er.type_name, er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("load account:{} error, msg:{}", AccountID, er.what());
        CTP_ABORT("load account:{} error, msg:{}", AccountID, er.what());
    }
    EXIT_FUNCTION;
}

nlohmann::json TradeInfo::to_json() {
    nlohmann::json j;
    j["account_id"] = account_id;
    j["order_id"] = order_id;
    j["order_ref"] = order_ref;
    j["trade_id"] = trade_id;
    j["code"] = code;
    j["trade_date"] = trade_date;
    j["trade_time"] = trade_time;
    j["Direction"] = Direction;
    j["offset_flag"] = offset_flag;
    j["Price"] = Price;
    j["commission"] = commission;
    j["close_profit"] = close_profit;
    j["close_all_profit"] = close_all_profit;
    j["volume"] = Volume;
    return j;
}
