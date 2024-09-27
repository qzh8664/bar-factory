//
// Created by admin、 on 2021/11/25.
//

#ifndef JSQPY_FUNC_ENTER_H
#define JSQPY_FUNC_ENTER_H

#include <nlohmann/json.hpp>
#include "common_header.h"

using namespace nlohmann;



class zmq_func {
public:
    ///登录
    static void echo(const json &request, nlohmann::json &respond);

    ///查询账户
    static void insert_match_smart_order(const json &request, nlohmann::json &respond);

    ///报单
    static void insert_order(const json &request, nlohmann::json &respond);

    static void modify_order(const json &request, json &respond);

    ///撤单
    static void cancel_order(const json &request, nlohmann::json &respond);
    ///Authenticate
    static void authenticate(const json &request, nlohmann::json &respond);
    ///止盈止损单报单
    static void req_condition_order(const json &request, nlohmann::json &respond);

    ///止盈止损单报单修改
    static void modify_condition_order(const json &request, nlohmann::json &respond);

    ///止盈止损单撤单
    static void cancel_condition_order(const json &request, nlohmann::json &respond);

    ///设置权益
    static void add_account(const json &request, nlohmann::json &respond);

    ///查询账户持仓
    static void query_position(const json &request, nlohmann::json &respond);

    ///查询账户权益
    static void query_account(const json &request, nlohmann::json &respond);

    ///查询成交
    static void query_trade(const json &request, nlohmann::json &respond);

    ///查询报单
    static void query_order(const json &request, nlohmann::json &respond);

    ///查询合约信息
    static void query_instrument_margin(const json &request, nlohmann::json &respond);

    ///查询手续费信息
    static void query_margin_commission(const json &request, nlohmann::json &respond);

    ///查询行情快照
    static void query_market_date(const json &request, nlohmann::json &respond);


    static void account_load(const json &request, nlohmann::json &respond);

    ///条件单查询
    static void query_condition_order(const json &request, json &respond);

    static void logon(const json &request, nlohmann::json &respond);

    static void test_tick(const json &request, json &respond);

    static void settle_info_confirm(const json &request, json &respond);

};


#endif //JSQPY_FUNC_ENTER_H
