//
// Created by xyd on 2024/4/16.
//

#include "spreed_volume_bar.h"
#include "InstrumentTradeConfig.h"
#include "tick_common/TradeDate.h"
#include "tick_common/global_content.h"
#include "mongo_header.h"
#include "module/module.h"
#include <module/register.h>

#define SPREED_VOLUME_BAR_DB "spreed_volume_bar"
#define BAR_PUBLISH_TOPIC "on_spreed_volume_bar"
#define BAR_BATCH_PUBLISH_TOPIC "on_batch_spreed_volume_bar_batch"
#define TICK_PUBLISH_TOPIC "on_spreed_tick"

/*spreed_config g_speed_config;

int get_speed_volume_by_volume(int first_volume, int second_volume) {
    return static_cast<int>(std::round(std::min(first_volume * g_speed_config.first_leg_volume_per,
                                                second_volume * g_speed_config.second_leg_volume_per)));
};*/

bool spreed_volume_bar::is_auction_tick(const tick_detail_info &detail) {
    auto it = begin_time_map.find(detail.code);
    if (it == begin_time_map.end()) {
        auto begin_time = InstrumentTradeConfig::GetBeginTime(detail.code);
        begin_time_map[detail.code] = begin_time;
        if ((detail.update_time == "09:29:00" && begin_time == "09:30:00") ||
            detail.update_time == "08:59:00"
            || detail.update_time == "20:59:00") {
            return true;
        }
    } else {
        if ((detail.update_time == "09:29:00" && it->second == "09:30:00") ||
            detail.update_time == "08:59:00"
            || detail.update_time == "20:59:00") {
            return true;
        }
    }
    return false;
}

bool spreed_volume_bar::check_out_time(const tick_detail_info &detail) {
    auto it = end_time_map.find(detail.code);
    if (it == end_time_map.end()) {
        auto end_time = InstrumentTradeConfig::GetEndTime(detail.code);
        end_time_map[detail.code] = end_time;
        if (detail.update_time > end_time && detail.update_time < "20:00:00") {
            return true;
        }
    } else {
        if (detail.update_time > it->second && detail.update_time < "20:00:00") {
            return true;
        }
    }
    return false;
}

void spreed_volume_bar::Init() {
    ENTER_FUNCTION_INFO;
    nlohmann::json &config = global_content::GetInstance().get_config();
    m_batch_size = 100;
    if (config.contains("batch_size")) {
        m_batch_size = config["batch_size"].get<int>();
    }
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database("share_db")
            .collection(SPREED_VOLUME_BAR_DB);
    auto builder = bsoncxx::builder::stream::document{};
    auto delete_conf = builder
            << "trade_date" << TradeDate::getTradeDate().format("%Y-%m-%d")
            << bsoncxx::builder::stream::finalize;
    collection.delete_many(delete_conf.view());
    ///从数据库加载差价合约配置到内存
//    speed_code_config_map = init_speed_code_config_map("VBar");
    for (auto &[key, value]: speed_code_config_map) {
        if (value.m_incrementUnit == 0) {
            continue;
        }
        SPDLOG_INFO("get begin lopp 1 for key:{}", key);
        auto first_it = code_to_speed_code_map.find(value.first_leg_code);
        if (first_it == code_to_speed_code_map.end()) {
            code_to_speed_code_map[value.first_leg_code] = unordered_set<string>({key});
        } else {
            first_it->second.insert(key);
        }
        SPDLOG_INFO("get begin lopp 2 for key:{}", key);
        auto second_it = code_to_speed_code_map.find(value.second_leg_code);
        if (second_it == code_to_speed_code_map.end()) {
            code_to_speed_code_map[value.second_leg_code] = unordered_set<string>({key});
        } else {
            second_it->second.insert(key);
        }
    }
    ///建立差价合约的内存结构
    build_speed_detail_info();
    auto minute_avg_volume = get_last_n_day_avg_volume(5);
    for (auto &windows_cache: windows_cache_map) {
        SPDLOG_INFO("windows_cache.second.spreed_volume_bar_map size:{}",
                    windows_cache.second.spreed_volume_bar_map.size());
        for (auto &spreed_detail: windows_cache.second.spreed_volume_bar_map) {
            SPDLOG_INFO("first_code:{} second_code:{}", spreed_detail.second.bar.code_detail->first_leg_code,
                        spreed_detail.second.bar.code_detail->second_leg_code);
            auto first_it = minute_avg_volume.find(spreed_detail.second.bar.code_detail->first_leg_code);
            auto second_it = minute_avg_volume.find(spreed_detail.second.bar.code_detail->second_leg_code);
            if (first_it == minute_avg_volume.end() || second_it == minute_avg_volume.end())
                continue;
            spreed_detail.second.bar.begin_time = "";
            spreed_detail.second.m_threshold = spreed_detail.second.bar.code_detail
                                                       ->calc_volume(first_it->second, second_it->second) *
                                               windows_cache.first;
        }
    }
    EXIT_FUNCTION_INFO;
}


unordered_map<string, double> spreed_volume_bar::get_last_n_day_avg_volume(int days) {
    unordered_map<string, double> code_avg_volume_map;
    auto last_trade_date = TradeDate::getLastNTradeDate(days).format(DEFAULT_DATE_FORMAT);
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database("share_db")
            .collection("day_bar");
    try {
        mongocxx::pipeline pipe{};
        bsoncxx::builder::basic::document match_builder{};
        bsoncxx::builder::basic::document trade_date_builder{};
        bsoncxx::builder::basic::document group_builder{};
        trade_date_builder.append(kvp("$gte", last_trade_date));
        trade_date_builder.append(kvp("$lt", trade_date));
        match_builder.append(kvp("trade_date", trade_date_builder));
        group_builder.append(kvp("_id", "$code"));
        group_builder.append(kvp("all_volume", make_document(kvp("$sum", "$volume"))));
        group_builder.append(kvp("count", make_document(kvp("$sum", 1))));
        pipe.match(match_builder.view());
        pipe.group(group_builder.view());
        auto results = collection.aggregate(pipe, mongocxx::options::aggregate{});
        for (auto &doc: results) {
            auto code = doc["_id"].get_string().value.to_string();
            if (code.size() > 6) continue;
            auto all_volume = MONGO_TOOL::getBsonInt64Value(doc["all_volume"]);
            auto count = MONGO_TOOL::getBsonInt64Value(doc["count"]);
            auto begin_time = InstrumentTradeConfig::GetBeginTime(code);
            auto end_time = InstrumentTradeConfig::GetEndTime(code);
            auto kline_time_list = InstrumentTradeConfig::get_dur_trade_minute_str
                    (code, begin_time.substr(0, 5), end_time.substr(0, 5));
            code_avg_volume_map[code] = static_cast<double>(all_volume) / count / kline_time_list.size();
        }
    }
    catch (...) {
        CTP_ABORT("code_volume_threshold::Init  error}");
    }
    return code_avg_volume_map;
}

void spreed_volume_bar::build_speed_detail_info() {
    ENTER_FUNCTION_INFO;
    vector<int> window_list;
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    if (config.contains("spreed_volume_bar_min")) {
        for (auto &window: config["spreed_volume_bar_min"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            window_list.push_back(cycle);
        }
    } else {
        window_list = {1, 5, 30, 60};
    }
    for (auto window: window_list) {
        auto& cache = windows_cache_map[window];
        for (auto &speed_detail: speed_code_config_map) {
            auto& speed_detail_info =  cache.spreed_volume_bar_map[speed_detail.first];
            speed_detail_info.bar.code_detail = &speed_detail.second;
            speed_detail_info.tick.code_detail = &speed_detail.second;
            speed_detail_info.bar.spreed_code = speed_detail.first;
            speed_detail_info.tick.first_leg_tick.code = speed_detail.second.first_leg_code;
            speed_detail_info.tick.second_leg_tick.code = speed_detail.second.second_leg_code;
            cache.spreed_volume_bar_map[speed_detail.first] = speed_detail_info;
        }
    }
    EXIT_FUNCTION_INFO;
}

void spreed_volume_bar::new_parse_detail(const tick_detail_info &detail, int window, spreed_detail &cache) {
    auto &spreed_volume_bar = cache;
    if (spreed_volume_bar.tick.first_leg_tick.code == detail.code) {
        spreed_volume_bar.tick.first_leg_tick = detail;
    }
    if (spreed_volume_bar.tick.second_leg_tick.code == detail.code) {
        spreed_volume_bar.tick.second_leg_tick = detail;
    }
    if (spreed_volume_bar.tick.second_leg_tick.volume == 0 || spreed_volume_bar.tick.first_leg_tick.volume == 0)
        return;
    spreed_volume_bar.tick.calc_the_speed_tick();
    spreed_volume_bar.fill_bar_detail(detail);
}


void spreed_volume_bar::dump_to_db_batch(const shared_ptr<list<spreed_volume_bar_db_detail>> &detail_list) {
    ENTER_FUNCTION_INFO;
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database("share_db")
            .collection(SPREED_VOLUME_BAR_DB);
    auto builder = bsoncxx::builder::stream::document{};
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    std::list<bsoncxx::document::value> detail_array;
    try {
        for (auto &detail: *detail_list) {
            auto update_data_builder = bsoncxx::builder::stream::document{};
            auto date_begin_time = ec::Date(detail._begin_time, "%Y%m%d %H:%M:%S");
            std::chrono::milliseconds begin_time_value = std::chrono::milliseconds
                    (date_begin_time.stamp() * 1000l
                     + 8 * 60 * 60 * 1000l);
            auto date_end_time = ec::Date(detail._end_time, "%Y%m%d %H:%M:%S");
            auto str_end_time = date_end_time.format("%H:%M:%S");
            auto code_str_end_time = InstrumentTradeConfig::GetEndTime(detail.code);
            auto code_str_begin_time = InstrumentTradeConfig::GetBeginTime(detail.code);
            if (str_end_time > code_str_end_time &&
                str_end_time < code_str_begin_time) {
                detail._end_time = TradeDate::get_minute_str(code_str_end_time);
                date_end_time = ec::Date(detail._end_time, "%Y%m%d %H:%M:%S");
            }
            std::chrono::milliseconds end_time_value = std::chrono::milliseconds
                    (date_end_time.stamp() * 1000l
                     + 8 * 60 * 60 * 1000l);
            auto insert_data = bsoncxx::builder::stream::document{}
                    << "code" << detail.code
                    << "trade_date" << trade_date
                    << "begin_time" << bsoncxx::types::b_date(begin_time_value)
                    << "end_time" << bsoncxx::types::b_date(end_time_value)
                    << "open" << local_string::Round(detail.open, 3)
                    << "high" << local_string::Round(detail.high, 3)
                    << "low" << local_string::Round(detail.low, 3)
                    << "close" << local_string::Round(detail.close, 3)
                    << "exchange" << "XYD"
                    << "volume" << detail.volume
                    << "window" << detail._window
                    << "dur_sec" << detail.dur_sec
                    << bsoncxx::builder::stream::finalize;
            detail_array.push_back(insert_data);
        }
        collection.insert_many(detail_array);
    } catch (exception &e) {
        SPDLOG_ERROR("dump_to_db_batch error errmsg:{}", e.what());
    } catch (...) {
        SPDLOG_ERROR("dump_to_db_batch error");
    }
    detail_list->clear();
    EXIT_FUNCTION_INFO;
}

void spreed_volume_bar::dump_to_db(spreed_volume_bar_db_detail &detail) {
    ENTER_FUNCTION;
    if (detail_db_cache == nullptr) {
        detail_db_cache = std::make_shared<list<spreed_volume_bar_db_detail>>();
    }
    detail_db_cache->push_back(detail);
/*    if (detail_db_cache->size() > m_batch_size) {
        auto &db_thread = global_content::GetInstance().get_db_thread();
        db_thread.commit(spreed_volume_bar::dump_to_db_batch, detail_db_cache);
        detail_db_cache = nullptr;
    }*/
    EXIT_FUNCTION;
}

void spreed_volume_bar::on_tick(const tick_detail_info &detail) {
    ENTER_FUNCTION;
    if (check_out_time(detail)) {
        return;
    }
    auto spreed_code_it = code_to_speed_code_map.find(detail.code);
    if (spreed_code_it == code_to_speed_code_map.end())
        return;
    if (is_auction_tick(detail)) {
        for (auto &spreed_code: spreed_code_it->second) {
            for (auto &[window, windows_cache]: windows_cache_map) {
                auto speed_detail_it = windows_cache.spreed_volume_bar_map.find(spreed_code);
                if (speed_detail_it == windows_cache.spreed_volume_bar_map.end())
                    continue;
                session_end_trunc(detail, window, speed_detail_it->second);
            }
        }
        return;
    }
    for (auto &spreed_code: spreed_code_it->second) {
        for (auto &[window, windows_cache]: windows_cache_map) {
            auto speed_detail_it = windows_cache.spreed_volume_bar_map.find(spreed_code);
            if (speed_detail_it == windows_cache.spreed_volume_bar_map.end())
                continue;
            if (speed_detail_it->second.bar.begin_time.empty()) {
                new_parse_detail(detail, window, speed_detail_it->second);
                continue;
            }
            auto &spreed_code_detail = speed_detail_it->second;
            ///更新spreed tick
            if (spreed_code_detail.tick.first_leg_tick.code == detail.code)
                spreed_code_detail.tick.first_leg_tick = detail;
            else if (spreed_code_detail.tick.second_leg_tick.code == detail.code)
                spreed_code_detail.tick.second_leg_tick = detail;
            spreed_code_detail.tick.calc_the_speed_tick();
            ///根据TICK更新spreed_bar
            spreed_code_detail.update_bar_detail();
            ///判断是否达到阈值，达到后，重置内存，并且存储数据库
            /*           SPDLOG_INFO("get the .tick.volume:{} bar.begin_volume:{} m_threshold:{} window:{}",
                                   spreed_code_detail.tick.volume, spreed_code_detail.bar.begin_volume,
                                   speed_detail_it->second.m_threshold, window);*/
            if (spreed_code_detail.tick.volume - spreed_code_detail.bar.begin_volume >=
                speed_detail_it->second.m_threshold) {
                spreed_code_detail.bar.end_time = TradeDate::get_minute_str(detail.update_time);
                spreed_volume_bar_db_detail dbDetail(spreed_code_detail.bar,
                                                     spreed_code_detail.tick.volume,
                                                     detail.update_time, window);
                SPDLOG_INFO("volume :{} begin_volume:{}"
                            "m_threshold :{}",spreed_code_detail.tick.volume,
                            spreed_code_detail.bar.begin_volume,speed_detail_it->second.m_threshold);
                dump_to_db(dbDetail);
                speed_detail_it->second.tick.calc_the_speed_tick();
                speed_detail_it->second.fill_bar_detail(detail);
            }
        }
    }
    EXIT_FUNCTION;
}

void spreed_volume_bar::session_end_trunc(const tick_detail_info &detail, int window, spreed_detail &spreed) {
    auto hour = detail.update_time.at(1);
    auto last_hour = spreed.bar.begin_time.at(10);
    SPDLOG_INFO("session_end_trunc code:{} window:{} hour:{} last_hour:{}",
                detail.code, window, hour, spreed.bar.begin_time);
    if ((hour == '8' || hour == '9') and last_hour != '8' && last_hour != '9') {
        auto end_time = InstrumentTradeConfig::GetNightEndTime(detail.code);
        spreed.bar.end_time = TradeDate::get_minute_str(end_time);
        spreed_volume_bar_db_detail dbDetail(spreed.bar,
                                             spreed.tick.volume,
                                             end_time, window);
        dump_to_db(dbDetail);
        spreed.tick.calc_the_speed_tick();
        spreed.fill_bar_detail(detail);
        return;
    }
}

void spreed_volume_bar::session_end(const string &end_minute) {
    ENTER_FUNCTION;
    for (auto &[window, windows_cache]: windows_cache_map) {
        for (auto &[spreed_code, detail]: windows_cache.spreed_volume_bar_map) {
            auto day_end_time = InstrumentTradeConfig::GetEndTime(detail.bar.code_detail->first_leg_code);
            auto end_time = TradeDate::get_minute_str(day_end_time);
            SPDLOG_INFO("check end_minute is night or last end time :{}", end_minute);
            detail.bar.end_time = end_time;
            if (detail.bar.begin_time.empty()) continue;
            spreed_volume_bar_db_detail dbDetail(detail.bar,
                                                 detail.tick.volume,
                                                 day_end_time, window);
            dump_to_db(dbDetail);
        }
    }
    if (detail_db_cache != nullptr) {
/*        auto &db_thread = global_content::GetInstance().get_db_thread();
        db_thread.commit(spreed_volume_bar::dump_to_db_batch, detail_db_cache);*/
        if (!detail_db_cache->empty()) {
            spreed_volume_bar::dump_to_db_batch(detail_db_cache);
        }
        detail_db_cache = nullptr;
    }
}

typedef tick_module_contain<spreed_volume_bar> spreed_volume_parser_contain;

REGISTER(spreed_volume_parser_contain)
