//
// Created by xyd on 2024/4/16.
//

#include "spreed_volume_bar.h"
#include "InstrumentTradeConfig.h"
#include "tick_common/TradeDate.h"
#include "tick_common/global_content.h"
#include "mongo_header.h"
#include "zmq_conn/zmq_adaptor.h"
#include "module/module.h"
#include "module/register.h"
#include "tick_common/mong_sync.h"
#include "tick_common/mong_sync.h"
#define SPREED_TICK_DB "spreed_tick"
#define SPREED_VOLUME_BAR_DB "spreed_volume_bar"
#define BAR_PUBLISH_TOPIC "on_spreed_volume_bar"
#define BAR_BATCH_PUBLISH_TOPIC "on_batch_spreed_volume_bar_batch"
#define TICK_PUBLISH_TOPIC "on_spreed_tick"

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
    ///从数据库加载差价合约配置到内存
    speed_code_config_map = init_speed_code_config_map("VBar");
    for (auto &[key, value]: speed_code_config_map) {
        if (value.m_incrementUnit == 0) {
            continue;
        }
        auto first_it = code_to_speed_code_map.find(value.first_leg_code);
        if (first_it == code_to_speed_code_map.end()) {
            code_to_speed_code_map[value.first_leg_code] = unordered_set<topic::SpreedSymbol>({key});
        } else {
            first_it->second.insert(key);
        }
        auto second_it = code_to_speed_code_map.find(value.second_leg_code);
        if (second_it == code_to_speed_code_map.end()) {
            code_to_speed_code_map[value.second_leg_code] = unordered_set<topic::SpreedSymbol>({key});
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
    load_cur_day_spreed_tick();
    EXIT_FUNCTION_INFO;
}

void spreed_volume_bar::load_cur_day_spreed_tick() {
    ENTER_FUNCTION_INFO;
    auto trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database(global_content::GetInstance().get_data_database())
            .collection(SPREED_TICK_DB);
    auto builder = bsoncxx::builder::stream::document{};
    auto cond_data = bsoncxx::builder::stream::document{}
            << "trade_date" << trade_date
            << finalize;
    auto result_list = collection.find(cond_data.view());
    for (auto &result: result_list) {
        topic::SpreedSymbol spreed_symbol;
        spreed_symbol.first_leg_code = result["first_leg_code"].get_string().value.to_string();
        spreed_symbol.second_leg_code = result["second_leg_code"].get_string().value.to_string();
        spreed_symbol.first_redio = MONGO_TOOL::getBsonDoubleValue(result["first_redio"]);
        spreed_symbol.second_redio = MONGO_TOOL::getBsonDoubleValue(result["second_redio"]);
        auto code = result["code"].get_string().value.to_string();
        auto open = MONGO_TOOL::getBsonDoubleValue(result["open"]);
        auto high = MONGO_TOOL::getBsonDoubleValue(result["high"]);
        auto low = MONGO_TOOL::getBsonDoubleValue(result["low"]);
        for (auto &windows_cache: windows_cache_map) {
            SPDLOG_INFO("windows_cache.second.spreed_volume_bar_map size:{}",
                        windows_cache.second.spreed_volume_bar_map.size());
            auto it = windows_cache.second.spreed_volume_bar_map.find(spreed_symbol);
            if (it != windows_cache.second.spreed_volume_bar_map.end()) {
                it->second.bar.open = open;
                it->second.bar.high = high;
                it->second.bar.low = low;
            }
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
    if (config.contains("spreed_time_hold_size")) {
        for (auto &window: config["spreed_time_hold_size"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            window_list.push_back(cycle);
        }
    } else {
        window_list = {1, 5, 30, 60};
    }
    for (auto window: window_list) {
        SpreedWindowsCache cache;
        for (auto &speed_detail: speed_code_config_map) {
            spreed_detail speed_detail_info;
            speed_detail_info.bar.code_detail = &speed_detail.second;
            speed_detail_info.tick.code_detail = &speed_detail.second;
            speed_detail_info.bar.spreed_code = speed_detail.second.speed_code;
//            speed_detail_info.bar.first_leg_volume_bar.code = speed_detail.second.first_leg_code;
//            speed_detail_info.bar.second_leg_volume_bar.code = speed_detail.second.second_leg_code;
            speed_detail_info.tick.first_leg_tick.code = speed_detail.second.first_leg_code;
            speed_detail_info.tick.second_leg_tick.code = speed_detail.second.second_leg_code;
            cache.spreed_volume_bar_map[speed_detail.first] = speed_detail_info;
        }
        windows_cache_map[window] = cache;
    }
    EXIT_FUNCTION_INFO;
}

void spreed_volume_bar::new_parse_detail(const tick_detail_info &detail, int window, spreed_detail &bar_it) {
    ENTER_FUNCTION_INFO;
    auto &spreed_volume_bar = bar_it;
    if (spreed_volume_bar.tick.first_leg_tick.code == detail.code) {
        spreed_volume_bar.tick.first_leg_tick = detail;
//        spreed_volume_bar.tick.second_leg_tick = detail;
    }
    if (spreed_volume_bar.tick.second_leg_tick.code == detail.code) {
//        spreed_volume_bar.tick.first_leg_tick = detail;
        spreed_volume_bar.tick.second_leg_tick = detail;
    }
    SPDLOG_INFO("new_parse_detail code:{} first volume:{} second volume:{}", detail.code,
                spreed_volume_bar.tick.second_leg_tick.volume,
                spreed_volume_bar.tick.first_leg_tick.volume);
    if (spreed_volume_bar.tick.second_leg_tick.volume == 0 || spreed_volume_bar.tick.first_leg_tick.volume == 0)
        return;
    spreed_volume_bar.tick.calc_the_speed_tick();
    spreed_volume_bar.fill_bar_detail(detail);
    EXIT_FUNCTION_INFO;
}

void spreed_volume_bar::dump_tick(const spreed_tick &tick_detail) {
    ENTER_FUNCTION;
    mongocxx::options::replace replace_opt;
    replace_opt.upsert(true);
    try {
        auto insert_data = bsoncxx::builder::stream::document{}
                << "code" << tick_detail.code_detail->speed_code
                << "first_leg_code" << tick_detail.code_detail->first_leg_code
                << "first_redio" << tick_detail.code_detail->first_redio
                << "second_leg_code" << tick_detail.code_detail->second_leg_code
                << "second_redio" << tick_detail.code_detail->second_redio
                << "trade_date" << tick_detail.trade_date
                << "low" << tick_detail.low
                << "high" << tick_detail.high
                << "open" << tick_detail.open
                << bsoncxx::builder::stream::finalize;
        auto conf_data = bsoncxx::builder::stream::document{}
                << "code" << tick_detail.code_detail->speed_code
                << bsoncxx::builder::stream::finalize;
        MongoSync::get()->replaceOneSync(SPREED_TICK_DB,conf_data,
                                         insert_data,replace_opt);
    } catch (exception &e) {
        SPDLOG_ERROR("dump_to_db_batch error errmsg:{}", e.what());
    } catch (...) {
        SPDLOG_ERROR("dump_to_db_batch error");
    }
    EXIT_FUNCTION;
}

void spreed_volume_bar::dump_to_db_batch(spreed_volume_bar_db_detail &detail) {
    ENTER_FUNCTION;
    auto builder = bsoncxx::builder::stream::document{};
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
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
            << "volume" << detail.volume
            << "exchange" << "XYD"
            << "window" << detail._window
            << "dur_sec" << detail.dur_sec
            << bsoncxx::builder::stream::finalize;
    MongoSync::get()->insertOneSync(SPREED_VOLUME_BAR_DB, std::move(insert_data));
    EXIT_FUNCTION;
}

void spreed_volume_bar::dump_to_db(spreed_volume_bar_db_detail &detail) {
    ENTER_FUNCTION;
    PublisherContain::GetInstance().publish("on_batch_volume_bar", detail.to_json());
    dump_to_db_batch(detail);
    EXIT_FUNCTION;
}

void spreed_volume_bar::add_pub_detail(spreed_volume_bar_db_detail &dbDetail) {
    nlohmann::json j_detail;
    j_detail["data"] = dbDetail.to_json();
    j_detail["msgType"] = 2;
    j_detail["period"] = fmt::format("m{}", dbDetail._window);
    j_detail["symbolName"] = fmt::format("XYD.{}.m{}",
                                         dbDetail.code,dbDetail._window);
    PublisherContain::GetInstance().publish(
            topic::format_spreed_volume_topic(
                    dbDetail.code,dbDetail._window),
            j_detail);
}

void spreed_volume_bar::on_tick(const tick_detail_info &detail) {
    ENTER_FUNCTION;
    if (check_out_time(detail)) {
        return;
    }
    if (is_auction_tick(detail)) {
        for (auto &[window, windows_cache]: windows_cache_map) {
            for (auto &[key, value]: windows_cache.spreed_volume_bar_map) {
                new_parse_detail(detail, window, value);
            }
        }
        return;
    }
/*    nlohmann::json bar_j;
    nlohmann::json tick_j;*/
    bool is_tick_dump = false;
    auto spreed_code_it = code_to_speed_code_map.find(detail.code);
    if (spreed_code_it == code_to_speed_code_map.end())
        return;
    for (auto &spreed_code: spreed_code_it->second) {
        string spreed_code_str;
        for (auto &[window, windows_cache]: windows_cache_map) {
            auto speed_detail_it = windows_cache.spreed_volume_bar_map.find(spreed_code);
            if (speed_detail_it == windows_cache.spreed_volume_bar_map.end())
                continue;
            if (speed_detail_it->second.bar.begin_time.empty()) {
                SPDLOG_INFO("speed_detail_it->second.bar.begin_time.empty()");
                new_parse_detail(detail, window, speed_detail_it->second);
                continue;
            }
            auto &spreed_code_detail = speed_detail_it->second;
            ///更新spreed tick
            if (spreed_code_detail.tick.first_leg_tick.code == detail.code) {
                spreed_code_detail.tick.first_leg_tick = detail;
            } else if (spreed_code_detail.tick.second_leg_tick.code == detail.code) {
                spreed_code_detail.tick.second_leg_tick = detail;
            }
            spreed_code_detail.tick.calc_the_speed_tick();
            ///根据TICK更新spreed_bar
            spreed_code_detail.update_bar_detail();
            ///判断是否达到阈值，达到后，重置内存，并且存储数据库
            if (spreed_code_detail.tick.volume - spreed_code_detail.bar.begin_volume >=
                speed_detail_it->second.m_threshold) {
                SPDLOG_INFO("get volume {} ,begin_volume:{} m_threshold:{}", spreed_code_detail.tick.volume,
                            spreed_code_detail.bar.begin_volume,
                            speed_detail_it->second.m_threshold);
                spreed_code_detail.bar.end_time = TradeDate::get_minute_str(detail.update_time);
                spreed_volume_bar_db_detail dbDetail(spreed_code_detail.bar,
                                                     spreed_code_detail.tick.volume,
                                                     detail.update_time, window);
                dump_to_db(dbDetail);
                PublisherContain::GetInstance().publish(BAR_PUBLISH_TOPIC, dbDetail.to_json());
                add_pub_detail(dbDetail);
                speed_detail_it->second.tick.calc_the_speed_tick();
                speed_detail_it->second.fill_bar_detail(detail);
            }
            spreed_code_str = speed_detail_it->second.bar.spreed_code;
            if (speed_detail_it->second.check_and_update()
                && BarTopic::get()->is_subscribed(BarTopic::TopicType::SpreedVBar, spreed_code)) {
                if (spreed_code_detail.bar.begin_time.empty()) {
                    continue;
                }
                spreed_volume_bar_db_detail dbDetail;
                dbDetail.init(spreed_code_detail.bar,
                              spreed_code_detail.tick.volume,
                              detail.update_time, window);
                dbDetail.dur_sec = InstrumentTradeConfig::get_trade_time_dur_second
                        (detail.code,
                         spreed_code_detail.bar.begin_time.substr(9),
                         detail.update_time);
                add_pub_detail( dbDetail);
            }
            if (speed_detail_it->second.check_tick_dump() && !is_tick_dump) {
                is_tick_dump = true;
                dump_tick(speed_detail_it->second.tick);
            }

        }
    }
    EXIT_FUNCTION;
}

void spreed_volume_bar::session_end(const string &end_minute) {
    ENTER_FUNCTION;
    if (TradeDate::isHolidays()) return;
    for (auto &[window, windows_cache]: windows_cache_map) {
        for (auto it = windows_cache.spreed_volume_bar_map.begin();
             it != windows_cache.spreed_volume_bar_map.end(); it++) {
            if (!InstrumentTradeConfig::IsNightOrLastEndTime(it->second.bar.code_detail->first_leg_code,
                                                             end_minute)) {
                continue;
            }
            auto end_time = TradeDate::get_minute_str(end_minute);
            it->second.bar.end_time = end_time;
//            it->second.bar.get_and_reset_field();
            spreed_volume_bar_db_detail dbDetail(it->second.bar,
                                                 it->second.tick.volume,
                                                 end_minute, window);
            dump_to_db(dbDetail);
        }
    }
}

typedef tick_module_contain<spreed_volume_bar> spreed_volume_parser_contain;

REGISTER(spreed_volume_parser_contain)
