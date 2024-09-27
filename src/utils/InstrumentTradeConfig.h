//
// Created by admin、 on 2021/11/4.
//

#ifndef INSTRUMENT_TRADE_CONFIG_H
#define INSTRUMENT_TRADE_CONFIG_H

#include <mongocxx/client.hpp>
#include "common_header.h"
#include "date.h"
#include <unordered_set>
#include <set>
#include "mongo_tool.h"
#include "mongo_tool.h"

struct TradeTime {
    ec::Date begin_time;
    ec::Date end_time;
};

class TraderSessionTime {
public:
    struct TimeRange {
        string start;
        string end;
    };

    inline void set_time_range(const string &start, const string &end) {
        if (start == "21:00") {
            has_night_time = true;
            m_night_time_range.start = start;
            if (end < "03:00") {
                m_night_time_range.end = fmt::format("{}:{}",
                                                     std::stoi(end.substr(0, 2)) + 24,
                                                     end.substr(2, 2));
            }
            m_night_time_range.end = end;
        } else {
            m_time_range.emplace_back(TimeRange{start, end});
        }
    }

    [[nodiscard]] inline bool is_in_same_session(const string &bar_time, const string &tick_time) const {
        for (auto &range: m_time_range) {
            if (bar_time >= range.start && bar_time <= range.end) {
                if (tick_time >= range.start && tick_time <= range.end) {
                    return true;
                }
            }
        }
        if (bar_time >= m_night_time_range.start && bar_time <= m_night_time_range.end) {
            if (tick_time >= m_night_time_range.start && tick_time <= m_night_time_range.end) {
                return true;
            }
        }
        return false;
    }
    [[nodiscard]] inline string get_day_end_time() const {
        string day_end_time;
        for (auto &range: m_time_range) {
            day_end_time = range.end > day_end_time ? range.end : day_end_time;
        }
        return day_end_time;
    }

    [[nodiscard]] inline bool is_night_session_end(const string &bar_time, const string &tick_time) const {
        if (bar_time >= m_night_time_range.start && bar_time < m_night_time_range.end) {
            if (tick_time < m_night_time_range.start && tick_time >= m_night_time_range.end) {
                return true;
            }
        }
        return false;
    }
    [[nodiscard]] inline bool is_minute_trade_time(const string &time) const {
        auto check_time = time;
        if (time <= "03:00:00") {
            check_time = fmt::format("{}:{}:00",
                                     std::stoi(time.substr(0, 2)) + 24,
                                     time.substr(2, 2));
        }
        for (auto &range: m_time_range) {
            if (check_time >= range.start && check_time < range.end) {
                return true;
            }
        }
        if (check_time >= m_night_time_range.start && check_time < m_night_time_range.end) {
            return true;
        }
        return false;
    }

    TraderSessionTime::TimeRange m_night_time_range;
private:
    bool has_night_time{false};
    vector<TimeRange> m_time_range;
};

struct InstrumentConfig {
    string exchange;
    string name;
    int multiplier;
    float tick_size;
    vector<TradeTime> m_trade_time_list;
    TraderSessionTime m_trade_session;
};

class InstrumentTradeConfig {
public:
    ///初始化
    static void Init(const string &comm_db_url, const string& trade_date = "");

    ///初始化后做时间排序，将夜盘开盘时间放到前面
    static void sort();

    static void init_history_session(const string &comm_db_url, const string &trade_date);

    static inline unordered_map<string, unordered_map<int, std::set<int>>> &get_all_cycle_time() {
        return code_cycle_time_map;
    }

    static bool iSTradeTime(const string &InstrumentId, ec::Date &time_str);

    static bool IsOpenTime(const string &InstrumentId, const string &);

    static bool IsSessionEndTime(const string &InstrumentId, const string &);

    static bool IsNightOrLastEndTime(const string &InstrumentId, const string &tick_minute);

    static string GetNightEndTime(const string &InstrumentId);
    static string GetFirstEndCode(const string &first_code,const string& second_code);
    static string GetEndTime(const string &InstrumentId);

    static string GetBeginTime(const string &InstrumentId);

    static string GetExchange(const string &code);

    static vector<TradeTime> GetTradeTimeSession(const string &code);

    static int GetMultiplier(const string &code);

    static float GetTickSize(const string &code);

    static std::unordered_set<ec::Date> get_all_end_time();

    static std::unordered_set<ec::Date> get_all_session_end_time();

    static int64 get_trade_time_dur_second(const string &code,
                                           const string &begin_time, const string &end_time);

    static string get_last_end_time(const string &code, const string &cur_time);

    static vector<string> get_dur_trade_minute_str(const string &code,
                                                   const string &begin_time, const string &end_time);
    static vector<string> get_dur_trade_minute_str_v2(const string &code,
                                                   const string &begin_time, const string &end_time);
    static bool is_config_code(const string &code);

    static void init_cycle_bar_time();

    static std::set<int> *get_cycle_bar_time(const string &code, int cycle);

    static const std::set<string> *get_cycle_bar_str_time(const string &code, int cycle);

    static std::tuple<string, string>
    get_cycle_bar_begin_end_time(const string &code, int cycle, const string &cur_time);

    static bool compare_time(const string &cur_time, const string &begin_time, const string &end_time);
    static InstrumentConfig* GetConfig(const string &code);
    static std::unordered_set<string> get_dur_trade_minute_str(const string &code);
private:
    static list<int> cycle_list;
    static unordered_map<string, InstrumentConfig> TradeConfigMap;
    static unordered_map<string, unordered_map<int, std::set<int>>> code_cycle_time_map;
    static unordered_map<string, unordered_map<int, std::set<string>>> code_cycle_str_time_map;
    static unordered_map<string, unordered_map<int, std::vector<std::tuple<string,string>>>> code_cycle_begin_time_map;
};


#endif //JSQPY_INSTRUMENTTRADECONFIG_H
