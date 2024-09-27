//
// Created by PC000 on 2021/8/16.
//

#ifndef JSQPY_TRADEDATE_H
#define JSQPY_TRADEDATE_H
#include "common_header.h"
#include <unordered_set>
#include "date.h"
using std::unordered_set;
struct TradeDate {
    static ec::Date getLastTradeDate();
    static ec::Date getNextTradeDate();
    static ec::Date getNextTradeDate( ec::Date &trade_date );
    static ec::Date getTradeDate();
    static ec::Date getLastNTradeDate(int n);
    static string get_minute_str(const string &tick_minute);
    ///判断是否为节假日后第一天
    static bool IsFirstDay();
    static bool InitIsFirstDay();
    ///是否为节假日
    static bool isHolidays();
    static bool isHolidays(const string&);
    static void init();
    static unordered_set<ec::Date> trade_date_set;
    static bool m_IsFirstDay;
    static bool m_IsLastDay;
    inline static void SetActionDay(const string &trade_date) {
        m_action_day = trade_date;
    };

    inline static const string &GetActionDay() {
        return m_action_day;
    };

    inline static void SetMonringDay(const string &trade_date) {
        m_monring_day = trade_date;
    };

    inline static const string &GetMonringDay() {
        return m_monring_day;
    };

    inline static void SetTradeDate(const string &trade_date){
        m_trade_date = ec::Date(trade_date,"%Y%m%d");
        m_trade_date.zeroSet(ec::Duration::Day);
        SPDLOG_INFO("SetTradeDate  :{}", m_trade_date.format());
    };
    static ec::Date m_trade_date;
    static string m_action_day;
    static string m_monring_day;
};


#endif //JSQPY_TRADEDATE_H
