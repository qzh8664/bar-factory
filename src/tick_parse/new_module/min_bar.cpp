//
// Created by xyd on 2024/6/18.
//

#include "min_bar.h"
#include <module/register.h>
#include "common/mong_sync.h"

void NewMinBar::Init() {
    cycle_list.clear();
    cycle_list.push_back(1);
    for (auto &cycle: cycle_list) {
        SPDLOG_INFO("NewMinBar init get cycle :{}", cycle);
    }
    m_bar_topic = "on_minute_bar";
    m_batch_bar_topic = "on_batch_minute_bar";
    m_collection_name = "new_min_bar";
    m_database_name = "test_db";
    BarParserBase::Init();
    load_the_last_minute_bar();
    struct_minute_kline();
    ///每分钟的第三秒执行一次判断任务
    global_content::GetInstance().AddTimer("3 * * * * * *",
                                           [this] { this->minute_end(); });
}

void NewMinBar::minute_end() {
    ENTER_FUNCTION;
    if (TradeDate::isHolidays()) return;
    auto now = ec::Date();
    auto check_minute_time = now.format("%H:%M");
    auto trade_date = TradeDate::getTradeDate().format("%Y%m%d");
    auto str_minute_time = check_minute_time;
    str_minute_time.append(":00");
    if (windows_cache_map.empty()) return;
    std::unordered_map<std::string, MinBarDetail> temp_tick_map = windows_cache_map.begin()->second;
    for (auto &tick: temp_tick_map) {
        tick_detail_info info;
        if (tick.second.cur_min.substr(0, 5) == check_minute_time) {
            continue;
        }
        if (!InstrumentTradeConfig::iSTradeTime(tick.second.code, now)) {
            continue;
        }
        SPDLOG_TRACE("porocess add tick for code:{}", tick.second.code);
        info.action_day = now.format("%Y%m%d");
        info.trade_day = trade_date;
        info.volume = tick.second.volume;
        info.update_time = str_minute_time;
        info.code = tick.second.code;
        info.money = tick.second.money;
        info.last_price = tick.second.close;
        info.exchange = tick.second.exchange;
        info.settle_price = 0;
        info.open_interest = tick.second.open_interest;
        SPDLOG_TRACE("tick_detail_info info action_day:{} trade_day:{} volume:{} update_time:{} "
                     "code:{} money:{} exchange:{} settle_price:{} open_interest:{}", info.action_day,
                     info.trade_day, info.volume, info.update_time, info.code,
                     info.money, info.exchange, info.settle_price, info.open_interest);
        on_tick(info);
    }
    if (check_minute_time == "21:00"
        || check_minute_time == "09:00"
        || check_minute_time == "09:15"
        || check_minute_time == "09:30") {
        SPDLOG_TRACE("init by last_bar");
        for (auto &last_bar: last_bar_map) {
            auto code = last_bar.first;
            if (!InstrumentTradeConfig::iSTradeTime(code, now)) {
                SPDLOG_INFO("code:{} is not trade_time", code);
                continue;
            }
            auto it = temp_tick_map.find(last_bar.first);
            if (it == temp_tick_map.end()) {
                tick_detail_info info;
                info.action_day = now.format("%Y%m%d");
                info.trade_day = trade_date;
                info.volume = 0;
                info.update_time = str_minute_time;
                info.code = last_bar.first;
                info.money = 0;
                info.last_price = last_bar.second.close;
                info.exchange = InstrumentTradeConfig::GetExchange(info.code);
                info.settle_price = 0;
                info.open_interest = last_bar.second.open_interest;
                SPDLOG_TRACE("new tick_detail_info info action_day:{} trade_day:{} volume:{} update_time:{} "
                             "code:{} money:{} exchange:{} settle_price:{} open_interest:{}", info.action_day,
                             info.trade_day, info.volume, info.update_time, info.code,
                             info.money, info.exchange, info.settle_price, info.open_interest);
                on_tick(info);
            }
        }
    }
    EXIT_FUNCTION;
}

void NewMinBar::load_the_last_minute_bar() {
    ENTER_FUNCTION_INFO;
    auto trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database(m_database_name)
            .collection(m_collection_name);
    auto builder = bsoncxx::builder::stream::document{};
    mongocxx::pipeline pipe{};
    auto match_doc = make_document(kvp("trade_date", trade_date));
    pipe.match(match_doc.view());

    auto sort_doc = make_document(kvp("datetime", 1));
    pipe.sort(sort_doc.view());

    auto first_doc = make_document(kvp("$last", "$$ROOT"));
    auto final_doc = make_document(kvp("_id", "$code"), kvp("last_bar", first_doc));
    pipe.group(final_doc.view());
    mongocxx::options::aggregate aggregate;
    aggregate.allow_disk_use(true);
    auto results = collection.aggregate(pipe, aggregate);
    for (auto &result: results) {
        MinBarDetail last_bar;
        bsoncxx::document::element code_el = result["_id"];
        bsoncxx::document::element bar_el = result["last_bar"];
        auto code = code_el.get_string().value.to_string();
        const auto &document = bar_el.get_document().value;
        last_bar.trade_day = document["trade_date"].get_string().value.to_string();
        last_bar.close = MONGO_TOOL::getBsonDoubleValue(document["close"]);
        last_bar.open_interest = MONGO_TOOL::getBsonInt64Value(document["open_interest"]);
        auto money = MONGO_TOOL::getBsonInt64Value(document["money"]);
        auto time = MONGO_TOOL::getBsonInt64Value(document["time"]);
        last_bar_map.emplace(code, last_bar);
    }
    auto last_trade_date = TradeDate::getLastTradeDate().format("%Y-%m-%d");
    auto cond_data = bsoncxx::builder::stream::document{}
            << "trade_date" << last_trade_date
            << finalize;
    auto collection_bar = conn->database(m_database_name)
            .collection("day_bar");
    auto result_list = collection_bar.find(cond_data.view());
    for (auto &result: result_list) {
        auto code = result["code"].get_string().value.to_string();
        if (code.size() != 5 && code.size() != 6) continue;
        auto it = last_bar_map.find(code);
        if (it != last_bar_map.end()) continue;
        MinBarDetail last_bar;
        last_bar.open_interest = MONGO_TOOL::getBsonInt64Value(result["openint"]);
        last_bar.close = MONGO_TOOL::getBsonDoubleValue(result["settle"]);
        last_bar_map.emplace(code, last_bar);
    }
    SPDLOG_INFO("load last_minute_bar size:{}", last_bar_map.size());
    EXIT_FUNCTION_INFO;
}

void NewMinBar::struct_minute_kline() {
    SPDLOG_INFO("struct struct_minute_kline BEGIN");
    for (auto &it: last_bar_map) {
        auto code = it.first;
        auto begin_time = InstrumentTradeConfig::GetBeginTime(code);
        auto end_time = InstrumentTradeConfig::GetEndTime(code);
        auto kline_time_list = InstrumentTradeConfig::get_dur_trade_minute_str
                (code, begin_time.substr(0, 5), end_time.substr(0, 5));
        for (auto &time: kline_time_list) {
            auto kline_it = minute_time_set.find(code);
            if (kline_it == minute_time_set.end()) {
                minute_time_set[code] = std::unordered_set<string>();
            }
            auto &temp_set = minute_time_set[code];
            temp_set.emplace(time.substr(0, 5));
        }
    }
    SPDLOG_INFO("struct struct_minute_kline END");
}

bool NewMinBar::check_bar_threshold(int window, const tick_detail_info &detail, const MinBarDetail &bar_detail) {
    return (get_tick_cur_time(detail).substr(0, 5) != bar_detail.cur_min);
}

void NewMinBar::calc_max_sub_bar_list(const string &code, const std::vector<MinBarDetail> &bar_list, CalcType type,
                                      size_t max_length) {
    if (bar_list.empty())
        return;
    if (max_length == 0 || max_length > bar_list.size())
        max_length = bar_list.size();
    size_t start_calc_pos = 0, end_cals_pos = 0, temp_pos = 0;
    int64_t dur_sec_delta = 0, volume = 0;
    auto start_pos = bar_list.size() - max_length;
    auto current = bar_list[start_pos].get_delta_volume();
    auto global = current;
    for (size_t i = start_pos + 1; i < bar_list.size(); ++i) {
        auto cur_delta_volume = bar_list[i].get_delta_volume();
        if (type == CalcTypeUp) {
            current = std::max(cur_delta_volume, current + cur_delta_volume);
            if (current == cur_delta_volume) temp_pos = i;
            if (current > global) {
                global = current;
                start_calc_pos = temp_pos;
                end_cals_pos = i;
            }
        } else if (type == CalcTypeDown) {
            current = std::min(cur_delta_volume, current + cur_delta_volume);
            if (current == cur_delta_volume) temp_pos = i;
            if (current < global) {
                global = current;
                start_calc_pos = temp_pos;
                end_cals_pos = i;
            }
        }
    }
    for (size_t i = start_calc_pos + 1; i <= end_cals_pos; ++i) {
        dur_sec_delta += bar_list[i].up_detail._dur_sec + bar_list[i].down_detail._dur_sec;
        volume += bar_list[i].volume;
    }
    auto all_dur_sec = InstrumentTradeConfig::get_trade_time_dur_second(code,
                                                                        bar_list[start_calc_pos].date_time.substr(11),
                                                                        bar_list[end_cals_pos].date_time.substr(11));
}

void NewMinBar::fit_one_min_bar(MinBarDetail &detail) {
    auto it = minute_bar_list_map.find(detail.code);
    if (it == minute_bar_list_map.end()) {
        minute_bar_list_map[detail.code] = std::vector<MinBarDetail>();
        minute_bar_list_map[detail.code].resize(500);
        it = minute_bar_list_map.find(detail.code);
    }
    auto &bar_list = it->second;
    bar_list.push_back(detail);
}

void NewMinBar::multi_cycle_bar_handle(MinBarDetail &detail) {
    ENTER_FUNCTION;
    auto builder = bsoncxx::builder::stream::document{};
    try {
        auto bar_time_str = local_string::_trimAll(detail.cur_min, ':');
        auto bar_time = std::atoi(bar_time_str.c_str());
        if (bar_time == 85900)
            return;
        auto date_time = ec::Date(detail.date_time, "%Y%m%d %H:%M:%S");
        std::chrono::milliseconds time_value = std::chrono::milliseconds
                (date_time.stamp() * 1000l
                 + 8 * 60 * 60 * 1000l);
        auto insert_data = builder
                << "trade_date" << detail.trade_day
                << "time" << bar_time
                << "window" << detail._window
                << "date" << stoi(detail.date_time.substr(0, 8))
                << "code" << detail.code
                << "jq_code" << detail.code
                << "open" << local_string::Round(detail.open, 2)
                << "high" << local_string::Round(detail.high, 2)
                << "low" << local_string::Round(detail.low, 2)
                << "close" << local_string::Round(detail.close, 2)
                << "volume" << detail.volume
                << "open_interest" << detail.open_interest
                << "money" << detail.money
                << "jq_code" << detail.code
                << "datetime" << bsoncxx::types::b_date(time_value)
                << "up_dur_sec" << detail.up_detail._dur_sec
                << "up_lift_volume" << detail.up_detail._lift_volume
                << "up_hit_volume" << detail.up_detail._hit_volume
                << "up_lift_OI_volume" << detail.up_detail._lift_OI_volume
                << "up_hit_OI_volume" << detail.up_detail._hit_OI_volume
                << "up_lift_open_OI" << detail.up_detail._lift_open_OI
                << "up_lift_close_OI" << detail.up_detail._lift_close_OI
                << "up_hit_open_OI" << detail.up_detail._hit_open_OI
                << "up_hit_close_OI" << detail.up_detail._hit_close_OI
                << "down_dur_sec" << detail.down_detail._dur_sec
                << "down_lift_volume" << detail.down_detail._lift_volume
                << "down_hit_volume" << detail.down_detail._hit_volume
                << "down_lift_OI_volume" << detail.down_detail._lift_OI_volume
                << "down_hit_OI_volume" << detail.down_detail._hit_OI_volume
                << "down_lift_open_OI" << detail.down_detail._lift_open_OI
                << "down_lift_close_OI" << detail.down_detail._lift_close_OI
                << "down_hit_open_OI" << detail.down_detail._hit_open_OI
                << "down_hit_close_OI" << detail.down_detail._hit_close_OI
                << bsoncxx::builder::stream::finalize;
        MongoSync::get()->insertOneSync(m_collection_name, std::move(insert_data));
    } catch (exception &e) {
        SPDLOG_ERROR("final_bar_handle error errmsg:{}", e.what());
    } catch (...) {
        SPDLOG_ERROR("final_bar_handle error");
    }
    EXIT_FUNCTION;
}

void VolumeBar::Init() {
    m_bar_topic = "on_minute_bar";
    m_batch_bar_topic = "on_batch_minute_bar";
    m_collection_name = "volume_bar";
    m_database_name = "test_db";
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    if (config.contains("volume_bar_hold_size")) {
        for (auto &window: config["volume_bar_hold_size"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            cycle_list.push_back(cycle);
            m_code_volume_threshold_map[cycle] = code_volume_threshold();
            auto &cache = m_code_volume_threshold_map[cycle];
            cache.Init(cycle);
        }
    }
    BarParserBase::Init();
}

bool VolumeBar::check_bar_threshold(int window, const tick_detail_info &detail, const NotMinBarDetail &bar_detail) {
    auto it = m_code_volume_threshold_map.find(window);
    if (it != m_code_volume_threshold_map.end()) {
        auto threshold = it->second.get_code_threshold(bar_detail.code);
        if (threshold == 0) {
            return false;
        }
        if (detail.volume - bar_detail.volume >= threshold) {
            SPDLOG_INFO("check_bar_threshold code:{} volume:{} threshold:{}", bar_detail.code, bar_detail.volume,
                        threshold);
            return true;
        }
    }
    return false;
}

void VolumeBar::final_bar_handle(NotMinBarDetail &detail) {
    ENTER_FUNCTION;
    auto builder = bsoncxx::builder::stream::document{};
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    try {
        auto date_begin_time = ec::Date(detail.begin_time, "%Y%m%d %H:%M:%S");
        std::chrono::milliseconds begin_time_value = std::chrono::milliseconds
                (date_begin_time.stamp() * 1000l
                 + 8 * 60 * 60 * 1000l);
        auto date_end_time = ec::Date(detail.end_time, "%Y%m%d %H:%M:%S");
        auto str_end_time = date_end_time.format("%H:%M:%S");
        auto code_str_end_time = InstrumentTradeConfig::GetEndTime(detail.code);
        auto code_str_begin_time = InstrumentTradeConfig::GetBeginTime(detail.code);
        if (str_end_time > code_str_end_time &&
            str_end_time < code_str_begin_time) {
            detail.end_time = TradeDate::get_minute_str(code_str_end_time);
            date_end_time = ec::Date(detail.end_time, "%Y%m%d %H:%M:%S");
        }
        std::chrono::milliseconds end_time_value = std::chrono::milliseconds
                (date_end_time.stamp() * 1000l
                 + 8 * 60 * 60 * 1000l);
        auto insert_data = bsoncxx::builder::stream::document{}
                << "code" << detail.code
                << "trade_date" << trade_date
                << "begin_time" << bsoncxx::types::b_date(begin_time_value)
                << "end_time" << bsoncxx::types::b_date(end_time_value)
                << "exchange" << detail.exchange
                << "open" << local_string::Round(detail.open, 3)
                << "high" << local_string::Round(detail.high, 3)
                << "low" << local_string::Round(detail.low, 3)
                << "close" << local_string::Round(detail.close, 3)
                << "volume" << detail.volume
                << "openint" << detail.open_interest
                << "turnover" << detail.money
                << "window" << detail._window
                << "symbol" << detail.symbol
                << "is_domain" << detail.is_domain
                << "dur_sec" << detail.dur_sec
                << "up_lift_volume" << detail.up_detail._lift_volume
                << "up_hit_volume" << detail.up_detail._hit_volume
                << "up_lift_OI_volume" << detail.up_detail._lift_OI_volume
                << "up_hit_OI_volume" << detail.up_detail._hit_OI_volume
                << "up_lift_open_OI" << detail.up_detail._lift_open_OI
                << "up_lift_close_OI" << detail.up_detail._lift_close_OI
                << "up_hit_open_OI" << detail.up_detail._hit_open_OI
                << "up_hit_close_OI" << detail.up_detail._hit_close_OI
                << "down_lift_volume" << detail.down_detail._lift_volume
                << "down_hit_volume" << detail.down_detail._hit_volume
                << "down_lift_OI_volume" << detail.down_detail._lift_OI_volume
                << "down_hit_OI_volume" << detail.down_detail._hit_OI_volume
                << "down_lift_open_OI" << detail.down_detail._lift_open_OI
                << "down_lift_close_OI" << detail.down_detail._lift_close_OI
                << "down_hit_open_OI" << detail.down_detail._hit_open_OI
                << "down_hit_close_OI" << detail.down_detail._hit_close_OI
                << bsoncxx::builder::stream::finalize;
        MongoSync::get()->insertOneSync(m_collection_name, std::move(insert_data));
    } catch (exception &e) {
        SPDLOG_ERROR("final_bar_handle error errmsg:{}", e.what());
    } catch (...) {
        SPDLOG_ERROR("final_bar_handle error");
    }
}

void RangeBar::Init() {
    m_bar_topic = "on_range_bar";
    m_batch_bar_topic = "on_batch_range_bar";
    m_collection_name = "range_bar";
    m_database_name = "test_db";
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    if (config.contains("volume_bar_hold_size")) {
        for (auto &window: config["volume_bar_hold_size"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            cycle_list.push_back(cycle);
            m_code_price_threshold_map[cycle] = CodePriceThreshold();
            auto &cache = m_code_price_threshold_map[cycle];
            cache.Init(cycle);
        }
    }
    BarParserBase::Init();
}

bool RangeBar::check_bar_threshold(int window, const tick_detail_info &detail, const NotMinBarDetail &bar_detail) {
    auto it = m_code_price_threshold_map.find(window);
    if (it != m_code_price_threshold_map.end()) {
        auto threshold = it->second.get_code_threshold(bar_detail.code);
        if (threshold == 0) {
            return false;
        }
        if (detail.last_price - detail.open >= threshold) {
            return true;
        }
    }
    return false;
}

void RangeBar::final_bar_handle(NotMinBarDetail &detail) {
    ENTER_FUNCTION;
    auto builder = bsoncxx::builder::stream::document{};
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    try {
        auto date_begin_time = ec::Date(detail.begin_time, "%Y%m%d %H:%M:%S");
        std::chrono::milliseconds begin_time_value = std::chrono::milliseconds
                (date_begin_time.stamp() * 1000l
                 + 8 * 60 * 60 * 1000l);
        auto date_end_time = ec::Date(detail.end_time, "%Y%m%d %H:%M:%S");
        auto str_end_time = date_end_time.format("%H:%M:%S");
        auto code_str_end_time = InstrumentTradeConfig::GetEndTime(detail.code);
        auto code_str_begin_time = InstrumentTradeConfig::GetBeginTime(detail.code);
        if (str_end_time > code_str_end_time &&
            str_end_time < code_str_begin_time) {
            detail.end_time = TradeDate::get_minute_str(code_str_end_time);
            date_end_time = ec::Date(detail.end_time, "%Y%m%d %H:%M:%S");
        }
        std::chrono::milliseconds end_time_value = std::chrono::milliseconds
                (date_end_time.stamp() * 1000l
                 + 8 * 60 * 60 * 1000l);
        auto insert_data = bsoncxx::builder::stream::document{}
                << "code" << detail.code
                << "trade_date" << trade_date
                << "begin_time" << bsoncxx::types::b_date(begin_time_value)
                << "end_time" << bsoncxx::types::b_date(end_time_value)
                << "exchange" << detail.exchange
                << "open" << local_string::Round(detail.open, 3)
                << "high" << local_string::Round(detail.high, 3)
                << "low" << local_string::Round(detail.low, 3)
                << "close" << local_string::Round(detail.close, 3)
                << "volume" << detail.volume
                << "openint" << detail.open_interest
                << "turnover" << detail.money
                << "window" << detail._window
                << "symbol" << detail.symbol
                << "is_domain" << detail.is_domain
                << "up_dur_sec" << detail.up_detail._dur_sec
                << "up_lift_volume" << detail.up_detail._lift_volume
                << "up_hit_volume" << detail.up_detail._hit_volume
                << "up_lift_OI_volume" << detail.up_detail._lift_OI_volume
                << "up_hit_OI_volume" << detail.up_detail._hit_OI_volume
                << "up_lift_open_OI" << detail.up_detail._lift_open_OI
                << "up_lift_close_OI" << detail.up_detail._lift_close_OI
                << "up_hit_open_OI" << detail.up_detail._hit_open_OI
                << "up_hit_close_OI" << detail.up_detail._hit_close_OI
                << "down_dur_sec" << detail.down_detail._dur_sec
                << "down_lift_volume" << detail.down_detail._lift_volume
                << "down_hit_volume" << detail.down_detail._hit_volume
                << "down_lift_OI_volume" << detail.down_detail._lift_OI_volume
                << "down_hit_OI_volume" << detail.down_detail._hit_OI_volume
                << "down_lift_open_OI" << detail.down_detail._lift_open_OI
                << "down_lift_close_OI" << detail.down_detail._lift_close_OI
                << "down_hit_open_OI" << detail.down_detail._hit_open_OI
                << "down_hit_close_OI" << detail.down_detail._hit_close_OI
                << bsoncxx::builder::stream::finalize;
        MongoSync::get()->insertOneSync(m_collection_name, std::move(insert_data));
    } catch (exception &e) {
        SPDLOG_ERROR("final_bar_handle error errmsg:{}", e.what());
    } catch (...) {
        SPDLOG_ERROR("final_bar_handle error");
    }
}

typedef tick_module_contain<NewMinBar> new_min_bar_contain;

REGISTER(new_min_bar_contain)
/*
typedef tick_module_contain<VolumeBar> volume_bar_contain;
REGISTER(volume_bar_contain)
typedef tick_module_contain<RangeBar> range_bar_contain;
REGISTER(range_bar_contain)*/
