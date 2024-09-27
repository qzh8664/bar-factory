//
// Created by admin、 on 2023/1/9.
//
#include "module/register.h"
#include "tick_common/global_content.h"
#include "utils/local_string.h"
#include <zmq_conn/zmq_adaptor.h>
#include "online_minute_bar_import.h"
#include "mongo_header.h"
#include "tick_common/TradeDate.h"
#include "tick_common/mong_sync.h"

#define TICK_SCHEME "share_db"
#define TICK_COLLECTION "fu_minbar"
#define DAY_BAR_COLLECTION "day_bar"

nlohmann::json minute_tick_detail::to_json() {
    nlohmann::json j;
    char *pEnd;
    j["code"] = code;
    j["trade_date"] = day;
    j["date"] = act_day;
    auto bar_time_str = local_string::_trimAll(cur_minute, ':');
    auto bar_time = std::strtol(bar_time_str.c_str(), &pEnd, 10);
    j["time"] = bar_time;
    j["open"] = open;
    j["close"] = close;
    j["high"] = high;
    j["low"] = low;
    j["open_interest"] = open_interest;
    j["volume"] = volume;
    j["exchange"] = exchange;
    auto ec_time = ec::Date(date_time, "%Y%m%d %H:%M:%S");
    std::chrono::milliseconds time_value = std::chrono::milliseconds
            (ec_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    j["datetime"] = time_value.count();
    return j;
}

static double Round(double dVal) {
    double dRetval;
    double dMod = 0.0000001;
    if (dVal < 0.0) dMod = -0.0000001;
    dRetval = dVal;
    dRetval += (5.0 / pow(10.0, 2 + 1.0));
    dRetval *= pow(10.0, 2);
    dRetval = floor(dRetval + dMod);
    dRetval /= pow(10.0, 2);
    return (dRetval);
}

void OnlineMinuteBarImport::load_the_last_minute_bar() {
    ENTER_FUNCTION_INFO;
    auto trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database(global_content::GetInstance().get_data_database())
            .collection(TICK_COLLECTION);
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
    /*auto results = collection.aggregate(pipe, aggregate);
    for (auto &result: results) {
        LastBar last_bar;
        bsoncxx::document::element code_el = result["_id"];
        bsoncxx::document::element bar_el = result["last_bar"];
        auto code = code_el.get_string().value.to_string();
        const auto &document = bar_el.get_document().value;
        last_bar.trade_date = document["trade_date"].get_string().value.to_string();
        last_bar.close = MONGO_TOOL::getBsonDoubleValue(document["close"]);
        last_bar.open_interest = MONGO_TOOL::getBsonInt64Value(document["open_interest"]);
        auto time = MONGO_TOOL::getBsonInt64Value(document["time"]);
        last_bar.time = fmt::format("{0:02d}:{1:02d}:00", time / 10000, time % 10000 / 100);
        last_bar_map.emplace(code, last_bar);
    }*/
    auto last_trade_date = TradeDate::getLastTradeDate().format("%Y-%m-%d");
    auto cond_data = bsoncxx::builder::stream::document{}
            << "trade_date" << last_trade_date
            << finalize;
    auto collection_bar = conn->database(TICK_SCHEME)
            .collection(DAY_BAR_COLLECTION);
    auto result_list = collection_bar.find(cond_data.view());
    for (auto &result: result_list) {
        auto code = result["code"].get_string().value.to_string();
        if (code.size() != 5 && code.size() != 6) continue;
        auto it = last_bar_map.find(code);
        if (it != last_bar_map.end()) continue;
        LastBar last_bar;
        last_bar.time = InstrumentTradeConfig::GetBeginTime(code);
        if (last_bar.time.empty()) continue;
        last_bar.open_interest = MONGO_TOOL::getBsonInt64Value(result["openint"]);
        last_bar.close = MONGO_TOOL::getBsonDoubleValue(result["settle"]);
        last_bar_map.emplace(code, last_bar);
    }
    SPDLOG_INFO("load last_minute_bar size:{}", last_bar_map.size());
    EXIT_FUNCTION_INFO;
}

void OnlineMinuteBarImport::struct_minute_kline() {
    SPDLOG_INFO("struct struct_minute_kline BEGIN last_bar_map size:{}",last_bar_map.size());
    for (auto &it: last_bar_map) {
        auto code = it.first;
        auto begin_time = InstrumentTradeConfig::GetBeginTime(code);
        auto end_time = InstrumentTradeConfig::GetEndTime(code);
        auto kline_time_list = InstrumentTradeConfig::get_dur_trade_minute_str
                (code, begin_time.substr(0, 5), end_time.substr(0, 5));
        SPDLOG_INFO("struct struct_minute_kline code:{} time_size:{}",code, kline_time_list.size());
        for (auto &time: kline_time_list) {
            if (time.substr(0, 5) == begin_time.substr(0, 5)) {
                continue;
            }
            SPDLOG_INFO("struct struct_minute_kline code:{} time:{}",code, time);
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

void OnlineMinuteBarImport::Init() {
    load_the_last_minute_bar();
    struct_minute_kline();
    if (tick_map.empty()) {
        tick_map.reserve(1000);
    }
    auto &config = global_content::GetInstance().get_config();
    ///每分钟的第三秒执行一次判断任务
    if (!reload_flag) {
        global_content::GetInstance().AddTimer("10 * * * * * *",
                                               [this] { this->minute_end(); });
        reload_flag = true;
    }

    m_batch_size = 10;
    if (config.contains("batch_size")) {
        m_batch_size = config["batch_size"].get<int>();
    }
}

void
OnlineMinuteBarImport::fillTick(minute_tick_detail &detail,
                                const tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
    auto cur_minute_time = string(pDepthMarketData.update_time).substr(0, 5);
    detail.code = pDepthMarketData.code;
    char temp_day[20];
    snprintf(temp_day, sizeof(temp_day), "%s-%s-%s",
             pDepthMarketData.trade_day.substr(0, 4).c_str(),
             pDepthMarketData.trade_day.substr(4, 2).c_str(),
             pDepthMarketData.trade_day.substr(6, 2).c_str());
    detail.day = temp_day;
    detail.money = pDepthMarketData.money;
    detail.exchange = InstrumentTradeConfig::GetExchange(pDepthMarketData.code);
    detail.open = pDepthMarketData.last_price;
    detail.close = pDepthMarketData.last_price;
    detail.high = pDepthMarketData.last_price;
    detail.low = pDepthMarketData.last_price;
    detail.begin_volume = pDepthMarketData.volume;
    detail.open_interest = pDepthMarketData.open_interest;
    detail.begin_money = pDepthMarketData.money;
    detail.last_volume = pDepthMarketData.volume;
    detail.last_money = pDepthMarketData.money;
    detail.cur_minute = cur_minute_time;
    EXIT_FUNCTION;
}

void
OnlineMinuteBarImport::UpdateTickForReplace(minute_tick_detail &detail,
                                            const tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
    detail.open = pDepthMarketData.last_price;
    detail.close = pDepthMarketData.last_price;
    detail.low = pDepthMarketData.last_price;
    detail.high = pDepthMarketData.last_price;
    detail.begin_volume = detail.last_volume;
    detail.open_interest = pDepthMarketData.open_interest;
    detail.begin_money = detail.last_money;
    EXIT_FUNCTION;
}

void
OnlineMinuteBarImport::UpdateTick(minute_tick_detail &detail, const tick_detail_info &pDepthMarketData) {
    auto last_price = pDepthMarketData.last_price;
    detail.low = last_price > detail.low ? detail.low : last_price;
    detail.high = last_price > detail.high ? last_price : detail.high;
    detail.open_interest = pDepthMarketData.open_interest;
    detail.close = last_price;
    detail.last_volume = pDepthMarketData.volume;
    detail.last_money = pDepthMarketData.money;
}

string OnlineMinuteBarImport::get_minute_str(const string &tick_minute) {
    if (tick_minute > "20:00:00") {
        return fmt::format("{} {}",
                           TradeDate::getLastTradeDate().format("%Y%m%d"), tick_minute);
    } else if (tick_minute < "05:00:00") {
        return fmt::format("{} {}", TradeDate::GetMonringDay(), tick_minute);
    } else {
        return fmt::format("{} {}",
                           TradeDate::getTradeDate().format("%Y%m%d"), tick_minute);
    }
}

void OnlineMinuteBarImport::process_last_tick(minute_tick_detail &detail, const tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
    auto tick_minute = string(pDepthMarketData.update_time).substr(0, 5);
    if (detail.cur_minute.substr(0, 5) != tick_minute) {
        SPDLOG_DEBUG("enter the minute the code:{} for minute:{}", detail.code, tick_minute);
        auto it = minute_time_set.find(detail.code);
        if (it == minute_time_set.end()) {
            SPDLOG_ERROR("can't fond the code:{} in minute_time_set", detail.code);
            return;
        } else {
            if (it->second.count(tick_minute) == 0) {
                detail.cur_minute = fmt::format("{}:00", tick_minute);
                detail.date_time = get_minute_str(detail.cur_minute);
                detail.money = pDepthMarketData.money;
                detail.open_interest = pDepthMarketData.open_interest;
                UpdateTickForReplace(detail, pDepthMarketData);
                SPDLOG_ERROR("can't fond the code:{} for minute:{}", detail.code, tick_minute);
                return;
            }
        }
        detail.cur_minute = fmt::format("{}:00", tick_minute);
        detail.date_time = get_minute_str(detail.cur_minute);
        detail.act_day = detail.date_time.substr(0, 8);
        detail.volume = detail.last_volume - detail.begin_volume;
        detail.money = pDepthMarketData.money;
        detail.open_interest = pDepthMarketData.open_interest;
        PublisherContain::GetInstance().publish("on_minute_bar", detail.to_json());
        dump_to_db(detail);
        UpdateTickForReplace(detail, pDepthMarketData);
    } else {
        UpdateTick(detail, pDepthMarketData);
    }

    EXIT_FUNCTION;
}

void OnlineMinuteBarImport::on_tick(tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(m_lock);
    if (pDepthMarketData.update_time == "08:59:00")
        pDepthMarketData.update_time = "09:00:00";
    else if (pDepthMarketData.update_time == "20:59:00")
        pDepthMarketData.update_time = "21:00:00";
    auto minte_time = ec::Date(fmt::format("{} {}",
                                           pDepthMarketData.action_day, pDepthMarketData.update_time),
                               "%Y%m%d %H:%M:%S");
    auto is_trade_time = InstrumentTradeConfig::iSTradeTime(pDepthMarketData.code, minte_time);
    if (!is_trade_time)return;
    auto it = tick_map.find(pDepthMarketData.code);
    if (it == tick_map.end()) {
        minute_tick_detail detail;
        fillTick(detail, pDepthMarketData);
        tick_map[pDepthMarketData.code] = detail;
        return;
    } else {
        process_last_tick(it->second, pDepthMarketData);
    }
    EXIT_FUNCTION;
}


void OnlineMinuteBarImport::dump_to_db(const minute_tick_detail &detail) {
    ENTER_FUNCTION;
    auto builder = bsoncxx::builder::stream::document{};
    try {
        auto bar_time_str = local_string::_trimAll(detail.cur_minute, ':');
        char *pEnd;
        auto bar_time = std::strtol(bar_time_str.c_str(), &pEnd, 10);
        if (bar_time == 85900)
            return;
        auto date_time = ec::Date(detail.date_time, "%Y%m%d %H:%M:%S");
        std::chrono::milliseconds time_value = std::chrono::milliseconds
                (date_time.stamp() * 1000l
                 + 8 * 60 * 60 * 1000l);
        auto volume = detail.last_volume - detail.begin_volume;
        auto money = detail.last_money - detail.begin_money;
        if (TradeDate::getTradeDate().year() < 2020) {
            volume = volume / 2;
            money = money / 2;
        }
        auto up_symbol = common::get_brief_code(detail.code);
        transform(up_symbol.begin(), up_symbol.end(), up_symbol.begin(), ::toupper);
        auto insert_data = builder
                << "trade_date" << detail.day
                << "time" << int(bar_time)
                << "date" << stoi(detail.date_time.substr(0, 8))
                << "code" << detail.code
                << "jq_code" << up_symbol
                << "open" << Round(detail.open)
                << "high" << Round(detail.high)
                << "low" << Round(detail.low)
                << "close" << Round(detail.close)
                << "volume" << volume
                << "open_interest" << detail.open_interest
                << "money" << money
                << "datetime" << bsoncxx::types::b_date(time_value)
                << bsoncxx::builder::stream::finalize;
        MongoSync::get()->insertOneSync(TICK_COLLECTION, std::move(insert_data));
    } catch (exception &e) {
        SPDLOG_ERROR("dump_to_db_batch error errmsg:{}", e.what());
    } catch (...) {
        SPDLOG_ERROR("dump_to_db_batch error");
    }
    EXIT_FUNCTION;
}


void OnlineMinuteBarImport::session_end(const string &end_minute) {
    ENTER_FUNCTION;
    if (TradeDate::isHolidays()) return;
    for (auto &tick: tick_map) {
        if (!InstrumentTradeConfig::IsSessionEndTime(tick.second.code, end_minute)) {
            continue;
        }
        tick_detail_info info;
        info.action_day = tick.second.act_day;
        info.trade_day = tick.second.day;
        info.volume = tick.second.last_volume;
        info.update_time = end_minute;
        info.code = tick.second.code;
        info.money = tick.second.money;
        info.last_price = tick.second.close;
        info.exchange = tick.second.exchange;
        info.settle_price = 0;
        info.open_interest = tick.second.open_interest;
        on_tick(info);
    }
}

void OnlineMinuteBarImport::minute_end() {
    ENTER_FUNCTION;
    if (TradeDate::isHolidays()) return;
    auto now = ec::Date();
    auto check_minute_time = now.format("%H:%M");
    auto trade_date = TradeDate::getTradeDate().format("%Y%m%d");
    auto str_minute_time = check_minute_time;
    str_minute_time.append(":00");
    std::unordered_map<std::string, minute_tick_detail> temp_tick_map = tick_map;
    for (auto &tick: temp_tick_map) {
        tick_detail_info info;
        if (tick.second.cur_minute.substr(0, 5) == check_minute_time) {
            continue;
        }
        if (!InstrumentTradeConfig::iSTradeTime(tick.second.code, now)) {
            continue;
        }
        SPDLOG_TRACE("porocess add tick for code:{}", tick.second.code);
        info.action_day = now.format("%Y%m%d");
        info.trade_day = trade_date;
        info.volume = tick.second.last_volume;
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

/*void trunc_minute_bar::process_minute_bar(const trunc_minute_tick_detail &minute_bar) {
    auto tail = minute_bar.code.substr(minute_bar.code.length() - 4, 4);
    if (tail == "8888" || tail == "9999" || minute_bar.begin_volume == 0) {
        return;
    }
    auto cur_date_time = ec::Date().format("%Y%m%d %H:%M:%S");
    for (auto cycle :cycle_list) {
        auto it = last_minute_bar_cache.find(cycle);
        if (it == last_minute_bar_cache.end()) {
            last_minute_bar_cache[cycle] = unordered_map<string, trunc_minute_tick_detail>();
            last_minute_bar_cache[cycle][minute_bar.code] = minute_bar;
            continue;
        }
        auto code_it = it->second.find(minute_bar.code);
        if (code_it == it->second.end()) {
            it->second[minute_bar.code] = minute_bar;
            continue;
        }
        try {
            auto &cycle_time_set = get_cycle_time_set(minute_bar.code, cycle);
            code_it->second.high = minute_bar.high > code_it->second.high ? minute_bar.high : code_it->second.high;
            code_it->second.low = minute_bar.low < code_it->second.low ? minute_bar.low : code_it->second.low;
            if (cycle_time_set.count(minute_bar.cur_minute) != 0) {
                code_it->second.close = minute_bar.close;
                code_it->second.open_interest = minute_bar.open_interest;
                code_it->second.date_time = minute_bar.date_time;
                code_it->second.last_volume = minute_bar.last_volume;
                code_it->second.window = cycle;
                ///数据库缓存
                m_bar_data_list.push_back(code_it->second);
                ///发送缓存
                cycle_minute_bar_data[cycle][code_it->second.code]
                        = code_it->second.to_json(m_trunc_minute_ahead_of_time_second);
                code_it->second = minute_bar;
                code_it->second.open = minute_bar.close;
                code_it->second.high = minute_bar.close;
                code_it->second.low = minute_bar.close;
                code_it->second.begin_volume = minute_bar.last_volume;
            }
        } catch (ctp_app::CtpError &e) {
            SPDLOG_ERROR("get_cycle_time_set error : err_info :{}", e.what());
            continue;
        }
    }
}*/
typedef tick_module_contain<OnlineMinuteBarImport> minute_tick_contain;

REGISTER(minute_tick_contain)

