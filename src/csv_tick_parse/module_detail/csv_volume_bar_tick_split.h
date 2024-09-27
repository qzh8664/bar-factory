//
// Created by xyd on 2024/8/15.
//

#ifndef SIM_TRADER_SERVER_CSV_VOLUME_BAR_TICK_SPLIT_H
#define SIM_TRADER_SERVER_CSV_VOLUME_BAR_TICK_SPLIT_H
#include "common_header.h"
#include "csv_volume_bar_new.h"
#include "high_level_bar_composite.h"

class CsvVolumeBarTickSplit {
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

    void dump_to_db(parse_detail &db_data,bool is_end);

    void dump_to_db_batch(std::shared_ptr<list<parse_detail>> &db_date_list);

    bool is_auction_tick(const tick_detail_info &detail);

    bool session_end_trunc(tick_detail_info &detail,
                           const unordered_map<string, code_detail>::iterator &it);

    void load_the_last_domain_code();

    void update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail);

    void fill_detail(const tick_detail_info &detail, parse_detail &p_detail);

private:
    list<bsoncxx::document::value> bar_composite(parse_detail &p_detail,bool is_end);
private:
    unordered_map<string, code_detail> tick_map;
    code_volume_threshold m_code_volume_threshold;
    unordered_map<string, string> end_time_map;
    unordered_map<string, string> begin_time_map;
    std::unordered_set<string> domain_code_set;
    std::unordered_set<string> all_domain_code_set;
    unordered_map<string, price_range> m_price_range_map;
    bool m_is_old_tick;
    list<bsoncxx::document::value> m_db_data_list_cache;
    high_level_bar_composite m_bar_composite;
};


#endif //SIM_TRADER_SERVER_CSV_VOLUME_BAR_TICK_SPLIT_H
