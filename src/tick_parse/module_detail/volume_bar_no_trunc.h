//
// Created by admin、 on 2024/1/31.
//

#ifndef SIM_TRADER_SERVER_VOLUME_BAR_NO_TRUNC_H
#define SIM_TRADER_SERVER_VOLUME_BAR_NO_TRUNC_H
#include "volume_parser.h"
using namespace std;

class volume_bar_no_trunc {
public:
    void Init();

    void on_tick(const tick_detail_info &detail);

    void session_end(const string &end_minute);

    inline void trade_ahead_end(const string &end_minute){};

private:
    static void volume_range_on_tick(const tick_detail_info &detail, range_delta &range);

    static void calc_new_field(code_detail &detail);


    bool check_out_time(const tick_detail_info &detail);
    bool is_auction_tick(const tick_detail_info &detail);
    void dump_to_db(parse_detail &db_data);

    void static dump_to_db_batch(parse_detail &detail_list);
    void new_parse_detail(const tick_detail_info &detail, int window,windows_cache &cache);

    static void update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail);

    static void fill_detail(const tick_detail_info &detail, parse_detail &p_detail);

private:
    unordered_map<int, windows_cache> windows_cache_map;
    unordered_map<string, string> end_time_map;
    unordered_map<string, string> begin_time_map;
    unordered_map<string, price_range> m_price_range_map;
    int m_batch_size;
};


#endif //SIM_TRADER_SERVER_VOLUME_BAR_NO_TRUNC_H
