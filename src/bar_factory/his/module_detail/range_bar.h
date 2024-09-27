//
// Created by xyd on 2024/5/24.
//

#ifndef SIM_TRADER_SERVER_RANGE_BAR_H
#define SIM_TRADER_SERVER_RANGE_BAR_H

#include "common_header.h"
#include <tick_common/tick_struct.h>
#include "csv_volume_bar_new.h"
#include <utils/tech.h>
#include "common_module_detail/code_volume_threshold.h"
#include "common_module_detail/code_price_threshold.h"
#include <iostream>
#include <fstream>

struct RangeBarCache {
    unordered_map<string, code_detail> tick_map;
    CodePriceThreshold m_code_volume_threshold;
};

class RangeBar {
public:
    bool check_out_time(tick_detail_info &detail);

    void Init();

    void on_tick(tick_detail_info &detail);

    void session_end(const string &end_minute);

private:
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

private:
    unordered_map<int, RangeBarCache> windows_cache_map;
    unordered_map<string, string> end_time_map;
    unordered_map<string, string> begin_time_map;
    std::unordered_set<string> domain_code_set;
    std::unordered_set<string> all_domain_code_set;
    unordered_map<string, price_range> m_price_range_map;
    int m_batch_size;
    bool m_is_old_tick;
};



#endif //SIM_TRADER_SERVER_RANGE_BAR_H
