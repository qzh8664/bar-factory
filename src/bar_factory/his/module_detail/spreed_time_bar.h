//
// Created by admin、 on 2023/8/22.
//

#ifndef SIM_TRADER_SERVER_SPREED_TIIME_BAR_H
#define SIM_TRADER_SERVER_SPREED_TIIME_BAR_H

#include <list>
#include <unordered_map>
#include <utility>
#include <utils/date.h>
#include <tick_common/tick_struct.h>
#include "tick_common/spreed_struct.h"
#include <iostream>
#include <fstream>
class spreed_time_bar {
public:
    struct LastBar {
        string trade_date;
        double close;
        string time;
    };


    void Init();

    void on_tick(tick_detail_info &pDepthMarketData);

    inline void session_end(const string &end_minute) {
        dump_to_db_batch();
        dimp_spreed_tick();
    };

    inline void trade_ahead_end(const string &end_minute) {};
private:
    void store_spreed_tick(const tick_detail_info &spreed_detail,const spreed_tick& speed_tick_detail);
    void dimp_spreed_tick();
    void on_spreed_tick(tick_detail_info &pDepthMarketData);
    void struct_minute_kline();
    void switch_csv_file();
    static void fill_minute_bar_struct(TruncMinuteTickDetail &detail,
                                const tick_detail_info &pDepthMarketData);

    void dump_to_db_batch();

    ///初始化自定义合约的内存结构
    void build_speed_detail_info();

private:
    std::list<int> cycle_list = {5, 10, 15, 30, 60, 120};
    unordered_map<int, unordered_map<string, TruncMinuteTickDetail>> last_minute_bar_cache;
    list<TruncMinuteTickDetail> m_bar_data_list;
    string m_trade_date;
    int m_trunc_minute_ahead_of_time_second,m_end_time_ahead_of_time_second;
    bool m_is_spreed_tick_csv;
    speed_code_config *cur_code_detail;
    unordered_map<string, spreed_tick> code_to_speed_tick_map;
    unordered_map<string, unordered_set<string>> code_to_speed_code_map;
    unordered_map<string, speed_code_config> speed_code_config_map;
    std::list<bsoncxx::document::value> spreed_tick_detail_list;
    std::ofstream m_ofs;
};


#endif //SIM_TRADER_SERVER_TRUNC_MINUTE_BAR_H
