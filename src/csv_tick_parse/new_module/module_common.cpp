//
// Created by xyd on 2024/6/18.
//
#include "module_common.h"
#include "common/TradeDate.h"
#include <common/tick_struct.h>
#include <utils/InstrumentTradeConfig.h>

string get_tick_cur_time(const tick_detail_info &detail) {
    if (detail.update_time >= "20:59:00" && detail.update_time < "21:00:00") {
        return "21:00:00";
    } else if (detail.update_time >= "08:59:00" && detail.update_time < "09:00:00") {
        return "09:00:00";
    } else if (detail.update_time >= "09:29:00" && detail.update_time < "09:30:00" && (*detail.code.begin()) == 'I') {
        return "09:30:00";
    } else {
        return detail.update_time;
    }
}

nlohmann::json BarBaseDetail::to_json() const {
    nlohmann::json j;
    j["code"] = code;
    j["trade_date"] = trade_day;
    j["exchange"] = exchange;
    j["open"] = open;
    j["close"] = close;
    j["high"] = high;
    j["low"] = low;
    j["open_interest"] = open_interest;
    j["volume"] = volume;
    j["turnover"] = money;
    j["symbol"] = symbol;
    j["is_domain"] = is_domain;
    j["low_limit_price"] = low_limit_price;
    j["up_limit_price"] = up_limit_price;
    j["window"] = _window;
    return j;
}

nlohmann::json BarWithExtentDetail::to_json() const {
    nlohmann::json j = BarBaseDetail::to_json();
    j["up_detail"] = up_detail.to_json();
    j["down_detail"] = down_detail.to_json();

    return j;
}

nlohmann::json MinBarDetail::to_json() const {
    nlohmann::json j = BarWithExtentDetail::to_json();
    auto ec_time = ec::Date(date_time, "%Y%m%d %H:%M:%S");
    std::chrono::milliseconds time_value = std::chrono::milliseconds
            (ec_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    j["datetime"] = time_value.count();
    return j;
}

nlohmann::json NotMinBarDetail::to_json() const {
    nlohmann::json j = BarWithExtentDetail::to_json();
    j["begin_time"] = begin_time;
    j["end_time"] = end_time;
    j["dur_sec"] = dur_sec;
    return j;
}

void BarBaseDetail::update(const tick_detail_info &detail) {
    ENTER_FUNCTION;
    low = detail.last_price > low ? low : detail.last_price;
    high = detail.last_price > high ? detail.last_price : high;
    close = detail.last_price;
    EXIT_FUNCTION;
}

void BarBaseDetail::fill(const tick_detail_info &detail) {
    ENTER_FUNCTION;
    code = detail.code;
    trade_day = detail.trade_day;
    volume = detail.volume;
    low = detail.last_price;
    high = detail.last_price;
    volume = detail.volume;
    open = detail.last_price;
    exchange = detail.exchange;
    open_interest = detail.open_interest;
/*    up_limit_price = detail.UpperLimitPrice;
    low_limit_price = detail.LowerLimitPrice;*/
    symbol = local_string::get_brief_code(detail.code);
    transform(symbol.begin(), symbol.end(), symbol.begin(), ::toupper);
    EXIT_FUNCTION;
}

void BarBaseDetail::final_update(const tick_detail_info &detail) {
    volume = detail.volume - volume;
    open_interest = detail.open_interest - open_interest;
}

void BarWithExtentDetail::update(const tick_detail_info &detail) {
    BarBaseDetail::update(detail);
    delta.fit(detail.code, detail.money, detail.volume, detail.open_interest, detail.ask_price,
              detail.bid_price, detail.update_time,true);
}

void BarWithExtentDetail::fill(const tick_detail_info &detail) {
    BarBaseDetail::fill(detail);
    delta.fit(detail.code, detail.money, detail.volume, detail.open_interest, detail.ask_price,
              detail.bid_price, detail.update_time,true);
}

void BarWithExtentDetail::final_update(const tick_detail_info &detail) {
    BarBaseDetail::final_update(detail);
    up_detail = delta.range_up_change;
    down_detail = delta.range_down_change;
    delta.reset_delta();

}

void BarWithExtentDetail::some_thing(const string &update_time) {
    BarBaseDetail::some_thing(update_time);
    up_detail = delta.range_up_change;
    down_detail = delta.range_down_change;
}

void NotMinBarDetail::final_update(const tick_detail_info &detail) {
    BarWithExtentDetail::final_update(detail);
    end_time = TradeDate::get_minute_str(get_tick_cur_time(detail));
    dur_sec = InstrumentTradeConfig::get_trade_time_dur_second(code,
                                                               begin_time.substr(9),
                                                               end_time.substr(9));
}

void NotMinBarDetail::some_thing(const string &update_time) {
    BarWithExtentDetail::some_thing(update_time);
    dur_sec = InstrumentTradeConfig::get_trade_time_dur_second(code,
                                                               begin_time.substr(9),
                                                               update_time);
}

void NotMinBarDetail::fill(const tick_detail_info &detail) {
    BarWithExtentDetail::fill(detail);
    begin_time = TradeDate::get_minute_str(get_tick_cur_time(detail));
}


void MinBarDetail::fill(const tick_detail_info &detail) {
    BarWithExtentDetail::fill(detail);
    cur_min = get_tick_cur_time(detail).substr(0, 5);
}

void MinBarDetail::final_update(const tick_detail_info &detail) {
    BarWithExtentDetail::final_update(detail);
    date_time = TradeDate::get_minute_str(get_tick_cur_time(detail));
}
void MinBarDetail::some_thing(const string &update_time) {
    BarWithExtentDetail::some_thing(update_time);
    date_time = TradeDate::get_minute_str(update_time);
}
