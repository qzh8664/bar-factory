//
// Created by xyd on 2024/6/12.
//

#ifndef SIM_TRADER_SERVER_MIN_BAR_H
#define SIM_TRADER_SERVER_MIN_BAR_H
#include "common_header.h"
#include "csv_tick_parse/common/tick_struct.h"
#include "utils/tech.h"
#include "csv_tick_parse/module_detail/code_volume_threshold.h"
#include <iostream>
#include <fstream>


struct min_tick_detail {
    nlohmann::json to_json();

    std::string day;
    std::string act_day;
    int time;
    ///合约代码
    std::string code;
    ///交易所
    std::string exchange;
    ///开始价格
    double open;
    ///最高价
    double high;
    ///最低价
    double low;
    ///开始数量
    int volume;
    int begin_volume;
    int last_volume;
    ///开始价格
    double close;
    int64_t open_interest;
    double SettlementPrice;
    int64_t money;
    int64_t begin_money;
    int64_t last_money;
    std::string date_time;
    std::string cur_minute;
    ec::Date db_date;
    double last_ask_price;
    double last_bid_price;
    int up_count{0};
    int down_count{0};
    double _lift_volume{};
    double _hit_volume{};
    double _lift_OI_volume{};
    double _hit_OI_volume{};
    double _lift_open_OI{};
    double _hit_open_OI{};
    double _lift_close_OI{};
    double _hit_close_OI{};
    range_delta range;
};

class MinBar{
    struct LastBar {
        string trade_date;
        double money;
        double close;
        int64 open_interest;
        string time;
    };
public:
    explicit MinBar() {}

    //加载上一个bar
    void load_the_last_minute_bar();

    void struct_minute_kline();

    void fill_the_last_bar(min_tick_detail &tick_info);

    void Init();

    void process_last_tick(min_tick_detail &detail, const tick_detail_info &pDepthMarketData);

    void
    fillTick(min_tick_detail *detail, const tick_detail_info &pDepthMarketData);

    void UpdateTickForReplace(min_tick_detail *detail,
                              const tick_detail_info &pDepthMarketData);

    void on_tick(tick_detail_info &pDepthMarketData);

    void dump_kline_to_db();

    void dump_to_db(min_tick_detail &db_data);

    void dump_to_db_batch();

    void session_end(const string &end_minute);

    ///分钟结束,补充数据
    void minute_end(const string &action_day, const string &time_minute);

    string get_minute_str(const string &tick_minute);

    void
    UpdateTick(min_tick_detail *detail, const tick_detail_info &pDepthMarketData);

private:
    void calc_new_field(min_tick_detail &detail);
    void load_the_last_domain_code();

    std::unordered_map<std::string, min_tick_detail> tick_map;
    std::unordered_map<std::string, LastBar> last_bar_map;
    ///上一次补的时间
    ec::Date *last_tick_time{nullptr};
    std::string last_minute_time{};
    bool reload_flag{false};
    int m_batch_size;
    std::mutex m_lock;
    std::unordered_set<std::string> time_set;
    std::mutex m_db_lock;
    std::unordered_map<string, std::unordered_map<std::string, min_tick_detail *>> minute_kline_map;
    std::unordered_map<string, std::list<min_tick_detail>> minute_kline_array;
    list<min_tick_detail> db_date_list;
    std::unordered_set<string> domain_code_set;
};


#endif //SIM_TRADER_SERVER_MIN_BAR_H
