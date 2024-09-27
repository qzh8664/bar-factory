//
// Created by admin、 on 2023/1/9.
//

#ifndef JSQPY_MINUTE_BAR_IMPORT_H
#define JSQPY_MINUTE_BAR_IMPORT_H

#include <list>
#include <unordered_map>
#include <utility>
#include <utils/date.h>
#include "tick_csv.h"

struct t_k_min;
struct minute_tick_detail {
    std::string day;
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
    ///开始价格
    double close;
    int64_t open_interest;
    double SettlementPrice;
    int64_t money;
    std::string date_time;
    std::string cur_minute;
    ec::Date db_date;
};


#endif //JSQPY_MINUTE_BAR_IMPORT_H
