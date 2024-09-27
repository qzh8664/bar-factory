//
// Created by admin、 on 2021/11/4.
//

#include "InstrumentTradeConfig.h"
#include <unordered_set>
#include <mongocxx/client.hpp>
#include <bsoncxx/builder/stream/document.hpp>
#include "ctp_error.h"
#include "nlohmann/json.hpp"
#include "trade_context.h"
#include "run_timer.h"
#include "mongo_tool.h"
//typedef Json::Value JsonValue;
using namespace std;
unordered_map<string, InstrumentConfig> InstrumentTradeConfig::TradeConfigMap;
list<int> InstrumentTradeConfig::cycle_list = {5, 10, 15, 30, 45, 60};
unordered_map<string, unordered_map<int, std::set<int>>> InstrumentTradeConfig::code_cycle_time_map;
unordered_map<string, unordered_map<int, std::set<string>>> InstrumentTradeConfig::code_cycle_str_time_map;
unordered_map<string, unordered_map<int, std::vector<tuple<string, string>>>>
        InstrumentTradeConfig::code_cycle_begin_time_map;


void generate_next_trade_time(TradeTime &trade_time,
                              const bsoncxx::types::b_array &item,
                              const string &cur_day,
                              const string &next_day) {
    string begin_time = item.value[0].get_string().value.to_string();
    string end_time = item.value[1].get_string().value.to_string();
    string begin_time_buf;
    long begin_session_hour = strtol(begin_time.substr(0, 2).c_str(),
                                     nullptr, 10);
    long end_session_hour = strtol(end_time.substr(0, 2).c_str(),
                                   nullptr, 10);
    if (begin_session_hour >= 20) {
        begin_time_buf = cur_day;
    } else {
        begin_time_buf = next_day;
    }
    begin_time_buf.append(" ");
    begin_time_buf.append(begin_time);
    begin_time_buf.append(":00");
    trade_time.begin_time = ec::Date(begin_time_buf);

    string end_time_buf;
    if (end_session_hour >= 20)
        end_time_buf = cur_day;
    else
        end_time_buf = next_day;
    end_time_buf.append(" ");
    end_time_buf.append(end_time);
    end_time_buf.append(":00");
    trade_time.end_time = ec::Date(end_time_buf);
}

void generate_cur_trade_time(TradeTime &trade_time,
                             const bsoncxx::types::b_array &item,
                             const string &cur_day,
                             const string &next_day,
                             const string &last_day) {
    string begin_time = item.value[0].get_string().value.to_string();
    string end_time = item.value[1].get_string().value.to_string();
    string begin_time_buf;
    long begin_session_hour = strtol(begin_time.substr(0, 2).c_str(),
                                     nullptr, 10);
    long end_session_hour = strtol(end_time.substr(0, 2).c_str(),
                                   nullptr, 10);
    if (begin_session_hour > 20)
        begin_time_buf = last_day;
    else
        begin_time_buf = cur_day;
    begin_time_buf.append(" ");
    begin_time_buf.append(begin_time);
    begin_time_buf.append(":00");
    trade_time.begin_time = ec::Date(begin_time_buf);

    string end_time_buf;
    if (end_session_hour > 20)
        end_time_buf = last_day;
    else
        end_time_buf = cur_day;
    end_time_buf.append(" ");
    end_time_buf.append(end_time);
    end_time_buf.append(":00");
    trade_time.end_time = ec::Date(end_time_buf);
}

void generate_his_trade_time(TradeTime &trade_time,
                             const string begin_time,
                             const string end_time,
                             const string &cur_day,
                             const string &next_day) {
    string begin_time_buf;
    long begin_session_hour = strtol(begin_time.substr(0, 2).c_str(),
                                     nullptr, 10);
    long end_session_hour = strtol(end_time.substr(0, 2).c_str(),
                                   nullptr, 10);
    begin_time_buf = cur_day;
    begin_time_buf.append(" ");
    begin_time_buf.append(begin_time);
    begin_time_buf.append(":00");
    trade_time.begin_time = ec::Date(begin_time_buf);

    string end_time_buf;
    if (end_session_hour <= 5)
        end_time_buf = next_day;
    else
        end_time_buf = cur_day;
    end_time_buf.append(" ");
    end_time_buf.append(end_time);
    end_time_buf.append(":00");
    trade_time.end_time = ec::Date(end_time_buf);
}

void InstrumentTradeConfig::Init(const string &comm_db_url, const string &trade_date) {
    ENTER_FUNCTION_INFO;
    TradeConfigMap.clear();
    mongocxx::client client{mongocxx::uri{comm_db_url}};
    auto cur_now = ec::Date();
    auto cur_day = cur_now.format(DEFAULT_DATE_FORMAT);
    auto nex_day = ec::Date().add(1, ec::Duration::Day).
            format(DEFAULT_DATE_FORMAT);
    auto last_day = ec::Date().add(-1, ec::Duration::Day).
            format(DEFAULT_DATE_FORMAT);
    auto collection = client.database("share_db")
            .collection("basic_info");
    auto cond_data = bsoncxx::builder::stream::document{}
            << "table" << "future_info"
            << bsoncxx::builder::stream::finalize;
    SPDLOG_INFO("begin find_one");
    auto result = collection.find_one(cond_data.view());
    SPDLOG_INFO("init find_one success");
    if (result->view().empty()) {
        SPDLOG_ERROR("init TradeDate error ,no date in basic_info.trading_calendar");
        return;
    }
    bsoncxx::document::element ele = result->view()["data"];
    if (ele.type() != bsoncxx::type::k_document) {
        SPDLOG_ERROR("init TradeDate error ,get data type error :{} ,not k_document", ele.type());
        return;
    }
    auto document = ele.get_document();
    for (auto &it: document.view()) {
        InstrumentConfig config;
        string Instrument_brief_name = it.key().to_string();
        config.exchange = it.get_document().view()["exchange"].get_string().value.to_string();
        config.name = it.get_document().view()["name"].get_string().value.to_string();
        config.multiplier = MONGO_TOOL::getBsonDoubleValue(it.get_document().view()["multiplier"]);
        config.tick_size = MONGO_TOOL::getBsonDoubleValue(it.get_document().view()["tick_size"]);
        auto time_pair_array = it.get_document().view()["trading_hour"];
        for (const auto &time_pair: time_pair_array.get_array().value) {
            TradeTime trade_time;
            if (cur_now.hour() < 20) {
                generate_cur_trade_time(trade_time, time_pair.get_array(), cur_day, nex_day, last_day);
            } else {
                generate_next_trade_time(trade_time, time_pair.get_array(), cur_day, nex_day);
            }
            ///如果跳日了，生成下一天的日期
            config.m_trade_time_list.push_back(trade_time);
            config.m_trade_session.set_time_range(time_pair.get_array().value[0].get_string().value.to_string(),
                                                  time_pair.get_array().value[1].get_string().value.to_string());
        }
        TradeConfigMap[Instrument_brief_name] = config;
    }
    sort();
    init_cycle_bar_time();
    init_history_session(comm_db_url, trade_date);
}

void InstrumentTradeConfig::init_history_session(const string &comm_db_url, const string &trade_date) {
    ENTER_FUNCTION_INFO;
    mongocxx::client client{mongocxx::uri{comm_db_url}};
    auto cur_now = ec::Date();
    string symbol;
    auto cur_day = cur_now.format(DEFAULT_DATE_FORMAT);
    auto nex_day = ec::Date().add(1, ec::Duration::Day).format(DEFAULT_DATE_FORMAT);
    unordered_map<string, vector<TradeTime>> TradeTimeMap;
    if (trade_date.size() != 10) return;

    auto collection = client.database("share_db")
            .collection("code_session_info");
    auto cond_data = bsoncxx::builder::stream::document{}
            << "trade_date" << trade_date
            << bsoncxx::builder::stream::finalize;
    auto results = collection.find(cond_data.view());
    for (auto &result: results) {
        auto session_list_array = result["session_list"];
        auto session_array = session_list_array.get_array();
        if (session_list_array.type() != bsoncxx::type::k_array) {
            SPDLOG_ERROR("init session_list error ,get data type error :{} ,not k_array", session_list_array.type());
            continue;
        }
        vector<TradeTime> temp_trade_time;
        try {
            symbol = result["symbol"].get_string().value.to_string();
            for (auto time_pair: session_array.value) {
                TradeTime trade_time;
                auto doc = time_pair.get_document();
                auto begin_time = doc.value["begin"].get_string().value.to_string();
                auto end_time = doc.value["end"].get_string().value.to_string();
                generate_his_trade_time(trade_time, begin_time, end_time, cur_day, nex_day);
                ///如果跳日了，生成下一天的日期
                temp_trade_time.push_back(trade_time);
            }
            TradeTimeMap[symbol] = temp_trade_time;
        } catch (exception &e) {
            SPDLOG_ERROR("init session_list  ,get data type  :{}  symbol:{} length:{} symbol:{}",
                         session_list_array.type(), e.what(), session_list_array.length(), symbol);
        }
    }
    if (TradeTimeMap.size() < 10) return;
    auto it = TradeConfigMap.begin();
    while (it != TradeConfigMap.end()) {
        auto up_symbol = it->first;
        transform(up_symbol.begin(), up_symbol.end(), up_symbol.begin(), ::toupper);
        auto temp_it = TradeTimeMap.find(up_symbol);
        if (temp_it == TradeTimeMap.end()) {
            TradeConfigMap.erase(it++);
            continue;
        }
        it->second.m_trade_time_list.clear();
        for (auto &temp_time_item: temp_it->second) {
            it->second.m_trade_time_list.emplace_back(temp_time_item);
        }
        it++;
    }
    EXIT_FUNCTION_INFO;
}

void InstrumentTradeConfig::sort() {
    ENTER_FUNCTION;
    for (auto &it: TradeConfigMap) {
        std::sort(it.second.m_trade_time_list.begin(), it.second.m_trade_time_list.end(),
                  [](const TradeTime &a, const TradeTime &b) {
                      string a_hour = a.begin_time.format("%H");
                      string b_hour = b.begin_time.format("%H");
                      if (a_hour >= "21") {
                          if (b_hour >= "21") {
                              return a_hour < b_hour;
                          } else {
                              return true;
                          }
                      } else {
                          if (b_hour >= "21") {
                              return false;
                          } else {
                              return a_hour < b_hour;
                          }
                      }
                  });
    }
/*    for (auto &it:TradeConfigMap) {
        string time_str;
        for (auto &time :it.second.m_trade_time_list) {
            SPDLOG_INFO("INIT trade time for code:{} begin_time:{} end_time:{}",
                        it.first, time.begin_time.format(), time.end_time.format());
        }
    }*/
    EXIT_FUNCTION;
}

bool InstrumentTradeConfig::iSTradeTime(const string &InstrumentId, ec::Date &time_check) {
    ENTER_FUNCTION;
//    time_str.setSecond(0);
    auto brief_code = common::get_brief_code(InstrumentId);
    auto config_it = TradeConfigMap.find(brief_code);
    if (config_it == TradeConfigMap.end()) {
        return false;
    }
    auto &time_array = config_it->second.m_trade_time_list;
    for (auto &time: time_array) {
        if ((time.begin_time < time_check || time.begin_time == time_check)
            && (time_check < time.end_time || time_check == time.end_time)) {
            return true;
        }
    }
    EXIT_FUNCTION;
    return false;
}

bool InstrumentTradeConfig::IsOpenTime(const string &InstrumentId, const string &tick_minute) {
    ENTER_FUNCTION;
    auto brief_code = common::get_brief_code(InstrumentId);
    auto config_it = TradeConfigMap.find(brief_code);
    if (config_it == TradeConfigMap.end()) {
        return false;
    }
    auto &time_array = config_it->second.m_trade_time_list;
    for (auto &time: time_array) {
        if (time.begin_time.format("%H:%M") == tick_minute) {
            return true;
        }
    }
    EXIT_FUNCTION;
    return false;
}

bool InstrumentTradeConfig::IsSessionEndTime(const string &InstrumentId, const string &tick_minute) {
    ENTER_FUNCTION;
    auto brief_code = common::get_brief_code(InstrumentId);
    auto config_it = TradeConfigMap.find(brief_code);
    if (config_it == TradeConfigMap.end()) {
        return false;
    }
    auto &time_array = config_it->second.m_trade_time_list;
    for (auto &time: time_array) {
        if (time.end_time.format("%H:%M:%S") == tick_minute) {
            return true;
        }
    }
    EXIT_FUNCTION;
    return false;
}

string InstrumentTradeConfig::GetFirstEndCode(const string &first_code, const string &second_code) {
    auto brief_code = common::get_brief_code(first_code);
    auto config_it = TradeConfigMap.find(brief_code);
    if (config_it == TradeConfigMap.end()) {
        return "";
    }
    auto &first_time_array = config_it->second.m_trade_time_list;
    brief_code = common::get_brief_code(second_code);
    config_it = TradeConfigMap.find(brief_code);
    if (config_it == TradeConfigMap.end()) {
        return "";
    }
    auto &second_time_array = config_it->second.m_trade_time_list;
    bool first_is_night = false, second_is_night = false;
    ec::Date first_end_time, second_end_time;
    for (auto &time: first_time_array) {
        if (time.begin_time.hour() == 21) {
            first_is_night = true;
            first_end_time = time.end_time;
        }
    }
    for (auto &time: second_time_array) {
        if (time.begin_time.hour() == 21) {
            second_is_night = true;
            second_end_time = time.end_time;
        }
    }
    if (!first_is_night) return first_code;
    if (!second_is_night) return second_code;
    if (first_end_time < second_end_time)
        return first_code;
    return second_code;
}

string InstrumentTradeConfig::GetNightEndTime(const string &InstrumentId) {
    ENTER_FUNCTION;
    auto brief_code = common::get_brief_code(InstrumentId);
    auto config_it = TradeConfigMap.find(brief_code);
    if (config_it == TradeConfigMap.end()) {
        return "";
    }
    auto &time_array = config_it->second.m_trade_time_list;
    EXIT_FUNCTION;
    for (auto &time: time_array) {
        if (time.begin_time.hour() == 21) {
            return time.end_time.format("%H:%M:%S");
        } else {
        }
    }
    return "";
}

bool InstrumentTradeConfig::IsNightOrLastEndTime(const string &InstrumentId, const string &tick_minute) {
    ENTER_FUNCTION;
    auto brief_code = common::get_brief_code(InstrumentId);
    auto config_it = TradeConfigMap.find(brief_code);
    if (config_it == TradeConfigMap.end()) {
        return false;
    }
    auto &time_array = config_it->second.m_trade_time_list;
    for (auto &time: time_array) {
        if (time.end_time.format("%H:%M:%S") == tick_minute
            && (time.begin_time.hour() == 21 || time.begin_time.hour() == 13)) {
            return true;
        }
    }
    EXIT_FUNCTION;
    return false;
}

string InstrumentTradeConfig::GetEndTime(const string &InstrumentId) {
    ENTER_FUNCTION;
    auto brief_code = common::get_brief_code(InstrumentId);
    auto config_it = TradeConfigMap.find(brief_code);
    if (config_it == TradeConfigMap.end()) {
        return "";
    }
    auto &time_array = config_it->second.m_trade_time_list;
    for (auto &time: time_array) {
        if (time.begin_time.hour() == 13) {
            return time.end_time.format("%H:%M:%S");
        }
    }
    return "";
}

string InstrumentTradeConfig::GetBeginTime(const string &InstrumentId) {
    ENTER_FUNCTION;
    auto brief_code = common::get_brief_code(InstrumentId);
    auto it = TradeConfigMap.find(brief_code);
    if (it == TradeConfigMap.end()) {
        return "";
    }
    auto &time_array = it->second.m_trade_time_list;
    auto &end_time = time_array.begin()->begin_time;
    EXIT_FUNCTION;
    return end_time.format("%H:%M:%S");
}

string InstrumentTradeConfig::GetExchange(const string &code) {
    auto config = GetConfig(code);
    if (config == nullptr) {
        return "";
    }
    return config->exchange;
}

vector<TradeTime> InstrumentTradeConfig::GetTradeTimeSession(const string &code) {
    auto config = GetConfig(code);
    if (config == nullptr) {
        return {};
    }
    return config->m_trade_time_list;
}

int InstrumentTradeConfig::GetMultiplier(const string &code) {
    auto config = GetConfig(code);
    if (config == nullptr) {
        return 10;
    }
    return config->multiplier;
}

float InstrumentTradeConfig::GetTickSize(const string &code) {
    auto config = GetConfig(code);
    if (config == nullptr) {
        return 1;
    }
    return config->tick_size;
}

bool InstrumentTradeConfig::is_config_code(const string &code) {
    auto brief_code = common::get_brief_code(code);
    auto it = TradeConfigMap.find(brief_code);
    if (it == TradeConfigMap.end()) {
        return false;
    }
    return true;
}

InstrumentConfig *InstrumentTradeConfig::GetConfig(const string &code) {
    auto brief_code = common::get_brief_code(code);
    auto it = TradeConfigMap.find(brief_code);
    if (it == TradeConfigMap.end()) {
        return nullptr;
    }
    return &it->second;
}

std::unordered_set<ec::Date> InstrumentTradeConfig::get_all_end_time() {
    ENTER_FUNCTION;
    std::unordered_set<ec::Date> all_end_date;
    for (auto &it: TradeConfigMap) {
        auto &end_session = it.second.m_trade_time_list.back();
        all_end_date.insert(end_session.end_time);
    }
    EXIT_FUNCTION;
    return all_end_date;
}

std::unordered_set<ec::Date> InstrumentTradeConfig::get_all_session_end_time() {
    ENTER_FUNCTION;
    std::unordered_set<ec::Date> all_end_date;
    for (auto &it: TradeConfigMap) {
        for (auto &time: it.second.m_trade_time_list) {
            all_end_date.insert(time.end_time);
        }
    }
    EXIT_FUNCTION;
    return all_end_date;
}

int64 InstrumentTradeConfig::get_trade_time_dur_second(const string &code,
                                                       const string &begin_time,
                                                       const string &end_time) {
    if (begin_time.size() != 8 || end_time.size() != 8)
        return 0;
    string end_day = "20220101", begin_day = "20220101";
    if (end_time < begin_time) {
        end_day = "20220102";
        begin_day = "20220101";
    }
    auto begin = ec::Date(fmt::format("{} {}", begin_day, begin_time),
                          "%Y%m%d %H:%M:%S");
    auto end = ec::Date(fmt::format("{} {}", end_day, end_time),
                        "%Y%m%d %H:%M:%S");
    auto dur = end - begin;

    auto sec_dur = dur.valueAs(ec::Duration::Second);
    if (abs(sec_dur) < 800)
        return sec_dur;
    auto brief_code = common::get_brief_code(code);
    auto &time_array = TradeConfigMap[brief_code].m_trade_time_list;
    auto begin_it = time_array.end(), end_it = time_array.end();
    for (auto it = time_array.begin(); it != time_array.end(); it++) {
        if (begin_time > "20:00:00" || begin_time < "03:00:00") {
            begin_it = time_array.begin();
        } else if ((it->begin_time.format("%H:%M:%S") < begin_time
                    || it->begin_time.format("%H:%M:%S") == begin_time
                   )
                   && (begin_time < it->end_time.format("%H:%M:%S")
                       || begin_time == it->end_time.format("%H:%M:%S"))) {
            begin_it = it;
        }
        if (end_time > "20:00:00" || end_time < "03:00:00") {
            end_it = time_array.begin();
        } else if ((it->begin_time.format("%H:%M:%S") < end_time
                    || it->begin_time.format("%H:%M:%S") == end_time)
                   && (end_time < it->end_time.format("%H:%M:%S") ||
                       end_time == it->end_time.format("%H:%M:%S"))) {
            end_it = it;
        }
    }
    if (begin_it == time_array.end() || end_it == time_array.end())
        return sec_dur;
    if (begin_it != end_it) {
        int session_dur_sec = 0;
        while (begin_it != time_array.end()) {
            auto next_it = begin_it + 1;
            auto session_dur = next_it->begin_time - begin_it->end_time;
            if (session_dur.valueAs(ec::Duration::Second) < 0) {
                session_dur += ec::Duration(1, ec::Duration::Day);
            }
            session_dur_sec += session_dur.valueAs(ec::Duration::Second);
            if (next_it == end_it) {
                break;
            }
            begin_it++;
        }
        return sec_dur - session_dur_sec;
    } else {
        return sec_dur;
    }
}

bool is_between_time(const string &tick_time, const TradeTime &trade_session) {
    if (tick_time > "20:00") {
        bool flag = (trade_session.begin_time.format("%H:%M") < tick_time
                     || trade_session.begin_time.format("%H:%M") == tick_time);
        if (trade_session.end_time.format("%H:%M") > "20:00") {
            return flag && tick_time < trade_session.end_time.format("%H:%M");
        } else {
            return flag && trade_session.begin_time.hour() > 20;
        }
    } else if (tick_time < "05:00") {
        return tick_time < trade_session.end_time.format("%H:%M")
               && trade_session.end_time.format("%H:%M") < "05:00";
    } else {
        return ((trade_session.begin_time.format("%H:%M") < tick_time
                 || trade_session.begin_time.format("%H:%M") == tick_time)
                && (tick_time < trade_session.end_time.format("%H:%M")
                    || trade_session.end_time.format("%H:%M") == tick_time));
    }
}

string InstrumentTradeConfig::get_last_end_time(const string &code, const string &cur_time) {
    if (cur_time.size() != 5)
        return "";
    auto brief_code = common::get_brief_code(code);
    auto config_it = TradeConfigMap.find(brief_code);
    if (config_it == TradeConfigMap.end()) {
        return "";
    }
    auto &time_array = config_it->second.m_trade_time_list;
    auto begin_it = time_array.end();
    for (auto it = time_array.begin(); it != time_array.end(); it++) {
        if (is_between_time(cur_time, *it)) {
            begin_it = it;
        }
    }
    if (begin_it == time_array.end() || begin_it == time_array.begin()) {
        return "";
    }
    begin_it--;
    return begin_it->end_time.format("%H:%M");
}

vector<string> InstrumentTradeConfig::get_dur_trade_minute_str(const string &code,
                                                               const string &begin_time,
                                                               const string &end_time) {
    vector<string> dur_trade_minute;
    if (begin_time.size() != 5 || end_time.size() != 5)
        return dur_trade_minute;
    string end_day = "20220101", begin_day = "20220101";
    if (end_time < begin_time) {
        end_day = "20220102";
        begin_day = "20220101";
    }
    SPDLOG_TRACE("begin_time:{} end_time:{}", begin_time, end_time);
    char temp_date[64];
    sprintf(temp_date, "%s %s", begin_day.c_str(), begin_time.c_str());
    auto begin = ec::Date(temp_date, "%Y%m%d %H:%M");
    begin.zeroSet(ec::Duration::Minute);
    sprintf(temp_date, "%s %s", end_day.c_str(), end_time.c_str());
    auto end = ec::Date(temp_date, "%Y%m%d %H:%M");
    end.zeroSet(ec::Duration::Minute);
    auto dur = end - begin;

    auto sec_dur = dur.valueAs(ec::Duration::Second);
    if (abs(sec_dur) < 700) {
        while (true) {
            begin = begin + ec::Duration(1, ec::Duration::Minute);
            if (begin == end) break;
            dur_trade_minute.push_back(begin.format("%H:%M:%S"));
        }
        return dur_trade_minute;
    }
    auto brief_code = common::get_brief_code(code);
    auto &time_array = TradeConfigMap[brief_code].m_trade_time_list;
    auto begin_it = time_array.end(), end_it = time_array.end();
    for (auto it = time_array.begin(); it != time_array.end(); it++) {
        if (is_between_time(begin_time, *it)) {
            begin_it = it;
        }
        if (is_between_time(end_time, *it)) {
            end_it = it;
        }
    }
    if (begin_it == time_array.end() || end_it == time_array.end()) {
        return dur_trade_minute;
    }
    if (begin_it == end_it) {
        while (true) {
            begin = begin + ec::Duration(1, ec::Duration::Minute);
            if (begin == end) break;
            dur_trade_minute.push_back(begin.format("%H:%M:%S"));
        }
        return dur_trade_minute;
    }
    while (begin_it != end_it + 1) {
        if (is_between_time(begin_time, *begin_it)) {
            auto tmp_begin_time = begin;
            auto tmp_end_time = begin_it->end_time;
            while (true) {
//                cout << " get 1 dur :" << tmp_begin_time.format("%H:%M:%S") << endl;
//                if (tmp_begin_time.format("%H:%M") != begin_time)
                dur_trade_minute.push_back(tmp_begin_time.format("%H:%M:%S"));
                if (tmp_begin_time.format("%H:%M") == begin_it->end_time.format("%H:%M")) break;
                tmp_begin_time = tmp_begin_time + ec::Duration(1, ec::Duration::Minute);
            }
        } else if (is_between_time(end_time, *begin_it)) {
            auto tmp_begin_time = begin_it->begin_time + ec::Duration(1, ec::Duration::Minute);
            const auto &tmp_end_time = end;
            while (true) {
//                cout << " get 2 dur :" << tmp_begin_time.format("%H:%M:%S") << endl;
                dur_trade_minute.push_back(tmp_begin_time.format("%H:%M:%S"));
                if (tmp_begin_time.format("%H:%M") >= tmp_end_time.format("%H:%M")) break;
                tmp_begin_time = tmp_begin_time + ec::Duration(1, ec::Duration::Minute);
            }
        } else {
            auto tmp_begin_time = begin_it->begin_time + ec::Duration(1, ec::Duration::Minute);
            while (true) {
//                    cout << " get 3 dur :"<<tmp_begin_time.format("%H:%M:%S") << endl;
                dur_trade_minute.push_back(tmp_begin_time.format("%H:%M:%S"));
                if (tmp_begin_time.format("%H:%M") == begin_it->end_time.format("%H:%M")) break;
                tmp_begin_time = tmp_begin_time + ec::Duration(1, ec::Duration::Minute);
            }
        }
        begin_it++;
    }
    return dur_trade_minute;
}

vector<string> InstrumentTradeConfig::get_dur_trade_minute_str_v2(const string &code,
                                                                  const string &begin_time,
                                                                  const string &end_time) {
    vector<string> dur_trade_minute;
    if (begin_time.size() != 5 || end_time.size() != 5)
        return dur_trade_minute;
    string end_day = "20220101", begin_day = "20220101";
    if (end_time < begin_time) {
        end_day = "20220102";
        begin_day = "20220101";
    }
    SPDLOG_TRACE("begin_time:{} end_time:{}", begin_time, end_time);
    char temp_date[64];
    sprintf(temp_date, "%s %s", begin_day.c_str(), begin_time.c_str());
    auto begin = ec::Date(temp_date, "%Y%m%d %H:%M");
    begin.zeroSet(ec::Duration::Minute);
    sprintf(temp_date, "%s %s", end_day.c_str(), end_time.c_str());
    auto end = ec::Date(temp_date, "%Y%m%d %H:%M");
    end.zeroSet(ec::Duration::Minute);
    auto dur = end - begin;

    auto sec_dur = dur.valueAs(ec::Duration::Second);
    if (abs(sec_dur) < 700) {
        while (true) {
            begin = begin + ec::Duration(1, ec::Duration::Minute);
            if (begin == end) break;
            dur_trade_minute.push_back(begin.format("%H:%M:%S"));
        }
        return dur_trade_minute;
    }
    auto brief_code = common::get_brief_code(code);
    auto &time_array = TradeConfigMap[brief_code].m_trade_time_list;
    auto begin_it = time_array.end(), end_it = time_array.end();
    for (auto it = time_array.begin(); it != time_array.end(); it++) {
        if (is_between_time(begin_time, *it)) {
            begin_it = it;
        }
        if (is_between_time(end_time, *it)) {
            end_it = it;
        }
    }
    if (begin_it == time_array.end() || end_it == time_array.end()) {
        return dur_trade_minute;
    }
    if (begin_it == end_it) {
        while (true) {
            begin = begin + ec::Duration(1, ec::Duration::Minute);
            if (begin == end) break;
            dur_trade_minute.push_back(begin.format("%H:%M:%S"));
        }
        return dur_trade_minute;
    }
    while (begin_it != end_it + 1) {
        if (is_between_time(begin_time, *begin_it)) {
            auto tmp_begin_time = begin;
            auto tmp_end_time = begin_it->end_time;
            while (true) {
                dur_trade_minute.push_back(tmp_begin_time.format("%H:%M:%S"));
                if (tmp_begin_time.format("%H:%M") == begin_it->end_time.format("%H:%M")) break;
                tmp_begin_time = tmp_begin_time + ec::Duration(1, ec::Duration::Minute);
            }
        } else if (is_between_time(end_time, *begin_it)) {
            auto tmp_begin_time = begin_it->begin_time;///+ ec::Duration(1, ec::Duration::Minute);
            const auto &tmp_end_time = end;
            while (true) {
                dur_trade_minute.push_back(tmp_begin_time.format("%H:%M:%S"));
                if (tmp_begin_time.format("%H:%M") >= tmp_end_time.format("%H:%M")) break;
                tmp_begin_time = tmp_begin_time + ec::Duration(1, ec::Duration::Minute);
            }
        } else {
            auto tmp_begin_time = begin_it->begin_time;
            while (true) {
                dur_trade_minute.push_back(tmp_begin_time.format("%H:%M:%S"));
                if (tmp_begin_time.format("%H:%M") == begin_it->end_time.format("%H:%M")) break;
                tmp_begin_time = tmp_begin_time + ec::Duration(1, ec::Duration::Minute);
            }
        }
        begin_it++;
    }
    return dur_trade_minute;
}

void InstrumentTradeConfig::init_cycle_bar_time() {
    ENTER_FUNCTION_INFO;
    vector<string> dur_trade_minute;
    ec::Date last_insert_date;
    unordered_set<string> financial_set = {"IC", "IF", "IH", "IM", "T", "TF", "TL", "TS"};
    for (auto &config: TradeConfigMap) {
        string last_time;
        vector<tuple<string, string>> trade_session_vector;
        auto brief_code = config.first;
        auto begin_time = InstrumentTradeConfig::GetBeginTime(brief_code);
        auto end_time = InstrumentTradeConfig::GetEndTime(brief_code);
        auto kline_time_list = InstrumentTradeConfig::get_dur_trade_minute_str_v2
                (brief_code, begin_time.substr(0, 5), end_time.substr(0, 5));
        for (auto &time: kline_time_list) {
            auto tmp_time = time;
//            if (financial_set.count(brief_code) == 0)
//                tmp_time = time == string("10:15:00") ? "10:30:00" : time;
            if (last_time.empty()) {
                last_time = tmp_time.substr(0, 5);
                continue;
            }
            trade_session_vector.emplace_back(last_time.substr(0, 5),
                                              tmp_time.substr(0, 5));
            last_time = tmp_time.substr(0, 5);
            if (IsSessionEndTime(brief_code, tmp_time)) {
                last_time.clear();
            }
        }
        SPDLOG_INFO("code:{} trade_session_vector:{}", brief_code, trade_session_vector.size());
        code_cycle_begin_time_map[brief_code][1] = trade_session_vector;
        if (brief_code == "IF") {
            for (auto &item: trade_session_vector) {
                SPDLOG_INFO("trade_session_vector {}:{}", std::get<0>(item), std::get<1>(item));
            }
        }
    }
    for (auto cycle: cycle_list) {
        for (auto &config: TradeConfigMap) {
            auto brief_code = config.first;
            auto &cycle_time_map = code_cycle_time_map[brief_code];
            auto &cycle_str_time_map = code_cycle_str_time_map[brief_code];
            auto &time_set = cycle_time_map[cycle];
            auto &str_time_set = cycle_str_time_map[cycle];
            auto &time_array = config.second.m_trade_time_list;
            int dur_length = 0;
            vector<string> trade_session_array;
            for (auto &time_session: time_array) {
                auto tmp_begin_time = time_session.begin_time;
                while (true) {
                    if (cycle == 60) {
                        if (!(tmp_begin_time == time_session.end_time) && tmp_begin_time.format("%H:%M") != "10:30")
                            str_time_set.insert(tmp_begin_time.format("%H:%M"));
                        if (tmp_begin_time.format("%H:%M") != "10:30") {
                            trade_session_array.emplace_back(tmp_begin_time.format("%H:%M"));
                        }
                        SPDLOG_INFO("code:{} begin_time:{} end_time:{}", brief_code, tmp_begin_time.format(),
                                    tmp_begin_time.format("%H:%M"));
                        tmp_begin_time.setMinute(0);
                        tmp_begin_time = tmp_begin_time + ec::Duration(cycle, ec::Duration::Minute);
                        if (time_session.end_time < tmp_begin_time || time_session.end_time == tmp_begin_time) {
                            if (time_session.end_time.format("%H:%M") != "10:15")
                                trade_session_array.emplace_back(time_session.end_time.format("%H:%M"));
                            break;
                        }
                        continue;
                    } else if (cycle == 30) {
                        if (!(tmp_begin_time == time_session.end_time))
                            str_time_set.insert(tmp_begin_time.format("%H:%M"));
                        trade_session_array.emplace_back(tmp_begin_time.format("%H:%M"));
                        SPDLOG_INFO("code:{} begin_time:{} end_time:{}", brief_code, tmp_begin_time.format(),
                                    tmp_begin_time.format("%H:%M"));
                        tmp_begin_time = tmp_begin_time + ec::Duration(cycle, ec::Duration::Minute);
                        if (time_session.end_time < tmp_begin_time || time_session.end_time == tmp_begin_time) {
                            trade_session_array.emplace_back(time_session.end_time.format("%H:%M"));
                            break;
                        }
                        continue;
                    }
                    if (dur_length % cycle == 0) {
                        /*                       if (tmp_begin_time.hour() == 10
                                                   && tmp_begin_time.minute() == 15
                                                   && config.second.exchange != "CFFEX") {
                                                   time_set.insert(103000);
                                                   str_time_set.insert("10:30");
                                                   trade_session_array.emplace_back("10:30");
                                               } else */{
                            time_set.insert(tmp_begin_time.hour() * 10000 + tmp_begin_time.minute() * 100);
                            if (!(tmp_begin_time == time_session.begin_time))
                                str_time_set.insert(tmp_begin_time.format("%H:%M"));
                            if (trade_session_array.empty() ||
                                *trade_session_array.rbegin() != tmp_begin_time.format("%H:%M")) {
                                trade_session_array.emplace_back(tmp_begin_time.format("%H:%M"));
                            }
                        }
                        last_insert_date = tmp_begin_time;
                    }
                    if (tmp_begin_time.format("%H:%M") == time_session.end_time.format("%H:%M")) {
                        if (last_insert_date.format("%H:%M") != tmp_begin_time.format("%H:%M")) {
                            if (time_session.begin_time.format("%H:%M") == "21:00" ||
                                time_session.begin_time.format("%H:%M") == "10:30") {
                                time_set.insert(tmp_begin_time.hour() * 10000 + tmp_begin_time.minute() * 100);
                                if (!(tmp_begin_time == time_session.begin_time))
                                    str_time_set.insert(tmp_begin_time.format("%H:%M"));
                                trade_session_array.emplace_back(tmp_begin_time.format("%H:%M"));
                                auto last_dur = tmp_begin_time - last_insert_date;
                                auto last_dur_min = last_dur.as(ec::Duration::Period::Minute);
                                if (last_dur_min.value() < cycle / 2) {
                                    time_set.erase(last_insert_date.hour() * 10000 + last_insert_date.minute() * 100);
                                    str_time_set.erase(last_insert_date.format("%H:%M"));
                                }
                                dur_length = 0;
                            }
                            if (dur_length % cycle >= 10 && time_session.end_time == time_array.rbegin()->end_time) {
                                time_set.insert(tmp_begin_time.hour() * 10000 + tmp_begin_time.minute() * 100);
                                if (!(tmp_begin_time == time_session.begin_time))
                                    str_time_set.insert(tmp_begin_time.format("%H:%M"));
                                trade_session_array.emplace_back(tmp_begin_time.format("%H:%M"));
                                auto last_dur = tmp_begin_time - last_insert_date;
                                auto last_dur_min = last_dur.as(ec::Duration::Period::Minute);
                                if (last_dur_min.value() < cycle / 2) {
                                    time_set.erase(last_insert_date.hour() * 10000 + last_insert_date.minute() * 100);
                                    str_time_set.erase(last_insert_date.format("%H:%M"));
                                }
                                dur_length = 0;
                            }
                        }
                        break;
                    }
                    dur_length += 1;
                    tmp_begin_time = tmp_begin_time + ec::Duration(1, ec::Duration::Minute);
                }
            }
            string last_str_time;
            vector<tuple<string, string>> trade_session_vector;
            for (auto str_time: trade_session_array) {
                if (last_str_time.empty()) {
                    last_str_time = str_time;
                    continue;
                }
                if (last_str_time == "10:15:00" && config.second.exchange != "CFFEX") {
                    last_str_time = "10:30:00";
                }
                trade_session_vector.emplace_back(last_str_time.substr(0, 5),
                                                  str_time.substr(0, 5));
                last_str_time = str_time;
                if (IsSessionEndTime(brief_code, str_time.append(":00"))) {
                    last_str_time.clear();
                }
            }
            code_cycle_begin_time_map[brief_code][cycle] = trade_session_vector;
        }
    }
    for (auto &config: code_cycle_begin_time_map) {
        for (auto &bar_config: config.second) {
            if (bar_config.first == 5) {
                SPDLOG_INFO(" code_cycle_begin_time_map for code:{} cycle:{}", config.first, bar_config.first);
                for (auto &time_session: bar_config.second) {
                    SPDLOG_INFO(" code_cycle_begin_time_map start:{} end:{}", std::get<0>(time_session),
                                std::get<1>(time_session));
                }
            }
        }
    }
/*    for (auto &config:TradeConfigMap) {
        auto brief_code = config.first;
        auto &cycle_str_time_map = code_cycle_str_time_map[brief_code];
        auto &str_time_set = cycle_str_time_map[5];
        for (auto &str_time : str_time_set) {
            SPDLOG_INFO(" 5 cycle bar for code:{} str_time:{}", brief_code, str_time);
        }
        auto &str_time_set_30 = cycle_str_time_map[30];
        for (auto &str_time : str_time_set_30) {
            SPDLOG_INFO(" 30 cycle bar for code:{} str_time:{}", brief_code, str_time);
        }
        auto &str_time_set_120 = cycle_str_time_map[45];
        for (auto &str_time : str_time_set_120) {
            SPDLOG_INFO(" 45 cycle bar for code:{} str_time:{}", brief_code, str_time);
        }
    }*/
    EXIT_FUNCTION_INFO;
}

std::set<int> *InstrumentTradeConfig::get_cycle_bar_time(const string &code, int cycle) {
    auto brief_code = common::get_brief_code(code);
    auto it = code_cycle_time_map.find(brief_code);
    if (it != code_cycle_time_map.end()) {
        auto time_set_it = it->second.find(cycle);
        if (time_set_it != it->second.end()) {
            return &time_set_it->second;
        }
    }
    return nullptr;
}

const std::set<string> *InstrumentTradeConfig::get_cycle_bar_str_time(const string &code, int cycle) {
    auto brief_code = common::get_brief_code(code);
    auto it = code_cycle_str_time_map.find(brief_code);
    if (it != code_cycle_str_time_map.end()) {
        auto time_set_it = it->second.find(cycle);
        if (time_set_it != it->second.end()) {
            return &time_set_it->second;
        }
    }
    return nullptr;
}

bool InstrumentTradeConfig::compare_time(const string &cur_time, const string &begin_time, const string &end_time) {
    if (end_time < begin_time) {
        return cur_time >= begin_time || cur_time < end_time;
    } else {
        return cur_time >= begin_time && cur_time < end_time;
    }
}

std::tuple<string, string> InstrumentTradeConfig::get_cycle_bar_begin_end_time
        (const string &code, int cycle, const string &cur_time) {
    auto brief_code = common::get_brief_code(code);
/*    if (cycle == 1) {
        auto it = code_cycle_str_time_map.find(brief_code);
        if (it != code_cycle_str_time_map.end()) {
            auto time_set_it = it->second.find(cycle);
            if (time_set_it != it->second.end()) {
                if (time_set_it->second.count(cur_time)) {
                    auto now_date_time = ec::Date(fmt::format("20200101 {}", cur_time),
                                                  "%Y%m%d %H:%M");
                    auto target_date_time = now_date_time.add(1, ec::Duration::Minute);
                    return make_tuple(cur_time, target_date_time.format("%H:%M"));
                } else
                    return make_tuple("", "");
            } else
                return make_tuple("", "");
        }
    }*/
    auto it = code_cycle_begin_time_map.find(brief_code);
    if (it != code_cycle_begin_time_map.end()) {
        auto time_vector_it = it->second.find(cycle);
        if (time_vector_it != it->second.end()) {
            for (auto &time_tuple: time_vector_it->second) {
                if (compare_time(cur_time, std::get<0>(time_tuple), std::get<1>(time_tuple))) {
                    return time_tuple;
                }
            }
        }
    }
    return make_tuple("", "");
}

unordered_set<string> InstrumentTradeConfig::get_dur_trade_minute_str(const string &code) {
    unordered_set<string> minute_time_set;
    auto begin_time = InstrumentTradeConfig::GetBeginTime(code);
    auto end_time = InstrumentTradeConfig::GetEndTime(code);
    auto exchange = InstrumentTradeConfig::GetExchange(code);
    auto kline_time_list = get_dur_trade_minute_str_v2
            (code, begin_time.substr(0, 5), end_time.substr(0, 5));
    for (auto &time: kline_time_list) {
        auto tmp_time = time == string("10:15:00") ? "10:30:00" : time;
        if (exchange == "CFFEX")
            tmp_time = time;
        minute_time_set.emplace(tmp_time.substr(0, 5));
    }
    return minute_time_set;
}
