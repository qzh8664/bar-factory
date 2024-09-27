//
// Created by xyd on 2024/8/16.
//

#ifndef SIM_TRADER_SERVER_VOLUME_BAR_SPLIT_TICK_H
#define SIM_TRADER_SERVER_VOLUME_BAR_SPLIT_TICK_H
#include "volume_parser.h"

class VolumeBarSplitTick{
public:
    void Init();

    void on_tick(const tick_detail_info &detail);

    void session_end(const string &end_minute);

    void trade_ahead_end(const string &end_minute);

private:
    void price_range_on_tick(const tick_detail_info &pDepthMarketData);

    static void volume_range_on_tick(const tick_detail_info &detail, range_delta &range);

    static void calc_new_field(code_detail &detail);


    bool check_out_time(const tick_detail_info &detail);
    bool is_auction_tick(const tick_detail_info &detail);
    void dump_to_db(parse_detail &db_data);

    void static dump_to_db_batch(parse_detail & detail_list);

    void new_parse_detail(const tick_detail_info &detail);

    void update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail);

    void fill_detail(const tick_detail_info &detail, parse_detail &p_detail);

    void bar_composite(parse_detail &p_detail);

private:
    unordered_map<string, code_detail> bar_map;
    code_volume_threshold m_code_volume_threshold;
    unordered_map<string, string> end_time_map;
    unordered_map<string, string> begin_time_map;
    unordered_map<string, price_range> m_price_range_map;
    int m_batch_size;
    mutex m_mutex;
    std::chrono::microseconds  m_tick_stamp_dur;
    high_level_bar_composite m_bar_composite;
    CodePublishCheck m_publishCheck{3};
};


#endif //SIM_TRADER_SERVER_VOLUME_BAR_SPLIT_TICK_H
