//
// Created by admin、 on 2023/8/22.
//

#ifndef SIM_TRADER_SERVER_TRUNC_MINUTE_BAR_H
#define SIM_TRADER_SERVER_TRUNC_MINUTE_BAR_H

#include <list>
#include <unordered_map>
#include <utility>
#include "utils/date.h"
#include "tick_common/tick_struct.h"
#include "common_module_detail/CodePublishCheck.h"

/*struct TruncMinuteTickDetail {
    nlohmann::json to_json(const int ahead_of_time);

    std::string day;
    std::string act_day;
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
    int begin_volume;
    int last_volume;
    ///开始价格
    double close;
    int64_t open_interest;
    int64_t money;
    std::string date_time;
    std::string cur_minute;
    int window;
    bool is_init;
};*/
class trunc_minute_bar {
public:
    struct LastBar {
        string trade_date;
        double money;
        double close;
        int64 open_interest;
        string time;
    };

    //加载上一个bar
    void load_the_last_minute_bar();

    void struct_minute_kline();

    void Init();

    void process_min_bar(const string &tick_minute);

    void struct_minute_bar_map();

    void on_tick(tick_detail_info &pDepthMarketData);

    void static dump_to_db_batch(TruncMinuteTickDetail &bar_list_ptr);

    inline void session_end(const string &end_minute) {};

    inline void trade_ahead_end(const string &end_minute) {};
private:
    bool check_out_time(const tick_detail_info &detail);
    void dump_all_to_db();
    bool is_minute_time(const string &code, const string &tick_minute);
    void fill_the_begin_end_time(const string &update_time, TruncMinuteTickDetail &detail);

    std::unordered_map<int, std::unordered_map<std::string, TruncMinuteTickDetail>> minute_bar_map;
    std::unordered_map<std::string, LastBar> last_bar_map;
    std::mutex m_lock;
    std::unordered_map<string, std::unordered_set<string>> minute_time_set;
    string last_dump_time;
    std::list<int> cycle_list = {1,5, 10, 15, 30, 45, 60};
    unordered_map<int, unordered_map<string, TruncMinuteTickDetail>> last_minute_bar_cache;
    map<int, nlohmann::json> cycle_minute_bar_data;
    string m_trade_date;
    int m_trunc_minute_ahead_of_time_second;
    int m_end_time_ahead_of_time_second;
    CodePublishCheck m_publishCheck{3};
};


#endif //SIM_TRADER_SERVER_TRUNC_MINUTE_BAR_H
