//
// Created by admin、 on 2023/3/21.
//

#ifndef SIM_TRADER_SERVER_CSV_VOLUME_PARSER_H
#define SIM_TRADER_SERVER_VOLUME_PARSER_H

#include <utils/tech.h>
#include "common_header.h"
//#include "code_volume_threshold.h"
//#include "common/tick_struct.h"
#include "nlohmann/json.hpp"

struct parse_detail {
    ///合约代码
    nlohmann::json to_json();

    string code;
    string trade_day;
    string begin_time;
    string end_time;
    ///交易所
    string exchange;
    string symbol;
    int is_domain;
    ///开始价格
    double open;
    ///最高价
    double high;
    ///最低价
    double low;
    int volume;
    int begin_volume;
    ///开始价格
    double close;
    double open_interest;
    double begin_open_interest;
    double money;
    int window;
    ///增加字段
    double dur_sec;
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
//    code_volume_threshold m_code_volume_threshold;
};

class CodePublishCheck {
public:
    explicit CodePublishCheck(int interval) : publish_interval(interval) {};

    inline bool check_and_update(const string &code) {
        auto it = m_last_pub_date.find(code);
        if (it == m_last_pub_date.end()) {
            m_last_pub_date.emplace(code, ec::Date());
            return false;
        }
        auto now = ec::Date();
        auto delta = now.diff(it->second);
        if (delta >= publish_interval) {
            m_last_pub_date[code] = now;
            return true;
        }
        return false;
    }

private:
    int publish_interval;
    unordered_map<string, ec::Date> m_last_pub_date;
};

/*class volume_parser {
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

    void static dump_to_db_batch(const shared_ptr<list<parse_detail>> detail_list);

    void fill_db_data(const parse_detail &detail);
    void new_parse_detail(const tick_detail_info &detail, int window,windows_cache &cache);

    void update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail);

    void fill_detail(const tick_detail_info &detail, parse_detail &p_detail);
    void add_pub_detail(nlohmann::json & data_list,int window,const nlohmann::json &data);

    void dump_volume_threshold_to_db();

private:
    unordered_map<int, windows_cache> windows_cache_map;
    unordered_map<string, string> end_time_map;
    unordered_map<string, string> begin_time_map;
    static unordered_set<string> domain_code_set;
    unordered_set<string> all_domain_code_set;
    shared_ptr<list<parse_detail>> parse_detail_db_cache;
    unordered_map<string, price_range> m_price_range_map;
    int m_batch_size;
    std::chrono::microseconds  m_tick_stamp_dur;
    CodePublishCheck m_publishCheck{3};
};*/


#endif //SIM_TRADER_SERVER_CSV_VOLUME_PARSER_H
