//
// Created by admin、 on 2023/3/21.
//

#ifndef SIM_TRADER_SERVER_CSV_VOLUME_PARSER_H
#define SIM_TRADER_SERVER_CSV_VOLUME_PARSER_H

#include "utils/tech.h"
#include "common_header.h"
#include "common_module_detail/code_volume_threshold.h"
#include "tick_common/tick_struct.h"
#include "nlohmann/json.hpp"
#include "common_module_detail/CodePublishCheck.h"

struct parse_detail {
    ///合约代码
    nlohmann::json to_json();
    nlohmann::json to_tac_json();
    string code;
    string trade_day;
    string begin_time;
    string end_time;
    ///交易所
    string exchange;
    string symbol;
    int is_domain;
    double up_limit_price{};
    double low_limit_price{};
    ///开始价格
    double open{};
    ///最高价
    double high{};
    ///最低价
    double low{};
    int volume{};
    int begin_volume{};
    ///开始价格
    double close{};
    int64_t open_interest{};
    int begin_millisecond{};
    int end_millisecond{};
    int64_t begin_open_interest{};
    double money{};
    int window;
    ///增加字段
    int64 dur_sec;
    double _lift_volume{};
    double _hit_volume{};
    double _lift_OI_volume{};
    double _hit_OI_volume{};
    double _lift_open_OI{};
    double _hit_open_OI{};
    double _lift_close_OI{};
    double _hit_close_OI{};
};

class t_tick_volume_threshold_parser;

struct code_detail {
    parse_detail parse;
    range_delta range;
    ec::Date last_pub_time;
};
struct windows_cache {
    unordered_map<string, code_detail> tick_map;
    code_volume_threshold m_code_volume_threshold;
};

class volume_parser {
public:
    void Init();

    void on_tick(const tick_detail_info &detail);

    void session_end(const string &end_minute);

    void trade_ahead_end(const string &end_minute);

private:
    void price_range_on_tick(const tick_detail_info &pDepthMarketData);

    void volume_range_on_tick(const tick_detail_info &detail, range_delta &range);

    void calc_new_field(code_detail &detail);


    bool check_out_time(const tick_detail_info &detail);
    bool is_auction_tick(const tick_detail_info &detail);
    void dump_to_db(parse_detail &db_data);

    void static dump_to_db_batch(parse_detail & detail_list);

    void new_parse_detail(const tick_detail_info &detail, int window,windows_cache &cache);

    void update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail);

    void fill_detail(const tick_detail_info &detail, parse_detail &p_detail);

    void dump_volume_threshold_to_db();

private:
    unordered_map<int, windows_cache> windows_cache_map;
    unordered_map<string, string> end_time_map;
    unordered_map<string, string> begin_time_map;
    unordered_map<string, price_range> m_price_range_map;
    int m_batch_size;
    mutex m_mutex;
    std::chrono::microseconds  m_tick_stamp_dur;
    CodePublishCheck m_publishCheck{3};
};


#endif //SIM_TRADER_SERVER_CSV_VOLUME_PARSER_H
