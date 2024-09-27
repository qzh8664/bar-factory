//
// Created by admin、 on 2023/3/21.
//

#ifndef SIM_TRADER_SERVER_CSV_VOLUME_PARSER_H
#define SIM_TRADER_SERVER_CSV_VOLUME_PARSER_H

#include "common_header.h"
#include "common_module_detail/code_volume_threshold.h"
#include "tick_common/tick_struct.h"

struct parse_detail {
    ///合约代码
    string code;
    string trade_day;
    string begin_time;
    string end_time;
    ///交易所
    string exchange;
    ///开始价格
    double open;
    ///最高价
    double high;
    ///最低价
    double low;
    int64_t begin_volume;
    int64_t volume;
    ///开始价格
    double close;
    int64_t open_interest;
    int64_t begin_open_interest;
    double money;
    int window;
};
struct windows_cache {
    unordered_map<string, parse_detail> tick_map;
    code_volume_threshold m_code_volume_threshold;
};

class t_tick_volume_threshold_parser;

class volume_parser {
public:
    bool check_out_time(tick_detail_info &detail);

    void Init();

    void on_tick(tick_detail_info &detail);

    void session_end(const string &end_minute);

private:
//    void filter_main_instrument(const tick_detail_info &detail, unordered_map<string, parse_detail>::iterator &it);

    void dump_to_db(parse_detail &db_data);

    void dump_to_db_batch(std::shared_ptr<list<parse_detail>> &db_date_list);

    void fill_db_data(const parse_detail &detail);

    void load_the_last_domain_code();
    void update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail);

    void fill_detail(const tick_detail_info &detail, parse_detail &p_detail);

private:
    unordered_map<int, windows_cache> windows_cache_map;
    unordered_map<string, string> end_time_map;
    unordered_set<string> domain_code_set;
    int m_batch_size;
};


#endif //SIM_TRADER_SERVER_CSV_VOLUME_PARSER_H
