//
// Created by admin、 on 2023/8/22.
//

#ifndef SIM_TRADER_SERVER_TRUNC_MINUTE_BAR_H
#define SIM_TRADER_SERVER_TRUNC_MINUTE_BAR_H

#include <list>
#include <unordered_map>
#include <utility>
#include <utils/date.h>
#include <tick_common/tick_struct.h>
#include "tick_common/spreed_struct.h"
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
        for (auto &spreed_tick_array: spreed_minute_array_tick_map) {
            if (!spreed_tick_array.second.cur_minute.empty()) {
                auto spreed_tick_aray = spreed_tick_array.second.dump_all_tick();
                for (auto &tick: *spreed_tick_aray) {
                    store_spreed_tick(tick);
                }
                process_tick_array(spreed_tick_aray, spreed_tick_array.second.code_detail,spreed_tick_array.second.cur_minute);
            }
        }
        dump_spreed_bar();
        dump_spreed_tick();
    };

    inline void trade_ahead_end(const string &end_minute) {};

    virtual SpreedTimeBar tick_array_to_bar(shared_ptr<list<spreed_tick_with_leg>> tick_array,
                                            speed_code_config *code_detail, const string &cur_minute);

protected:
    void process_tick_array(shared_ptr<list<spreed_tick_with_leg>> tick_array, speed_code_config *code_detail,
                            const string &cur_minute);

    void store_spreed_tick(const spreed_tick_with_leg &spreed_detail);

    void dump_spreed_bar();

    void dump_spreed_tick();

    void on_spreed_tick(tick_detail_info &pDepthMarketData, const spreed_tick &speed_tick_detail);

    void struct_minute_kline();

    void switch_csv_file();

    ///初始化自定义合约的内存结构
    void build_speed_detail_info();

protected:
    std::vector<int> cycle_list = {5, 15, 30, 60};
    unordered_map<string, spreed_minute_array_tick> spreed_minute_array_tick_map;
    string m_trade_date;
    unordered_map<string, spreed_tick> code_to_speed_tick_map;
    unordered_map<string, unordered_set<string>> code_to_speed_code_map;
    unordered_map<string, speed_code_config> speed_code_config_map;
    std::list<bsoncxx::document::value> spreed_tick_detail_list;
    std::list<bsoncxx::document::value> spreed_bar_detail_list;
    std::ofstream m_ofs;
    bool is_online = false;
    MinuteBarComposite<SpreedTimeBar> m_bar_composite;
};

class SpreadMinuteBar : public spreed_minute_bar {
public:
    SpreedTimeBar tick_array_to_bar(shared_ptr<list<spreed_tick_with_leg>> tick_array,
                                    speed_code_config *code_detail, const string &cur_minute) override;
};

#endif //SIM_TRADER_SERVER_TRUNC_MINUTE_BAR_H
