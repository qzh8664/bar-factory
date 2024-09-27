//
// Created by admin、 on 2023/11/6.
//

#ifndef SIM_TRADER_SERVER_TECH_H
#define SIM_TRADER_SERVER_TECH_H

#include "InstrumentTradeConfig.h"
#include "local_string.h"
#include "nlohmann/json.hpp"
class Ema {
public:
    Ema() {
        _alpha = 0.1;
        _ema = 0;
    };

    Ema(int span) {
        _alpha = 2.0 / (1.0 + span);
        _ema = 0;
    };

    void reset() {
        _ema = 0;
    }

    float value() {
        return _alpha;
    }

    float fit(float val) {
        if (_ema == 0) {
            _ema = val;
        } else {
            _ema = _alpha * val + (1 - _alpha) * _ema;
        }
        return _ema;
    }

private:
    float _alpha;
    float _ema;
};

class Macd {
private:
    Ema _ema_short;
    Ema _ema_long;
    Ema _ema_e;
    float diff;
    float dea;
    float macd;

public:
    Macd(int s, int l, int m) {
        _ema_short = Ema(s);
        _ema_long = Ema(l);
        _ema_e = Ema(m);
        diff = 0;
        dea = 0;
        macd = 0;
    }

    float value() {
        return macd;
    }


    float fit(float val) {
        diff = _ema_short.fit(val) - _ema_long.fit(val);
        dea = _ema_e.fit(diff);
        macd = 2 * (diff - dea);
        return macd;
    }

    void reset() {
        diff = 0;
        dea = 0;
        macd = 0;
        _ema_e.reset();
        _ema_long.reset();
        _ema_short.reset();
    }
};

class price_range {
public:

    explicit price_range(const string &code, int threshold);

    void fit(double price, const string &update_time);

    double get_max_range() const;

    PRICE_DIRECT get_direct();

    double get_this_delta();

private:
    double m_threshold_value;
    string high_time, low_time;
    double _high = 0, _low = 10000000;
    double _this_price;
    PRICE_DIRECT direct = PRICE_DIRECT::P_DIRECT_DOWN;
};

class range_delta {
public:
    range_delta() : _last_volume(0), _last_avg_price(0),
                    _lift_volume(0), _hit_volume(0), _lift_OI_volume(0),
                    _hit_OI_volume(0) {};
    enum class change_type {
        up = 0,
        down,
        none
    };

    change_type get_tick_price_change_type(const string &code, const double ask_p, const double bid_p) {
        auto tick_size = InstrumentTradeConfig::GetTickSize(code);
        if ((bid_p > _last_bid_p && ask_p > _last_ask_p)
            || ((bid_p > _last_bid_p && ask_p > _last_ask_p) && (abs(bid_p - ask_p - tick_size) < 0.00001))) {
            return change_type::up;
        } else if ((bid_p < _last_bid_p && ask_p < _last_ask_p)
                   || ((bid_p < _last_bid_p || ask_p < _last_ask_p) && (abs(bid_p - ask_p - tick_size) < 0.00001))) {
            return change_type::down;
        } else {
            return change_type::none;
        }
    }

    inline std::tuple<int, int, int, int, int, int, int, int>
    fit(const string &code, double turnover, const int volume,
        const int64 OI, const double ask_p, const double bid_p,
        const string &up_time,bool is_update_price = true) {
        double lift_volume = 0, lift_OI_volume = 0, hit_OI_volume;
        double hit_volume = 0;
        if (_last_volume == 0) {
            if (volume != 0) {
                update_field(turnover / volume, volume, OI, ask_p, bid_p, turnover,true);
            }
            return std::make_tuple(0, 0, 0, 0, 0, 0, 0, 0);
        }
        auto delta_volume = volume - _last_volume;
        if (delta_volume == 0) {
            return std::make_tuple(0, 0, 0, 0, 0, 0, 0, 0);
        }
        auto delta_OI = OI - _last_OI;
        int multiplier = 0;
        try {
            multiplier = InstrumentTradeConfig::GetMultiplier(code);
        } catch (...) {
            return std::make_tuple(0, 0, 0, 0, 0, 0, 0, 0);
        }
        auto avg_price = (turnover - _last_turnover) / delta_volume / multiplier;
        if (up_time == "20:59:00" || up_time == "08:59:00") {
            update_field(avg_price, volume, OI, ask_p, bid_p, turnover,true);
            return std::make_tuple(0, 0, 0, 0, 0, 0, 0, 0);
        }
        if (avg_price > _last_ask_p || _last_bid_p == 0) {
            lift_volume = delta_volume;
        } else if (avg_price < _last_bid_p || _last_ask_p == 0) {
            hit_volume = delta_volume;
        } else {
            if (_last_ask_p - _last_bid_p != 0) {
                lift_volume = delta_volume * (avg_price - _last_bid_p) / (_last_ask_p - _last_bid_p);
                hit_volume = delta_volume * (_last_ask_p - avg_price) / (_last_ask_p - _last_bid_p);
            }
        }
        if (lift_volume + hit_volume != 0) {
            lift_OI_volume = delta_OI * (lift_volume) / (lift_volume + hit_volume);
            hit_OI_volume = delta_OI * (hit_volume) / (lift_volume + hit_volume);
            _lift_OI_volume += lift_OI_volume;
            _hit_OI_volume += hit_OI_volume;
            _lift_open_OI += lift_OI_volume > 0 ? lift_OI_volume : 0;
            _lift_close_OI += lift_OI_volume < 0 ? lift_OI_volume : 0;
            _hit_open_OI += hit_OI_volume > 0 ? hit_OI_volume : 0;
            _hit_close_OI += hit_OI_volume < 0 ? hit_OI_volume : 0;
        }
        _lift_volume += lift_volume;
        _hit_volume += hit_volume;
/*        if (code == "ec2404")
            SPDLOG_INFO ("delta_volume:{} volume:{} _last_volume:{} ode:{} up_time:{} lift_volume:{},"
                         "avg_price:{} hit_volume:{} _last_ask_p:{} _last_bid_p:{}",
                         delta_volume, volume, _last_volume, code, up_time, lift_volume,
                         avg_price, hit_volume, _last_ask_p, _last_bid_p);*/
        update_field(avg_price, volume, OI, ask_p, bid_p, turnover,is_update_price);
        return std::make_tuple(
                local_string::Round(_lift_volume, 0),
                local_string::Round(_hit_volume, 0),
                local_string::Round(_lift_OI_volume, 0),
                local_string::Round(_hit_OI_volume, 0),
                local_string::Round(_lift_open_OI, 0),
                local_string::Round(_lift_close_OI, 0),
                local_string::Round(_hit_open_OI, 0),
                local_string::Round(_hit_close_OI, 0));
    }

    std::tuple<int, int, int, int, int, int, int, int> get_and_reset_delta() {
        auto return_value = std::make_tuple(
                local_string::Round(_lift_volume, 0),
                local_string::Round(_hit_volume, 0),
                local_string::Round(_lift_OI_volume, 0),
                local_string::Round(_hit_OI_volume, 0),
                local_string::Round(_lift_open_OI, 0),
                local_string::Round(_lift_close_OI, 0),
                local_string::Round(_hit_open_OI, 0),
                local_string::Round(_hit_close_OI, 0));
        _lift_volume = 0;
        _hit_volume = 0;
        _lift_OI_volume = 0;
        _hit_OI_volume = 0;
        _lift_open_OI = 0;
        _lift_close_OI = 0;
        _hit_open_OI = 0;
        _hit_close_OI = 0;
        return return_value;
    }

    void reset_delta() {
        _last_volume = 0;
        _lift_volume = 0;
        _hit_volume = 0;
        _lift_OI_volume = 0;
        _hit_OI_volume = 0;
        _lift_open_OI = 0;
        _lift_close_OI = 0;
        _hit_open_OI = 0;
        _hit_close_OI = 0;
        _dur_sec = 0;
    }

    std::tuple<int, int, int, int, int, int, int, int> get_delta() const {
        return std::make_tuple(
                local_string::Round(_lift_volume, 0),
                local_string::Round(_hit_volume, 0),
                local_string::Round(_lift_OI_volume, 0),
                local_string::Round(_hit_OI_volume, 0),
                local_string::Round(_lift_open_OI, 0),
                local_string::Round(_lift_close_OI, 0),
                local_string::Round(_hit_open_OI, 0),
                local_string::Round(_hit_close_OI, 0));
    }
public:
    inline void update_field(double avg_price, const int volume, const int OI,
                             const double ask_p, const double bid_p, const double turnover,bool is_update_price) {
        _last_volume = volume;
        _last_turnover = turnover;
        if(is_update_price) {
            _last_ask_p = ask_p;
            _last_bid_p = bid_p;
            _last_avg_price = avg_price;
        }
        _last_OI = OI;
    }
    inline nlohmann::json to_json() const {
        return nlohmann::json{
                {"lift_volume", local_string::Round(_lift_volume, 0)},
                {"hit_volume", local_string::Round(_hit_volume, 0)},
                {"lift_OI_volume", local_string::Round(_lift_OI_volume, 0)},
                {"hit_OI_volume", local_string::Round(_hit_OI_volume, 0)},
                {"lift_open_OI", local_string::Round(_lift_open_OI, 0)},
                {"lift_close_OI", local_string::Round(_lift_close_OI, 0)},
                {"hit_open_OI", local_string::Round(_hit_open_OI, 0)},
                {"hit_close_OI", local_string::Round(_hit_close_OI, 0)}
        };
    };

    inline void update_field_1(const int volume, const int OI, const double turnover) {
        _last_volume = volume;
        _last_turnover = turnover;
        _last_OI = OI;
    }

    double _last_turnover{};
    double _last_ask_p{};
    double _last_bid_p{};
    int _last_volume;
    int _last_OI{};
    double _last_avg_price;

    double _lift_volume{};
    double _hit_volume{};
    double _lift_OI_volume{};
    double _hit_OI_volume{};
    double _lift_open_OI{};
    double _lift_close_OI{};
    double _hit_open_OI{};
    double _hit_close_OI{};
    int64_t _dur_sec{};
};

struct tech {
    static float get_ema(float var, float last_ema, float window);
};

class tick_price_change_detail {
public:
    void fit(const string &code, double turnover, const int volume,
             const int64 OI, const double ask_p, const double bid_p, const string &up_time, bool is_offline = false) {
        auto type = cur_change.get_tick_price_change_type(code, ask_p, bid_p);
        if (type == range_delta::change_type::up) {
            auto result = cur_change.get_and_reset_delta();
            range_up_change._lift_volume += std::get<0>(result);
            range_up_change._hit_volume += std::get<1>(result);
            range_up_change._lift_OI_volume += std::get<2>(result);
            range_up_change._hit_OI_volume += std::get<3>(result);
            range_up_change._lift_open_OI += std::get<4>(result);
            range_up_change._lift_close_OI += std::get<5>(result);
            range_up_change._hit_open_OI += std::get<6>(result);
            range_up_change._hit_close_OI += std::get<7>(result);
            range_up_change._dur_sec += get_and_reset_dur_sec(code,up_time,is_offline);
        } else if (type == range_delta::change_type::down) {
            auto result = cur_change.get_and_reset_delta();
            range_down_change._lift_volume += std::get<0>(result);
            range_down_change._hit_volume += std::get<1>(result);
            range_down_change._lift_OI_volume += std::get<2>(result);
            range_down_change._hit_OI_volume += std::get<3>(result);
            range_down_change._lift_open_OI += std::get<4>(result);
            range_down_change._lift_close_OI += std::get<5>(result);
            range_down_change._hit_open_OI += std::get<6>(result);
            range_down_change._hit_close_OI += std::get<7>(result);
            range_down_change._dur_sec += get_and_reset_dur_sec(code,up_time,is_offline);
        }
        cur_change.fit(code, turnover, volume, OI, ask_p, bid_p, up_time);
    };

    inline void reset_delta() {
        range_up_change.reset_delta();
        range_down_change.reset_delta();
    }
    inline int64_t get_and_reset_dur_sec(const string & code,const string &up_time,bool is_offline = false){
        if(is_offline){
            auto dur = InstrumentTradeConfig::get_trade_time_dur_second(code,last_up_time,up_time);
            last_up_time = up_time;
            return dur;
        }
        auto dur_sec = time(nullptr) - last_dump_time;
        ///如果间隔太大,可能是茶歇时间,根据下发时间计算
        if(dur_sec > 800){
            dur_sec = InstrumentTradeConfig::get_trade_time_dur_second(code,last_up_time,up_time);
        }
        time(&last_dump_time);
        last_up_time = up_time;
        return dur_sec;
    }
public:
    time_t last_dump_time;
    string last_up_time;
    range_delta cur_change;
    range_delta range_up_change;
    range_delta range_down_change;
};


#endif //SIM_TRADER_SERVER_TECH_H
