//
// Created by admin、 on 2023/7/27.
//

#ifndef SIM_TRADER_SERVER_RANGE_BAR_H
#define SIM_TRADER_SERVER_RANGE_BAR_H

#include "common_header.h"
#include "tick_common/tick_struct.h"
#include "volume_parser.h"
#include "common_module_detail/code_price_threshold.h"


struct RangeBarCache {
    unordered_map<string, code_detail> tick_map;
    CodePriceThreshold m_code_price_threshold;
};

class RangeBarParser {
public:
    void Init();

    void on_tick(const tick_detail_info &detail);

    void session_end(const string &end_minute);

    void trade_ahead_end(const string &end_minute);

private:
    void price_range_on_tick(const tick_detail_info &pDepthMarketData);

    void volume_range_on_tick(const tick_detail_info &detail, range_delta &range);

    void calc_new_field(code_detail &detail);

    void load_the_last_domain_code();

    bool check_out_time(const tick_detail_info &detail);
    bool is_auction_tick(const tick_detail_info &detail);
    void dump_to_db(parse_detail &db_data);

    void static dump_to_db_batch(const std::shared_ptr<list<parse_detail>> detail_list);

    void fill_db_data(const parse_detail &detail);
    void new_parse_detail(const tick_detail_info &detail, int window,RangeBarCache &cache);

    void update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail);

    void fill_detail(const tick_detail_info &detail, parse_detail &p_detail);
    void add_pub_detail(nlohmann::json & data_list,int window,const nlohmann::json &data);

    void dump_volume_threshold_to_db();

private:
    unordered_map<int, RangeBarCache> windows_cache_map;
    unordered_map<string, string> end_time_map;
    unordered_map<string, string> begin_time_map;
    static std::unordered_set<string> domain_code_set;
    std::unordered_set<string> all_domain_code_set;
    std::shared_ptr<list<parse_detail>> parse_detail_db_cache;
    unordered_map<string, price_range> m_price_range_map;
    int m_batch_size;
    std::chrono::microseconds  m_tick_stamp_dur;
    CodePublishCheck m_publishCheck{3};
};

#endif //SIM_TRADER_SERVER_RANGE_BAR_H
