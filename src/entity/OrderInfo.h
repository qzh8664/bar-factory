//
// Created by admin、 on 2023/2/9.
//

#ifndef SIM_TRADER_SERVER_ORDER_INFO_H
#define SIM_TRADER_SERVER_ORDER_INFO_H

#include "mysql++/mysql++.h"
#include "common_header.h"
#include <mysql++/ssqls.h>
#include "nlohmann/json.hpp"

class t_order;

struct OrderList;

struct OrderInfo {
    OrderInfo() = default;

    nlohmann::json to_json();

    explicit OrderInfo(t_order &info);

    static void load_order(const string &AccountId,
                           list<OrderInfo> &order_list,
                           unordered_map<string, OrderInfo> &un_trade_list);

    void insert_dump_to_db();

    void update_dump_to_db();

    static void replace_dump_list_to_db(unordered_map<string, OrderInfo> &order_map);

    static void insert(const OrderInfo &order_info);

    static void update(const OrderInfo &order_info);


    enum ORDER_STATUS {
        AllTraded = 1,
        Cancel = 2,
        InQueen = 3,
        SystemCancel = 4
    };
    ///报单引用
    string order_id;
    ///报单外部引用
    string order_ref;
    ///账户标识
    string account_id;
    ///合约
    string code;
    string trade_date;
    ///价格
    double order_price;
    double trade_price;
    ORDER_STATUS last_order_status;
    ORDER_STATUS order_status;
    ///组合开平标志
    string offset_flag;
    ///买卖方向 THOST_FTDC_D_Buy THOST_FTDC_D_Sell
    string direction;
    ///数量
    int volume;
    string order_time;
    string trade_time;
    ///下单冻结保证金
    double frozen_margin_occupancy;
    int order_ver;
};


#endif //SIM_TRADER_SERVER_ORDER_INFO_H
