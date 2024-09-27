//
// Created by PC000 on 2021/8/16.
//

#include "TradeDate.h"
#include "spdlog/spdlog.h"
#include "global_content.h"
#include "mongo_header.h"

unordered_set<ec::Date> TradeDate::trade_date_set = {};
bool TradeDate::m_IsFirstDay = false;
bool TradeDate::m_IsLastDay = false;
ec::Date TradeDate::m_trade_date;
string TradeDate::m_action_day = {};;
string TradeDate::m_monring_day = {};;

bool TradeDate::IsFirstDay() {
    return m_IsFirstDay;
}
string TradeDate::get_minute_str(const string &tick_minute) {
    if (tick_minute > "20:00:00") {
        return fmt::format("{} {}",
                           TradeDate::getLastTradeDate().format("%Y%m%d"), tick_minute);
    } else if (tick_minute < "05:00:00") {
        return fmt::format("{} {}", TradeDate::GetMonringDay(), tick_minute);
    } else {
        return fmt::format("{} {}",
                           TradeDate::getTradeDate().format("%Y%m%d"), tick_minute);
    }
}
bool TradeDate::InitIsFirstDay() {
    ENTER_FUNCTION;
    m_IsFirstDay = false;
    int day_count = 0;
    ec::Date Trade = getTradeDate();
    Trade.add(-1, ec::Duration::Day);
    SPDLOG_INFO("IsFirstDay :{}", Trade.format());
    while (trade_date_set.count(Trade) == 0) {
        Trade.add(-1, ec::Duration::Day);
        day_count++;
    }
    if (day_count != 2 && day_count != 0) {
        m_IsFirstDay = true;
    }
    SPDLOG_INFO("IsFirstDay :{}", m_IsFirstDay);
    day_count = 0;
    Trade = getTradeDate();
    Trade.add(1, ec::Duration::Day);
    while (trade_date_set.count(Trade) == 0) {
        Trade.add(1, ec::Duration::Day);
        day_count++;
    }
    if (day_count != 2 && day_count != 0) {
        m_IsLastDay = true;
    }
    SPDLOG_INFO("set m_IsFirstDay:{} m_IsLastDay:{}", m_IsFirstDay, m_IsLastDay);
    EXIT_FUNCTION;
    return m_IsFirstDay;
}

ec::Date TradeDate::getLastTradeDate() {
    ENTER_FUNCTION;
    ec::Date Trade = getTradeDate();
    Trade.add(-1, ec::Duration::Day);
    while (trade_date_set.count(Trade) == 0) {
        Trade.add(-1, ec::Duration::Day);
    }
    EXIT_FUNCTION;
    return Trade;
}
ec::Date TradeDate::getLastNTradeDate(int n) {
    ec::Date Trade = getTradeDate();
    while (n-- > 0) {
        Trade.add(-1, ec::Duration::Day);
        while (trade_date_set.count(Trade) == 0) {
            Trade.add(-1, ec::Duration::Day);
        }
    }
    EXIT_FUNCTION;
    return Trade;
}
ec::Date TradeDate::getNextTradeDate() {
    ENTER_FUNCTION;
    ec::Date Trade = getTradeDate();
    Trade.add(1, ec::Duration::Day);
    while (trade_date_set.count(Trade) == 0) {
        Trade.add(1, ec::Duration::Day);
    }
    SPDLOG_INFO("get next trade date :{}", Trade.format(DEFAULT_DATE_FORMAT));
    EXIT_FUNCTION;
    return Trade;
}

ec::Date TradeDate::getNextTradeDate(ec::Date &trade_date) {
    ENTER_FUNCTION;
    trade_date.add(1, ec::Duration::Day);
    while (trade_date_set.count(trade_date) == 0) {
        trade_date.add(1, ec::Duration::Day);
    }
    SPDLOG_INFO("get next trade date :{}", trade_date.format(DEFAULT_DATE_FORMAT));
    EXIT_FUNCTION;
    return trade_date;
}

ec::Date TradeDate::getTradeDate() {
    return m_trade_date;
}

bool TradeDate::isHolidays() {
//    ENTER_FUNCTION;
    bool isHolidays;
    ec::Date CurDate;
    auto hour = CurDate.hour();
    if (hour < 3 && !m_IsLastDay) {
        CurDate.add(-1, ec::Duration::Day);
    }
    CurDate.setHour(0);
    CurDate.setMinute(0);
    CurDate.setSecond(0);
    isHolidays = trade_date_set.count(CurDate) == 0;
//    EXIT_FUNCTION;
    return isHolidays || (hour > 20 && m_IsLastDay);
}

void TradeDate::init() {
    ENTER_FUNCTION_INFO;
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database("share_db")
            .collection("basic_info");
    auto cond_data = bsoncxx::builder::stream::document{}
            << "table" << "trading_calendar"
            << finalize;
    auto result = collection.find_one(cond_data.view());
    if (result->view().empty()) {
        SPDLOG_ERROR("init TradeDate error ,no date in basic_info.trading_calendar");
        return;
    }
    bsoncxx::document::element ele = result->view()["data"];
    if (ele.type() != bsoncxx::type::k_array) {
        SPDLOG_ERROR("init TradeDate error ,get data type error :{} ,not k_array", ele.type());
        return;
    }
    auto array = ele.get_array();
    ///过滤无用交易日
    trade_date_set.clear();
    for (auto it : array.value) {
        auto trade = it.get_string().value.to_string();
        int year = stoi(string(trade.begin(), trade.begin() + 4));
        int month = stoi(string(trade.begin() + 4, trade.begin() + 6));
        int day = stoi(string(trade.begin() + 6, trade.begin() + 8));
        trade_date_set.insert(ec::Date(year, month, day));
    }
    SPDLOG_INFO("get trade_date_set size :{}", trade_date_set.size());
    InitIsFirstDay();
    EXIT_FUNCTION_INFO;
}
bool TradeDate::isHolidays(const string &trade_day) {
    string default_fmt = "%Y-%m-%d";
    if(trade_day.length() == 8)
        default_fmt = "%Y%m%d";
    ec::Date CurDate(trade_day, default_fmt.c_str());
    CurDate.setHour(0);
    CurDate.setMinute(0);
    CurDate.setSecond(0);
    return trade_date_set.count(CurDate) == 0;

}