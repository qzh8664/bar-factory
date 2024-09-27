//
// Created by admin、 on 2023/8/22.
//
#include <module/register.h>
#include "module/module.h"
#include <tick_parse/common/TradeDate.h>
#include <tick_parse/common/global_content.h>
#include "spreed_time_bar.h"
#include "spdlog/spdlog.h"
#include "common_header.h"
#include <utils/mongo_tool.h>
#include <utils/InstrumentTradeConfig.h>
#include <utils/local_string.h>
#include "mongo_header.h"
#include "system.h"

#define TICK_SCHEME "share_db"
#define TICK_COLLECTION "fu_minbar"
#define DAY_BAR_COLLECTION "day_bar"
#define SPREED_TIME_BAR_DB "spreed_min_bar"

void spreed_time_bar::switch_csv_file() {
    string tick_info_file = fmt::format("./spreed_tick_info.csv");
    if (m_ofs.is_open()) {
        m_ofs.flush();
        m_ofs.close();
    }
    auto file_exists_flag = system_func::file_exists_check(tick_info_file);
    m_ofs.open(tick_info_file, ios::app);
    if (!file_exists_flag) {
        m_ofs << "code,last_price,ask_price,bid_price,update_time,trade_day,f_last_p,f_ask_v,f_ask_p,f_bid_v,f_bid_p,"
                 "s_last_p,s_ask_v,s_ask_p,s_bid_v,s_bid_p" << endl;
    }
    SPDLOG_INFO("switch_csv_file new");
}

void spreed_time_bar::struct_minute_kline() {
    for (auto &cycle: cycle_list) {
        last_minute_bar_cache[cycle] = unordered_map<string, trunc_minute_tick_detail>();
    }
    SPDLOG_INFO("struct struct_minute_kline END");
}

void spreed_time_bar::fill_minute_bar_struct(trunc_minute_tick_detail &detail,
                                             const tick_detail_info &pDepthMarketData) {
    detail.code = pDepthMarketData.code;
    detail.day = pDepthMarketData.trade_day;
    detail.exchange = pDepthMarketData.exchange;
    detail.open = pDepthMarketData.last_price;
    detail.high = pDepthMarketData.last_price;
    detail.low = pDepthMarketData.last_price;
    detail.begin_volume = pDepthMarketData.volume;
    detail.last_volume = pDepthMarketData.volume;
    detail.is_limit_price = pDepthMarketData.is_limit_price;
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
            spreed_detail.code = spreed_code;
            spreed_detail.is_limit_price = detail.is_limit_price;
            spreed_detail.last_price = tick_it->second.last_price;
            spreed_detail.volume = tick_it->second.volume;
            spreed_detail.ask_volume = tick_it->second.ask_volume;
            spreed_detail.ask_price = tick_it->second.ask_price;
            spreed_detail.bid_price = tick_it->second.bid_price;
            spreed_detail.bid_volume = tick_it->second.bid_volume;
            cur_code_detail = tick_it->second.code_detail;
//            store_spreed_tick(spreed_detail, tick_it->second);
            if (m_is_spreed_tick_csv) {
                /*m_ofs << fmt::format("{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}", spreed_detail.code,
                                     spreed_detail.last_price,
                                     spreed_detail.ask_price, spreed_detail.bid_price, detail.update_time,
                                     detail.trade_day,
                                     tick_it->second.first_leg_tick.last_price,
                                     tick_it->second.first_leg_tick.ask_price,
                                     tick_it->second.first_leg_tick.ask_volume,
                                     tick_it->second.first_leg_tick.bid_price,
                                     tick_it->second.first_leg_tick.bid_volume,
                                     tick_it->second.second_leg_tick.last_price,
                                     tick_it->second.second_leg_tick.ask_price,
                                     tick_it->second.second_leg_tick.ask_volume,
                                     tick_it->second.second_leg_tick.bid_price,
                                     tick_it->second.second_leg_tick.bid_volume)
                      << endl;*/
            }
            on_spreed_tick(spreed_detail);
        }
    }
}
void spreed_time_bar::dimp_spreed_tick(){
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection("spreed_tick");
    if(spreed_tick_detail_list.empty())
        return;
    collection.insert_many(spreed_tick_detail_list);
    spreed_tick_detail_list.clear();
}
void spreed_time_bar::store_spreed_tick(const tick_detail_info &spreed_detail, const spreed_tick &speed_tick_detail) {
    auto date_time = ec::Date(fmt::format("{} {}", spreed_detail.action_day, spreed_detail.update_time),
                              "%Y%m%d %H:%M:%S");
    std::chrono::milliseconds time_value = std::chrono::milliseconds
            (date_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    auto insert_data = bsoncxx::builder::stream::document{}
            << "trade_date" << m_trade_date
            << "code" << spreed_detail.code
            << "exchange" << "SPREED"
            << "spreed_ask_volume" << spreed_detail.ask_volume
            << "spreed_bid_volume" << spreed_detail.bid_volume
            << "spreed_volume" << spreed_detail.volume
            << "spreed_ask_price" << spreed_detail.ask_price
            << "spreed_bid_price" << spreed_detail.bid_price
            << "spreed_last_price" << spreed_detail.last_price
            << "datetime" << bsoncxx::types::b_date(time_value)
            << "leg1_code" << speed_tick_detail.first_leg_tick.code
            << "leg1_exchange" << speed_tick_detail.first_leg_tick.exchange
            << "leg1_last_price" << speed_tick_detail.first_leg_tick.last_price
            << "leg1_ask_price" << speed_tick_detail.first_leg_tick.ask_price
            << "leg1_ask_volume" << speed_tick_detail.first_leg_tick.ask_volume
            << "leg1_bid_price" << speed_tick_detail.first_leg_tick.bid_price
            << "leg1_bid_volume" << speed_tick_detail.first_leg_tick.bid_volume
            << "leg2_code" << speed_tick_detail.second_leg_tick.code
            << "leg2_exchange" << speed_tick_detail.second_leg_tick.exchange
            << "leg2_last_price" << speed_tick_detail.second_leg_tick.last_price
            << "leg2_ask_price" << speed_tick_detail.second_leg_tick.ask_price
            << "leg2_ask_volume" << speed_tick_detail.second_leg_tick.ask_volume
            << "leg2_bid_price" << speed_tick_detail.second_leg_tick.bid_price
            << "leg2_bid_volume" << speed_tick_detail.second_leg_tick.bid_volume
            << bsoncxx::builder::stream::finalize;
    spreed_tick_detail_list.push_back(insert_data);
    if(spreed_tick_detail_list.size() >5000){
        dimp_spreed_tick();
        spreed_tick_detail_list.clear();
    }
}

void spreed_time_bar::on_spreed_tick(tick_detail_info &tick_detail) {
    ENTER_FUNCTION;
    if (tick_detail.update_time >= "08:58:00" && tick_detail.update_time < "09:00:00")
        tick_detail.update_time = "09:00:00";
    else if (tick_detail.update_time >= "20:58:00" && tick_detail.update_time < "21:00:00")
        tick_detail.update_time = "21:00:00";
    for (auto &[cycle, minute_bar_map]: last_minute_bar_cache) {
        auto it = minute_bar_map.find(tick_detail.code);
        if (it == minute_bar_map.end()) {
            trunc_minute_tick_detail detail;
            auto time_tuple =
                    InstrumentTradeConfig::get_cycle_bar_begin_end_time(cur_code_detail->main_code,
                                                                        cycle,
                                                                        tick_detail.update_time);
            auto begin_minute = std::get<0>(time_tuple);
            auto end_minute = std::get<1>(time_tuple);
            SPDLOG_INFO("cycle:{} code :{} begin_minute:{} end_minute:{}", cycle, cur_code_detail->main_code,
                        begin_minute, end_minute);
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
                it->second.window = cycle;
                it->second.date_time = TradeDate::get_minute_str(it->second.begin_minute);
                it->second.date_time.append(":00");

            }
            auto last_price = tick_detail.last_price;
            it->second.low = last_price > it->second.low ? it->second.low : last_price;
            it->second.high = last_price > it->second.high ? last_price : it->second.high;
            it->second.last_volume = tick_detail.volume;
            it->second.close = last_price;
            it->second.is_limit_price = tick_detail.is_limit_price;
        }
        if (!InstrumentTradeConfig::compare_time(tick_detail.update_time.substr(0, 5),
                                                 it->second.begin_minute,
                                                 it->second.end_minute)) {

            if (!it->second.begin_minute.empty()) {
                m_bar_data_list.push_back(it->second);
            }
            ///发送缓存
            auto time_tuple =
                    InstrumentTradeConfig::get_cycle_bar_begin_end_time(cur_code_detail->main_code,
                                                                        cycle,
                                                                        tick_detail.update_time.substr(0, 5));
            it->second.begin_minute = std::get<0>(time_tuple);
            it->second.end_minute = std::get<1>(time_tuple);
            it->second.date_time = TradeDate::get_minute_str(it->second.begin_minute);
            it->second.date_time.append(":00");
            it->second.window = cycle;
            fill_minute_bar_struct(it->second, tick_detail);
        }
    }
    dump_to_db_batch();
    EXIT_FUNCTION;
}


void spreed_time_bar::dump_to_db_batch() {
    ENTER_FUNCTION;
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection(SPREED_TIME_BAR_DB);
    auto builder = bsoncxx::builder::stream::document{};
    std::list<bsoncxx::document::value> detail_array;
    if (m_bar_data_list.empty()) return;
    try {
        for (auto &detail: m_bar_data_list) {
            auto date_time = ec::Date(detail.date_time, "%Y%m%d %H:%M");
            date_time.setSecond(0);
            std::chrono::milliseconds time_value = std::chrono::milliseconds
                    (date_time.stamp() * 1000l
                     + 8 * 60 * 60 * 1000l);
            auto update_data_builder = bsoncxx::builder::stream::document{};
            auto
                    insert_data = builder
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
                    << "is_limit_trade" << detail.is_limit_price
                    << bsoncxx::builder::stream::finalize;
            detail_array.push_back(insert_data);
        }
        collection.insert_many(detail_array);
    } catch (exception &e) {
        SPDLOG_ERROR("dump_to_db_batch error errmsg:{}", e.what());
    } catch (...) {
        SPDLOG_ERROR("dump_to_db_batch error");
    }
    m_bar_data_list.clear();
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
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database("share_db")
            .collection(SPREED_TIME_BAR_DB);
    auto builder = bsoncxx::builder::stream::document{};
    auto delete_conf = builder
            << "trade_date" << TradeDate::getTradeDate().format("%Y-%m-%d")
            << bsoncxx::builder::stream::finalize;
    collection.delete_many(delete_conf.view());
//    speed_code_config_map = init_speed_code_config_map("TBar");
    speed_code_config_map = init_history_speed_code_config_map(TradeDate::getTradeDate().format("%Y-%m-%d"));
    for (auto &[key, value]: speed_code_config_map) {
        auto first_it = code_to_speed_code_map.find(value.first_leg_code);
        if (first_it == code_to_speed_code_map.end()) {
            code_to_speed_code_map[value.first_leg_code] = unordered_set<string>({key});
        } else {
            first_it->second.insert(key);
        }
        auto second_it = code_to_speed_code_map.find(value.second_leg_code);
        if (second_it == code_to_speed_code_map.end()) {
            code_to_speed_code_map[value.second_leg_code] = unordered_set<string>({key});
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
    m_is_spreed_tick_csv = false;
    if (config.contains("is_spreed_tick_csv")) {
        m_is_spreed_tick_csv = config["is_spreed_tick_csv"].get<bool>();
    }
/*    if (m_is_spreed_tick_csv) {
        switch_csv_file();
    }*/
}

typedef tick_module_contain<spreed_time_bar> spreed_time_bar_contain;

REGISTER(spreed_time_bar_contain)
