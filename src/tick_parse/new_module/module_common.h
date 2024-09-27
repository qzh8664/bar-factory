//
// Created by xyd on 2024/6/18.
//

#ifndef SIM_TRADER_SERVER_MODULE_COMMON_H
#define SIM_TRADER_SERVER_MODULE_COMMON_H

#include "common_header.h"
#include "common/global_content.h"
#include <utils/tech.h>
#include <tick_parse/common/tick_struct.h>
#include <utils/InstrumentTradeConfig.h>
#include <zmq_conn/zmq_adaptor.h>
#include "CodePublishCheck.h"
#include <common/TradeDate.h>
#include "mongo_header.h"
#include "module_detail/spreed_struct.h"

string get_tick_cur_time(const tick_detail_info &detail);

class BarBaseDetail {
public:
    virtual nlohmann::json to_json() const;

    virtual void update(const tick_detail_info &detail);

    virtual void fill(const tick_detail_info &detail);

    virtual void final_update(const tick_detail_info &detail);

    virtual void some_thing(const string &update_time) {};

    virtual void force_end(const string end_time) {};

    virtual bool is_end(const string &end_time) { return false; };

    inline void set_window(int window) {
        _window = window;
    };

    virtual void clear() {
        open = close;
        close = 0;
        low = 1000000;
        high = 0;
        open_interest = 0;
        volume = 0;
        money = 0;
    }

    string code;
    string trade_day;
    string symbol;
    string exchange;
    ///开始价格
    double open{};
    ///最高价
    double high{};
    ///最低价
    double low{};
    double close{};
    int volume{};
    int is_domain{};
    double money{};
    int64_t open_interest{};
    double low_limit_price;
    double up_limit_price;
    int _window;
};

class BarExtentDetail {
public:
    void clear() {
        _lift_close_OI = 0;
        _hit_close_OI = 0;
        _lift_volume = 0;
        _hit_volume = 0;
        _lift_OI_volume = 0;
        _hit_OI_volume = 0;
        _lift_open_OI = 0;
        _hit_open_OI = 0;
        _dur_sec = 0;
    }

    BarExtentDetail &operator=(const range_delta &other) {
        _lift_close_OI = other._lift_close_OI;
        _hit_close_OI = other._hit_close_OI;
        _lift_volume = other._lift_volume;
        _hit_volume = other._hit_volume;
        _lift_OI_volume = other._lift_OI_volume;
        _hit_OI_volume = other._hit_OI_volume;
        _lift_open_OI = other._lift_open_OI;
        _dur_sec = other._dur_sec;
        return *this;
    }

    [[nodiscard]] nlohmann::json to_json() const {
        nlohmann::json j;
        j["lift_volume"] = _lift_volume;
        j["hit_volume"] = _hit_volume;
        j["lift_OI_volume"] = _lift_OI_volume;
        j["hit_OI_volume"] = _hit_OI_volume;
        j["lift_open_OI"] = _lift_open_OI;
        j["lift_close_OI"] = _lift_close_OI;
        j["hit_open_OI"] = _hit_open_OI;
        j["hit_close_OI"] = _hit_close_OI;
        j["dur_sec"] = _dur_sec;
        return j;
    }

    BarExtentDetail &operator+=(const BarExtentDetail &detail) {
        _lift_volume += detail._lift_volume;
        _hit_volume += detail._hit_volume;
        _lift_OI_volume += detail._lift_OI_volume;
        _hit_OI_volume += detail._hit_OI_volume;
        _lift_open_OI += detail._lift_open_OI;
        _lift_close_OI += detail._lift_close_OI;
        _hit_open_OI += detail._hit_open_OI;
        _hit_close_OI += detail._hit_close_OI;
        _dur_sec += detail._dur_sec;
        return *this;
    }

    double _lift_volume{};
    double _hit_volume{};
    double _lift_OI_volume{};
    double _hit_OI_volume{};
    double _lift_open_OI{};
    double _hit_open_OI{};
    double _lift_close_OI{};
    double _hit_close_OI{};
    int64_t _dur_sec{};
};

class BarWithExtentDetail : public BarBaseDetail {
public:
    BarWithExtentDetail &operator+=(const BarWithExtentDetail &detail) {
        high = std::max(high, detail.high);
        low = std::min(low, detail.low);
        if (open == 0) {
            open = detail.open;
        }
        volume += detail.volume;
        open_interest += detail.open_interest;
        money += detail.money;
        up_detail += detail.up_detail;
        down_detail += detail.down_detail;
        return *this;
    }

    void clear() override {
        BarBaseDetail::clear();
        up_detail.clear();
        down_detail.clear();
    }

    [[nodiscard]] nlohmann::json to_json() const override;

    void update(const tick_detail_info &detail) override;

    void fill(const tick_detail_info &detail) override;

    void final_update(const tick_detail_info &detail) override;

    void some_thing(const string &update_time) override;

    void force_end(const string end_time) override {
        some_thing(end_time);
    };
    BarExtentDetail up_detail;
    BarExtentDetail down_detail;
    tick_price_change_detail delta;
};

class MinBarDetail : public BarWithExtentDetail {
public:
    [[nodiscard]] nlohmann::json to_json() const override;

    void fill(const tick_detail_info &detail) override;

    void final_update(const tick_detail_info &detail) override;

    void some_thing(const string &update_time) override;

    [[nodiscard]] inline double get_delta_volume() const {
        return up_detail._lift_volume + down_detail._lift_volume
               - up_detail._hit_volume - down_detail._hit_volume;
    };

    inline void force_end(const string force_end_time) override {
        BarWithExtentDetail::force_end(force_end_time);
        cur_min = force_end_time.substr(0, 5);
        date_time = TradeDate::get_minute_str(force_end_time);
    };

    inline bool is_end(const string &end_time) override {
        return cur_min == end_time.substr(0, 5);
    };
    string cur_min;
    string date_time;
};

class NotMinBarDetail : public BarWithExtentDetail {
public:
    [[nodiscard]] nlohmann::json to_json() const override;

    void fill(const tick_detail_info &detail) override;

    void final_update(const tick_detail_info &detail) override;

    void some_thing(const string &update_time) override;

    inline bool is_end(const string &force_end_time) override {
        return end_time.substr(9) == force_end_time;
    };

    inline void force_end(const string force_end_time) override {
        BarWithExtentDetail::force_end(force_end_time);
        end_time = TradeDate::get_minute_str(force_end_time);
        dur_sec = InstrumentTradeConfig::get_trade_time_dur_second(code,
                                                                   begin_time.substr(9),
                                                                   end_time.substr(9));
    };
    string begin_time;
    string end_time;
    int64 dur_sec;
};

template<class T>
class BarParserBase {
public:
    virtual void Init() {
        SPDLOG_INFO("enter BarParserBase init");
        nlohmann::json &config = global_content::GetInstance().get_config();
        for (auto &cycle: cycle_list) {
            SPDLOG_INFO("get cycle :{}", cycle);
            windows_cache_map[cycle] = std::unordered_map<string, T>();
        }
        string volume_bar_hold_size;
        if (config.contains("pub_interval")) {
            m_publishCheck.set_publish_interval(config["pub_interval"].get<int>());
        } else {
            m_publishCheck.set_publish_interval(0);
        }
        load_the_last_domain_code();
        SPDLOG_INFO("exit BarParserBase init");
    };

    virtual void on_tick(const tick_detail_info &detail) {
        ENTER_FUNCTION;
        if (check_out_time(detail)) {
            return;
        }
        if (is_auction_tick(detail)) {
            for (auto &[window, windows_cache]: windows_cache_map) {
                windows_cache.erase(detail.code);
                T bar_detail;
                bar_detail.fill(detail);
                bar_detail.set_window(window);
                windows_cache.emplace(detail.code, bar_detail);
            }
            return;
        }
        nlohmann::json j;
        auto now = std::chrono::system_clock::now();
        m_tick_stamp_dur = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch());
        bool is_domain = all_domain_code_set.count(detail.code) != 0;
        ///检测是否是domain,spreed不做检测
        bool publish_flag = m_publishCheck.check_and_update(detail.code) && (is_domain || detail.code.size() > 8);
        for (auto &[window, windows_cache]: windows_cache_map) {
            auto it = windows_cache.find(detail.code);
            if (it == windows_cache.end()) {
                T bar_detail;
                bar_detail.fill(detail);
                bar_detail.set_window(window);
                windows_cache.emplace(detail.code, bar_detail);
            } else {
                it->second.update(detail);
                if (check_bar_threshold(window, detail, it->second)) {
                    it->second.final_update(detail);
                    push_to_queue(it->second);
                    if (is_domain)
                        add_pub_detail(j, window, it->second.to_json());
                    it->second.fill(detail);
                } else {
                    if (publish_flag) {
                        it->second.some_thing(detail.update_time);
                        auto data = it->second.to_json();
                        ///批量推送接口
                        add_pub_detail(j, window, data);
                    }
                }
            }
        }
        if (!j.empty()) {
            nlohmann::json j_detail;
            j_detail["code"] = detail.code;
            j_detail["exchange"] = detail.exchange;
            j_detail["detail"] = j;
            PublisherContain::GetInstance().publish(m_batch_bar_topic, j_detail);
        }
        EXIT_FUNCTION;
    };

    void add_pub_detail(nlohmann::json &data_list, int window, const nlohmann::json &data) {
        nlohmann::json j_detail;
        string period;
        if (window < 200) {
            period = fmt::format("{}m", window);
        } else {
            period = std::to_string(window);
        }
        j_detail["period"] = period;
        j_detail["data"] = data;
        data_list.push_back(j_detail);
    }

    virtual void session_end(const string &end_minute) {
        ENTER_FUNCTION;
        if (TradeDate::isHolidays()) return;
        for (auto &[window, windows_cache]: windows_cache_map) {
            for (auto it = windows_cache.begin(); it != windows_cache.end();) {
                if (!InstrumentTradeConfig::IsNightOrLastEndTime(it->second.code, end_minute)) {
                    it++;
                    continue;
                }
                auto end_time = TradeDate::get_minute_str(end_minute);
                if (it->second.is_end(end_time)) {
                    windows_cache.erase(it++);
                    continue;
                }
                it->second.force_end(end_minute);
                push_to_queue(it->second);
                windows_cache.erase(it++);
            }
        }
    };

    virtual void trade_ahead_end(const string &end_minute) {};
private:
    virtual bool check_bar_threshold(int window, const tick_detail_info &detail, const T &bar_detail) = 0;

    void load_the_last_domain_code() {
        ENTER_FUNCTION_INFO;
        auto trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");
        auto conn = global_content::GetInstance().GetMongoCommonDbConn();
        auto collection = conn->database("share_db")
                .collection("dominate");
        auto cond_data = bsoncxx::builder::stream::document{}
                << finalize;
        auto results = collection.find(cond_data.view());
        for (auto &result: results) {
            auto symbol_list = result["data"];
            if (symbol_list.type() != bsoncxx::type::k_array) {
                SPDLOG_ERROR("init symbol_list error ,get data type error :{} ,not k_array", symbol_list.type());
                continue;
            }
            auto symbol_array = symbol_list.get_array();
            for (const auto &symbol_info: symbol_array.value) {
                auto doc = symbol_info.get_document();
                auto std_code = doc.value["std_code"].get_string().value.to_string();
                auto start = doc.value["start"].get_string().value.to_string();
                string end;
                if (doc.value["end"].type() == bsoncxx::type::k_null) {
                    end = trade_date;
                } else {
                    end = doc.value["end"].get_string().value.to_string();
                }
                if (trade_date >= start && trade_date <= end) {
                    domain_code_set.insert(std_code);
                }
                all_domain_code_set.insert(std_code);
            }
        }
        SPDLOG_INFO("load domain_code size:{}", domain_code_set.size());
        EXIT_FUNCTION_INFO;
    };

    static bool check_out_time(const tick_detail_info &detail) {
        auto brief_code = common::get_brief_code(detail.code);
        if ((detail.update_time > "15:00:00" ||
             (detail.update_time > "15:15:00" &&
              (brief_code == "T" || brief_code == "TL" || brief_code == "TS" || brief_code == "TF"))) &&
            detail.update_time < "20:50:00") {
            return true;
        }
        if (detail.update_time > "03:00:00" && detail.update_time < "08:00:00") {
            return true;
        }
        return false;
    }

    static bool is_auction_tick(const tick_detail_info &detail) {
        ///I 代表中金所的合约
        if ((detail.update_time == "09:29:00" && *detail.code.begin() == 'I') ||
            detail.update_time == "08:59:00"
            || detail.update_time == "20:59:00") {
            return true;
        }
        return false;
    }

    void push_to_queue(T &bar_detail) {
        ENTER_FUNCTION;
        bar_detail.is_domain = domain_code_set.count(bar_detail.code) == 1 ? 1 : 0;
        bar_detail.symbol = local_string::get_brief_code(bar_detail.code);
        transform(bar_detail.symbol.begin(), bar_detail.symbol.end(), bar_detail.symbol.begin(), ::toupper);
        final_bar_handle(bar_detail);
        public_detail(bar_detail);
        EXIT_FUNCTION;
    }

    void public_detail(const T &detail) {
        nlohmann::json pub_msg = detail.to_json();
        pub_msg["tick_micro_stamp"] = m_tick_stamp_dur.count();
        PublisherContain::GetInstance().publish(m_bar_topic, pub_msg);
//        SPDLOG_INFO("on_volume_bar :{}", pub_msg.dump());
    }

    virtual void final_bar_handle(T &detail_list) = 0;

protected:
    unordered_map<int, unordered_map<string, T>> windows_cache_map;
    std::unordered_set<string> domain_code_set;
    std::unordered_set<string> all_domain_code_set;
    string m_bar_topic;
    string m_batch_bar_topic;
    std::chrono::microseconds m_tick_stamp_dur{};
    CodePublishCheck m_publishCheck{3};
    list<int> cycle_list;
    string m_database_name;
    string m_collection_name;
};

template<class T>
class MultiCycleBarParser : public BarParserBase<T> {
public:
    virtual void multi_cycle_bar_handle(T &detail) = 0;

    void final_bar_handle(T &detail) override {
        ENTER_FUNCTION;
        multi_cycle_bar_handle(detail);
        auto tail = detail.code.substr(detail.code.length() - 4, 4);
        if (tail == "8888" || tail == "9999") {
            return;
        }
        auto cur_date_time = ec::Date().format("%Y%m%d %H:%M:%S");
        for (auto cycle: multi_cycle_list) {
            auto it = last_minute_bar_cache.find(cycle);
            if (it == last_minute_bar_cache.end()) {
                last_minute_bar_cache[cycle] = unordered_map<string, T>();
                last_minute_bar_cache[cycle][detail.code] = detail;
                continue;
            }
            auto code_it = it->second.find(detail.code);
            if (code_it == it->second.end()) {
                it->second[detail.code] = detail;
                continue;
            }

            try {
                auto *cycle_time_set = InstrumentTradeConfig::get_cycle_bar_str_time(detail.code, cycle);
                if (cycle_time_set == nullptr) continue;
                code_it->second += detail;
                auto cur_min = detail.date_time.substr(9, 5);
                if (cycle_time_set->count(cur_min) != 0) {
                    code_it->second.close = detail.close;
                    code_it->second.date_time = detail.date_time;
                    code_it->second._window = cycle;
                    ///数据库缓存
                    multi_cycle_bar_handle(code_it->second);
                    code_it->second.clear();
                }
            } catch (ctp_app::CtpError &e) {
                SPDLOG_ERROR("get_cycle_time_set error : err_info :{}", e.what());
                continue;
            }
        }
        EXIT_FUNCTION;
    }

protected:
    unordered_map<int, unordered_map<string, T>> last_minute_bar_cache;
    list<T> m_bar_data_list;
    std::list<int> multi_cycle_list = {5, 10, 15, 30, 45, 60};
};

template<class T>
class SpreedBarParser : public BarParserBase<T> {
public:
    void on_tick(const tick_detail_info &detail) override {
        auto spreed_code_it = code_to_speed_code_map.find(detail.code);
        if (spreed_code_it == code_to_speed_code_map.end())
            return;
        for (auto &spreed_code: spreed_code_it->second) {
            auto tick_it = code_to_speed_tick_map.find(spreed_code);
            if (tick_it == code_to_speed_tick_map.end())
                continue;
            if (tick_it->second.first_leg_tick.code == detail.code)
                tick_it->second.first_leg_tick = detail;
            else if (tick_it->second.second_leg_tick.code == detail.code)
                tick_it->second.second_leg_tick = detail;
            if (tick_it->second.second_leg_tick.last_price == 0
                || tick_it->second.first_leg_tick.last_price == 0)
                continue;
            if (detail.code == tick_it->second.code_detail->main_code) {
                tick_it->second.calc_the_speed_tick();
                tick_detail_info spreed_detail_data = detail;
                spreed_detail_data.code = spreed_code;
                spreed_detail_data.last_price = tick_it->second.last_price;
                spreed_detail_data.volume = tick_it->second.volume;
                spreed_detail_data.ask_volume = tick_it->second.ask_volume;
                spreed_detail_data.ask_price = tick_it->second.ask_price;
                spreed_detail_data.bid_price = tick_it->second.bid_price;
                spreed_detail_data.bid_volume = tick_it->second.bid_volume;
                BarParserBase<T>::on_tick(detail);
            } else {
                SPDLOG_INFO("on_spreed_tick code:{} main_code:{}", detail.code, tick_it->second.code_detail->main_code);
            }
        }
    }

protected:
    unordered_map<string, unordered_set<string>> code_to_speed_code_map;
    unordered_map<string, spreed_tick> code_to_speed_tick_map;
};

#endif //SIM_TRADER_SERVER_MODULE_COMMON_H
