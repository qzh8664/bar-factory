//
// Created by admin、 on 2023/11/10.
//

#ifndef SIM_TRADER_SERVER_CSV_MAIN_CODE_VOLUME_BAR_NEW_H
#define SIM_TRADER_SERVER_CSV_MAIN_CODE_VOLUME_BAR_NEW_H


#include <csv_tick_parse/common/tick_struct.h>
#include <utils/tech.h>
#include "common_header.h"
#include "common_module_detail/code_volume_threshold.h"
#include <iostream>
#include <fstream>

struct parse_detail {
    ///合约代码
    string code;
    string trade_day;
    string begin_time;
    string end_time;
    ///交易所
    string exchange;
    ///开始价格
    double open{};
    ///最高价
    double high{};
    ///最低价
    double low{};
    int64_t begin_volume{};
    int64_t volume{};
    ///开始价格
    double close{};
    int64_t open_interest{};
    int64_t begin_open_interest{};
    double money{};
    int window{};
    ///增加字段
    int dur_sec{};
    double _lift_volume{};
    double _hit_volume{};
    double _lift_OI_volume{};
    double _hit_OI_volume{};
    double _lift_open_OI{};
    double _hit_open_OI{};
    double _lift_close_OI{};
    double _hit_close_OI{};
};
struct code_detail {
    parse_detail parse;
    range_delta range;
};

struct main_code_detail {
    parse_detail calc_parse;
    code_detail domain_code_parse;
    unordered_map<string, code_detail> other_code_parse;
};
struct windows_cache {
    unordered_map<string, main_code_detail> tick_map;
    code_volume_threshold m_code_volume_threshold;
};

class t_tick_volume_threshold_parser;

class csv_main_code_volume_bar {
public:
    bool check_out_time(tick_detail_info &detail);

    void Init();

    void on_tick(tick_detail_info &detail);

    void session_end(const string &end_minute);

private:
    void calc_main_code_bar(main_code_detail &detail);
    void reset_main_code_bar(main_code_detail &detail, tick_detail_info &tick_detail);
    void init_csv_file();

//    void filter_main_instrument(const tick_detail_info &detail, unordered_map<string, parse_detail>::iterator &it);
    void price_range_on_tick(const tick_detail_info &pDepthMarketData);

    void volume_range_on_tick(const tick_detail_info &detail, range_delta &range, int window);

    void calc_new_field(code_detail &detail);

    void dump_to_db(parse_detail &db_data);

    void dump_to_db_batch(std::shared_ptr<list<parse_detail>> &db_date_list);

    bool is_auction_tick(const tick_detail_info &detail);

    void session_end_trunc(tick_detail_info &detail,
                           main_code_detail &main_code_detail);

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


#endif //SIM_TRADER_SERVER_CSV_VOLUME_BAR_NEW_H
