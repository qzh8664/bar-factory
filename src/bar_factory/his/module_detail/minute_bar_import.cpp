//
// Created by admin、 on 2023/1/9.
//
#include <module/register.h>
#include <utils/InstrumentTradeConfig.h>
#include <ThostFtdcUserApiStruct.h>
#include <tick_common/global_content.h>
#include <utils/local_string.h>
#include <utils/run_timer.h>
#include <utils/mongo_tool.h>
#include "minute_bar_import.h"
#include "common_header.h"
#include "spdlog/spdlog.h"
#include "tick_common/tick_struct.h"
#include "mongo_header.h"
#include "tick_common/TradeDate.h"

#define TICK_SCHEME "share_db"
#define TICK_COLLECTION "fu_minbar"
#define DAY_BAR_COLLECTION "day_bar"
static std::shared_ptr<list<minute_tick_detail>> static_db_date_list = nullptr;

nlohmann::json minute_tick_detail::to_json() {
    nlohmann::json j;
    j["code"] = code;
    j["trade_date"] = day;
    j["date"] = act_day;
    auto bar_time_str = local_string::_trimAll(cur_minute, ':');
    auto bar_time = std::atoi(bar_time_str.c_str());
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

void MinuteBarImport::load_the_last_minute_bar() {
    ENTER_FUNCTION_INFO;
    auto trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection(TICK_COLLECTION);
    auto builder = bsoncxx::builder::stream::document{};
    mongocxx::pipeline pipe{};
    auto match_doc = make_document(kvp("trade_date", trade_date));
    pipe.match(match_doc.view());

    auto sort_doc = make_document(kvp("datetime", -1));
    pipe.sort(sort_doc.view());

    auto first_doc = make_document(kvp("$first", "$$ROOT"));
    auto final_doc = make_document(kvp("_id", "$code"), kvp("last_bar", first_doc));
    pipe.group(final_doc.view());
    mongocxx::options::aggregate agg;
    agg.allow_disk_use(true);
    auto results = collection.aggregate(pipe, agg);
    for (auto &result : results) {
        LastBar last_bar;
        bsoncxx::document::element code_el = result["_id"];
        bsoncxx::document::element bar_el = result["last_bar"];
        auto code = code_el.get_string().value.to_string();
        const auto &document = bar_el.get_document().value;
        last_bar.trade_date = document["trade_date"].get_string().value.to_string();
        last_bar.close = MONGO_TOOL::getBsonDoubleValue(document["close"]);
        last_bar.open_interest = MONGO_TOOL::getBsonInt64Value(document["open_interest"]);
        last_bar.money = MONGO_TOOL::getBsonInt64Value(document["money"]);
        auto time = MONGO_TOOL::getBsonInt64Value(document["time"]);
        last_bar.time = fmt::format("{0:02d}:{1:02d}:00", time / 10000, time % 10000 / 100);
        last_bar_map.emplace(code, last_bar);
    }
    SPDLOG_INFO("load last_minute_bar 1 size:{}", last_bar_map.size());
    auto last_trade_date = TradeDate::getLastTradeDate().format("%Y-%m-%d");
    auto cond_data = bsoncxx::builder::stream::document{}
            << "trade_date" << last_trade_date
            << finalize;
    auto collection_bar = conn->database(TICK_SCHEME)
            .collection(DAY_BAR_COLLECTION);
    auto result_list = collection_bar.find(cond_data.view());
    for (auto &result:result_list) {
        auto code = result["code"].get_string().value.to_string();
        if (code.size() != 5 && code.size() != 6) continue;
        auto it = last_bar_map.find(code);
        if (it != last_bar_map.end()) continue;
        LastBar last_bar;
        last_bar.time = InstrumentTradeConfig::GetBeginTime(code);
        if (last_bar.time.empty()) continue;
        last_bar.open_interest = MONGO_TOOL::getBsonInt64Value(result["openint"]);
        last_bar.close = MONGO_TOOL::getBsonDoubleValue(result["settle"]);
        last_bar.money = MONGO_TOOL::getBsonDoubleValue(result["turnover"]);
        last_bar_map.emplace(code, last_bar);
    }
    SPDLOG_INFO("load last_minute_bar 2 size:{}", last_bar_map.size());
    EXIT_FUNCTION_INFO;
}

void MinuteBarImport::struct_minute_kline() {
    SPDLOG_INFO("struct minute_kline_array BEGIN");
    for (auto &it:last_bar_map) {
        auto code = it.first;
        auto begin_time = InstrumentTradeConfig::GetBeginTime(code);
        auto end_time = InstrumentTradeConfig::GetEndTime(code);
        auto kline_time_list = InstrumentTradeConfig::get_dur_trade_minute_str
                (code, begin_time.substr(0, 5), end_time.substr(0, 5));
        for (auto &time : kline_time_list) {
            if (time == begin_time) continue;
            auto kline_it = minute_kline_array.find(code);
            if (kline_it == minute_kline_array.end()) {
                minute_kline_array[code] = std::list<minute_tick_detail>();
            }
            auto &temp_map = minute_kline_array[code];
            minute_tick_detail detail;
            detail.code = "";
            detail.cur_minute = time;
            temp_map.push_back(detail);
        }
    }
    SPDLOG_INFO("struct minute_kline_array BEGIN");
    for (auto &kline : minute_kline_array) {
        auto list_code = kline.first;
        for (auto &kline_node :kline.second) {
            auto map_it = minute_kline_map.find(list_code);
            if (map_it == minute_kline_map.end()) {
                minute_kline_map[list_code] = std::unordered_map<std::string, minute_tick_detail *>();
            }
            auto &temp_kline_node = minute_kline_map[list_code];
//                SPDLOG_INFO("set the time:{} size:{}", kline_node.cur_minute, temp_kline_node.size());
            temp_kline_node[kline_node.cur_minute] = &kline_node;
        }
    }
    SPDLOG_INFO("struct minute_kline_array END");
}

void MinuteBarImport::Init() {
    ENTER_FUNCTION_INFO;
    if (last_tick_time != nullptr) {
        delete last_tick_time;
        last_tick_time = nullptr;
    }
    if (tick_map.empty()) {
        tick_map.reserve(1000);
    }
    auto &config = global_content::GetInstance().get_config();

    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection(TICK_COLLECTION);
    auto builder = bsoncxx::builder::stream::document{};
    auto delete_conf = builder
            << "trade_date" << TradeDate::getTradeDate().format("%Y-%m-%d")
            << bsoncxx::builder::stream::finalize;
    collection.delete_many(delete_conf.view());
    load_the_last_minute_bar();
    struct_minute_kline();
    m_batch_size = 10;
    if (config.contains("batch_size")) {
        m_batch_size = config["batch_size"].get<int>();
    }
    ENTER_FUNCTION_INFO;
}

void
MinuteBarImport::fillTick(minute_tick_detail *detail,
                          const tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
    auto cur_minute_time = string(pDepthMarketData.update_time).substr(0, 5);
    detail->code = pDepthMarketData.code;
    char temp_day[20];
    snprintf(temp_day, sizeof(temp_day), "%s-%s-%s",
             pDepthMarketData.trade_day.substr(0, 4).c_str(),
             pDepthMarketData.trade_day.substr(4, 2).c_str(),
             pDepthMarketData.trade_day.substr(6, 2).c_str());
    detail->day = temp_day;
    detail->money = pDepthMarketData.money;
    detail->exchange = InstrumentTradeConfig::GetExchange(pDepthMarketData.code);
    detail->open = pDepthMarketData.last_price;
    detail->close = pDepthMarketData.last_price;
    detail->high = pDepthMarketData.last_price;
    detail->low = pDepthMarketData.last_price;
    if (detail->cur_minute == InstrumentTradeConfig::GetBeginTime(detail->code)) {
        detail->begin_volume = 0;
    } else {
        detail->begin_volume = pDepthMarketData.volume;
    }
    detail->open_interest = pDepthMarketData.open_interest;
    detail->begin_money = pDepthMarketData.money;
    detail->last_volume = pDepthMarketData.volume;
    detail->last_money = pDepthMarketData.money;
//    detail.cur_minute = cur_minute_time;
    EXIT_FUNCTION;
}

void
MinuteBarImport::UpdateTickForReplace(minute_tick_detail *detail,
                                      const tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
    detail->open = pDepthMarketData.last_price;
    detail->close = pDepthMarketData.last_price;
    detail->low = pDepthMarketData.last_price;
    detail->high = pDepthMarketData.last_price;
    detail->begin_volume = detail->last_volume;
    detail->open_interest = pDepthMarketData.open_interest;
    detail->begin_money = detail->last_money;
    EXIT_FUNCTION;
}

void
MinuteBarImport::UpdateTick(minute_tick_detail *detail, const tick_detail_info &pDepthMarketData) {
    auto last_price = pDepthMarketData.last_price;
    detail->low = last_price > detail->low ? detail->low : last_price;
    detail->high = last_price > detail->high ? last_price : detail->high;
    detail->open_interest = pDepthMarketData.open_interest;
    detail->close = last_price;
    detail->last_volume = pDepthMarketData.volume;
    detail->last_money = pDepthMarketData.money;
}

string MinuteBarImport::get_minute_str(const string &tick_minute) {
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

void MinuteBarImport::fill_the_last_bar(minute_tick_detail &tick_info) {
    auto it = last_bar_map.find(tick_info.code);
    if (it == last_bar_map.end()) return;
    auto &last_bar_info = it->second;
    tick_info.day = TradeDate::getTradeDate().format("%Y-%m-%d");
    tick_info.open = last_bar_info.close;
    tick_info.close = last_bar_info.close;
    tick_info.open_interest = last_bar_info.open_interest;
    tick_info.money = last_bar_info.money;
    tick_info.high = last_bar_info.close;
    tick_info.low = last_bar_info.close;
    tick_info.exchange = InstrumentTradeConfig::GetExchange(tick_info.code);
//    tick_info.cur_minute = InstrumentTradeConfig::GetBeginTime(tick_info.code);
    tick_info.date_time = get_minute_str(tick_info.cur_minute);
    tick_info.act_day = tick_info.date_time.substr(0, 8);
    tick_info.money = last_bar_info.money;
    tick_info.volume = 0;
}

void MinuteBarImport::dump_kline_to_db() {
    minute_kline_map.clear();
    for (auto &kline_list:minute_kline_array) {
        auto begin_it = kline_list.second.begin();
        if (begin_it->code.empty()) {
            begin_it->code = kline_list.first;
            fill_the_last_bar(*begin_it);
        }
    }
    minute_tick_detail last_bar_detail;
    last_bar_detail.code = "";
    for (auto &kline_list:minute_kline_array) {
        for (auto &kline:kline_list.second) {
            if (kline.code.empty()) {
                auto tick_time = kline.cur_minute;
                kline = last_bar_detail;
                kline.open = last_bar_detail.close;
                kline.high = last_bar_detail.close;
                kline.low = last_bar_detail.close;
                kline.volume = 0;
                kline.begin_volume = last_bar_detail.last_volume;
                kline.last_volume = last_bar_detail.last_volume;
                kline.begin_money = last_bar_detail.last_money;
                kline.last_money = last_bar_detail.last_money;
                kline.cur_minute = tick_time;
                dump_to_db(kline);
            } else {
                if (last_bar_detail.code == kline.code) {
                    kline.begin_volume = last_bar_detail.last_volume;
                }
                dump_to_db(kline);
            }
            last_bar_detail = kline;
        }
    }
}

void MinuteBarImport::on_tick(tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(m_lock);
    if (pDepthMarketData.update_time == "08:59:00")
        pDepthMarketData.update_time = "09:00:01";
    else if (pDepthMarketData.update_time == "20:59:00")
        pDepthMarketData.update_time = "21:00:01";
    auto it = minute_kline_map.find(pDepthMarketData.code);
    if (it != minute_kline_map.end()) {
        auto tick_time = ec::Date(fmt::format("2022-01-01 {}", pDepthMarketData.update_time));
        tick_time.add(1, ec::Duration::Minute);
        auto str_tick_time = tick_time.format("%H:%M");
        str_tick_time.append(":00");
        auto minute_bar_it = it->second.find(str_tick_time);
        if (minute_bar_it != it->second.end()) {
            if (minute_bar_it->second->code.empty()) {
                fillTick(minute_bar_it->second, pDepthMarketData);
            } else {
                UpdateTick(minute_bar_it->second, pDepthMarketData);
            }
        } else {
            SPDLOG_ERROR("can't find the time:{}", str_tick_time);
        }
        return;
    } else {
//        SPDLOG_ERROR("can't find the code:{}",pDepthMarketData.code);
    }
    EXIT_FUNCTION;
}

void MinuteBarImport::dump_to_db_batch() {
    ENTER_FUNCTION_INFO;
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection(TICK_COLLECTION);
    auto builder = bsoncxx::builder::stream::document{};
    std::list<bsoncxx::document::value> detail_array;
    try {
        for (auto &detail :db_date_list) {
            detail.date_time = get_minute_str(detail.cur_minute);
            auto bar_time_str = local_string::_trimAll(detail.cur_minute, ':');
            auto bar_time = std::atoi(bar_time_str.c_str());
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
            transform(up_symbol.begin(),up_symbol.end(),up_symbol.begin(),::toupper);
            auto update_data_builder = bsoncxx::builder::stream::document{};
            auto insert_data = builder
                    << "trade_date" << detail.day
                    << "time" << bar_time
                    << "date" << stoi(detail.date_time.substr(0, 8))
                    << "code" << detail.code
                    << "open" <<  local_string::Round(detail.open)
                    << "high" <<  local_string::Round(detail.high)
                    << "low" <<  local_string::Round(detail.low)
                    << "close" <<  local_string::Round(detail.close)
                    << "volume" << volume
                    << "open_interest" << detail.open_interest
                    << "money" << money
                    << "jq_code" << up_symbol
                    << "datetime" << bsoncxx::types::b_date(time_value)
                    << bsoncxx::builder::stream::finalize;
            detail_array.push_back(insert_data);
        }
        collection.insert_many(detail_array);
    } catch (exception &e) {
        SPDLOG_ERROR("dump_to_db_batch error errmsg:{}", e.what());
    } catch (...) {
        SPDLOG_ERROR("dump_to_db_batch error");
    }
    EXIT_FUNCTION_INFO;
}

void MinuteBarImport::dump_to_db(minute_tick_detail &detail) {
    ENTER_FUNCTION;
    if (TradeDate::IsFirstDay()) {
        if (detail.cur_minute > "20:00:00" || detail.cur_minute < "08:00:00") {
            return;
        }
    }
    db_date_list.push_back(detail);
    if(db_date_list.size() > 5000){
        dump_to_db_batch();
        db_date_list.clear();
    }
    /*auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection(TICK_COLLECTION);
    auto builder = bsoncxx::builder::stream::document{};
    std::list<bsoncxx::document::value> detail_array;
    try {
        detail.date_time = get_minute_str(detail.cur_minute);
        auto bar_time_str = local_string::_trimAll(detail.cur_minute, ':');
        auto bar_time = std::atoi(bar_time_str.c_str());
        if (bar_time == 85900)
            return;
        auto date_time = ec::Date(detail.date_time, "%Y%m%d %H:%M:%S");
        std::chrono::milliseconds time_value = std::chrono::milliseconds
                (date_time.stamp() * 1000l
                 + 8 * 60 * 60 * 1000l);
        auto volume = detail.last_volume - detail.begin_volume;
        if (TradeDate::getTradeDate().year() < 2020) {
            volume = volume / 2;
        }
        auto update_data_builder = bsoncxx::builder::stream::document{};
        auto insert_data = builder
                << "trade_date" << detail.day
                << "time" << bar_time
                << "date" << stoi(detail.date_time.substr(0, 8))
                << "code" << detail.code
                << "jq_code" << detail.code
                << "open" << Round(detail.open, 2)
                << "high" << Round(detail.high, 2)
                << "low" << Round(detail.low, 2)
                << "close" << Round(detail.close, 2)
                << "volume" << volume
                << "open_interest" << detail.open_interest
                << "money" << detail.money
                << "symbol" << common::get_brief_code(detail.code)
                << "datetime" << bsoncxx::types::b_date(time_value)
                << bsoncxx::builder::stream::finalize;
        collection.insert_one(insert_data.view());
    } catch (exception &e) {
        SPDLOG_ERROR("dump_to_db_batch error errmsg:{}", e.what());
    } catch (...) {
        SPDLOG_ERROR("dump_to_db_batch error");
    }*/
    EXIT_FUNCTION;
}

void MinuteBarImport::session_end(const string &end_minute) {
    ENTER_FUNCTION_INFO;
    dump_kline_to_db();
    dump_to_db_batch();
    db_date_list.clear();
    EXIT_FUNCTION_INFO;

}

typedef tick_module_contain<MinuteBarImport> minute_tick_contain;

REGISTER(minute_tick_contain)

