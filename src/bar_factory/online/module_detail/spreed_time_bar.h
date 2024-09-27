//
// Created by admin、 on 2023/8/22.
//

#ifndef SIM_TRADER_SERVER_SPREED_TIIME_BAR_H
#define SIM_TRADER_SERVER_SPREED_TIIME_BAR_H

#include <list>
#include <unordered_map>
#include <utility>
#include "utils/date.h"
#include "tick_common/tick_struct.h"
#include "tick_common/spreed_struct.h"
#include "common_module_detail/CodePublishCheck.h"

class spreed_time_bar {
public:
    struct LastBar {
        string trade_date;
        double close;
        string time;
    };


    void Init();

    void on_tick(tick_detail_info &pDepthMarketData);

    inline void session_end(const string &end_minute) {};

    inline void trade_ahead_end(const string &end_minute) {};
private:
    bool check_out_time(const tick_detail_info &detail);
    void on_spreed_tick(tick_detail_info &pDepthMarketData,const topic::SpreedSymbol &spreed_symbol);
    void struct_minute_kline();
    void real_time_pub(TruncMinuteTickDetail detail);

    static void fill_minute_bar_struct(TruncMinuteTickDetail &detail,
                                const tick_detail_info &pDepthMarketData);

    void dump_to_db_batch(TruncMinuteTickDetail &detail);

    ///初始化自定义合约的内存结构
    void build_speed_detail_info();

private:
    std::list<int> cycle_list = {5, 10, 15, 30, 60, 120};
    unordered_map<string, string> end_time_map;
    unordered_map<int, unordered_map<string, TruncMinuteTickDetail>> last_minute_bar_cache;
    string m_trade_date;
    int m_trunc_minute_ahead_of_time_second,m_end_time_ahead_of_time_second;
    speed_code_config *cur_code_detail;
    unordered_map<topic::SpreedSymbol, spreed_tick> code_to_speed_tick_map;
    unordered_map<string, unordered_set<topic::SpreedSymbol>> code_to_speed_code_map;
    unordered_map<topic::SpreedSymbol, speed_code_config> speed_code_config_map;
    CodePublishCheck m_publishCheck{1};
};


#endif //SIM_TRADER_SERVER_TRUNC_MINUTE_BAR_H
