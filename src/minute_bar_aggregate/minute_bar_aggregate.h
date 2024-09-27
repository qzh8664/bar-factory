//
// Created by admin、 on 2023/5/9.
//

#ifndef SIM_TRADER_SERVER_MINUTE_BAR_AGGREGATE_H
#define SIM_TRADER_SERVER_MINUTE_BAR_AGGREGATE_H

#include "common_header.h"
#include <fstream>
#include <set>

struct MinuteBar {
    int cycle;
    string code;
    int64_t date;
    string trade_date;
    std::chrono::milliseconds date_time;
    double open;
    double close;
    double high;
    double low;
    int64_t open_int;
    int64_t volume;
    int64_t time;
    int64_t money;
};

class minute_bar_aggregate {
public:
    void load_minute_bar(const string &trade_date);

    void delete_db_date(const string &trade_date);

    void init();

private:
    void dump_to_db_batch();

    void dump_to_db(int cycle, const MinuteBar &minute_bar);

    void dump_to_file(int cycle, const MinuteBar &minute_bar);

    void switch_day(const string &trade_date);

    void process_minute_bar(const MinuteBar &minute_bar);

    static std::set<int> &get_cycle_time_set(const string &code, int cycle);

    std::list<int> cycle_list = {5, 10, 15, 30, 60, 120};
    unordered_map<int, MinuteBar> last_minute_bar_cache;
    unordered_map<int, std::ofstream> fd_map;
    string base_dir;
    list<MinuteBar> m_bar_data_list;
};


#endif //SIM_TRADER_SERVER_MINUTE_BAR_AGGREGATE_H
