//
// Created by admin、 on 2023/4/3.
//

#ifndef SIM_TRADER_SERVER_TICK_STRUCT_H
#define SIM_TRADER_SERVER_TICK_STRUCT_H
#include "nlohmann/json.hpp"
class tick_detail_info {
public:
    ///合约代码
    string code{};
    string trade_day{};
    string action_day{};
    string update_time{};
    string exchange{};
    double last_price{};
    double settle_price{};
    double ask_price{};
    int bid_volume{};
    double bid_price{};
    int ask_volume{};
    int volume{};
    int update_millisec{};
    int update_sec{};
    int64_t open_interest{};
    int64_t pre_open_interest{};
    bool is_limit_price{};
    double money{};
};
struct trunc_minute_tick_detail {
    nlohmann::json to_json(const int ahead_of_time) {
        nlohmann::json j;
        j["code"] = code;
        j["trade_date"] = day;
        j["open"] = open;
        j["close"] = close;
        j["high"] = high;
        j["low"] = low;
        j["volume"] = last_volume - begin_volume;
        j["exchange"] = exchange;
        j["datetime"] = date_time;
        j["ahead_of_time_second"] = ahead_of_time;
        return j;
    }

    void clear_minute_info() {
        begin_volume = last_volume;
        open = close;
        high = close;
        low = close;
        is_init = true;
    }

    std::string day;
    std::string act_day;
    ///合约代码
    std::string code;
    ///交易所
    std::string exchange;
    ///开始价格
    double open;
    ///最高价
    double high;
    ///最低价
    double low;
    ///开始数量
    int begin_volume;
    int last_volume;
    ///开始价格
    double close;
    std::string date_time;
    std::string cur_minute;
    std::string begin_minute{};
    std::string end_minute{};
    int window;
    bool is_limit_price;
    int64_t open_interest;
    int64_t money;
    bool is_init;
    double leg1_open;
    double leg2_open;
    double leg1_close;
    double leg2_close;
    double leg1_high;
    double leg2_high;
    double leg1_low;
    double leg2_low;
    double leg1_volume;
    double leg2_volume;
};
#endif //SIM_TRADER_SERVER_TICK_STRUCT_H
