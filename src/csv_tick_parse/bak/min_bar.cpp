//
// Created by xyd on 2024/6/12.
//

#include "min_bar.h"
#include "csv_tick_parse/module/register.h"
#include "utils/InstrumentTradeConfig.h"
#include "ThostFtdcUserApiStruct.h"
#include "csv_tick_parse/common/global_content.h"
#include "utils/local_string.h"
#include "utils/run_timer.h"
#include "tick_parse/zmq_conn/zmq_adaptor.h"
#include "utils/mongo_tool.h"
#include "common_header.h"
#include "spdlog/spdlog.h"
#include "common/tick_struct.h"
#include "mongo_header.h"
#include "common/TradeDate.h"

#define TICK_SCHEME "share_db"
#define TICK_COLLECTION "min_bar_new"
#define DAY_BAR_COLLECTION "day_bar"
static std::shared_ptr<list<min_tick_detail>> static_db_date_list = nullptr;

nlohmann::json min_tick_detail::to_json() {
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

static double Round(double dVal, short iPlaces) {
    double dRetval;
    double dMod = 0.0000001;
    if (dVal < 0.0) dMod = -0.0000001;
    dRetval = dVal;
    dRetval += (5.0 / pow(10.0, iPlaces + 1.0));
    dRetval *= pow(10.0, iPlaces);
    dRetval = floor(dRetval + dMod);
    dRetval /= pow(10.0, iPlaces);
    return (dRetval);
}

void MinBar::load_the_last_minute_bar() {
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

void MinBar::struct_minute_kline() {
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
                minute_kline_array[code] = std::list<min_tick_detail>();
            }
            auto &temp_map = minute_kline_array[code];
            min_tick_detail detail;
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
                minute_kline_map[list_code] = std::unordered_map<std::string, min_tick_detail *>();
            }
            auto &temp_kline_node = minute_kline_map[list_code];
//                SPDLOG_INFO("set the time:{} size:{}", kline_node.cur_minute, temp_kline_node.size());
            temp_kline_node[kline_node.cur_minute] = &kline_node;
        }
    }
    SPDLOG_INFO("struct minute_kline_array END");
}

void MinBar::Init() {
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
    load_the_last_domain_code();
    ENTER_FUNCTION_INFO;
}

void
MinBar::fillTick(min_tick_detail *detail,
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
    detail->range.fit(pDepthMarketData.code, pDepthMarketData.money, pDepthMarketData.volume, pDepthMarketData.open_interest,
                      pDepthMarketData.ask_price,
                      pDepthMarketData.bid_price, pDepthMarketData.update_time);
    EXIT_FUNCTION;
}

void
MinBar::UpdateTickForReplace(min_tick_detail *detail,
                                      const tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
    detail->open = pDepthMarketData.last_price;
    detail->close = pDepthMarketData.last_price;
    detail->low = pDepthMarketData.last_price;
    detail->high = pDepthMarketData.last_price;
    detail->begin_volume = detail->last_volume;
    detail->open_interest = pDepthMarketData.open_interest;
    detail->begin_money = detail->last_money;
    if(pDepthMarketData.ask_price > detail->last_ask_price && pDepthMarketData.bid_price > detail->last_bid_price){
        detail->up_count++;
    }else if (pDepthMarketData.ask_price < detail->last_ask_price && pDepthMarketData.bid_price < detail->last_bid_price){
        detail->down_count++;
    }
    detail->last_ask_price = pDepthMarketData.ask_price;
    detail->last_bid_price = pDepthMarketData.bid_price;
    EXIT_FUNCTION;
}

void
MinBar::UpdateTick(min_tick_detail *detail, const tick_detail_info &pDepthMarketData) {
    auto last_price = pDepthMarketData.last_price;
    detail->low = last_price > detail->low ? detail->low : last_price;
    detail->high = last_price > detail->high ? last_price : detail->high;
    detail->open_interest = pDepthMarketData.open_interest;
    detail->close = last_price;
    detail->last_volume = pDepthMarketData.volume;
    detail->last_money = pDepthMarketData.money;
    if(pDepthMarketData.ask_price > detail->last_ask_price && pDepthMarketData.bid_price > detail->last_bid_price){
        detail->up_count++;
    }else if (pDepthMarketData.ask_price < detail->last_ask_price && pDepthMarketData.bid_price < detail->last_bid_price){
        detail->down_count++;
    }
    detail->last_ask_price = pDepthMarketData.ask_price;
    detail->last_bid_price = pDepthMarketData.bid_price;
    detail->range.fit(pDepthMarketData.code, pDepthMarketData.money, pDepthMarketData.volume, pDepthMarketData.open_interest,
                      pDepthMarketData.ask_price,
                      pDepthMarketData.bid_price, pDepthMarketData.update_time);
}

string MinBar::get_minute_str(const string &tick_minute) {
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

void MinBar::fill_the_last_bar(min_tick_detail &tick_info) {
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

void MinBar::dump_kline_to_db() {
    minute_kline_map.clear();
    for (auto &kline_list:minute_kline_array) {
        auto begin_it = kline_list.second.begin();
        if (begin_it->code.empty()) {
            begin_it->code = kline_list.first;
            fill_the_last_bar(*begin_it);
        }
    }
    min_tick_detail last_bar_detail;
    last_bar_detail.code = "";
    for (auto &kline_list:minute_kline_array) {
        auto begin_it = kline_list.second.begin();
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
                calc_new_field(kline);
                dump_to_db(kline);
            }
            last_bar_detail = kline;
        }
    }
}
void MinBar::calc_new_field(min_tick_detail &detail) {
    auto result = detail.range.get_and_reset_delta();
    detail._lift_volume = std::get<0>(result);
    detail._hit_volume = std::get<1>(result);
    detail._lift_OI_volume = std::get<2>(result);
    detail._hit_OI_volume = std::get<3>(result);
    detail._lift_open_OI = std::get<4>(result);
    detail._lift_close_OI = std::get<5>(result);
    detail._hit_open_OI = std::get<6>(result);
    detail._hit_close_OI = std::get<7>(result);
};
void MinBar::on_tick(tick_detail_info &pDepthMarketData) {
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
void MinBar::load_the_last_domain_code() {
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
        for (auto symbol_info: symbol_array.value) {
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
        }
    }
    SPDLOG_INFO("load domain_code size:{}", domain_code_set.size());
    EXIT_FUNCTION_INFO;
}
void MinBar::dump_to_db_batch() {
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
            int is_domain = domain_code_set.count(detail.code) == 1 ? 1 : 0;
            auto insert_data = builder
                    << "trade_date" << detail.day
                    << "time" << bar_time
                    << "date" << stoi(detail.date_time.substr(0, 8))
                    << "code" << detail.code
                    << "open" << Round(detail.open, 2)
                    << "high" << Round(detail.high, 2)
                    << "low" << Round(detail.low, 2)
                    << "close" << Round(detail.close, 2)
                    << "volume" << volume
                    << "open_interest" << detail.open_interest
                    << "money" << money
                    << "is_domain" << is_domain
                    << "jq_code" << up_symbol
                    << "up_count" << detail.up_count
                    << "down_count" << detail.down_count
                    << "lift_volume" << detail._lift_volume
                    << "hit_volume" << detail._hit_volume
                    << "lift_OI_volume" << detail._lift_OI_volume
                    << "hit_OI_volume" << detail._hit_OI_volume
                    << "lift_open_OI" << detail._lift_open_OI
                    << "hit_open_OI" << detail._hit_open_OI
                    << "lift_close_OI" << detail._lift_close_OI
                    << "hit_close_OI" << detail._hit_close_OI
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

void MinBar::dump_to_db(min_tick_detail &detail) {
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
    EXIT_FUNCTION;
}

void MinBar::session_end(const string &end_minute) {
    ENTER_FUNCTION_INFO;
    dump_kline_to_db();
    dump_to_db_batch();
    db_date_list.clear();
    EXIT_FUNCTION_INFO;

}

typedef tick_module_contain<MinBar> min_bar_contain;

REGISTER(min_bar_contain)
