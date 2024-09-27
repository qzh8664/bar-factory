//
// Created by admin、 on 2023/2/9.
//

#ifndef SIM_TRADER_SERVER_TRADE_INFO_H
#define SIM_TRADER_SERVER_TRADE_INFO_H

#include "mysql++/mysql++.h"
#include "common_header.h"
#include <mysql++/ssqls.h>
#include "nlohmann/json.hpp"
class t_trade;

struct TradeInfo {
    TradeInfo() = default;
    nlohmann::json to_json();
    explicit TradeInfo(t_trade &info);

    void insert_dump_to_db();

    static void load_trade(const string &AccountID,list<TradeInfo> &m_trade_list);

    static void insert(const TradeInfo &trade_info);
    static void replace_dump_list_to_db(const list<TradeInfo> &trade_list);
    ///账户代码
    std::string account_id;
    ///报价编号
    std::string order_id;
    ///报价外部编号
    std::string order_ref;
    ///成交编号
    std::string trade_id;
    ///合约代码
    std::string code;
    ///成交编号
    std::string trade_date;
    ///成交时间
    string trade_time;
    ///买卖方向
    std::string Direction;
    ///开平标志
    std::string offset_flag;
    ///价格
    float Price{};
    ///数量
    int Volume{};
    ///手续费
    double commission{};
    double close_profit{};
    double close_all_profit{};
};


#endif //SIM_TRADER_SERVER_TRADE_INFO_H
