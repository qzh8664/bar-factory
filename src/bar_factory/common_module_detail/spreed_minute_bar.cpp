//
// Created by admin、 on 2023/8/22.
//
#include <module/register.h>
#include "module/module.h"
#include <tick_common/TradeDate.h>
#include <tick_common/global_content.h>
#include "spreed_minute_bar.h"
#include "spdlog/spdlog.h"
#include "common_header.h"
#include <utils/mongo_tool.h>
#include <utils/InstrumentTradeConfig.h>
#include <utils/local_string.h>
#include "mongo_header.h"
#include "system.h"
#include "tick_common/mong_sync.h"
#include "zmq_conn/zmq_adaptor.h"

#define TICK_SCHEME "share_db"
#define TICK_COLLECTION "fu_minbar"
#define DAY_BAR_COLLECTION "day_bar"
#define spreed_minute_bar_DB "spread_min_bar"
#define SPREAD_TICK "spread_tick"
#include "tick_common/rabbitmq.h"

void spreed_minute_bar::switch_csv_file() {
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

void spreed_minute_bar::on_tick(tick_detail_info &detail) {
    auto spreed_code_it = code_to_speed_code_map.find(detail.code);
    if (spreed_code_it == code_to_speed_code_map.end())
        return;
    if (detail.update_time.size() < 5) return;
    if (detail.update_time >= "20:59:00" && detail.update_time < "21:00:00") {
        detail.update_time = "21:00:00";
        detail.millisecond = 0;
    } else if (detail.update_time >= "08:59:00" && detail.update_time < "09:00:00") {
        detail.update_time = "09:00:00";
        detail.millisecond = 0;
    } else if (detail.update_time >= "09:29:00" && detail.update_time < "09:30:00" && detail.exchange == "CFFEX") {
        detail.update_time = "09:30:00";
        detail.millisecond = 0;
    }
    auto tick_minute = detail.update_time.substr(0, 5);
    for (auto &spreed_code: spreed_code_it->second) {
        auto tick_it = spreed_minute_array_tick_map.find(spreed_code);
        if (tick_it == spreed_minute_array_tick_map.end()) {
            if (speed_code_config_map[spreed_code].trade_minute_set.count(tick_minute) == 0) {
                SPDLOG_INFO("on_tick speed_code:{} tick_minute:{}  not found size:{}",
                            spreed_code, tick_minute, speed_code_config_map[spreed_code].trade_minute_set.size());
                return;
            }
            spreed_minute_array_tick_map[spreed_code] = spreed_minute_array_tick{};
            spreed_minute_array_tick_map[spreed_code].code_detail
                    = &speed_code_config_map[spreed_code];
            spreed_minute_array_tick_map[spreed_code].fit_tick(detail);
            spreed_minute_array_tick_map[spreed_code].cur_minute = tick_minute;
        } else {
            if (tick_minute != tick_it->second.cur_minute) {
                SPDLOG_DEBUG("on_tick speed_code:{} tick_minute:{} cur_minute:{}",
                             tick_it->second.code_detail->speed_code,
                             tick_minute, tick_it->second.cur_minute);
                if (detail.update_time.substr(6, 2) == "00" && detail.millisecond < 499
                    && !tick_it->second.cur_minute.empty()) {
                    auto end_hour = std::stoi(detail.update_time.substr(0, 2));
                    auto begin_hour = std::stoi(tick_it->second.cur_minute.substr(0, 2));
                    ///解决跨夜的情况
                    if (abs(begin_hour - end_hour) <= 1 || abs(begin_hour - end_hour) > 20) {
                        spreed_minute_array_tick_map[spreed_code].fit_tick(detail);
                    } else {
                        auto spreed_tick_aray = tick_it->second.dump_all_tick();
                        for (auto &tick: *spreed_tick_aray) {
                            store_spreed_tick(tick);
                        }
                        process_tick_array(spreed_tick_aray, tick_it->second.code_detail, tick_it->second.cur_minute);
                        tick_it->second.clear_tick_array();
                    }
                    ///00秒的两腿都齐全了
                    if (!tick_it->second.first_leg_tick_array.rbegin()->code.empty()
                        && !tick_it->second.second_leg_tick_array.rbegin()->code.empty()) {
                        SPDLOG_INFO("+++++on_tick speed_code:{} tick_minute:{} cur_minute:{}",
                                    tick_it->second.code_detail->speed_code,
                                    tick_minute, tick_it->second.cur_minute);
                        auto spreed_tick_aray = tick_it->second.dump_all_tick();
                        for (auto &tick: *spreed_tick_aray) {
                            store_spreed_tick(tick);
                        }
                        process_tick_array(spreed_tick_aray, tick_it->second.code_detail, tick_it->second.cur_minute);
/*                        for (auto &tick: spreed_tick_aray) {
                            store_spreed_tick(tick);
                        }*/
                        tick_it->second.clear_tick_array();
                    }
                    return;
                }
                if (tick_it->second.cur_minute.empty()) {
                    if (tick_it->second.code_detail->trade_minute_set.count(tick_minute) != 0
                        && !InstrumentTradeConfig::IsSessionEndTime(detail.code, fmt::format("{}:00", tick_minute))) {
                        tick_it->second.cur_minute = tick_minute;
                        tick_it->second.fit_tick(detail);
                    }
                } else {
                    if (tick_minute < tick_it->second.cur_minute && tick_minute != "00:00"
                        && !(tick_minute < "21:00" && tick_it->second.cur_minute >= "21:00")) {
                        SPDLOG_INFO("tick_minute:{} cur_minute:{}", tick_minute, tick_it->second.cur_minute);
                        return;
                    }
                    SPDLOG_DEBUG("+++++on_tick speed_code:{} tick_minute:{} cur_minute:{}",
                                 tick_it->second.code_detail->speed_code,
                                 tick_minute, tick_it->second.cur_minute);
                    ///分钟切换将上一个入库
                    auto spreed_tick_aray = tick_it->second.dump_all_tick();
                    for (auto &tick: *spreed_tick_aray) {
                        store_spreed_tick(tick);
                    }
                    process_tick_array(spreed_tick_aray, tick_it->second.code_detail, tick_it->second.cur_minute);
                    tick_it->second.clear_tick_array();
                    spreed_minute_array_tick_map[spreed_code].fit_tick(detail);
                }
            } else {
                if (!tick_it->second.cur_minute.empty()) {
                    spreed_minute_array_tick_map[spreed_code].fit_tick(detail);
                }
            }
        }
    }
}

SpreedTimeBar spreed_minute_bar::tick_array_to_bar(shared_ptr<list<spreed_tick_with_leg>> tick_array,
                                                   speed_code_config *code_detail,
                                                   const string &cur_minute) {
    SpreedTimeBar spread_bar;
    std::map<double, int> spread_price_count_map;
    spread_bar.open = tick_array->begin()->last_price;
    spread_bar.close = tick_array->rbegin()->last_price;
    spread_bar.leg1_bar.open = tick_array->begin()->leg1_last_price;
    spread_bar.leg1_bar.close = tick_array->rbegin()->leg1_last_price;
    spread_bar.leg2_bar.open = tick_array->begin()->leg2_last_price;
    spread_bar.leg2_bar.close = tick_array->rbegin()->leg2_last_price;
    tick_array->sort([](spreed_tick_with_leg &a, spreed_tick_with_leg &b) {
        return a.last_price < b.last_price;
    });
    int count = 0;
    for (auto &tick: *tick_array) {
        count++;
        if (count <= 6 || count >= 114) {
            continue;
        }
        if (spread_bar.code.empty()) {
            spread_bar.code = tick.code;
            spread_bar.date_time = tick.act_date + " " + cur_minute.substr(0, 5) + ":00";
            spread_bar.high = tick.last_price;
            spread_bar.exchange = code_detail->exchange;
            spread_bar.low = tick.last_price;
            spread_bar.symbol = code_detail->symbol;
            spread_bar.trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
            spread_bar.leg1_bar.code = code_detail->first_leg_code;
            spread_bar.leg1_bar.exchange = InstrumentTradeConfig::GetExchange(tick.leg1_code);
            spread_bar.leg1_bar.high = tick.leg1_last_price;
            spread_bar.leg1_bar.low = tick.leg1_last_price;
            spread_bar.leg1_bar.volume = tick.leg1_volume;
            spread_bar.leg1_bar.turnover = tick.leg1_money;
            spread_bar.leg1_bar.open_interest = tick.leg1_open_interest;
            spread_bar.leg2_bar.code = code_detail->second_leg_code;
            spread_bar.leg2_bar.exchange = InstrumentTradeConfig::GetExchange(tick.leg2_code);
            spread_bar.leg2_bar.high = tick.leg2_last_price;
            spread_bar.leg2_bar.low = tick.leg2_last_price;
            spread_bar.leg2_bar.volume = tick.leg2_volume;
            spread_bar.leg2_bar.turnover = tick.leg2_money;
            spread_bar.leg2_bar.open_interest = tick.leg2_open_interest;
            spread_bar.ask_bar.open = tick.leg1_ask_price - tick.leg2_ask_price;
            spread_bar.ask_bar.close = spread_bar.ask_bar.open;
            spread_bar.ask_bar.low = spread_bar.ask_bar.open;
            spread_bar.ask_bar.high = spread_bar.ask_bar.open;
            spread_bar.bid_bar.open = tick.leg1_bid_price - tick.leg2_bid_price;
            spread_bar.bid_bar.close = spread_bar.bid_bar.open;
            spread_bar.bid_bar.low = spread_bar.bid_bar.open;
            spread_bar.bid_bar.high = spread_bar.bid_bar.open;
        } else {
            spread_bar.high = std::max(spread_bar.high, tick.last_price);
            spread_bar.low = std::min(spread_bar.low, tick.last_price);
            spread_bar.leg1_bar.high = std::max(spread_bar.leg1_bar.high, tick.leg1_last_price);
            spread_bar.leg1_bar.low = std::min(spread_bar.leg1_bar.low, tick.leg1_last_price);
            spread_bar.leg2_bar.high = std::max(spread_bar.leg2_bar.high, tick.leg2_last_price);
            spread_bar.leg2_bar.low = std::min(spread_bar.leg2_bar.low, tick.leg2_last_price);
            spread_bar.volume += tick.Volume;
            spread_bar.leg1_bar.volume += tick.leg1_volume;
            spread_bar.leg2_bar.volume += tick.leg2_volume;
            spread_bar.leg1_bar.turnover += tick.leg1_money;
            spread_bar.leg2_bar.turnover += tick.leg2_money;
            spread_bar.leg1_bar.open_interest += tick.leg1_open_interest;
            spread_bar.leg2_bar.open_interest += tick.leg2_open_interest;
            auto ask_delta = tick.leg1_ask_price - tick.leg2_ask_price;
            auto bid_delta = tick.leg1_bid_price - tick.leg2_bid_price;
            spread_bar.ask_bar.high = std::max(spread_bar.ask_bar.high, ask_delta);
            spread_bar.ask_bar.low = std::min(spread_bar.ask_bar.low, ask_delta);
            spread_bar.bid_bar.high = std::max(spread_bar.bid_bar.high, bid_delta);
            spread_bar.bid_bar.low = std::min(spread_bar.bid_bar.low, bid_delta);
            spread_bar.bid_bar.close = bid_delta;
            spread_bar.ask_bar.close = ask_delta;
        }
    }
    if (spread_bar.leg1_bar.open == 0 || spread_bar.leg2_bar.open == 0) {
        spread_bar.code.clear();
        return spread_bar;
    }
    spread_bar.high = std::max(spread_bar.close, spread_bar.high);
    spread_bar.low = std::min(spread_bar.close, spread_bar.low);
    if (spread_bar.high < spread_bar.open) spread_bar.open = spread_bar.high;
    if (spread_bar.low > spread_bar.open) spread_bar.open = spread_bar.low;
    return spread_bar;
}

void spreed_minute_bar::dump_spreed_bar() {
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection(spreed_minute_bar_DB);
    if (spreed_bar_detail_list.empty())
        return;
    collection.insert_many(spreed_bar_detail_list);
    spreed_bar_detail_list.clear();
}

void spreed_minute_bar::dump_spreed_tick() {
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection(SPREAD_TICK);
    if (spreed_tick_detail_list.empty())
        return;
    collection.insert_many(spreed_tick_detail_list);
    spreed_tick_detail_list.clear();
}

void
spreed_minute_bar::process_tick_array(shared_ptr<list<spreed_tick_with_leg>> tick_array, speed_code_config *code_detail,
                                      const string &cur_minute) {
    auto spread_bar = tick_array_to_bar(tick_array, code_detail, cur_minute);
    if (spread_bar.code.empty())
        return;
    auto bar_list = m_bar_composite.on_one_minute_bar(spread_bar, code_detail->first_leg_code);
    if (is_online) {
        nlohmann::json push_data_json;
        nlohmann::json json_data;
        for (auto &bar: bar_list) {
            MongoSync::get()->insertOneSync(spreed_minute_bar_DB, bar.to_bson(bar.window));
            json_data.push_back(bar.to_strategy_json());
        }
        push_data_json["code"] = spread_bar.code;
        push_data_json["data"] = json_data;
        PublisherContain::GetInstance().publish("on_spread_batch_tbar", push_data_json);

        RabbitMQ::get()->publish("on_spread_batch_tbar", push_data_json.dump());
    } else {
        for (auto &bar: bar_list) {
            auto bson_value = bar.to_bson(bar.window);
            spreed_bar_detail_list.push_back(bson_value);
        }
        SPDLOG_DEBUG("spreed_bar_detail_list bson size:{}", spreed_bar_detail_list.size());
        if (spreed_bar_detail_list.size() >= 5000) {
            dump_spreed_bar();
        }
    }
}

void spreed_minute_bar::store_spreed_tick(const spreed_tick_with_leg &spreed_detail) {
    if (is_online) return;
    auto date_time = ec::Date(fmt::format("{} {}:{:02d}",
                                          spreed_detail.act_date, spreed_detail.update_time.substr(0, 5),
                                          spreed_detail.seconds),
                              "%Y%m%d %H:%M:%S");
    std::chrono::milliseconds time_value = std::chrono::milliseconds
            (date_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l + spreed_detail.milliseconds);
    auto insert_data = bsoncxx::builder::stream::document{}
            << "trade_date" << m_trade_date
            << "code" << spreed_detail.code
            << "exchange" << "SPREAD"
            << "spreed_volume" << spreed_detail.Volume
            << "spreed_last_price" << local_string::Round(spreed_detail.last_price,3)
            << "datetime" << bsoncxx::types::b_date(time_value)
            << "leg1_code" << spreed_detail.leg1_code
            << "leg1_exchange" << spreed_detail.leg1_exchange
            << "leg1_volume" << spreed_detail.leg1_volume
            << "leg1_money" << spreed_detail.leg1_money
            << "leg1_open_interest" << spreed_detail.leg1_open_interest
            << "leg1_last_price" << spreed_detail.leg1_last_price
            << "leg2_code" << spreed_detail.leg2_code
            << "leg2_exchange" << spreed_detail.leg2_exchange
            << "leg2_volume" << spreed_detail.leg2_volume
            << "leg2_money" << spreed_detail.leg2_money
            << "leg2_open_interest" << spreed_detail.leg2_open_interest
            << "leg2_last_price" << local_string::Round(spreed_detail.leg2_last_price,3)
            << "spread_bid" << local_string::Round(spreed_detail.leg1_bid_price - spreed_detail.leg2_bid_price,3)
            << "spread_ask" << local_string::Round(spreed_detail.leg1_ask_price - spreed_detail.leg2_ask_price,3)
            << bsoncxx::builder::stream::finalize;
    spreed_tick_detail_list.push_back(insert_data);
    if (spreed_tick_detail_list.size() > 5000) {
        dump_spreed_tick();
        spreed_tick_detail_list.clear();
    }
}


void spreed_minute_bar::build_speed_detail_info() {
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

void spreed_minute_bar::Init() {
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    if (config.contains("spreed_time_hold_size")) {
        cycle_list.clear();
        for (auto &window: config["spreed_time_hold_size"]) {
            auto cycle = window.get<int>();
            cycle_list.push_back(cycle);
        }
    }
    if (config.contains("pub_url")) {
        is_online = true;
    }
    ///初始化spreed相关配置
    if(!is_online) {
        auto conn = global_content::GetInstance().GetMongodbConn();
        auto collection = conn->database("share_db")
                .collection(spreed_minute_bar_DB);
        auto builder = bsoncxx::builder::stream::document{};
        auto delete_conf = builder
                << "trading_day" << TradeDate::getTradeDate().format("%Y-%m-%d")
                << bsoncxx::builder::stream::finalize;
        collection.delete_many(delete_conf.view());
        collection = conn->database("share_db")
                .collection(SPREAD_TICK);
        delete_conf = builder
                << "trade_date" << TradeDate::getTradeDate().format("%Y-%m-%d")
                << bsoncxx::builder::stream::finalize;
        collection.delete_many(delete_conf.view());
    }
//    speed_code_config_map = init_speed_code_config_map("TBar");
    speed_code_config_map = init_spead_code_config_map(TradeDate::getTradeDate().format("%Y-%m-%d"));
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
    m_trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");
    m_bar_composite.set_window_list(cycle_list);
}

SpreedTimeBar SpreadMinuteBar::tick_array_to_bar(shared_ptr<list<spreed_tick_with_leg>> tick_array,
                                                 speed_code_config *code_detail,
                                                 const string &cur_minute) {
    SpreedTimeBar spread_bar;
    std::map<double, int> spread_price_count_map;
    spread_bar.open = tick_array->begin()->last_price;
    spread_bar.close = tick_array->rbegin()->last_price;
    spread_bar.leg1_bar.open = tick_array->begin()->leg1_last_price;
    spread_bar.leg1_bar.close = tick_array->rbegin()->leg1_last_price;
    spread_bar.leg2_bar.open = tick_array->begin()->leg2_last_price;
    spread_bar.leg2_bar.close = tick_array->rbegin()->leg2_last_price;
    tick_array->sort([](spreed_tick_with_leg &a, spreed_tick_with_leg &b) {
        return a.last_price < b.last_price;
    });
    for (auto &tick: *tick_array) {
        if (spread_bar.code.empty()) {
            spread_bar.code = tick.code;
            spread_bar.date_time = tick.act_date + " " + cur_minute.substr(0, 5) + ":00";
            spread_bar.high = tick.last_price;
            spread_bar.exchange = code_detail->exchange;
            spread_bar.low = tick.last_price;
            spread_bar.symbol = code_detail->symbol;
            spread_bar.trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
            spread_bar.leg1_bar.code = code_detail->first_leg_code;
            spread_bar.leg1_bar.exchange = InstrumentTradeConfig::GetExchange(tick.leg1_code);
            spread_bar.leg1_bar.high = tick.leg1_last_price;
            spread_bar.leg1_bar.low = tick.leg1_last_price;
            spread_bar.leg1_bar.volume = tick.leg1_volume;
            spread_bar.leg1_bar.turnover = tick.leg1_money;
            spread_bar.leg1_bar.open_interest = tick.leg1_open_interest;
            spread_bar.leg2_bar.code = code_detail->second_leg_code;
            spread_bar.leg2_bar.exchange = InstrumentTradeConfig::GetExchange(tick.leg2_code);
            spread_bar.leg2_bar.high = tick.leg2_last_price;
            spread_bar.leg2_bar.low = tick.leg2_last_price;
            spread_bar.leg2_bar.volume = tick.leg2_volume;
            spread_bar.leg2_bar.turnover = tick.leg2_money;
            spread_bar.leg2_bar.open_interest = tick.leg2_open_interest;
            spread_bar.ask_bar.open = tick.leg1_ask_price - tick.leg2_ask_price;
            spread_bar.ask_bar.close = spread_bar.ask_bar.open;
            spread_bar.ask_bar.low = spread_bar.ask_bar.open;
            spread_bar.ask_bar.high = spread_bar.ask_bar.open;
            spread_bar.bid_bar.open = tick.leg1_bid_price - tick.leg2_bid_price;
            spread_bar.bid_bar.close = spread_bar.bid_bar.open;
            spread_bar.bid_bar.low = spread_bar.bid_bar.open;
            spread_bar.bid_bar.high = spread_bar.bid_bar.open;
        } else {
            spread_bar.high = std::max(spread_bar.high, tick.last_price);
            spread_bar.low = std::min(spread_bar.low, tick.last_price);
            spread_bar.leg1_bar.high = std::max(spread_bar.leg1_bar.high, tick.leg1_last_price);
            spread_bar.leg1_bar.low = std::min(spread_bar.leg1_bar.low, tick.leg1_last_price);
            spread_bar.leg2_bar.high = std::max(spread_bar.leg2_bar.high, tick.leg2_last_price);
            spread_bar.leg2_bar.low = std::min(spread_bar.leg2_bar.low, tick.leg2_last_price);
            spread_bar.volume += tick.Volume;
            spread_bar.leg1_bar.volume += tick.leg1_volume;
            spread_bar.leg2_bar.volume += tick.leg2_volume;
            spread_bar.leg1_bar.turnover += tick.leg1_money;
            spread_bar.leg2_bar.turnover += tick.leg2_money;
            spread_bar.leg1_bar.open_interest += tick.leg1_open_interest;
            spread_bar.leg2_bar.open_interest += tick.leg2_open_interest;
            auto ask_delta = tick.leg1_ask_price - tick.leg2_ask_price;
            auto bid_delta = tick.leg1_bid_price - tick.leg2_bid_price;
            spread_bar.ask_bar.high = std::max(spread_bar.ask_bar.high, ask_delta);
            spread_bar.ask_bar.low = std::min(spread_bar.ask_bar.low, ask_delta);
            spread_bar.bid_bar.high = std::max(spread_bar.bid_bar.high, bid_delta);
            spread_bar.bid_bar.low = std::min(spread_bar.bid_bar.low, bid_delta);
            spread_bar.bid_bar.close = bid_delta;
            spread_bar.ask_bar.close = ask_delta;
        }
    }
    if (spread_bar.leg1_bar.open == 0 || spread_bar.leg2_bar.open == 0) {
        return spread_bar;
    }
    return spread_bar;
}

typedef tick_module_contain<spreed_minute_bar> spreed_minute_bar_contain;

REGISTER(spreed_minute_bar_contain)
