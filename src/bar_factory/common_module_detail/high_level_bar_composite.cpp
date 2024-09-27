//
// Created by xyd on 2024/8/2.
//

#include "high_level_bar_composite.h"
#include "utils/local_string.h"
#include "nlohmann/json.hpp"
#include "zmq_conn/zmq_adaptor.h"
#include "mongo_header.h"
#include "tick_common/TradeDate.h"
#include "InstrumentTradeConfig.h"
#include "Singleton.h"
#include "tick_common/mong_sync.h"

#define  VOLUME_BAR_DB "volume_bar_split_tick"

nlohmann::json OneMinuteBar::to_json(int window) {
    nlohmann::json j;
    j["code"] = code;
    j["trade_date"] = trade_day;
    j["begin_time"] = fmt::format("{}.{}", begin_time, begin_millisecond);
    j["end_time"] = fmt::format("{}.{}", end_time, end_millisecond);
    j["exchange"] = exchange;
    j["open"] = open;
    j["close"] = close;
    j["high"] = high;
    j["low"] = low;
    j["open_interest"] = open_interest;
    j["volume"] = volume;
    j["turnover"] = turnover;
    j["symbol"] = symbol;
    j["is_domain"] = is_domain;
    j["window"] = window;
    j["dur_sec"] = dur_sec;
    j["lift_volume"] = _lift_volume;
    j["hit_volume"] = _hit_volume;
    j["lift_OI_volume"] = _lift_OI_volume;
    j["hit_OI_volume"] = _hit_OI_volume;
    j["lift_open_OI"] = _lift_open_OI;
    j["lift_close_OI"] = _lift_close_OI;
    j["hit_open_OI"] = _hit_open_OI;
    j["hit_close_OI"] = _hit_close_OI;
    j["low_limit_price"] = low_limit_price;
    j["up_limit_price"] = up_limit_price;
    return j;
}

void high_level_bar_composite::dump_to_db(OneMinuteBar &bar, int window) {
    ENTER_FUNCTION;
    auto builder = bsoncxx::builder::stream::document{};
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    auto update_data_builder = bsoncxx::builder::stream::document{};
    auto date_begin_time = ec::Date(bar.begin_time, "%Y%m%d %H:%M:%S");
    std::chrono::milliseconds begin_time_value = std::chrono::milliseconds
            (date_begin_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l + bar.begin_millisecond);
    auto date_end_time = ec::Date(bar.end_time, "%Y%m%d %H:%M:%S");
    auto str_end_time = date_end_time.format("%H:%M:%S");
    auto code_str_end_time = InstrumentTradeConfig::GetEndTime(bar.code);
    auto code_str_begin_time = InstrumentTradeConfig::GetBeginTime(bar.code);
    if (str_end_time > code_str_end_time &&
        str_end_time < code_str_begin_time) {
        bar.end_time = TradeDate::get_minute_str(code_str_end_time);
        date_end_time = ec::Date(bar.end_time, "%Y%m%d %H:%M:%S");
    }
    std::chrono::milliseconds end_time_value = std::chrono::milliseconds
            (date_end_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l + bar.end_millisecond);
    auto insert_data = builder
            << "code" << bar.code
            << "trade_date" << trade_date
            << "begin_time" << bsoncxx::types::b_date(begin_time_value)
            << "end_time" << bsoncxx::types::b_date(end_time_value)
            << "exchange" << bar.exchange
            << "open" << local_string::Round(bar.open, 3)
            << "high" << local_string::Round(bar.high, 3)
            << "low" << local_string::Round(bar.low, 3)
            << "close" << local_string::Round(bar.close, 3)
            << "volume" << bar.volume
            << "openint" << bar.open_interest
            << "turnover" << bar.turnover
            << "window" << window
            << "symbol" << bar.symbol
            << "is_domain" << bar.is_domain
            << "dur_sec" << bar.dur_sec
            << "lift_volume" << bar._lift_volume
            << "hit_volume" << bar._hit_volume
            << "lift_OI_volume" << bar._lift_OI_volume
            << "hit_OI_volume" << bar._hit_OI_volume
            << "lift_open_OI" << bar._lift_open_OI
            << "lift_close_OI" << bar._lift_close_OI
            << "hit_open_OI" << bar._hit_open_OI
            << "hit_close_OI" << bar._hit_close_OI
            << bsoncxx::builder::stream::finalize;
    MongoSync::get()->insertOneSync(m_db_name, std::move(insert_data));
}

OneMinuteBar merge_bar(const std::list<OneMinuteBar> &bar_list) {
    auto minute_bar = *bar_list.begin();
    for (auto it = bar_list.begin(); it != bar_list.end(); it++) {
        if (it == bar_list.begin()) continue;
        minute_bar._hit_OI_volume += it->_hit_OI_volume;
        minute_bar._hit_close_OI += it->_hit_close_OI;
        minute_bar._hit_open_OI += it->_hit_open_OI;
        minute_bar._hit_volume += it->_hit_volume;
        minute_bar._lift_OI_volume += it->_lift_OI_volume;
        minute_bar._lift_close_OI += it->_lift_close_OI;
        minute_bar._lift_open_OI += it->_lift_open_OI;
        minute_bar._lift_volume += it->_lift_volume;
        minute_bar.close = it->close;
        minute_bar.high = std::max(minute_bar.high, it->high);
        minute_bar.low = std::min(minute_bar.low, it->low);
        minute_bar.volume += it->volume;
        minute_bar.turnover = it->turnover;
        minute_bar.dur_sec += it->dur_sec;
        minute_bar.end_time = it->end_time;
        minute_bar.end_millisecond = it->end_millisecond;
        minute_bar.open_interest += it->open_interest;
        minute_bar.up_limit_price = it->up_limit_price;
        minute_bar.low_limit_price = it->low_limit_price;
    }
    return minute_bar;
}

void high_level_bar_composite::on_one_minute_bar(const OneMinuteBar &bar) {
    if (local_string::EndWith(bar.code, "888") || local_string::EndWith(bar.code, "999"))
        return;
    if (bar.end_time.size() < 17 && bar.date_time.size() < 17) {
        return;
    }
    unordered_map<int, OneMinuteBar> pub_bar_list;
    pub_bar_list[1] = bar;
    auto iter = m_cache.find(bar.code);
    if (iter == m_cache.end()) {
        m_cache[bar.code] = std::unordered_map<int, std::list<OneMinuteBar>>();
        iter = m_cache.find(bar.code);
        for (auto &window: m_window_list) {
            iter->second[window] = std::list<OneMinuteBar>();
            iter->second[window].push_back(bar);
        }
    } else {
        auto end_time = InstrumentTradeConfig::GetEndTime(bar.code);
        auto night_end_time = InstrumentTradeConfig::GetNightEndTime(bar.code);
        auto bar_end_time = bar.end_time.substr(9, 8);
        for (auto &window: m_window_list) {
            iter->second[window].push_back(bar);
            if (iter->second[window].size() >= window || (bar_end_time == end_time
                                                          || bar_end_time == night_end_time)) {
                pub_bar_list[window] = merge_bar(iter->second[window]);
                iter->second[window].clear();
            }
        }
    }
    if (!pub_bar_list.empty()) {
        nlohmann::json pub_j;
        nlohmann::json pub_data;
        for (auto &[window, minute_bar]: pub_bar_list) {
            pub_data[to_string(window)] = minute_bar.to_json(window);
            dump_to_db(minute_bar, window);
        }
        pub_j["code"] = bar.code;
        pub_j["data"] = pub_data;
        PublisherContain::GetInstance().publish(m_topic_name, pub_j);
    }
}

bsoncxx::document::value BaseMinuteBar::to_bson(int window) const {
    auto date_begin_time = ec::Date(date_time, "%Y%m%d %H:%M:%S");
    std::chrono::milliseconds date_time_value = std::chrono::milliseconds
            (date_begin_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    auto builder = bsoncxx::builder::stream::document{};
    return builder
            << "code" << code
            << "trade_date" << trade_date
            << "datetime" << bsoncxx::types::b_date(date_time_value)
            << "exchange" << exchange
            << "open" << local_string::Round(open, 3)
            << "high" << local_string::Round(high, 3)
            << "low" << local_string::Round(low, 3)
            << "close" << local_string::Round(close, 3)
            << "volume" << volume
            << "openint" << open_interest
            << "turnover" << turnover
            << "window" << window
            << bsoncxx::builder::stream::finalize;
}

bsoncxx::document::value SpreedTimeBar::to_bson(int window) const {
    auto date_begin_time = ec::Date(date_time, "%Y%m%d %H:%M:%S");
    std::chrono::milliseconds date_time_value = std::chrono::milliseconds
            (date_begin_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    auto date_end_time = ec::Date(end_time, "%Y%m%d %H:%M:%S");
    std::chrono::milliseconds end_time_value = std::chrono::milliseconds
            (date_end_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    auto builder = bsoncxx::builder::stream::document{};
    return builder
            << "code" << code
            << "symbol" << symbol
            << "trading_day" << trade_date
            << "datetime" << bsoncxx::types::b_date(date_time_value)
            << "end_time" << bsoncxx::types::b_date(end_time_value)
            << "exchange" << exchange
            << "open_price" << local_string::Round(open, 3)
            << "high_price" << local_string::Round(high, 3)
            << "low_price" << local_string::Round(low, 3)
            << "close_price" << local_string::Round(close, 3)
            << "volume" << volume
            << "interval" << fmt::format("{}m", window)
            << "leg1_open" << local_string::Round(leg1_bar.open, 3)
            << "leg1_high" << local_string::Round(leg1_bar.high, 3)
            << "leg1_low" << local_string::Round(leg1_bar.low, 3)
            << "leg1_close" << local_string::Round(leg1_bar.close, 3)
            << "leg2_open" << local_string::Round(leg2_bar.open, 3)
            << "leg2_high" << local_string::Round(leg2_bar.high, 3)
            << "leg2_low" << local_string::Round(leg2_bar.low, 3)
            << "leg2_close" << local_string::Round(leg2_bar.close, 3)
            << "leg1_open_interest" << leg1_bar.open_interest
            << "leg2_open_interest" << leg2_bar.open_interest
            << "leg1_money" << leg1_bar.turnover
            << "leg2_money" << leg2_bar.turnover
            << "leg1_volume" << leg1_bar.volume
            << "leg2_volume" << leg2_bar.volume
            << "leg1_exchange" << leg1_bar.exchange
            << "leg2_exchange" << leg2_bar.exchange
            << "leg1_code" << leg1_bar.code
            << "leg2_code" << leg2_bar.code
            << "ask_high" << local_string::Round(ask_bar.high, 3)
            << "ask_low" << local_string::Round(ask_bar.low, 3)
            << "ask_open" << local_string::Round(ask_bar.open, 3)
            << "ask_close" << local_string::Round(ask_bar.close, 3)
            << "bid_high" << local_string::Round(bid_bar.high, 3)
            << "bid_low" << local_string::Round(bid_bar.low, 3)
            << "bid_open" << local_string::Round(bid_bar.open, 3)
            << "bid_close" << local_string::Round(bid_bar.close, 3)
            << bsoncxx::builder::stream::finalize;

/*            if(window == 1 && trade_date.substr(0, 4) >= "2024"){
                auto temp = bson_doc <<"tick_detail" << bsoncxx::builder::stream::open_array;
                for(auto &tick_detail:*tick_array){
                    temp << bsoncxx::builder::stream::open_document
                    << "leg1_ask_price" << tick_detail.leg1_ask_price
                    << "leg1_bid_price" << tick_detail.leg1_bid_price
                    << "leg1_last_price" << tick_detail.leg1_last_price
                    << "leg2_ask_price" << tick_detail.leg2_ask_price
                    << "leg2_bid_price" << tick_detail.leg2_bid_price
                    << "leg2_last_price" << tick_detail.leg2_last_price
                    << bsoncxx::builder::stream::close_document;
                }
                temp << bsoncxx::builder::stream::close_array;
            }*/
}
