//
// Created by admin、 on 2023/4/7.
//

#ifndef SIM_TRADER_SERVER_PRICE_CHG_H
#define SIM_TRADER_SERVER_PRICE_CHG_H

#include <utils/tech.h>

struct chg_db {
    string trade_date;
    double price;
    ///合约代码
    string code;
    string update_time;
    double bid_price;
    double ask_price;
    int chg_times;
    int dur_sec;
    int v_delta;
    int max_bid_volume;
    int max_ask_volume;
    int volume;
    double price_range;
    string price_direct;
    double price_delta;
};
struct price_chg_detail {
    string trade_date;
    double price;
    ///合约代码
    string code;
    string update_time;
    double bid_price;
    double ask_price;
    list<tick_detail_info> dur_info;
};

class price_chg {
public:
    void Init();

    void on_tick( tick_detail_info &pDepthMarketData);

    void process_chg(price_chg_detail &chg_detail, const tick_detail_info &pDepthMarketData);

    void session_end(const string &end_minute);

    void dump_to_db_batch();
    void dump_to_mysql_batch();
    void dump_to_db(chg_db &detail);

private:
    void price_range_on_tick(const tick_detail_info &pDepthMarketData);

    void get_range_detail(chg_db &db);
    int m_batch_size;
    list<chg_db> db_date_list;
    unordered_map<string, price_range> m_price_range_map;
    unordered_map<string, price_chg_detail> m_price_chg_map;
};


#endif //SIM_TRADER_SERVER_PRICE_CHG_H
