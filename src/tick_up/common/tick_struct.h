//
// Created by admin、 on 2023/4/3.
//

#ifndef SIM_TRADER_SERVER_TICK_STRUCT_H
#define SIM_TRADER_SERVER_TICK_STRUCT_H
struct tick_detail_info {
    ///合约代码
    string code;
    string trade_day;
    string action_day;
    string update_time;
    string exchange;
    double last_price;
    double settle_price;
    double ask_price;
    int bid_volume;
    double bid_price;
    int ask_volume;
    int volume;
    int64_t open_interest;
    int64_t pre_open_interest;
    double money;
};

#endif //SIM_TRADER_SERVER_TICK_STRUCT_H
