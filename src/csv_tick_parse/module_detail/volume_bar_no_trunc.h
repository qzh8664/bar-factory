//
// Created by admin、 on 2024/2/2.
//

#ifndef SIM_TRADER_SERVER_VOLUME_BAR_NO_TRUNC_H
#define SIM_TRADER_SERVER_VOLUME_BAR_NO_TRUNC_H

#include "csv_volume_bar_new.h"
#include "common_header.h"
using namespace std;
class volume_bar_no_trunc {
public:
    bool check_out_time(tick_detail_info &detail);

    void Init();

    void on_tick(tick_detail_info &detail);

    void session_end(const string &end_minute);

private:
    void init_csv_file();

//    void filter_main_instrument(const tick_detail_info &detail, unordered_map<string, parse_detail>::iterator &it);
    void price_range_on_tick(const tick_detail_info &pDepthMarketData);

    void volume_range_on_tick(const tick_detail_info &detail, range_delta &range, int window);

    void calc_new_field(code_detail &detail);

    void dump_to_db(parse_detail &db_data);

    void dump_to_db_batch(std::shared_ptr<list<parse_detail>> &db_date_list);

    bool is_auction_tick(const tick_detail_info &detail);

    void session_end_trunc(tick_detail_info &detail,
                           const unordered_map<string, code_detail>::iterator &it);

    void load_the_last_domain_code();

    void update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail);

    void fill_detail(const tick_detail_info &detail, parse_detail &p_detail);

    void dump_volume_threshold_to_db();

private:
    unordered_map<int, windows_cache> windows_cache_map;
    unordered_map<string, string> end_time_map;
    unordered_map<string, string> begin_time_map;
    unordered_set<string> domain_code_set;
    unordered_set<string> all_domain_code_set;
    unordered_map<string, price_range> m_price_range_map;
//    unordered_map<string, unordered_map<int, range_delta>> _volume_range_map;
    int m_batch_size;
    bool m_is_old_tick;
};

#endif //SIM_TRADER_SERVER_VOLUME_BAR_NO_TRUNC_H
