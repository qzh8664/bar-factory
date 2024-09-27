//
// Created by admin、 on 2023/3/23.
//

#ifndef SIM_TRADER_SERVER_CONDITIONORDERINFO_H
#define SIM_TRADER_SERVER_CONDITIONORDERINFO_H

#include "mysql++/mysql++.h"
#include "common_header.h"
#include <mysql++/ssqls.h>
#include "nlohmann/json.hpp"

class t_condition_order;

struct ConditionOrderInfo {
    ConditionOrderInfo() = default;

    nlohmann::json to_json();

    explicit ConditionOrderInfo(t_condition_order &info);

    static void load_order(const string &AccountId,
                           list<ConditionOrderInfo> &order_list,
                           unordered_map<string, ConditionOrderInfo> &un_trade_list);

    void insert_dump_to_db();

    void update_dump_to_db();

    static void insert(const ConditionOrderInfo &order_info);

    static void update(const ConditionOrderInfo &order_info);


    enum ORDER_STATUS {
        STOP_TRADE = 1,
        TAKE_PROFIT_TRADE,
        CANCEL,
        OPEN_IN_QUEEN,
        SYSTEM_CANCEL,
        OPEN_TRADE,
        STOP_QUEEN,
        TAKE_PROFIT_QUEEN,
        STOP_AND_TAKE_PROFIT_QUEEN,
        NONE_ORDER_STATUS
    };
    enum CONDITION_TYPE {
        ///开仓止损
        OPEN_STOP = 1,
        ///开仓止盈
        OPEN_TAKE_PROFIT = 2,
        ///开仓止盈止损
        OPEN_TAKE_PROFIT_AND_STOP = 3,
        ///不开仓止损
        CLOSE_STOP = 4,
        ///不开仓止盈
        CLOSE_TAKE_PROFIT = 5,
        ///不开仓止盈止损
        CLOSE_TAKE_PROFIT_AND_STOP = 6
    };
    ///报单引用
    string condition_order_id;
    ///账户标识
    string account_id;
    ///合约
    string code;
    string trade_date;
    string order_type;
    double order_price{};
    double open_trade_price{};
    double close_trade_price{};
    double stop_price{};
    double take_profit_price{};
    ORDER_STATUS last_order_status;
    ORDER_STATUS order_status;
    CONDITION_TYPE condition_type;
    string direction;
    int volume{};
    string order_time;
    string open_trade_id;
    string close_trade_id;
    string open_trade_time;
    string close_trade_time;
    ///下单冻结保证金
    double frozen_margin_occupancy{};
    ///订单修改版本标识,比对报价队列中的版本是否和该版本一致,不一致则丢弃
    int order_ver = 0;
};


#endif //SIM_TRADER_SERVER_CONDITIONORDERINFO_H
