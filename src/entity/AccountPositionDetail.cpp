//
// Created by admin、 on 2023/2/9.
//

#include <common/trade_context.h>
#include "AccountPositionDetail.h"
#include "sql_entity/t_position_detail.h"
#include "AccountPosition.h"

AccountPositionDetail::AccountPositionDetail(t_position_detail &info) {
    account_id = info.account_id;
    trade_date = info.trade_date;
    trade_id = info.trade_id;
    time = info.time;
    code = info.code;
    direction = info.direction;
    volume = info.volume;
    position_price = info.position_price;
    close_volume = info.close_volume;
    close_profit = info.close_profit;
    status = static_cast<POSITION_STATUS>(info.status);
    modify_flag = false;
}

void AccountPositionDetail::insert(const AccountPositionDetail &detail) {
    ENTER_FUNCTION;
    try {
        t_position_detail row(detail.account_id,
                              detail.trade_id,
                              detail.trade_date,
                              detail.time,
                              detail.code,
                              detail.direction,
                              detail.volume,
                              detail.position_price,
                              detail.close_volume,
                              detail.close_profit,
                              detail.status);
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

void AccountPositionDetail::insert_dump_to_db()  {
    ENTER_FUNCTION;
/*    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(AccountPositionDetail::insert, *this);*/
    modify_flag = true;
    EXIT_FUNCTION;
}

void AccountPositionDetail::replace_dump_to_db() {
    ENTER_FUNCTION;
    modify_flag = true;
/*    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(AccountPositionDetail::replace, *this);*/
    EXIT_FUNCTION;
}

void AccountPositionDetail::replace_dump_list_to_db(const list<AccountPositionDetail> &detail_list) {
    ENTER_FUNCTION;
    try {
        SPDLOG_INFO("AccountPositionDetail replace_dump_list_to_db size:{}",detail_list.size());
        if(detail_list.empty())
            return;
        list<t_position_detail> position_detail_list;
        for(auto &detail :detail_list){
            position_detail_list.emplace_back(detail.account_id,
                                              detail.trade_id,
                                              detail.trade_date,
                                              detail.time,
                                              detail.code,
                                              detail.direction,
                                              detail.volume,
                                              detail.position_price,
                                              detail.close_volume,
                                              detail.close_profit,
                                              detail.status);
        }
        if(position_detail_list.empty()) return;
        auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
        if (mysql_pool == nullptr) {
            SPDLOG_ERROR("get mysql_pool is nullptr");
            return;
        }
        mysqlpp::ScopedConnection cp(*mysql_pool, true);

        mysqlpp::Query query(cp->query());
        query.replace(position_detail_list.begin(),position_detail_list.end());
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

void AccountPositionDetail::load_detail(const AccountPosition &account_pos,
                                        list<AccountPositionDetail> &position_detail_list) {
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
                                   "  trade_id, \n"
                                   "  trade_date,\n"
                                   "  TIME,\n"
                                   "  CODE,\n"
                                   "  direction,\n"
                                   "  volume,\n"
                                   "  position_price,\n"
                                   "  close_volume,\n"
                                   "  close_profit,\n"
                                   "  STATUS \n"
                                   "FROM\n"
                                   "  t_position_detail \n"
                                   "WHERE account_id = '{}' \n"
                                   "  AND CODE = '{}' \n"
                                   "  AND direction = '{}'"
                                   "  and STATUS = '{}'", account_pos.account_id, account_pos.code,
                                   account_pos.direction, ACTIVE);
        mysqlpp::Query query(cp->query(sql_buf));
        mysqlpp::StoreQueryResult res = query.store();
        if (res.empty()) {
            CTP_ABORT("can't find the pos detail for account_id:{} code:{} direction:{}",
                           account_pos.account_id, account_pos.code, account_pos.direction);
        }
        for (size_t i = 0; i < res.num_rows(); ++i) {
            t_position_detail row = res[i];
            position_detail_list.emplace_back(row);
        }
    }
    catch (const mysqlpp::BadQuery &er) {
        CTP_ABORT("load account_id:{} code:{} direction:{} error,errnum:{} msg:{}",
                       account_pos.account_id, account_pos.code, account_pos.direction, er.errnum(), er.what());
    }
    catch (const mysqlpp::BadConversion &er) {
        CTP_ABORT("load account_id:{} code:{} direction:{} error,type_name:{} msg:{}",
                       account_pos.account_id, account_pos.code, account_pos.direction, er.type_name, er.what());
    }
    catch (const mysqlpp::Exception &er) {
        CTP_ABORT("load account_id:{} code:{} direction:{} error, msg:{}",
                       account_pos.account_id, account_pos.code, account_pos.direction, er.what());
    }
    EXIT_FUNCTION;
}

nlohmann::json AccountPositionDetail::to_json() {
    nlohmann::json j;
    j["trade_id"] = trade_id;
    j["trade_date"] = trade_date;
    j["time"] = time;
    j["code"] = code;
    j["direction"] = direction;
    j["volume"] = volume;
    j["position_price"] = position_price;
    j["close_volume"] = close_volume;
    j["close_profit"] = close_profit;
    j["status"] = status;
    return j;
}
