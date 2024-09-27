//
// Created by xyd on 2024/9/4.
//

#include "spread_min_bar.h"
#include <module/register.h>
#include "system.h"
#include "Singleton.h"
#include "common/mong_sync.h"
#define TICK_SCHEME "share_db"
#define TICK_COLLECTION "fu_minbar"
#define DAY_BAR_COLLECTION "day_bar"
#define SpreadMinBar_DB "spread_min_bar"


void SpreadMinBar::on_tick(tick_detail_info &detail) {
    auto spreed_code_it = code_to_speed_code_map.find(detail.code);
    if (spreed_code_it == code_to_speed_code_map.end())
        return;
    if(detail.update_time.size() < 5) return;
    if (detail.update_time >= "20:59:00" && detail.update_time < "21:00:00") {
        detail.update_time= "21:00:00";
        detail.millisecond = 0;
    } else if (detail.update_time >= "08:59:00" && detail.update_time < "09:00:00") {
        detail.update_time = "09:00:00";
        detail.millisecond = 0;
    } else if (detail.update_time >= "09:29:00" && detail.update_time < "09:30:00" && detail.exchange == "CFFEX") {
        detail.update_time= "09:30:00";
        detail.millisecond = 0;
    }
    auto tick_minute = detail.update_time.substr(0, 5);
    for (auto &spreed_code: spreed_code_it->second) {
        auto tick_it = spreed_minute_array_tick_map.find(spreed_code);
        if (tick_it == spreed_minute_array_tick_map.end()) {
            if (speed_code_config_map[spreed_code].trade_minute_set.count(tick_minute) == 0){
                SPDLOG_INFO("on_tick speed_code:{} tick_minute:{}  not found size:{}",
                            spreed_code,tick_minute,speed_code_config_map[spreed_code].trade_minute_set.size());
                return;
            }
            spreed_minute_array_tick_map[spreed_code] = spreed_minute_array_tick{};
            spreed_minute_array_tick_map[spreed_code].code_detail
                    = &speed_code_config_map[spreed_code];
            spreed_minute_array_tick_map[spreed_code].fit_tick(detail);
            spreed_minute_array_tick_map[spreed_code].cur_minute = tick_minute;
        } else {
            if (tick_minute != tick_it->second.cur_minute) {
                SPDLOG_INFO("on_tick speed_code:{} tick_minute:{} cur_minute:{}",
                            tick_it->second.code_detail->speed_code,
                            tick_minute,tick_it->second.cur_minute);
                if(detail.update_time.substr(6,2) == "00" && detail.millisecond < 499
                && !tick_it->second.cur_minute.empty()){
                    spreed_minute_array_tick_map[spreed_code].fit_tick(detail);
                    ///00秒的两腿都齐全了
                    if (!tick_it->second.first_leg_tick_array.rbegin()->code.empty()
                        && !tick_it->second.second_leg_tick_array.rbegin()->code.empty()) {
                        auto spreed_tick_aray = tick_it->second.dump_all_tick();
                        tick_array_to_bar(spreed_tick_aray,tick_it->second.code_detail);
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
                    if(tick_minute < tick_it->second.cur_minute && tick_minute != "00:00"
                       &&!(tick_minute < "21:00" && tick_it->second.cur_minute >= "21:00")) {
                        SPDLOG_INFO("tick_minute:{} cur_minute:{}",tick_minute,tick_it->second.cur_minute);
                        return;
                    }
                    ///分钟切换将上一个入库
                    auto spreed_tick_aray = tick_it->second.dump_all_tick();
                    tick_array_to_bar(spreed_tick_aray,tick_it->second.code_detail);
/*                    for (auto &tick: spreed_tick_aray) {
                        store_spreed_tick(tick);
                    }*/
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
void SpreadMinBar::tick_array_to_bar(const vector<spreed_tick_with_leg> &tick_array,
                                          speed_code_config *code_detail){
    SpreedTimeBar spread_bar;
    for (auto &tick: tick_array) {
        if(spread_bar.code.empty()){
            spread_bar.code = tick.code;
            spread_bar.date_time = tick.act_date + " " + tick.update_time.substr(0,5) + ":00";
            spread_bar.open = tick.last_price;
            spread_bar.high = tick.last_price;
            spread_bar.exchange = code_detail->exchange;
            spread_bar.low = tick.last_price;
            spread_bar.close = tick.last_price;
            spread_bar.symbol = code_detail->symbol;
            spread_bar.trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
            spread_bar.leg1_bar.code = code_detail->second_leg_code;
            spread_bar.leg1_bar.exchange = InstrumentTradeConfig::GetExchange(tick.leg1_code);
            spread_bar.leg1_bar.open = tick.leg1_last_price;
            spread_bar.leg1_bar.high = tick.leg1_last_price;
            spread_bar.leg1_bar.low = tick.leg1_last_price;
            spread_bar.leg1_bar.close = tick.leg1_last_price;
            spread_bar.leg1_bar.volume = tick.leg1_volume;
            spread_bar.leg1_bar.turnover = tick.leg1_money;
            spread_bar.leg1_bar.open_interest = tick.leg1_open_interest;
            spread_bar.leg2_bar.code = code_detail->second_leg_code;
            spread_bar.leg2_bar.exchange = InstrumentTradeConfig::GetExchange(tick.leg2_code);
            spread_bar.leg2_bar.open = tick.leg2_last_price;
            spread_bar.leg2_bar.high = tick.leg2_last_price;
            spread_bar.leg2_bar.low = tick.leg2_last_price;
            spread_bar.leg2_bar.close = tick.leg2_last_price;
            spread_bar.leg2_bar.volume = tick.leg2_volume;
            spread_bar.leg2_bar.turnover = tick.leg2_money;
            spread_bar.leg2_bar.open_interest = tick.leg2_open_interest;
        }else{
            spread_bar.high = std::max(spread_bar.high, tick.last_price);
            spread_bar.low = std::min(spread_bar.low, tick.last_price);
            spread_bar.close = tick.last_price;
            spread_bar.leg1_bar.high = std::max(spread_bar.leg1_bar.high, tick.leg1_last_price);
            spread_bar.leg1_bar.low = std::min(spread_bar.leg1_bar.low, tick.leg1_last_price);
            spread_bar.leg1_bar.close = tick.leg1_last_price;
            spread_bar.leg2_bar.high =  std::max(spread_bar.leg2_bar.high, tick.leg2_last_price);
            spread_bar.leg2_bar.low = std::min(spread_bar.leg2_bar.low, tick.leg2_last_price);
            spread_bar.leg2_bar.close = tick.leg2_last_price;
            spread_bar.volume += tick.Volume;
            spread_bar.leg1_bar.volume += tick.leg1_volume;
            spread_bar.leg2_bar.volume += tick.leg2_volume;
            spread_bar.leg1_bar.turnover += tick.leg1_money;
            spread_bar.leg2_bar.turnover += tick.leg2_money;
            spread_bar.leg1_bar.open_interest += tick.leg1_open_interest;
            spread_bar.leg2_bar.open_interest += tick.leg2_open_interest;
        }
    }
    auto bson_list = m_bar_composite.on_one_minute_bar(spread_bar, code_detail->first_leg_code);
    dump_spreed_bar(bson_list);
}
void SpreadMinBar::dump_spreed_bar(std::vector<bsoncxx::document::value> &spreed_bar_detail_list) {
    if (spreed_bar_detail_list.empty())
        return;
    MongoSync::get()->insertManySync(SpreadMinBar_DB, spreed_bar_detail_list);
}
void SpreadMinBar::dump_spreed_tick() {
/*    for (auto &[cycle, minute_bar_map]: minute_bar_cache) {
        for (auto &[minute, minute_bar]: minute_bar_map) {
            auto day_end_time = InstrumentTradeConfig::GetEndTime(minute_bar.code);
            if (!minute_bar.begin_minute.empty() && !minute_bar.end_minute.empty()) {
                auto mis_bar_list = process_last_bar(minute_bar);
                m_bar_data_list.splice(m_bar_data_list.end(), mis_bar_list);
                m_bar_data_list.push_back(minute_bar);
                auto tick_it = code_to_speed_tick_map.find(minute_bar.code);
                if (tick_it == code_to_speed_tick_map.end()) continue;
                dump_to_db_batch(tick_it->second);
            }
        }
    }*/
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection("spreed_tick");
    if (spreed_tick_detail_list.empty())
        return;
    collection.insert_many(spreed_tick_detail_list);
    spreed_tick_detail_list.clear();
}
void SpreadMinBar::store_spreed_tick(const spreed_tick_with_leg &spreed_detail) {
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
            << "spreed_last_price" << spreed_detail.last_price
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
            << "leg2_last_price" << spreed_detail.leg2_last_price
            << bsoncxx::builder::stream::finalize;
    spreed_tick_detail_list.push_back(insert_data);
    if (spreed_tick_detail_list.size() > 5000) {
        dump_spreed_tick();
        spreed_tick_detail_list.clear();
    }
}
void SpreadMinBar::build_speed_detail_info() {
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

void SpreadMinBar::Init() {
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    if (config.contains("spreed_time_hold_size")) {
        cycle_list.clear();
        for (auto &window: config["spreed_time_hold_size"]) {
            auto cycle = window.get<int>();
            cycle_list.push_back(cycle);
        }
    }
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

typedef tick_module_contain<SpreadMinBar> SpreadMinBar_contain;

REGISTER(SpreadMinBar_contain)
