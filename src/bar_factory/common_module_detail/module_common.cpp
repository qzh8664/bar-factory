//
// Created by xyd on 2024/6/18.
//
#include "module_common.h"
#include "tick_common/TradeDate.h"
#include "tick_common/tick_struct.h"
#include "utils/InstrumentTradeConfig.h"

string get_tick_cur_time(const tick_detail_info &detail) {
    if (detail.update_time >= "20:59:00" && detail.update_time < "21:00:00") {
        return "21:00:00";
    } else if (detail.update_time >= "08:59:00" && detail.update_time < "09:00:00") {
        return "09:00:00";
    } else if (detail.update_time >= "09:29:00" && detail.update_time < "09:30:00"
               && (detail.exchange) == "CFFEX") {
        return "09:30:00";
    } else {
        return detail.update_time;
    }
}

nlohmann::json BarBaseDetail::to_tac_json() const {
    nlohmann::json j;
    j["code"] = code;
    if (date_time.size() == 17) {
        j["time"] = ec::Date(date_time, "%Y%m%d %H:%M:%S").stamp();
    }
    j["open"] = open;
    j["close"] = close;
    j["high"] = high;
    j["low"] = low;
    j["volume"] = last_volume - volume;
    j["window"] = _window;
    return j;
}

nlohmann::json BarBaseDetail::to_json() const {
    nlohmann::json j;
    j["code"] = code;
    j["trade_date"] = trade_day;
    j["exchange"] = exchange;
    j["datetime"] = date_time;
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
    j.update(ext_detail.to_json());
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
    j["begin_time"] = date_time;
    j["end_time"] = end_time;
    j["dur_sec"] = dur_sec;
    return j;
}

void BarBaseDetail::update(const tick_detail_info &detail, bool is_update_price) {
    ENTER_FUNCTION;
    low = detail.last_price > low ? low : detail.last_price;
    high = detail.last_price > high ? detail.last_price : high;
    close = detail.last_price;
    last_volume = detail.volume;
    last_open_interest = detail.open_interest;
    last_money = detail.money;
    EXIT_FUNCTION;
}

void BarBaseDetail::update(const BarBaseDetail &detail) {
    ENTER_FUNCTION;
    low = detail.low > low ? low : detail.low;
    high = detail.high > high ? detail.high : high;
    close = detail.close;
    EXIT_FUNCTION;
}

void BarBaseDetail::fill(const tick_detail_info &detail) {
    ENTER_FUNCTION;
    code = detail.code;
    trade_day = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    volume = detail.volume;
    low = detail.last_price;
    high = detail.last_price;
    volume = detail.volume;
    money = detail.money;
    open = detail.last_price;
    exchange = detail.exchange;
    open_interest = detail.open_interest;
    up_limit_price = detail.UpperLimitPrice;
    low_limit_price = detail.LowerLimitPrice;
    last_volume = detail.volume;
    last_open_interest = detail.open_interest;
    last_money = detail.money;
    symbol = local_string::get_brief_code(detail.code);
    date_time = TradeDate::get_minute_str(get_tick_cur_time(detail));
//    transform(symbol.begin(), symbol.end(), symbol.begin(), ::toupper);
    m_code_config = InstrumentTradeConfig::GetConfig(code);
    EXIT_FUNCTION;
}

void BarBaseDetail::final_update(const tick_detail_info &detail) {
    volume = detail.volume - volume;
    open_interest = detail.open_interest - open_interest;
    money = detail.money - money;
}

void BarWithExtentDetail::update(const tick_detail_info &detail, bool is_update_price) {
    BarBaseDetail::update(detail, is_update_price);
    delta.fit(detail.code, detail.money, detail.volume, detail.open_interest, detail.ask_price,
              detail.bid_price, detail.update_time, is_update_price);
}

void BarWithExtentDetail::fill(const tick_detail_info &detail) {
    BarBaseDetail::fill(detail);
    delta.fit(detail.code, detail.money, detail.volume, detail.open_interest, detail.ask_price,
              detail.bid_price, detail.update_time);
}

void BarWithExtentDetail::final_update(const tick_detail_info &detail) {
    BarBaseDetail::final_update(detail);
    ext_detail = delta;
    delta.reset_delta();

}

void BarWithExtentDetail::some_thing(const string &update_time) {
    BarBaseDetail::some_thing(update_time);
    if (_window == 1) {
        ext_detail = delta;
    } else {
        ext_detail += delta;
    };
}

void NotMinBarDetail::final_update(const tick_detail_info &detail) {
    BarWithExtentDetail::final_update(detail);
    end_time = TradeDate::get_minute_str(get_tick_cur_time(detail));
    dur_sec = InstrumentTradeConfig::get_trade_time_dur_second(code,
                                                               date_time.substr(9),
                                                               end_time.substr(9));
}

void NotMinBarDetail::some_thing(const string &update_time) {
    BarWithExtentDetail::some_thing(update_time);
    dur_sec = InstrumentTradeConfig::get_trade_time_dur_second(code,
                                                               date_time.substr(9),
                                                               update_time);
}

void NotMinBarDetail::fill(const tick_detail_info &detail) {
    BarWithExtentDetail::fill(detail);
    end_time = TradeDate::get_minute_str(get_tick_cur_time(detail));
}


void MinBarDetail::fill(const tick_detail_info &detail) {
    BarWithExtentDetail::fill(detail);
    cur_min = get_tick_cur_time(detail).substr(0, 5);
}

void MinBarDetail::final_update(const tick_detail_info &detail) {
    BarWithExtentDetail::final_update(detail);
    cur_min = detail.update_time.substr(0, 5);
}

void MinBarDetail::some_thing(const string &update_time) {
    BarWithExtentDetail::some_thing(update_time);
}
