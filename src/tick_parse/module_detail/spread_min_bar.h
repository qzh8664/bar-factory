//
// Created by xyd on 2024/9/4.
//

#ifndef SIM_TRADER_SERVER_SPREAD_MIN_BAR_H
#define SIM_TRADER_SERVER_SPREAD_MIN_BAR_H
#include <list>
#include <unordered_map>
#include <utility>
#include <utils/date.h>
#include <common/tick_struct.h>
#include "spreed_struct.h"
#include "high_level_bar_composite.h"
#include <iostream>
#include <fstream>
class SpreadMinBar {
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
                if (!InstrumentTradeConfig::IsNightOrLastEndTime(spreed_tick_array.second.code_detail->first_leg_code,
                                                                 end_minute)) {
                    continue;
                }
                auto spreed_tick_aray = spreed_tick_array.second.dump_all_tick();
                tick_array_to_bar(spreed_tick_aray,spreed_tick_array.second.code_detail);
            }
        }
        dump_spreed_tick();
    };
    inline void trade_ahead_end(const string &end_minute) {};
private:
    static void dump_spreed_bar(std::vector<bsoncxx::document::value> &spreed_bar_detail_list);
    void dump_spreed_tick();
    void store_spreed_tick(const spreed_tick_with_leg &spreed_detail);
    void tick_array_to_bar(const vector<spreed_tick_with_leg> &tick_array,speed_code_config *code_detail);
    ///初始化自定义合约的内存结构
    void build_speed_detail_info();

private:
    std::vector<int> cycle_list = {5,  15, 30, 60};
    unordered_map<string, spreed_minute_array_tick> spreed_minute_array_tick_map;
    string m_trade_date;
    unordered_map<string, spreed_tick> code_to_speed_tick_map;
    unordered_map<string, unordered_set<string>> code_to_speed_code_map;
    unordered_map<string, speed_code_config> speed_code_config_map;
    std::list<bsoncxx::document::value> spreed_tick_detail_list;
    std::ofstream m_ofs;
    MinuteBarComposite<SpreedTimeBar> m_bar_composite;
};



#endif //SIM_TRADER_SERVER_SPREAD_MIN_BAR_H
