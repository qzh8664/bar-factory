//
// Created by xyd on 2024/8/2.
//

#ifndef SIM_TRADER_SERVER_HIGH_LEVEL_BAR_COMPOSITE_H
#define SIM_TRADER_SERVER_HIGH_LEVEL_BAR_COMPOSITE_H

#include "common_header.h"
#include "nlohmann/json.hpp"
#include "InstrumentTradeConfig.h"
#include "local_string.h"
#include "tick_common/spreed_struct.h"

struct OneMinuteBar {
    nlohmann::json to_json(int window);

    string code;
    string trade_day;
    string date_time;
    string begin_time;
    string end_time;
    ///交易所
    string exchange;
    string symbol;
    int is_domain;
    ///开始价格
    double open{};
    ///最高价
    double high{};
    ///最低价
    double low{};
    int volume{};
    ///开始价格
    double close{};
    int64_t open_interest{};
    double turnover{};
    ///增加字段
    int64 dur_sec;
    double _lift_volume{};
    double _hit_volume{};
    double _lift_OI_volume{};
    double _hit_OI_volume{};
    double _lift_open_OI{};
    double _hit_open_OI{};
    double _lift_close_OI{};
    double _hit_close_OI{};
    double up_limit_price{};
    double low_limit_price{};
    int begin_millisecond{};
    int end_millisecond{};
};

class high_level_bar_composite {
public:
    void dump_to_db(OneMinuteBar &bar, int window);

    void Init(const std::vector<int> &window_list) {
        m_window_list = window_list;
    }

    inline void set_window_list(const std::vector<int> &window_list) {
        for (auto &window: window_list) {
            if (window == 1) continue;
            m_window_list.push_back(window);
        }
    }

    void on_one_minute_bar(const OneMinuteBar &bar);

    void set_db_name(const string &db_name) {
        m_db_name = db_name;
    }

    void set_topic_name(const string &topic_name) {
        m_topic_name = topic_name;
    }

private:
    std::vector<int> m_window_list;
    string m_topic_name = "high_level_bar_composite";
    string m_db_name = "high_level_bar_composite";
    std::unordered_map<std::string, std::unordered_map<int, std::list<OneMinuteBar>>> m_cache;
};

class BaseMinuteBar {
public:
    [[nodiscard]] bsoncxx::document::value to_bson(int window) const;

    void merge_into_bar(BaseMinuteBar &bar) const {
        bar.close = close;
        bar.high = std::max(bar.high, high);
        bar.low = std::min(bar.low, low);
        bar.volume += volume;
        bar.turnover += turnover;
        bar.open_interest += open_interest;
    }

    string code;
    string trade_date;
    string date_time;
    string end_time;
    ///交易所
    string exchange;
    string symbol;
    int window;
    int is_domain;
    ///开始价格
    double open{};
    ///最高价
    double high{};
    ///最低价
    double low{};
    int64_t volume{};
    ///开始价格
    double close{};
    int64_t open_interest{};
    double turnover{};
};

class SpreedTimeBar : public BaseMinuteBar {
public:
    nlohmann::json to_strategy_json() {
        nlohmann::json j;
        j["code"] = code;
        j["symbol"] = symbol;
        j["trading_day"] = trade_date;
        j["datetime"] = date_time;
        j["end_time"] = end_time;
        j["exchange"] = exchange;
        j["open_price"] = local_string::Round(open, 3);
        j["high_price"] = local_string::Round(high, 3);
        j["low_price"] = local_string::Round(low, 3);
        j["close_price"] = local_string::Round(close, 3);
        j["volume"] = volume;
        j["interval"] = fmt::format("{}m", window);
        j["leg1_open"] = local_string::Round(leg1_bar.open, 3);
        j["leg1_high"] = local_string::Round(leg1_bar.high, 3);
        j["leg1_low"] = local_string::Round(leg1_bar.low, 3);
        j["leg1_close"] = local_string::Round(leg1_bar.close, 3);
        j["leg2_open"] = local_string::Round(leg2_bar.open, 3);
        j["leg2_high"] = local_string::Round(leg2_bar.high, 3);
        j["leg2_low"] = local_string::Round(leg2_bar.low, 3);
        j["leg2_close"] = local_string::Round(leg2_bar.close, 3);
        j["leg1_open_interest"] = leg1_bar.open_interest;
        j["leg2_open_interest"] = leg2_bar.open_interest;
        j["leg1_money"] = leg1_bar.turnover;
        j["leg2_money"] = leg2_bar.turnover;
        j["leg1_volume"] = leg1_bar.volume;
        j["leg2_volume"] = leg2_bar.volume;
        j["leg1_exchange"] = leg1_bar.exchange;
        j["leg2_exchange"] = leg2_bar.exchange;
        j["leg1_code"] = leg1_bar.code;
        j["leg2_code"] = leg2_bar.code;
        return j;
    }

    [[nodiscard]] bsoncxx::document::value to_bson(int window) const;

    void merge_into_bar(SpreedTimeBar &bar) const {
        bar.close = close;
        bar.high = std::max(bar.high, high);
        bar.low = std::min(bar.low, low);
        bar.volume += volume;
        leg1_bar.merge_into_bar(bar.leg1_bar);
        leg2_bar.merge_into_bar(bar.leg2_bar);
        ask_bar.merge_into_bar(bar.ask_bar);
        bid_bar.merge_into_bar(bar.bid_bar);
    }

    BaseMinuteBar leg1_bar;
    BaseMinuteBar leg2_bar;
    BaseMinuteBar bid_bar;
    BaseMinuteBar ask_bar;
};

template<typename T>
class MinuteBarComposite {
public:
    void Init(const std::vector<int> &window_list) {
        m_window_list = window_list;
    }

    inline void set_window_list(const std::vector<int> &window_list) {
        for (auto &window: window_list) {
            if (window == 1) continue;
            m_window_list.push_back(window);
        }
    }

    T merge_bar(const std::list<T> &bar_list) {
        auto minute_bar = *bar_list.begin();
        for (auto it = bar_list.begin(); it != bar_list.end(); it++) {
            if (it == bar_list.begin()) continue;
            it->merge_into_bar(minute_bar);
        }
        return minute_bar;
    }

    list<T> on_one_minute_bar(const T &bar, const string &code) {
        list<T> db_list;
        if (local_string::EndWith(bar.code, "888") || local_string::EndWith(bar.code, "999"))
            return {};
        if (bar.date_time.size() < 17) {
            return {};
        }
        map<int, T> pub_bar_list;
        pub_bar_list[1] = bar;
        pub_bar_list[1].window = 1;
        pub_bar_list[1].end_time = bar.date_time;
        auto iter = m_cache.find(bar.code);
        if (iter == m_cache.end()) {
            m_cache[bar.code] = std::unordered_map<int, std::list<T>>();
            iter = m_cache.find(bar.code);
            for (auto &window: m_window_list) {
                iter->second[window] = std::list<T>();
                iter->second[window].push_back(bar);
            }
        } else {
            auto end_time = InstrumentTradeConfig::GetEndTime(code);
            auto night_end_time = InstrumentTradeConfig::GetNightEndTime(code);
            auto exchange = InstrumentTradeConfig::GetExchange(code);
            auto bar_end_time = ec::Date(bar.date_time, "%Y%m%d %H:%M:%S").
                    add(1, ec::Duration::Minute);
            auto bar_end_time_str = bar_end_time.format("%H:%M:%S");
            for (auto &window: m_window_list) {
                iter->second[window].push_back(bar);
                if (bar_end_time.minute() % window == 0
                    || bar_end_time_str == end_time || bar_end_time_str == night_end_time
                    || (window == 30 && bar_end_time_str == "10:15:00" && exchange != "CFFEX")
                    || (window == 60 && (bar_end_time.minute() == 0 || bar_end_time_str == "11:30:00"))) {
                    pub_bar_list[window] = merge_bar(iter->second[window]);
                    pub_bar_list[window].end_time = bar.date_time;
                    pub_bar_list[window].window = window;
                    iter->second[window].clear();
                }
            }
        }
        for (auto &[window, minute_bar]: pub_bar_list) {
            db_list.push_back(minute_bar);
        }
        return db_list;
    }

private:
    std::vector<int> m_window_list;
    std::unordered_map<std::string, std::unordered_map<int, std::list<T>>> m_cache;
};

#endif //SIM_TRADER_SERVER_HIGH_LEVEL_BAR_COMPOSITE_H
