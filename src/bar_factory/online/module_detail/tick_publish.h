//
// Created by xyd on 2024/6/21.
//

#ifndef SIM_TRADER_SERVER_TICK_PUBLISH_H
#define SIM_TRADER_SERVER_TICK_PUBLISH_H

#include "tick_common/tick_struct.h"
#include "common_header.h"
#include "common_module_detail/CodePublishCheck.h"
#include "nlohmann/json.hpp"

class tick_publisher {
public:
    void Init();

    inline void session_end(const string &end_minute) {};

    void on_tick(tick_detail_info &pDepthMarketData);

    inline void trade_ahead_end(const string &end_minute) {};
    void day_main_code_process(tick_detail_info &tick_detail,bool is_domain);
    void dump_day_main_code();
private:
    tick_detail_info calc_main_code_bar(const unordered_map<string, tick_detail_info>& detail,const string& symbol);
private:
    CodePublishCheck m_publishCheck{3};
    CodePublishCheck m_day_main_code_publishCheck{3};
    TimePublishCheck m_redis_publish_check{60};
    TimePublishCheck m_redis_tick_check{1};
    TimePublishCheck m_db_dump_check{60};
    time_t day_bar_timestamp{0};
    string m_trade_date;
    unordered_map<string, tick_detail_info> m_publish_map;
    std::mutex m_publish_map_mutex;
    ///日线主连推送
    unordered_map<string, unordered_map<string, tick_detail_info>> m_main_code_publish_map;
};


#endif //SIM_TRADER_SERVER_TICK_PUBLISH_H
