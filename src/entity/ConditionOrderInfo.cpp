//
// Created by admin、 on 2023/3/23.
//

#include "ConditionOrderInfo.h"
#include "sql_entity/t_condition_order.h"
#include <common/trade_context.h>
#include <trade/FeeCalc.h>
#include "memory_data/OrderQueue.h"

ConditionOrderInfo::ConditionOrderInfo(t_condition_order &info) {
    condition_order_id = info.condition_order_id;;
    account_id = info.account_id;
    code = info.code;
    order_type = info.order_type;
    trade_date = info.trade_date;
    order_price = info.order_price;
    open_trade_price = info.open_trade_price;
    close_trade_price = info.close_trade_price;
    stop_price = info.stop_price;
    take_profit_price = info.take_profit_price;
    order_status = static_cast<ORDER_STATUS>(info.order_status);
    condition_type = static_cast<CONDITION_TYPE>(info.condition_type);
    last_order_status = order_status;
    direction = info.direction;
    volume = info.volume;
    order_time = info.order_time;
    open_trade_id = info.open_trade_id;
    close_trade_id = info.close_trade_id;
    open_trade_time = info.open_trade_time;
    close_trade_time = info.close_trade_time;
}

void ConditionOrderInfo::insert(const ConditionOrderInfo &order_info) {
    ENTER_FUNCTION;
    try {
        t_condition_order row(order_info.condition_order_id,
                              order_info.account_id,
                              order_info.code,
                              order_info.trade_date,
                              order_info.condition_type,
                              order_info.order_price,
                              order_info.order_type,
                              order_info.stop_price,
                              order_info.open_trade_price,
                              order_info.close_trade_price,
                              order_info.take_profit_price,
                              order_info.order_status,
                              order_info.direction,
                              order_info.volume,
                              order_info.order_time,
                              order_info.open_trade_id,
                              order_info.close_trade_id,
                              order_info.open_trade_time,
                              order_info.close_trade_time);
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

void ConditionOrderInfo::insert_dump_to_db() {
    ENTER_FUNCTION;
    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(ConditionOrderInfo::insert, *this);
    EXIT_FUNCTION;
}

void ConditionOrderInfo::update_dump_to_db() {
    ENTER_FUNCTION;
    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(ConditionOrderInfo::update, *this);
    EXIT_FUNCTION;
}

void ConditionOrderInfo::update(const ConditionOrderInfo &order_info) {
    ENTER_FUNCTION;
    try {
        t_condition_order row(order_info.condition_order_id,
                              order_info.account_id,
                              order_info.code,
                              order_info.trade_date,
                              order_info.condition_type,
                              order_info.order_price,
                              order_info.order_type,
                              order_info.stop_price,
                              order_info.open_trade_price,
                              order_info.close_trade_price,
                              order_info.take_profit_price,
                              order_info.order_status,
                              order_info.direction,
                              order_info.volume,
                              order_info.order_time,
                              order_info.open_trade_id,
                              order_info.close_trade_id,
                              order_info.open_trade_time,
                              order_info.close_trade_time);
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

void ConditionOrderInfo::load_order(const string &AccountId,
                                    list<ConditionOrderInfo> &order_list,
                                    unordered_map<string, ConditionOrderInfo> &un_trade_list) {
    ENTER_FUNCTION;
    auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
    if (mysql_pool == nullptr) {
        SPDLOG_ERROR("get mysql_pool is nullptr");
        return;
    }
    mysqlpp::ScopedConnection cp(*mysql_pool, true);
    try {
        auto sql_buf = fmt::format("SELECT \n"
                                   "  condition_order_id,\n"
                                   "  account_id,\n"
                                   "  CODE,\n"
                                   "  trade_date,\n"
                                   "  condition_type,\n"
                                   "  order_price,\n"
                                   "  order_type,\n"
                                   "  stop_price,\n"
                                   "  open_trade_price,\n"
                                   "  close_trade_price,\n"
                                   "  take_profit_price,\n"
                                   "  order_status,\n"
                                   "  direction,\n"
                                   "  volume,\n"
                                   "  order_time,\n"
                                   "  open_trade_id,\n"
                                   "  close_trade_id,\n"
                                   "  open_trade_time,\n"
                                   "  close_trade_time \n"
                                   "FROM\n"
                                   "  t_condition_order \n"
                                   "WHERE account_id = '{}' \n"
                                   "  AND trade_date = '{}' \n"
                                   "ORDER BY order_time DESC  ",
                                   AccountId, trade_context::GetInstance().get_trade_day());
        mysqlpp::Query query(cp->query(sql_buf));
        mysqlpp::StoreQueryResult res = query.store();
        SPDLOG_INFO("load t_condition_order sql_buf:{},res size:{}", sql_buf, res.num_rows());
        for (size_t i = 0; i < res.num_rows(); ++i) {
            t_condition_order row = res[i];
            ConditionOrderInfo order_detail(row);
            order_detail.frozen_margin_occupancy =
                    FeeCalc::CalcMarginOccupancy(order_detail.code, order_detail.volume);;
            if (row.order_status == OPEN_IN_QUEEN
                || row.order_status == STOP_QUEEN
                || row.order_status == TAKE_PROFIT_QUEEN
                || row.order_status == STOP_AND_TAKE_PROFIT_QUEEN) {
                ///未成交的报价插入到两个地方
                SPDLOG_INFO("load un complete condition order:{}",order_detail.to_json().dump());
                un_trade_list.insert(std::make_pair(row.condition_order_id, order_detail));
                trade_context::GetInstance().get_trade()
                        .load_add_un_complete_condition_order(order_detail);
            } else {
                SPDLOG_INFO("load  complete condition order:{}",order_detail.condition_order_id);
                order_list.emplace_back(order_detail);
            }
        }
    }
    catch (const mysqlpp::BadQuery &er) {
        CTP_ABORT("load account:{} error,errnum:{} msg:{}", AccountId, er.errnum(), er.what());
    }
    catch (const mysqlpp::BadConversion &er) {
        CTP_ABORT("load account:{} error,type_name:{} msg:{}", AccountId, er.type_name, er.what());
    }
    catch (const mysqlpp::Exception &er) {
        CTP_ABORT("load account:{} error, msg:{}", AccountId, er.what());
    }
    EXIT_FUNCTION;
}

nlohmann::json ConditionOrderInfo::to_json() {
    nlohmann::json j;
    j["condition_order_id"] = condition_order_id;
    j["account_id"] = account_id;
    j["code"] = code;
    j["trade_date"] = trade_date;
    j["order_price"] = order_price;
    j["order_type"] = order_type;
    j["open_trade_price"] = open_trade_price;
    j["close_trade_price"] = close_trade_price;
    j["take_profit_price"] = take_profit_price;
    j["stop_price"] = stop_price;
    j["last_order_status"] = last_order_status;
    j["order_status"] = order_status;
    j["condition_type"] = condition_type;
    j["direction"] = direction;
    j["volume"] = volume;
    j["order_time"] = order_time;
    j["open_trade_id"] = open_trade_id;
    j["close_trade_id"] = close_trade_id;
    j["open_trade_time"] = open_trade_time;
    j["close_trade_time"] = close_trade_time;
    return j;
}
