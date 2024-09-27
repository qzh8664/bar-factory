//
// Created by xyd on 2024/4/16.
//

#ifndef SIM_TRADER_SERVER_SPREED_VOLUME_BAR_H
#define SIM_TRADER_SERVER_SPREED_VOLUME_BAR_H

#include "common_header.h"
#include "nlohmann/json.hpp"
#include "tick_common/tick_struct.h"
#include "spdlog/spdlog.h"
#include "tick_common/TradeDate.h"
#include <utils/tech.h>
#include "tick_common/spreed_struct.h"
class spreed_detail;
/// @brief Butterfly价格计算器
/// @details 封装了Butterfly的价格计算逻辑
class volume_bar_detail {
public:
    inline void fill_detail(const tick_detail_info &detail) {
        ENTER_FUNCTION;
        code = detail.code;
        trade_day = detail.trade_day;
        begin_volume = detail.volume;
        low = detail.last_price;
        high = detail.last_price;
        volume = detail.volume;
        open = detail.last_price;
        begin_open_interest = detail.open_interest;
        open_interest = detail.open_interest;
        EXIT_FUNCTION;
    };
public:
    ///合约代码
    string code;
    string trade_day;
    ///交易所
    string symbol;
    ///开始价格
    double open;
    ///最高价
    double high;
    ///最低价
    double low;
    int volume;
    int begin_volume;
    ///开始价格
    double close;
    int64_t open_interest;
    int64_t begin_open_interest;
    double money{};
};
class future_detail {
public:
    inline void volume_range_on_tick(const tick_detail_info &detail) {
        ENTER_FUNCTION;
        range.fit(detail.code, detail.money, detail.volume, detail.open_interest, detail.ask_price,
                  detail.bid_price, detail.update_time);
        EXIT_FUNCTION;
    }

public:
    string code;
    range_delta range;
    volume_bar_detail bar{};
};

class spreed_volume_bar_detail {
public:
    string spreed_code;
    string trade_date;
    ///开始价格
    double open;
    ///最高价
    double high;
    ///最低价
    double low;
    ///开始价格
    double close;
    ///增加字段
    string begin_time;
    int64 begin_volume;
    string end_time;
    int64 dur_sec;
    speed_code_config *code_detail;
};

struct spreed_config {
    double ask_volume_per;
    double bid_volume_per;
    double first_leg_volume_per;
    double second_leg_volume_per;
};

class t_tick_volume_threshold_parser;

class spreed_detail {
public:
    inline bool check_and_update() {
        auto now = ec::Date();
        if (now.diff(m_last_pub_date) >= 1) {
            m_last_pub_date = now;
            return true;
        }
        return false;
    }

    inline void update_bar_detail() {
        bar.low = tick.last_price > bar.low ? bar.low : tick.last_price;
        bar.high = tick.last_price > bar.high ? tick.last_price : bar.high;
        bar.close = tick.last_price;
    }

    void fill_bar_detail(const tick_detail_info &detail) {
        ENTER_FUNCTION;
        bar.open = tick.last_price;
        bar.close = tick.last_price;
        bar.high = tick.last_price;
        bar.low = tick.last_price;
        bar.begin_time = detail.update_time;
        bar.trade_date = detail.trade_day;
        if (detail.update_time == "20:59:00") {
            bar.begin_time = TradeDate::get_minute_str("21:00:00");
        } else if (detail.update_time == "08:59:00") {
            bar.begin_time = TradeDate::get_minute_str("09:00:00");
        } else if (detail.update_time == "09:29:00") {
            bar.begin_time = TradeDate::get_minute_str("09:30:00");
        } else {
            bar.begin_time = TradeDate::get_minute_str(detail.update_time);
        }
        bar.begin_volume = tick.volume;
        EXIT_FUNCTION;
    }

public:
    int m_threshold;
    ec::Date m_last_pub_date;
    spreed_tick tick{};
    spreed_volume_bar_detail bar{};
};

class spreed_volume_bar_db_detail {
public:
    spreed_volume_bar_db_detail() = default;

    spreed_volume_bar_db_detail(const spreed_volume_bar_detail &detail,
                                int64 tick_volume,
                                const string &end_time, int window) {
        code = detail.code_detail->speed_code;
        trade_day = detail.trade_date;
        open = detail.open;
        high = detail.high;
        low = detail.low;
        close = detail.close;
        volume = tick_volume - detail.begin_volume;
        dur_sec = InstrumentTradeConfig::get_trade_time_dur_second
                (detail.code_detail->first_leg_code,
                 detail.begin_time.substr(9),
                 end_time);
        _begin_time = detail.begin_time;
        _end_time = TradeDate::get_minute_str(end_time);
        _window = window;
    };

    inline void init(const spreed_volume_bar_detail &detail,
                     int64 tick_volume,
                     const string &end_time, int window) {
        code = detail.code_detail->speed_code;
        trade_day = detail.trade_date;
        open = detail.open;
        high = detail.high;
        low = detail.low;
        close = detail.close;
        volume = tick_volume - detail.begin_volume;
        dur_sec = InstrumentTradeConfig::get_trade_time_dur_second
                (detail.code_detail->first_leg_code,
                 detail.begin_time.substr(9),
                 end_time);
        _begin_time = detail.begin_time;
        _end_time = TradeDate::get_minute_str(end_time);
        _window = window;
    }

    inline nlohmann::json to_json() {
        return {
                {"begin_time", _begin_time},
                {"end_time",   _end_time},
                {"window",     _window},
                {"symbolName", code},
                {"trade_day",  trade_day},
                {"open",       open},
                {"high",       high},
                {"low",        low},
                {"volume",     volume},
                {"close",      close},
                {"dur_sec",    dur_sec},
        };
    };
    ///合约代码
    string code;
    string trade_day;
    string _begin_time;
    string _end_time;
    int _window{};
    ///开始价格
    double open{};
    ///最高价
    double high{};
    ///最低价
    double low{};
    int64 volume{};
    ///开始价格
    double close{};
    ///增加字段
    int64 dur_sec{};
};

struct WindowsCache {
    unordered_map<string, spreed_detail> spreed_volume_bar_map;
};

class spreed_volume_bar {
public:
    void Init();

    void on_tick(const tick_detail_info &detail);

    void session_end(const string &end_minute);

    void trade_ahead_end(const string &end_minute) {};
private:
    void session_end_trunc(const tick_detail_info &detail, int window, spreed_detail &spreed);
    static unordered_map<string, double> get_last_n_day_avg_volume(int days);

    static void add_pub_detail(nlohmann::json &data_list, int window, const nlohmann::json &data);

    ///入库进程
    void dump_to_db(spreed_volume_bar_db_detail &detail);

    static void dump_to_db_batch(const std::shared_ptr<list<spreed_volume_bar_db_detail>> &detail_list);

    bool check_out_time(const tick_detail_info &detail);

    bool is_auction_tick(const tick_detail_info &detail);

    void new_parse_detail(const tick_detail_info &detail, int window, spreed_detail &cache);

    ///初始化自定义合约的内存结构
    void build_speed_detail_info();


private:
    unordered_map<string, unordered_set<string>> code_to_speed_code_map;
    unordered_map<string, string> end_time_map;
    unordered_map<string, string> begin_time_map;
    unordered_map<int, WindowsCache> windows_cache_map;
    unordered_map<string, speed_code_config> speed_code_config_map;
    std::shared_ptr<list<spreed_volume_bar_db_detail>> detail_db_cache;
    int m_batch_size;
};


#endif //SIM_TRADER_SERVER_SPREED_VOLUME_BAR_H
