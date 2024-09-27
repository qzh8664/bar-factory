//
// Created by admin、 on 2023/4/3.
//

#ifndef SIM_TRADER_SERVER_TICK_STRUCT_H
#define SIM_TRADER_SERVER_TICK_STRUCT_H

#include "nlohmann/json.hpp"
#include "spdlog/spdlog.h"
#include "utils/InstrumentTradeConfig.h"
#include "TradeDate.h"

class tick_detail_info {
public:
    inline nlohmann::json to_tac_json(const string pub_code = "") {
        auto hm = fmt::format("{}.{} {}", update_time.substr(0, 2),
                              update_time.substr(3, 2),
                              update_time.substr(6));
        auto datetime = fmt::format("{}-{}-{} {}.000+08:00", action_day.substr(0, 4), action_day.substr(4, 2),
                                    action_day.substr(6, 2), update_time);
        auto config = InstrumentTradeConfig::GetConfig(code);
        string name;
        int multiplier = 1;
        float tick_size = 1;
        if (config != nullptr) {
            name = config->name;
            multiplier = config->multiplier;
            tick_size = config->tick_size;
        }
        auto InstId = code;
        if (!pub_code.empty()) InstId = pub_code;
        nlohmann::json data = {
                {"Name",           name},
                {"hm",             std::stof(hm)},
                {"T",              datetime},
                {"O",              open},
                {"InstId",         InstId},
                {"L",              low},
                {"H",              high},
                {"C",              last_price},
                {"Fd",             (last_price - pre_settle_price) / pre_settle_price},
                {"BV",             bid_volume},
                {"AV",             ask_volume},
                {"V",              volume},
                {"I",              open_interest},
                {"UL",             UpperLimitPrice},
                {"LL",             LowerLimitPrice},
                {"VolumeMultiple", multiplier},
                {"PriceTick",      tick_size},
                {"B",              bid_price},
                {"Turnover",       money},
                {"A",              ask_price},
                {"open_interest",  open_interest}
        };
        return data;
    }
   inline nlohmann::json to_tac_redis_json(const string pub_code = "") {
        auto hm = fmt::format("{}.{}{}", update_time.substr(0, 2),
                              update_time.substr(3, 2),
                              update_time.substr(6));
        auto datetime = fmt::format("{}-{}-{}{}.000+08:00", action_day.substr(0, 4), action_day.substr(4, 2),
                                    action_day.substr(6, 2), update_time);
        auto config = InstrumentTradeConfig::GetConfig(code);
        string name;
        int multiplier = 1;
        float tick_size = 1;
        if (config != nullptr) {
            name = config->name;
            multiplier = config->multiplier;
            tick_size = config->tick_size;
        }
        auto InstId = code;
        if (!pub_code.empty()) InstId = pub_code;
        nlohmann::json data = {
                {"hm",             std::stof(hm)},
                {"T",              datetime},
                {"O",              open},
                {"InstId",         InstId},
                {"L",              low},
                {"H",              high},
                {"C",              last_price},
                {"Fd",             (last_price - pre_settle_price) / pre_settle_price},
                {"BV",             bid_volume},
                {"AV",             ask_volume},
                {"V",              volume},
                {"I",              open_interest},
                {"UL",             UpperLimitPrice},
                {"LL",             LowerLimitPrice},
                {"VolumeMultiple", multiplier},
                {"PriceTick",      tick_size},
                {"B",              bid_price},
                {"Turnover",       money},
                {"A",              ask_price},
                {"open_interest",  open_interest}
        };
        return data;
    }
    inline nlohmann::json to_redis_json() {
        nlohmann::json data = {
                {"InstrumentID",       code},
                {"TradingDay",         trade_day},
                {"ExchangeID",         exchange},
                {"LastPrice",          last_price},
                {"PreSettlementPrice", pre_settle_price},
                {"Fd",                 (last_price - pre_settle_price) / pre_settle_price},
                {"HighestPrice",       high},
                {"LowestPrice",        low},
                {"Volume",             volume},
                {"OpenInterest",       open_interest},
                {"Turnover",           turnover},
                {"UpperLimitPrice",    UpperLimitPrice},
                {"LowerLimitPrice",    LowerLimitPrice},
                {"UpdateMillisec",     millisecond},
                {"UpdateTime",         update_time},
                {"ActionDay",           action_day}
        };
        return data;
    }

    nlohmann::json to_day_bar_json(const string &pub_code, time_t day_bar_timestamp, const string &trade_date) {
        nlohmann::json j;
        nlohmann::json data = {
                {"date_time", fmt::format("{} 00:00:00", trade_date)},
                {"time",      day_bar_timestamp},
                {"open",      open},
                {"high",      high},
                {"low",       low},
                {"close",     last_price},
                {"volume",    volume}
        };
        j["msgType"] = 1;
        j["data"] = data;
        j["symbolName"] = fmt::format("{}.{}", exchange, pub_code);
        j["resolution"] = "1D";
        return j;
    }

    ///合约代码
    string code{};
    string trade_day{};
    string action_day{};
    string update_time{};
    string exchange{};
    double last_price{};
    double settle_price{};
    double ask_price{};
    int64_t bid_volume{};
    double bid_price{};
    int64_t ask_volume{};
    int64_t volume{};
    int64_t open_interest{};
    int64_t pre_open_interest{};
    int64_t turnover{};
    double pre_settle_price{};
    double open{};
    double close{};
    double low{};
    double high{};
    double money{};
    double UpperLimitPrice;
    double LowerLimitPrice;
    float PriceTick;
    int update_sec;
    int millisecond;
    int VolumeMultiple;
};

class TruncMinuteTickDetail {
public:
    nlohmann::json to_spreed_json() {
        auto begin_time = ec::Date(date_time, "%Y%m%d %H:%M:%S");
        nlohmann::json data = {{"datetime",   begin_time.stamp()},
                               {"exchange",   "XYD"},
                               {"window",     window},
                               {"symbolName", code},
                               {"trade_day",  day},
                               {"open",       open},
                               {"high",       high},
                               {"low",        low},
                               {"volume",     last_volume - begin_volume},
                               {"close",      close}
        };
        return {
                {"data",   data},
                {"period", fmt::format("m{}", window)}
        };
    }

    nlohmann::json to_tac_json(const string &pub_code) {
        nlohmann::json j;
        string time = date_time;
        if (date_time.size() < 16) {
            time.append(":00");
        }
        if (time.size() != 17) {
            return j;
        }
        nlohmann::json data = {
                {"date_time", time},
                {"time",      ec::Date(time, "%Y%m%d %H:%M:%S").stamp()},
                {"open",      open},
                {"high",      high},
                {"low",       low},
                {"close",     close},
                {"volume",    last_volume - begin_volume}
        };
        j["msgType"] = 1;
        j["data"] = data;
        j["symbolName"] = fmt::format("{}.{}", exchange, pub_code);
        if (window == 60) {
            j["resolution"] = "1H";
        } else {
            j["resolution"] = fmt::format("{}M", window);
        }
        return j;
    }

    nlohmann::json to_json() {
        nlohmann::json j;
        j["code"] = code;
        j["trade_date"] = day;
        j["open"] = open;
        j["close"] = close;
        j["high"] = high;
        j["low"] = low;
        j["volume"] = last_volume - begin_volume;
        j["exchange"] = "XYD";
        j["datetime"] = date_time;
        j["time"] = ec::Date(date_time, "%Y%m%d %H:%M:%S").stamp();
        j["is_domain"] = is_domain;
        return j;
    }

    nlohmann::json to_strategy_json() {
        nlohmann::json j;
        j["code"] = code;
        j["trade_date"] = day;
        j["open"] = open;
        j["close"] = close;
        j["high"] = high;
        j["low"] = low;
        j["volume"] = last_volume - begin_volume;
        j["exchange"] = exchange;
        j["open_interest"] = open_interest;
        j["datetime"] = date_time;
        j["time"] = ec::Date(date_time, "%Y%m%d %H:%M:%S").stamp();
        j["is_domain"] = is_domain;
        return j;
    }

    void clear_minute_info() {
        begin_volume = last_volume;
        open = close;
        high = close;
        low = close;
        is_init = true;
    }

    std::string day;
    std::string act_day;
    ///合约代码
    std::string code;
    ///交易所
    std::string exchange;
    std::string symbol;
    ///开始价格
    double open{};
    ///最高价
    double high{};
    ///最低价
    double low{};
    ///开始数量
    int64_t begin_volume{};
    int64_t last_volume{};
    ///开始价格
    double close{};
    std::string date_time;
    std::string cur_minute{};
    std::string begin_minute{};
    std::string end_minute{};
    int window{};
    int is_domain{};
    int64_t open_interest;
    double money;
    double begin_money;
    bool is_init;
};

#endif //SIM_TRADER_SERVER_TICK_STRUCT_H
