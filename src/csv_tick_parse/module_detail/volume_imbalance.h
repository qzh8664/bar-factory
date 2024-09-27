//
// Created by admin、 on 2023/11/6.
//

#ifndef SIM_TRADER_SERVER_VOLUME_IMBALANCE_H
#define SIM_TRADER_SERVER_VOLUME_IMBALANCE_H

#include <csv_tick_parse/common/tick_struct.h>
#include "common_header.h"
#include <unordered_set>
#include "utils/tech.h"

class volume_imbalance_detail {
public:
    volume_imbalance_detail() : macd(120, 260, 90),
                                theta(8000),
                                last_bid_price(0),
                                bv_mean(0),
                                tick_size(0),
                                bv_mean_ema(0),
                                is_ignore(true) {};
    ///合约代码
    string code;
    string trade_day;
    string begin_time;
    string end_time;
    ///交易所
    string exchange;
    ///开始价格
    double open;
    ///最高价
    double high;
    ///最低价
    double low;
    int begin_volume;
    int volume;
    ///开始价格
    double close;
    int open_interest;
    int begin_open_interest;
    double money;
    int window;
    ///计算判断数值
    int theta;
    float last_bid_price;
    float last_ask_price;
    float bv_mean;
    int tick_size;
    float bv_mean_ema;
    ///忽略前N根bar
    bool is_ignore;
    Macd macd;
};

class volume_imbalance {
public:
    bool check_out_time(tick_detail_info &detail);

    void Init();

    bool check_and_calc_tick(volume_imbalance_detail &, tick_detail_info &detail);

    void on_tick(tick_detail_info &detail);

    void session_end(const string &end_minute);

private:
//    void filter_main_instrument(const tick_detail_info &detail, unordered_map<string, parse_detail>::iterator &it);

    void dump_to_db(volume_imbalance_detail &db_data);

    void dump_to_db_batch(std::shared_ptr<list<volume_imbalance_detail>> &db_date_list);

    void fill_db_data(const volume_imbalance_detail &detail);

    void load_the_last_domain_code();

    void update_parse_detail(const tick_detail_info &detail, volume_imbalance_detail &p_detail);

    void fill_detail(const tick_detail_info &detail, volume_imbalance_detail &p_detail);

private:
    unordered_map<string, volume_imbalance_detail> volume_imbalance_map;
    unordered_map<string, string> end_time_map;
    std::unordered_set<string> domain_code_set;
    int m_batch_size;
    int window = 30;
};

#endif //SIM_TRADER_SERVER_VOLUME_IMBALANCE_H
