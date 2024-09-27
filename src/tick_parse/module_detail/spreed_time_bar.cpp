//
// Created by admin、 on 2023/8/22.
//
#include <module/register.h>
#include <tick_parse/common/TradeDate.h>
#include <tick_parse/common/global_content.h>
#include "spreed_time_bar.h"
#include <tick_parse/zmq_conn/zmq_adaptor.h>
#include "mongo_header.h"
#include "common/mong_sync.h"
#define TICK_SCHEME "share_db"
#define TICK_COLLECTION "fu_minbar"
#define DAY_BAR_COLLECTION "day_bar"
#define SPREED_TIME_BAR_DB "spreed_min_bar"

string get_minute_str(const string &tick_minute);

void spreed_time_bar::struct_minute_kline() {
    for (auto &cycle: cycle_list) {
        last_minute_bar_cache[cycle] = unordered_map<string, TruncMinuteTickDetail>();
    }
    SPDLOG_INFO("struct struct_minute_kline END");
}

bool spreed_time_bar::check_out_time(const tick_detail_info &detail) {
    auto it = end_time_map.find(cur_code_detail->main_code);
    if (it == end_time_map.end()) {
        auto end_time = InstrumentTradeConfig::GetEndTime(cur_code_detail->main_code);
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

void spreed_time_bar::fill_minute_bar_struct(TruncMinuteTickDetail &detail,
                                             const tick_detail_info &pDepthMarketData) {
    detail.code = pDepthMarketData.code;
    detail.day = pDepthMarketData.trade_day;
    detail.exchange = pDepthMarketData.exchange;
    detail.open = pDepthMarketData.last_price;
    detail.high = pDepthMarketData.last_price;
    detail.low = pDepthMarketData.last_price;
    detail.begin_volume = pDepthMarketData.volume;
    detail.last_volume = pDepthMarketData.volume;
}

void spreed_time_bar::on_tick(tick_detail_info &detail) {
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
            tick_detail_info spreed_detail = detail;
            spreed_detail.code = tick_it->second.code_detail->speed_code;
            spreed_detail.last_price = tick_it->second.last_price;
            spreed_detail.volume = tick_it->second.volume;
            spreed_detail.ask_volume = tick_it->second.ask_volume;
            spreed_detail.ask_price = tick_it->second.ask_price;
            spreed_detail.bid_price = tick_it->second.bid_price;
            spreed_detail.bid_volume = tick_it->second.bid_volume;
            cur_code_detail = tick_it->second.code_detail;
            on_spreed_tick(spreed_detail, spreed_code);
        } /*else {
            SPDLOG_INFO("on_spreed_tick code:{} main_code:{}", detail.code, tick_it->second.code_detail->main_code);
        }*/
    }
}

void spreed_time_bar::on_spreed_tick(tick_detail_info &tick_detail, const topic::SpreedSymbol &spreed_symbol) {
    if (check_out_time(tick_detail)) {
        return;
    }
/*    nlohmann::json pub_j;*/
    if (tick_detail.update_time >= "08:58:00" && tick_detail.update_time < "09:00:00")
        tick_detail.update_time = "09:00:00";
    else if (tick_detail.update_time >= "20:58:00" && tick_detail.update_time < "21:00:00")
        tick_detail.update_time = "21:00:00";
    string spreed_code_str;
    for (auto &[cycle, minute_bar_map]: last_minute_bar_cache) {
        auto it = minute_bar_map.find(tick_detail.code);
        if (it == minute_bar_map.end()) {
            TruncMinuteTickDetail detail;
            auto time_tuple =
                    InstrumentTradeConfig::get_cycle_bar_begin_end_time(cur_code_detail->main_code,
                                                                        cycle,
                                                                        tick_detail.update_time);
            auto begin_minute = std::get<0>(time_tuple);
            auto end_minute = std::get<1>(time_tuple);
            if (begin_minute.empty() || end_minute.empty())
                continue;
            fill_minute_bar_struct(detail, tick_detail);
            detail.begin_minute = begin_minute;
            detail.end_minute = end_minute;
            detail.window = cycle;
            detail.date_time = TradeDate::get_minute_str(detail.begin_minute);
            detail.date_time.append(":00");
            minute_bar_map[tick_detail.code] = detail;
            continue;
        } else {
            if (it->second.begin_minute.empty() || it->second.end_minute.empty()) {
                auto time_tuple =
                        InstrumentTradeConfig::get_cycle_bar_begin_end_time(cur_code_detail->main_code,
                                                                            cycle,
                                                                            tick_detail.update_time.substr(0, 5));
                it->second.begin_minute = std::get<0>(time_tuple);
                it->second.end_minute = std::get<1>(time_tuple);
                if (it->second.begin_minute.empty() || it->second.end_minute.empty())
                    continue;
                it->second.window = cycle;
                it->second.date_time = TradeDate::get_minute_str(it->second.begin_minute);
                it->second.date_time.append(":00");
            }
            auto last_price = tick_detail.last_price;
            it->second.low = last_price > it->second.low ? it->second.low : last_price;
            it->second.high = last_price > it->second.high ? last_price : it->second.high;
            it->second.last_volume = tick_detail.volume;
            it->second.close = last_price;
        }
        spreed_code_str = it->second.code;
        if (!InstrumentTradeConfig::compare_time(tick_detail.update_time.substr(0, 5),
                                                 it->second.begin_minute,
                                                 it->second.end_minute)) {
            if (!it->second.begin_minute.empty()) {
/*                if(tick_detail.update_time.substr(0, 5) < it->second.begin_minute
                    && it->second.end_minute > it->second.begin_minute){
                    continue;
                }*/
                dump_to_db_batch(it->second);
                SPDLOG_INFO("on_spreed_time_bar:{}", it->second.to_spreed_json().dump());
                PublisherContain::GetInstance().publish("on_spreed_time_bar", it->second.to_spreed_json());
            } else {
                SPDLOG_INFO("on_spreed_time_bar:{}", it->second.to_spreed_json().dump());
            }
            auto time_tuple =
                    InstrumentTradeConfig::get_cycle_bar_begin_end_time(cur_code_detail->main_code,
                                                                        cycle,
                                                                        tick_detail.update_time.substr(0, 5));
            it->second.begin_minute = std::get<0>(time_tuple);
            it->second.end_minute = std::get<1>(time_tuple);
            if (it->second.begin_minute.empty() || it->second.end_minute.empty())
                continue;
            it->second.date_time = TradeDate::get_minute_str(it->second.begin_minute);
            it->second.date_time.append(":00");
            it->second.window = cycle;
            fill_minute_bar_struct(it->second, tick_detail);
        }
    }
    if (m_publishCheck.check_and_update(tick_detail.code)
        && BarTopic::get()->is_subscribed(BarTopic::TopicType::SpreedTBar, spreed_symbol)) {
        for (auto &[cycle, minute_bar_map]: last_minute_bar_cache) {
            auto it = minute_bar_map.find(tick_detail.code);
            if (it != minute_bar_map.end()) {
                real_time_pub(it->second);
//                pub_j.push_back(it->second.to_spreed_json());
            }
        }
    }
/*    if (!pub_j.empty()) {
        PublisherContain::GetInstance().publish(topic::format_spreed_min_topic(spreed_code_str), pub_j);
    }*/
    EXIT_FUNCTION;
}


void spreed_time_bar::dump_to_db_batch(TruncMinuteTickDetail &detail) {
    ENTER_FUNCTION;
    auto builder = bsoncxx::builder::stream::document{};
    auto date_time = ec::Date(detail.date_time, "%Y%m%d %H:%M");
    date_time.setSecond(0);
    std::chrono::milliseconds time_value = std::chrono::milliseconds
            (date_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    auto update_data_builder = bsoncxx::builder::stream::document{};
    auto insert_data = builder
            << "window" << detail.window
            << "trade_date" << m_trade_date
            << "code" << detail.code
            << "exchange" << "XYD"
            << "open" << local_string::Round(detail.open, 2)
            << "high" << local_string::Round(detail.high, 2)
            << "low" << local_string::Round(detail.low, 2)
            << "close" << local_string::Round(detail.close, 2)
            << "volume" << detail.last_volume - detail.begin_volume
            << "datetime" << bsoncxx::types::b_date(time_value)
            << bsoncxx::builder::stream::finalize;
    MongoSync::get()->insertOneSync(SPREED_TIME_BAR_DB, std::move(insert_data));
    EXIT_FUNCTION;
}

void spreed_time_bar::build_speed_detail_info() {
    ENTER_FUNCTION_INFO;
    for (auto &speed_detail: speed_code_config_map) {
        spreed_tick speed_tick_info;
        speed_tick_info.code_detail = &speed_detail.second;
        speed_tick_info.first_leg_tick.code = speed_detail.second.first_leg_code;
        speed_tick_info.second_leg_tick.code = speed_detail.second.second_leg_code;
        code_to_speed_tick_map[speed_detail.first] = speed_tick_info;
    }

    EXIT_FUNCTION_INFO;
}

void spreed_time_bar::Init() {
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    if (config.contains("spreed_time_hold_size")) {
        cycle_list.clear();
        for (auto &window: config["spreed_time_hold_size"]) {
            auto cycle = window.get<int>();
            cycle_list.push_back(cycle);
        }
    }
    ///初始化spreed相关配置
    speed_code_config_map = init_speed_code_config_map("TBar");
    for (auto &[key, value]: speed_code_config_map) {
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
    struct_minute_kline();
    m_trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");

    if (config.contains("trunc_minute_ahead_of_time_second")) {
        m_trunc_minute_ahead_of_time_second
                = config["trunc_minute_ahead_of_time_second"].get<int>();
    } else {
        m_trunc_minute_ahead_of_time_second = 2;
    }
    if (config.contains("m_end_time_ahead_of_time_second")) {
        m_end_time_ahead_of_time_second
                = config["m_end_time_ahead_of_time_second"].get<int>();
    } else {
        m_end_time_ahead_of_time_second = 10;
    }
    ///确定是否实时推送bar
    if (config.contains("pub_interval")) {
        m_publishCheck.set_publish_interval(config["pub_interval"].get<int>());
    } else {
        m_publishCheck.set_publish_interval(0);
    }
}

void spreed_time_bar::real_time_pub(TruncMinuteTickDetail detail) {
    nlohmann::json j_detail;
    j_detail["data"] = detail.to_json();
    j_detail["msgType"] = 2;
    j_detail["period"] = fmt::format("m{}", detail.window);
    j_detail["symbolName"] = fmt::format("XYD.{}.m{}",
                                         detail.code,detail.window);
    PublisherContain::GetInstance().publish(
            topic::format_spreed_min_topic(
                    detail.code,detail.window),
            j_detail);
}

typedef tick_module_contain<spreed_time_bar> spreed_time_bar_contain;

REGISTER(spreed_time_bar_contain)
