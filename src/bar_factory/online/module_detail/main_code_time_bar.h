//
// Created by xyd on 2024/7/4.
//

#ifndef SIM_TRADER_SERVER_MAIN_CODE_TIME_BAR_H
#define SIM_TRADER_SERVER_MAIN_CODE_TIME_BAR_H

#include "tick_common/tick_struct.h"
#include "utils/tech.h"
#include "common_header.h"
#include "common_module_detail/CodePublishCheck.h"
#include <iostream>
#include <fstream>
class MainCodeDetail {
public:
    TruncMinuteTickDetail calc_parse{};
    TruncMinuteTickDetail domain_code_parse{};
    unordered_map<string, TruncMinuteTickDetail> other_code_parse{};
};

class main_code_time_bar {
public:
    bool check_out_time(const tick_detail_info &detail);

    void Init();

    void on_tick(tick_detail_info &detail);
    void session_end(const string &end_minute);
    inline void trade_ahead_end(const string &end_minute) {};
private:
    void dump_all_to_db();
    static void calc_main_code_bar(MainCodeDetail &detail);
    void process_minute_bar(const string &tick_minute);
    bool is_minute_time(const string &code, const string &tick_minute);

    //    void filter_main_instrument(const tick_detail_info &detail, unordered_map<string, parse_detail>::iterator &it);
    void price_range_on_tick(const tick_detail_info &pDepthMarketData);

    void reset_main_code_bar(MainCodeDetail &detail);
    void dump_to_db(TruncMinuteTickDetail &db_data);

    void dump_to_db_batch(TruncMinuteTickDetail &detail);

    bool is_auction_tick(const tick_detail_info &detail);

    void struct_minute_kline(const string& code);

    static void update_parse_detail(const tick_detail_info &detail, TruncMinuteTickDetail &p_detail);

    static void fill_detail(const tick_detail_info &detail, TruncMinuteTickDetail &p_detail);

    void clear_detail(TruncMinuteTickDetail &detail);
    void fill_the_begin_end_time(const string &, TruncMinuteTickDetail &p_detail);
private:
    unordered_map<int, unordered_map<string,MainCodeDetail>> windows_cache_map;
    string last_dump_time;
    unordered_map<string, string> end_time_map;
    unordered_map<string, string> begin_time_map;
    unordered_map<string, price_range> m_price_range_map;
    std::list<int> cycle_list = {1,5, 10, 15, 30, 45, 60};
    std::unordered_map<string, std::unordered_set<string>> minute_time_set;
    std::mutex m_mutex;
    CodePublishCheck m_publishCheck{3};
};


#endif //SIM_TRADER_SERVER_MAIN_CODE_TIME_BAR_H
