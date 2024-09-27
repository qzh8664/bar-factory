//
// Created by admin、 on 2024/2/28.
//

#ifndef SIM_TRADER_SERVER_FACTOR_CALC_H
#define SIM_TRADER_SERVER_FACTOR_CALC_H

#include "common_header.h"

#define MAX_BAR_COUNT  2000
#define MIN_BAR_COUNT  300
struct parse_detail;

class bar_contain {
public:
    void update(const parse_detail &detail);

    void reset_contain();

    void calc_all_factor();
    int cur_index;
public:
    double open[MAX_BAR_COUNT];
    double high[MAX_BAR_COUNT];
    double low[MAX_BAR_COUNT];
    double close[MAX_BAR_COUNT];
    double volume[MAX_BAR_COUNT];
    double lift_open_oi[MAX_BAR_COUNT];
    double lift_close_oi[MAX_BAR_COUNT];
    double hit_open_oi[MAX_BAR_COUNT];
    double hit_close_oi[MAX_BAR_COUNT];
    double dur_sec[MAX_BAR_COUNT];
    double open_interest[MAX_BAR_COUNT];
    double hit_volume[MAX_BAR_COUNT];
    double lift_volume[MAX_BAR_COUNT];
    double hit_oi_volume[MAX_BAR_COUNT];
    double lift_oi_volume[MAX_BAR_COUNT];
};

class factor_calc {
public:
    void init();

    void on_bar(const parse_detail &detail);

private:

    std::unordered_map<string, std::unordered_map<int, bar_contain>> m_code_bar_contain;
};


#endif //SIM_TRADER_SERVER_FACTOR_CALC_H
