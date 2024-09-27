//
// Created by admin、 on 2023/2/9.
//

#include "OrderInfo.h"
#include <common/trade_context.h>
#include <trade/FeeCalc.h>
#include <utils/InstrumentTradeConfig.h>
#include "sql_entity/t_order.h"
#include "memory_data/OrderQueue.h"

OrderInfo::OrderInfo(t_order &info) {
    order_id = info.order_id;
    account_id = info.account_id;
    code = info.code;
    trade_date = info.trade_date;
    order_price = info.order_price;
    trade_price = info.trade_price;
    order_status = static_cast<ORDER_STATUS>(info.order_status);
    offset_flag = info.offset_flag;
    direction = info.direction;
    volume = info.volume;
    order_time = info.order_time;
    trade_time = info.trade_time;
}

void OrderInfo::insert(const OrderInfo &order_info) {
    ENTER_FUNCTION;
    try {
        t_order row(order_info.order_id,
                    order_info.account_id,
                    order_info.code,
                    order_info.trade_date,
                    order_info.order_price,
                    order_info.trade_price,
                    order_info.order_status,
                    order_info.offset_flag,
                    order_info.direction,
                    order_info.volume,
                    order_info.order_time,
                    order_info.trade_time);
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

void OrderInfo::insert_dump_to_db() {
    ENTER_FUNCTION;
    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(OrderInfo::insert, *this);
    EXIT_FUNCTION;
}

void OrderInfo::update_dump_to_db() {
    ENTER_FUNCTION;
    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(OrderInfo::update, *this);
    EXIT_FUNCTION;
}

void OrderInfo::replace_dump_list_to_db(unordered_map<string, OrderInfo> &order_map) {
    ENTER_FUNCTION;
    SPDLOG_INFO("OrderInfo replace_dump_list_to_db size:{}",order_map.size());
    if(order_map.empty())
        return;
    try {
        list<t_order> order_db_list;
        for (auto &[key,order_info]:order_map) {
            order_db_list.emplace_back(order_info.order_id,
                                       order_info.account_id,
                                       order_info.code,
                                       order_info.trade_date,
                                       order_info.order_price,
                                       order_info.trade_price,
                                       order_info.order_status,
                                       order_info.offset_flag,
                                       order_info.direction,
                                       order_info.volume,
                                       order_info.order_time,
                                       order_info.trade_time);
        }
        auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
        if (mysql_pool == nullptr) {
            SPDLOG_ERROR("get mysql_pool is nullptr");
            return;
        }
        mysqlpp::ScopedConnection cp(*mysql_pool, true);

        mysqlpp::Query query(cp->query());
        query.replace(order_db_list.begin(),order_db_list.end());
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

void OrderInfo::update(const OrderInfo &order_info) {
    ENTER_FUNCTION;
    try {
        t_order row(order_info.order_id,
                    order_info.account_id,
                    order_info.code,
                    order_info.trade_date,
                    order_info.order_price,
                    order_info.trade_price,
                    order_info.order_status,
                    order_info.offset_flag,
                    order_info.direction,
                    order_info.volume,
                    order_info.order_time,
                    order_info.trade_time);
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

void OrderInfo::load_order(const string &AccountId,
                           list<OrderInfo> &order_list,
                           unordered_map<string, OrderInfo> &un_trade_list) {
    ENTER_FUNCTION;
    auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
    if (mysql_pool == nullptr) {
        SPDLOG_ERROR("get mysql_pool is nullptr");
        return;
    }
    mysqlpp::ScopedConnection cp(*mysql_pool, true);
    try {
        auto sql_buf = fmt::format("SELECT \n"
                                   "  order_id,\n"
                                   "  account_id,\n"
                                   "  CODE,\n"
                                   "  trade_date,\n"
                                   "  order_price,\n"
                                   "  trade_price,\n"
                                   "  order_status,\n"
                                   "  offset_flag,\n"
                                   "  direction,\n"
                                   "  volume,\n"
                                   "  order_time,\n"
                                   "  trade_time \n"
                                   "FROM\n"
                                   "  t_order \n"
                                   "WHERE account_id = '{}' \n"
                                   "  AND trade_date = '{}'\n"
                                   "  ORDER BY order_time DESC ",
                                   AccountId, trade_context::GetInstance().get_trade_day());
        mysqlpp::Query query(cp->query(sql_buf));
        mysqlpp::StoreQueryResult res = query.store();
        SPDLOG_INFO("load sql_buf:{},res size:{}", sql_buf, res.num_rows());
        for (size_t i = 0; i < res.num_rows(); ++i) {
            t_order row = res[i];
            OrderInfo order_detail(row);
            order_detail.frozen_margin_occupancy =
                    FeeCalc::CalcMarginOccupancy(order_detail.code, order_detail.volume);
            if (row.order_status == InQueen) {
                ///未成交的报价插入到两个地方
                SPDLOG_INFO("load in queen order:{}", row.order_id);
                un_trade_list.insert(std::make_pair(row.order_id, order_detail));
                trade_context::GetInstance().get_trade().load_add_un_deal_order(order_detail);
            } else {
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

nlohmann::json OrderInfo::to_json() {
    nlohmann::json j;
    j["exchange_id"] = InstrumentTradeConfig::GetExchange(code);
    j["order_id"] = order_id;
    j["order_ref"] = order_ref;
    j["account_id"] = account_id;
    j["code"] = code;
    j["trade_date"] = trade_date;
    j["order_price"] = order_price;
    j["trade_price"] = trade_price;
    j["last_order_status"] = last_order_status;
    j["order_status"] = order_status;
    j["offSet"] = offset_flag;
    j["direct"] = direction;
    j["volume"] = volume;
    j["order_time"] = order_time;
    j["trade_time"] = trade_time;
    j["order_ver"] = order_ver;
    return j;
}
