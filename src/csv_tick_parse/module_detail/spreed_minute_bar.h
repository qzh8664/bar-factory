//
// Created by admin、 on 2023/8/22.
//

#ifndef SIM_TRADER_SERVER_TRUNC_MINUTE_BAR_H
#define SIM_TRADER_SERVER_TRUNC_MINUTE_BAR_H

#include <list>
#include <unordered_map>
#include <utility>
#include <utils/date.h>
#include <common/tick_struct.h>
#include "spreed_struct.h"
#include "high_level_bar_composite.h"
#include <iostream>
#include <fstream>
class spreed_minute_bar {
public:
    struct LastBar {
        string trade_date;
        double close;
        string time;
    };


    void Init();

    void on_tick(tick_detail_info &pDepthMarketData);

    inline void session_end(const string &end_minute) {
        for(auto &spreed_tick_array:spreed_minute_array_tick_map){
            if(!spreed_tick_array.second.cur_minute.empty()) {
                auto spreed_tick_aray = spreed_tick_array.second.dump_all_tick();
                tick_array_to_bar(spreed_tick_aray,spreed_tick_array.second.code_detail);
            }
        }
        dump_spreed_bar();
        dump_spreed_tick();
    };
    inline void trade_ahead_end(const string &end_minute) {};
private:
    void store_spreed_tick(const spreed_tick_with_leg &spreed_detail);
    list<trunc_minute_tick_detail> process_last_bar(const trunc_minute_tick_detail &detail);
    void dump_spreed_bar();
    void dump_spreed_tick();
    void tick_array_to_bar(list<spreed_tick_with_leg> &tick_array,speed_code_config *code_detail);
    void on_spreed_tick(tick_detail_info &pDepthMarketData, const spreed_tick &speed_tick_detail);
    void struct_minute_kline();
    void switch_csv_file();
    static void fill_minute_bar_struct(trunc_minute_tick_detail &detail,
                                       const tick_detail_info &pDepthMarketData,
                                       const spreed_tick &speed_tick_detail);

    void dump_to_db_batch( const spreed_tick &speed_tick_detail);

    ///初始化自定义合约的内存结构
    void build_speed_detail_info();

private:
    std::vector<int> cycle_list = {5,  15, 30, 60};
    unordered_map<string, spreed_minute_array_tick> spreed_minute_array_tick_map;
    unordered_map<int, unordered_map<string, trunc_minute_tick_detail>> minute_bar_cache;
    unordered_map<int, unordered_map<string, trunc_minute_tick_detail>> last_minute_bar_cache;
    list<trunc_minute_tick_detail> m_bar_data_list;
    string m_trade_date;
    int m_trunc_minute_ahead_of_time_second,m_end_time_ahead_of_time_second;
    bool m_is_spreed_tick_csv;
    speed_code_config *cur_code_detail;
    unordered_map<string, spreed_tick> code_to_speed_tick_map;
    unordered_map<string, unordered_set<string>> code_to_speed_code_map;
    unordered_map<string, speed_code_config> speed_code_config_map;
    std::list<bsoncxx::document::value> spreed_tick_detail_list;
    std::list<bsoncxx::document::value> spreed_bar_detail_list;
    std::ofstream m_ofs;
    MinuteBarComposite<SpreedTimeBar> m_bar_composite;
};

#endif //SIM_TRADER_SERVER_TRUNC_MINUTE_BAR_H
