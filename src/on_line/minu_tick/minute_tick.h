//
// Created by admin、 on 2022/12/21.
//

#ifndef JSQPY_MinuteTick_H
#define JSQPY_MinuteTick_H


#include <utility>
#include "common_header.h"
#include "date_time/date.h"

class t_k_min;

struct tick_detail {
    string day;
    int time;
    ///合约代码
    string code;
    ///交易所
    string exchange;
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
    string date_time;
    string cur_minute;
    ec::Date db_date;
};

class MinuteTick {
public:
    void Init();


    ///补充上一分钟未下发行情的合约行情
    void process_last_tick(const ec::Date &tick_date,const string& cur_tick_time);

    void fillTick(tick_detail &detail, const ec::Date &tick_date, CThostFtdcDepthMarketDataField *pDepthMarketData);

/*
    bool check_un_effect_time(CThostFtdcDepthMarketDataField *pDepthMarketData);
*/

    void fill_db_data(tick_detail &detail, shared_ptr<list<t_k_min>> &db_date_list);

    void on_tick(CThostFtdcDepthMarketDataField *pDepthMarketData);

    void load_last_close_tick(const string& trade_date,const string & last_trade_date);

    static void dump_to_db(tick_detail &db_data);

    static void dump_to_db_batch(shared_ptr<list<t_k_min>> &db_date_list);

    static void clear_bak_date();

private:
    unordered_map<string, tick_detail> tick_map;
    ///上一次补的时间
    ec::Date last_tick_fill_date;
    string last_minute_time{0};
    std::mutex m_lock;
};

#endif //JSQPY_MinuteTick_H
