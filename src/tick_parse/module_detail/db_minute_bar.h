//
// Created by admin、 on 2023/1/9.
//

#ifndef DB_MINUTE_BAR_IMPORT_H
#define DB_MINUTE_BAR_IMPORT_H

#include <list>
#include <unordered_map>
#include <utility>
#include <utils/date.h>
#include <tick_parse/common/tick_struct.h>
#include <nlohmann/json.hpp>
#include "common_header.h"

struct t_k_min;

struct minute_tick_detail {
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
    double money;
    double begin_money;
    double last_money;
    std::string date_time;
    std::string cur_minute;
    ec::Date db_date;
};

class DbMinuteBar {
    struct LastBar {
        string trade_date;
        double money;
        double close;
        int64 open_interest;
        string time;
    };
public:
    explicit DbMinuteBar() = default;

    //加载上一个bar
    void load_the_last_minute_bar();

    void Init();

    void process_last_tick(minute_tick_detail &detail, const tick_detail_info &pDepthMarketData);

    void
    fillTick(minute_tick_detail &detail, const tick_detail_info &pDepthMarketData);

    void UpdateTickForReplace(minute_tick_detail &detail,
                              const tick_detail_info &pDepthMarketData);

    void on_tick( tick_detail_info &pDepthMarketData);

    static void dump_to_db(minute_tick_detail db_data);
    void insert_dump_to_db(minute_tick_detail &db_data);
    void struct_minute_kline();

    void dump_to_db_batch(std::shared_ptr<std::list<minute_tick_detail>> &db_date_list);

    void session_end(const string &end_minute);
    inline void trade_ahead_end(const string &end_minute){};
    ///分钟结束,补充数据
    void minute_end();

    string get_minute_str(const string &tick_minute);

    void
    UpdateTick(minute_tick_detail &detail, const tick_detail_info &pDepthMarketData);

private:
    std::unordered_map<std::string, minute_tick_detail> tick_map;
    std::unordered_map<std::string, LastBar> last_bar_map;
    ///上一次补的时间
    ec::Date *last_tick_time{nullptr};
    std::string last_minute_time{};
    bool reload_flag{false};
    int m_batch_size{};
    std::mutex m_lock;
    std::mutex m_db_lock;
    std::unordered_map<string, std::unordered_set<string>> minute_time_set;
};

#endif //JSQPY_MINUTE_BAR_IMPORT_H
