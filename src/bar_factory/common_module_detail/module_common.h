//
// Created by xyd on 2024/6/18.
//

#ifndef SIM_TRADER_SERVER_MODULE_COMMON_H
#define SIM_TRADER_SERVER_MODULE_COMMON_H

#include "common_header.h"
#include "tick_common/global_content.h"
#include "utils/tech.h"
#include "tick_common/tick_struct.h"
#include "utils/InstrumentTradeConfig.h"
#include <zmq_conn/zmq_adaptor.h>
#include "CodePublishCheck.h"
#include "tick_common/TradeDate.h"
#include "mongo_header.h"
#include "tick_common/spreed_struct.h"
#include "tick_common/mong_sync.h"

string get_tick_cur_time(const tick_detail_info &detail);

class BarBaseDetail {
public:
    [[nodiscard]] virtual nlohmann::json to_json() const;

    [[nodiscard]] virtual nlohmann::json to_tac_json() const;

    virtual void update(const tick_detail_info &detail, bool is_update_price);

    virtual void update(const BarBaseDetail &detail);

    virtual void fill(const tick_detail_info &detail);

    virtual void final_update(const tick_detail_info &detail);

    virtual void some_thing(const string &update_time) {};

    virtual void force_end(const string &end_time) {
        volume = last_volume - volume;
        money = last_money - money;
        open_interest = last_open_interest - open_interest;
    };

    virtual bool is_end(const string &end_time) {
        return end_time.substr(0,5) == m_code_config->m_trade_session.get_day_end_time()
        || end_time.substr(0,5) == m_code_config->m_trade_session.m_night_time_range.end;
    };

    inline void set_window(int window) {
        _window = window;
    };

    virtual bsoncxx::builder::stream::document create_bson_data() {
        bsoncxx::builder::stream::document m_bson_doc;
        auto date_begin_time = ec::Date(date_time, "%Y%m%d %H:%M:%S");
        std::chrono::milliseconds date_time_value = std::chrono::milliseconds
                (date_begin_time.stamp() * 1000l
                 + 8 * 60 * 60 * 1000l);
        m_bson_doc << "open" << open;
        m_bson_doc << "code" << code;
        m_bson_doc << "trade_date" << trade_day;
        m_bson_doc << "datetime" << bsoncxx::types::b_date(date_time_value);
        m_bson_doc << "exchange" << exchange;
        m_bson_doc << "open" << local_string::Round(open, 3);
        m_bson_doc << "high" << local_string::Round(high, 3);
        m_bson_doc << "low" << local_string::Round(low, 3);
        m_bson_doc << "close" << local_string::Round(close, 3);
        m_bson_doc << "volume" << volume;
        m_bson_doc << "open_interest" << open_interest;
        m_bson_doc << "is_domain" << is_domain;
        m_bson_doc << "symbol" << symbol;

        return m_bson_doc;
    };

    virtual BarBaseDetail &operator+=(const BarBaseDetail &detail) {
        high = std::max(high, detail.high);
        low = std::min(low, detail.low);
        if (open == 0) {
            open = detail.open;
        }
        volume += detail.volume;
        open_interest += detail.open_interest;
        money += detail.money;
        close = detail.close;
        return *this;
    }

    virtual void clear() {
        open = close;
        low = close;
        high = close;
        open_interest = last_open_interest;
        volume = last_volume;
        money = last_money;
        date_time.clear();
        code.clear();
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
    int last_volume{};
    int is_domain{};
    double money{};
    int64_t open_interest{};
    double last_money{};
    int64_t last_open_interest{};
    double low_limit_price;
    double up_limit_price;
    string date_time;
    int _window;
    InstrumentConfig *m_code_config;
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
    }

    BarExtentDetail &operator=(const range_delta &other) {
        _lift_close_OI = other._lift_close_OI;
        _hit_close_OI = other._hit_close_OI;
        _lift_volume = other._lift_volume;
        _hit_volume = other._hit_volume;
        _lift_OI_volume = other._lift_OI_volume;
        _hit_OI_volume = other._hit_OI_volume;
        _lift_open_OI = other._lift_open_OI;
        _hit_open_OI = other._hit_open_OI;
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
        return j;
    }

    BarExtentDetail &operator+=(const range_delta &detail) {
        _lift_volume += detail._lift_volume;
        _hit_volume += detail._hit_volume;
        _lift_OI_volume += detail._lift_OI_volume;
        _hit_OI_volume += detail._hit_OI_volume;
        _lift_open_OI += detail._lift_open_OI;
        _lift_close_OI += detail._lift_close_OI;
        _hit_open_OI += detail._hit_open_OI;
        _hit_close_OI += detail._hit_close_OI;
        return *this;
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
};

class BarWithExtentDetail : public BarBaseDetail {
public:
    BarWithExtentDetail &operator+=(const BarWithExtentDetail &detail) {
        BarBaseDetail::operator+=(detail);
        ext_detail += detail.ext_detail;
        return *this;
    }

    void clear() override {
        BarBaseDetail::clear();
        ext_detail.clear();
    }

    [[nodiscard]] nlohmann::json to_json() const override;

    void update(const tick_detail_info &detail, bool is_update_price) override;

    void fill(const tick_detail_info &detail) override;

    void final_update(const tick_detail_info &detail) override;

    void some_thing(const string &update_time) override;

    void force_end(const string &end_time) override {
        BarBaseDetail::force_end(end_time);
        ext_detail = delta;
        delta.reset_delta();;
    };

    [[nodiscard]] nlohmann::json to_tac_json() const override {
        auto j = BarBaseDetail::to_tac_json();
        j["lift_volume"] = local_string::Round(ext_detail._lift_volume, 0);
        j["hit_volume"] = local_string::Round(ext_detail._hit_volume, 0);
        j["lift_OI_volume"] = local_string::Round(ext_detail._lift_OI_volume, 0);
        j["hit_OI_volume"] = local_string::Round(ext_detail._hit_OI_volume, 0);
        j["lift_open_OI"] = local_string::Round(ext_detail._lift_open_OI, 0);
        j["lift_close_OI"] = local_string::Round(ext_detail._lift_close_OI, 0);
        j["hit_open_OI"] = local_string::Round(ext_detail._hit_open_OI, 0);
        j["hit_close_OI"] = local_string::Round(ext_detail._hit_close_OI, 0);
        return j;
    }

    bsoncxx::builder::stream::document create_bson_data() override {
        auto m_bson_doc = BarBaseDetail::create_bson_data();
        m_bson_doc << "lift_volume" << local_string::Round(ext_detail._lift_volume, 0);
        m_bson_doc << "hit_volume" << local_string::Round(ext_detail._hit_volume, 0);
        m_bson_doc << "lift_OI_volume" << local_string::Round(ext_detail._lift_OI_volume, 0);
        m_bson_doc << "hit_OI_volume" << local_string::Round(ext_detail._hit_OI_volume, 0);
        m_bson_doc << "lift_open_OI" << local_string::Round(ext_detail._lift_open_OI, 0);
        m_bson_doc << "lift_close_OI" << local_string::Round(ext_detail._lift_close_OI, 0);
        m_bson_doc << "hit_open_OI" << local_string::Round(ext_detail._hit_open_OI, 0);
        m_bson_doc << "hit_close_OI" << local_string::Round(ext_detail._hit_close_OI, 0);
        m_bson_doc << "turnover" << money;
        m_bson_doc << "window" << _window;
        return m_bson_doc;
    }

    BarExtentDetail ext_detail;
    range_delta delta;
};

class MinBarDetail : public BarWithExtentDetail {
public:
    [[nodiscard]] nlohmann::json to_json() const override;

    void fill(const tick_detail_info &detail) override;

    void final_update(const tick_detail_info &detail) override;

    inline void update(const tick_detail_info &detail, bool is_update_price) override {
        BarWithExtentDetail::update(detail, is_update_price);
    }

    void some_thing(const string &update_time) override;

    [[nodiscard]] inline double get_delta_volume() const {
        return ext_detail._lift_volume - ext_detail._hit_volume;
    };

    inline void force_end(const string &force_end_time) override {
        BarWithExtentDetail::force_end(force_end_time);
        cur_min = force_end_time.substr(0, 5);
    };

    bsoncxx::builder::stream::document create_bson_data() override {
        auto m_bson_doc = BarWithExtentDetail::create_bson_data();
        return m_bson_doc;
    }

    inline bool is_end(const string &end_time) override {
        return cur_min == end_time.substr(0, 5);
    };
    string cur_min;
};

class TimeBarDetail : public BarBaseDetail {
public:
/*    [[nodiscard]] nlohmann::json to_json() const override;

    void fill(const tick_detail_info &detail) override;*/

    inline void final_update(const tick_detail_info &detail) override{
        BarBaseDetail::final_update(detail);
        insert_time = TradeDate::get_minute_str(detail.update_time.substr(0, 5));
        insert_time += ":00";
        cur_min = detail.update_time.substr(0, 5);
    };

    inline void update(const tick_detail_info &detail, bool is_update_price) override {
        BarBaseDetail::update(detail, is_update_price);
    }

//    void some_thing(const string &update_time) override;
    TimeBarDetail &operator+=(const TimeBarDetail &detail) {
        BarBaseDetail::operator+=(detail);
        insert_time = detail.insert_time;
        return *this;
    };
    inline void force_end(const string &force_end_time) override {
        BarBaseDetail::force_end(force_end_time);
        insert_time = TradeDate::get_minute_str(force_end_time);
        if(force_end_time.size() < 7){
            insert_time += ":00";
        }
        cur_min = force_end_time.substr(0, 5);
    };

    bsoncxx::builder::stream::document create_bson_data() override {
        bsoncxx::builder::stream::document new_doc;
        auto m_bson_doc = BarBaseDetail::create_bson_data();
        auto date_insert_time = ec::Date(insert_time, "%Y%m%d %H:%M:%S");
        std::chrono::milliseconds date_insert_time_value = std::chrono::milliseconds
                (date_insert_time.stamp() * 1000l
                 + 8 * 60 * 60 * 1000l);
        m_bson_doc << "windows" << _window;
        m_bson_doc << "money" << money;
        m_bson_doc << "insert_time" << bsoncxx::types::b_date(date_insert_time_value);
        return m_bson_doc;
    }
    string insert_time;
    string cur_min;
};

class NotMinBarDetail : public BarWithExtentDetail {
public:
    [[nodiscard]] nlohmann::json to_json() const override;

    void fill(const tick_detail_info &detail) override;

    inline void update(const tick_detail_info &detail, bool is_update_price) override {
        BarWithExtentDetail::update(detail, is_update_price);
        end_time = TradeDate::get_minute_str(detail.update_time);
        dur_sec = InstrumentTradeConfig::get_trade_time_dur_second(code,
                                                                   date_time.substr(9),
                                                                   end_time.substr(9));
    }

    void final_update(const tick_detail_info &detail) override;

    void some_thing(const string &update_time) override;

    NotMinBarDetail &operator+=(const NotMinBarDetail &detail) {
        BarWithExtentDetail::operator+=(detail);
        end_time = detail.end_time;
        dur_sec += detail.dur_sec;
        return *this;
    };

    inline bool is_end(const string &force_end_time) override {
        return end_time.substr(9) == force_end_time;
    };

    inline void force_end(const string &force_end_time) override {
        BarWithExtentDetail::force_end(force_end_time);
        if (force_end_time.size() < 7) {
            end_time = TradeDate::get_minute_str(force_end_time + ":00");
        } else {
            end_time = TradeDate::get_minute_str(force_end_time);
        }
        dur_sec = InstrumentTradeConfig::get_trade_time_dur_second(code,
                                                                   date_time.substr(9),
                                                                   end_time.substr(9));
    };

    [[nodiscard]] nlohmann::json to_tac_json() const override {
        auto j = BarWithExtentDetail::to_tac_json();
        j["dur_sec"] = dur_sec;
        j["end_time"] = end_time;
        return j;
    }

    bsoncxx::builder::stream::document create_bson_data() override {
        auto date_end_time = ec::Date(end_time, "%Y%m%d %H:%M:%S");
        std::chrono::milliseconds date_time_value = std::chrono::milliseconds
                (date_end_time.stamp() * 1000l
                 + 8 * 60 * 60 * 1000l);
        SPDLOG_INFO("create_bson_data end_time:{}", end_time);
        auto m_bson_doc = BarWithExtentDetail::create_bson_data();
        m_bson_doc << "end_time" << bsoncxx::types::b_date(date_time_value);
        m_bson_doc << "dur_sec" << dur_sec;
        return m_bson_doc;
    }

    string end_time;
    int64 dur_sec;
};

template<class T>
class BarParserBase {
public:
    class HighBarDetail {
    public:
        void fit(const T &detail, int window) {
            bar_list.push_back(detail);
            for (auto it = bar_list.begin(); it != bar_list.end(); ++it) {
                if (it == bar_list.begin()) {
                    bar = *bar_list.begin();
                } else {
                    bar += *it;
                }
            }
            bar._window = window;
        }

        T &fit_temp_bar(const T &detail, int window) {
            if (bar_list.empty()) {
                bar = detail;
                bar._window = window;
            } else {
                bar += detail;
            }
            return bar;
        }

        T &fit(const tick_detail_info &detail) {
            bar.update(detail, true);
            bar.some_thing(detail.update_time);
            return bar;
        }

        void clear() {
            bar.clear();
            bar_list.clear();
        }

    public:
        list<T> bar_list{};
        T bar;
    };

    virtual void Init() {
        SPDLOG_INFO("enter BarParserBase init");
        nlohmann::json &config = global_content::GetInstance().get_config();
        string volume_bar_hold_size;
        if(config.contains("pub_interval")) {
            m_publishCheck.set_publish_interval(config["pub_interval"].get<int>());
        } else {
            m_publishCheck.set_publish_interval(0);
        }
        if (config.contains("interval_list")) {
            cycle_list.clear();
            for (auto &window: config["interval_list"]) {
                auto cycle = window.get<int>();
                cycle_list.push_back(cycle);
            }
        }
        if (config.contains(m_container_name)) {
            auto process_config = config[m_container_name];
            if (process_config.contains("tac_bar_topic")) {
                m_tac_bar_topic = process_config["tac_bar_topic"].get<string>();
            }
            if (process_config.contains("topic_name")) {
                m_topic_name = process_config["topic_name"].get<string>();
            }
            if (process_config.contains("collection_name")) {
                m_collection_name = process_config["collection_name"].get<string>();
            }
        }
        if (!config.contains("pub_url")) {
            is_online = false;
            is_session_end_truncate = true;
            auto conn = global_content::GetInstance().GetMongodbConn();
            auto data_bse = global_content::GetInstance().get_data_database();
            auto collection = conn->database(data_bse)
                    .collection(m_collection_name);
            auto builder = bsoncxx::builder::stream::document{};
            auto delete_conf = builder
                    << "trade_date" << TradeDate::getTradeDate().format("%Y-%m-%d")
                    << bsoncxx::builder::stream::finalize;
            collection.delete_many(delete_conf.view());
        } else {
            is_online = true;
        }
        load_the_last_domain_code();
        SPDLOG_INFO("exit BarParserBase init");
    };

    virtual bool check_high_bar_window(HighBarDetail &high_bar_detail) = 0;

    virtual tuple<bool, tick_detail_info> split_tick(const tick_detail_info &detail, T &bar_detail) {
        return make_tuple(false, detail);
    };

    list<T> process_base_bar(T &bar_detail, bool force_end = false) {
        list<T> pub_bar_list;
        auto iter = high_bar_cache_map.find(bar_detail.code);
        if(iter == high_bar_cache_map.end()) {
            high_bar_cache_map[bar_detail.code] = std::unordered_map<int, HighBarDetail>();
            iter = high_bar_cache_map.find(bar_detail.code);
            for (auto &window: cycle_list) {
                iter->second[window] = HighBarDetail();
                iter->second[window].fit(bar_detail, window);
            }
        }else {
            for (auto &window: cycle_list) {
                iter->second[window].fit(bar_detail, window);
                if (check_high_bar_window(iter->second[window]) || force_end) {
                    iter->second[window].bar._window = window;
                    pub_bar_list.push_back(iter->second[window].bar);
                    iter->second[window].clear();
                }
            }
        }
        return pub_bar_list;
    }

    list<nlohmann::json> process_publish_bar(const T &bar_detail) {
        list<nlohmann::json> pub_bar_list;
        auto iter = high_bar_cache_map.find(bar_detail.code);
        if (iter == high_bar_cache_map.end()) {
            return pub_bar_list;
        } else {
            for (auto &window: cycle_list) {
                pub_bar_list.emplace_back(iter->second[window].fit_temp_bar(bar_detail, window).to_tac_json());
            }
        }
        return pub_bar_list;
    }

    void night_end_handle(const tick_detail_info &tick_detail, T &bar_detail) {
        auto config = bar_detail.m_code_config;
        if (config == nullptr) return;
        bool is_night_session_end = config->m_trade_session
                .is_night_session_end(bar_detail.date_time,
                                      tick_detail.update_time);
        if (is_night_session_end) {
            auto night_end_time = fmt::format("{}:00", config->m_trade_session.m_night_time_range.end);
            bar_detail.force_end(night_end_time);
            for (auto &bar: process_base_bar(bar_detail)) {
                push_to_queue(bar);
            }
            push_to_queue(bar_detail);
        }
    }

    string get_day_end_time(const T &bar_detail) {
        auto config = bar_detail.m_code_config;
        if (config == nullptr) return "15:00";
        return config->m_trade_session
                .get_day_end_time();
    }

    bool is_valid_bar(const T &bar_detail) {
        auto config = bar_detail.m_code_config;
        if (config == nullptr) return false;
        auto bar_minute = bar_detail.date_time.substr(9, 5);
        auto is_valid_bar = config->m_trade_session.is_minute_trade_time(bar_minute);
        return is_valid_bar;
    }

    virtual void on_tick(const tick_detail_info &detail) {
        ENTER_FUNCTION;
        bool re_call = false;
        bool is_domain = all_domain_code_set.count(detail.code) != 0;
        ///检测是否是domain,spreed不做检测
        bool publish_flag = m_publishCheck.check_and_update(detail.code) && (is_domain || detail.code.size() > 8);
        auto it = bar_cache_map.find(detail.code);
        if (it == bar_cache_map.end()) {
            T bar_detail;
            bar_detail.fill(detail);
            bar_detail.is_domain = is_domain;
            bar_cache_map.emplace(detail.code, bar_detail);
        } else {
            night_end_handle(detail, it->second);
            ///volume_bar重新切分需求 begin
            auto [is_recall, new_tick] = split_tick(detail, it->second);
            re_call = is_recall;
            auto call_tick = &detail;
            if (re_call) {
                call_tick = &new_tick;
            }
            ///end
            it->second.update(*call_tick, !re_call);
            if (check_bar_threshold(*call_tick, it->second)) {
                it->second.final_update(*call_tick);
                if (is_valid_bar(it->second)) {
                    auto multiple_bar_list = process_base_bar(it->second);
                    for (auto &bar: multiple_bar_list) {
                        push_to_queue(bar);
                        add_tac_pub_detail(bar.to_tac_json());
                    }
                    it->second._window = 1;
                    push_to_queue(it->second);
                    multiple_bar_list.push_front(it->second);
                    add_batch_pub_detail(multiple_bar_list);
                }
                add_tac_pub_detail(it->second.to_tac_json());
                it->second.fill(*call_tick);
            } else {
                if (publish_flag) {
                    it->second.some_thing(detail.update_time);
                    for (auto &bar_j: process_publish_bar(it->second)) {
                        add_tac_pub_detail(bar_j);
                    }
                    add_tac_pub_detail(it->second.to_tac_json());
                }
            }
        }
        ///volume_bar重新切分需求 begin
        if (re_call) {
            on_tick(detail);
        }
        ///end
        EXIT_FUNCTION;
    };

    string format_topic(const string &code, int window, const string &exchange) {
        string str_window;
        if (window == 60) {
            str_window = "1H";
        } else {
            str_window = fmt::format("{}M", window);
        }
        return fmt::format("{}.{}.{}.{}", exchange, code, str_window, m_tac_bar_topic);
    };

    void add_tac_pub_detail(const nlohmann::json &data) {
        if (!is_online) return;
        nlohmann::json j_detail;
        j_detail["code"] = data["code"].get<string>();
        j_detail["period"] = fmt::format("{}m", data["window"].get<int>());
        j_detail["data"] = data;
        auto code = data["code"].get<string>();
        auto exchange = data["exchange"].get<string>();
        auto window = data["window"].get<int>();
        PublisherContain::GetInstance().publish(format_topic(code, window, exchange), j_detail);
    }

    void add_batch_pub_detail(list<T> &multiple_bar_list) {
        if (!is_online && !is_batch_mode) return;
        nlohmann::json pub_j;
        nlohmann::json pub_data;
        for (auto &bar: multiple_bar_list) {
            pub_data[to_string(bar._window)] = bar.to_json();
        }
        pub_j["code"] = multiple_bar_list.begin()->code;
        pub_j["data"] = pub_data;
        PublisherContain::GetInstance().publish(m_topic_name, pub_j);
    }

    virtual void session_end(const string &end_minute) {
        ENTER_FUNCTION_INFO;
        if (TradeDate::isHolidays()) return;
        for (auto &[code, bar_detail]: bar_cache_map) {
            auto code_end_minute = end_minute;
            if (code_end_minute.empty()) {
                code_end_minute = get_day_end_time(bar_detail);
            } else if (code_end_minute.size() < 7) {
                code_end_minute.append(":00");
            }
            if (!(InstrumentTradeConfig::IsNightOrLastEndTime(code,
                                                              code_end_minute)
                  || is_session_end_truncate)) {
                continue;
            }
            auto end_time = TradeDate::get_minute_str(code_end_minute);
            if (bar_detail.is_end(code_end_minute)) {
                continue;
            }
            bar_detail.force_end(code_end_minute);
            for (auto &bar: process_base_bar(bar_detail, true)) {
                push_to_queue(bar);
            }
            push_to_queue(bar_detail);
        }
        if (!is_online) {
            if (!m_bar_detail_list_cache.empty()) {
                MongoSync::get()->insertMany(m_collection_name, m_bar_detail_list_cache);
                m_bar_detail_list_cache.clear();
            }
        }
        EXIT_FUNCTION_INFO;
    };

    virtual void trade_ahead_end(const string &end_minute) {};
private:
    virtual bool check_bar_threshold(const tick_detail_info &detail, const T &bar_detail) = 0;

//    virtual bool check_bar_threshold(const HighBarDetail &detail) = 0;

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

    void push_to_queue(T &bar_detail) {
        ENTER_FUNCTION;
        bar_detail.symbol = local_string::get_brief_code(bar_detail.code);
//        transform(bar_detail.symbol.begin(), bar_detail.symbol.end(), bar_detail.symbol.begin(), ::toupper);
        final_bar_handle(bar_detail);
        auto insert_data = bar_detail.create_bson_data() << bsoncxx::builder::stream::finalize;
        if (is_online) {
            if (!is_batch_mode) {
                public_detail(bar_detail);
            }
            MongoSync::get()->insertOneSync(m_collection_name, std::move(insert_data));
        } else {
            m_bar_detail_list_cache.push_back(insert_data);
            if (m_bar_detail_list_cache.size() >= 5000) {
                MongoSync::get()->insertMany(m_collection_name, m_bar_detail_list_cache);
                m_bar_detail_list_cache.clear();
            }
        }
        EXIT_FUNCTION;
    }

    void public_detail(const T &detail) {
        nlohmann::json pub_msg = detail.to_json();
        PublisherContain::GetInstance().publish(m_topic_name, pub_msg);
//        SPDLOG_INFO("on_volume_bar :{}", pub_msg.dump());
    }

    virtual void final_bar_handle(T &detail_list) {};

protected:
    unordered_map<string, T> bar_cache_map{};
    unordered_map<string, unordered_map<int, HighBarDetail>> high_bar_cache_map{};
    std::unordered_set<string> domain_code_set{};
    std::unordered_set<string> all_domain_code_set{};
    ///TAC topic标识
    string m_tac_bar_topic;
    ///给策略的订阅标识,简单的策略标识
    string m_topic_name;
    ///是否会批量发送K线
    bool is_batch_mode = false;
    string m_container_name;
    CodePublishCheck m_publishCheck{3};
    list<int> cycle_list{};
    string m_collection_name;
    bool is_session_end_truncate = false;
    bool is_online = false;
    std::list<bsoncxx::document::value> m_bar_detail_list_cache{};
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
