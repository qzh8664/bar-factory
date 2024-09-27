//
// Created by admin、 on 2023/7/27.
//

#include "range_bar.h"
#include <utils/date.h>
#include <utils/InstrumentTradeConfig.h>
#include <utils/local_string.h>
#include <tick_parse/module/register.h>
#include <tick_parse/common/TradeDate.h>
#include <tick_parse/zmq_conn/zmq_adaptor.h>

#include "common/global_content.h"
#include "mongo_header.h"

#define RANGE_BAR_DB "range_bar"
unordered_set<string> RangeBarParser::domain_code_set;

void RangeBarParser::Init() {
    ENTER_FUNCTION_INFO;
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    if (config.contains("volume_bar_hold_size")) {
        for (auto &window: config["volume_bar_hold_size"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            windows_cache_map[cycle] = RangeBarCache();
            auto &cache = windows_cache_map[cycle];
            cache.m_code_price_threshold.Init(cycle);
        }
    }
    m_batch_size = 10;
    if (config.contains("batch_size")) {
        m_batch_size = config["batch_size"].get<int>();
    }
    if (config.contains("pub_interval")) {
        m_publishCheck.set_publish_interval(config["pub_interval"].get<int>());
    } else {
        m_publishCheck.set_publish_interval(0);
    }
    load_the_last_domain_code();
    EXIT_FUNCTION_INFO;
}

void RangeBarParser::load_the_last_domain_code() {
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
            all_domain_code_set.insert(std_code);
        }
    }
    SPDLOG_INFO("load domain_code size:{}", domain_code_set.size());
    EXIT_FUNCTION_INFO;
}

void RangeBarParser::dump_to_db_batch(const shared_ptr<list<parse_detail>> detail_list) {
    ENTER_FUNCTION;
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(global_content::GetInstance().get_data_database())
            .collection(RANGE_BAR_DB);
    auto builder = bsoncxx::builder::stream::document{};
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    std::list<bsoncxx::document::value> detail_array;
    try {
        for (auto &detail: *detail_list) {
            auto update_data_builder = bsoncxx::builder::stream::document{};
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
                    << "volume" << detail.volume - detail.begin_volume
                    << "openint" << detail.open_interest - detail.begin_open_interest
                    << "turnover" << detail.money
                    << "window" << detail.window
                    << "symbol" << detail.symbol
                    << "is_domain" << detail.is_domain
                    << "dur_sec" << detail.dur_sec
                    << "lift_volume" << detail._lift_volume
                    << "hit_volume" << detail._hit_volume
                    << "lift_OI_volume" << detail._lift_OI_volume
                    << "hit_OI_volume" << detail._hit_OI_volume
                    << "lift_open_OI" << detail._lift_open_OI
                    << "lift_close_OI" << detail._lift_close_OI
                    << "hit_open_OI" << detail._hit_open_OI
                    << "hit_close_OI" << detail._hit_close_OI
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
    EXIT_FUNCTION;
}

void RangeBarParser::dump_to_db(parse_detail &detail) {
    ENTER_FUNCTION;
    if (parse_detail_db_cache == nullptr) {
        parse_detail_db_cache = std::make_shared<list<parse_detail>>();
    }

    detail.is_domain = domain_code_set.count(detail.code) == 1 ? 1 : 0;
    detail.symbol = local_string::get_brief_code(detail.code);
    transform(detail.symbol.begin(), detail.symbol.end(), detail.symbol.begin(), ::toupper);
    auto pub_msg = detail.to_json();
    pub_msg["tick_micro_stamp"] = m_tick_stamp_dur.count();
    PublisherContain::GetInstance().publish("on_volume_bar", pub_msg);
    SPDLOG_INFO("on_volume_bar :{}", pub_msg.dump());
    parse_detail_db_cache->push_back(detail);
    if (parse_detail_db_cache->size() > m_batch_size) {
        auto &db_thread = global_content::GetInstance().get_db_thread();
        db_thread.commit(RangeBarParser::dump_to_db_batch, parse_detail_db_cache);
        parse_detail_db_cache = nullptr;
    }
    EXIT_FUNCTION;
}

void RangeBarParser::trade_ahead_end(const string &end_minute) {
    ENTER_FUNCTION;
    EXIT_FUNCTION;
}

void RangeBarParser::update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail) {
    ENTER_FUNCTION;
    p_detail.low = detail.last_price > p_detail.low ? p_detail.low : detail.last_price;
    p_detail.high = detail.last_price > p_detail.high ? detail.last_price : p_detail.high;
    p_detail.close = detail.last_price;
    p_detail.volume = detail.volume;
    p_detail.money = detail.money;
    p_detail.open_interest = detail.open_interest;
    EXIT_FUNCTION;
}

void RangeBarParser::fill_detail(const tick_detail_info &detail, parse_detail &p_detail) {
    ENTER_FUNCTION;
    p_detail.code = detail.code;
    p_detail.trade_day = detail.trade_day;
    p_detail.begin_volume = detail.volume;
    if (detail.update_time == "20:59:00") {
        p_detail.begin_time = TradeDate::get_minute_str("21:00:00");
    } else if (detail.update_time == "08:59:00") {
        p_detail.begin_time = TradeDate::get_minute_str("09:00:00");
    } else if (detail.update_time == "09:29:00") {
        p_detail.begin_time = TradeDate::get_minute_str("09:30:00");
    } else {
        p_detail.begin_time = TradeDate::get_minute_str(detail.update_time);
    }
    p_detail.end_time = "";
    p_detail.low = detail.last_price;
    p_detail.high = detail.last_price;
    p_detail.volume = detail.volume;
    p_detail.open = detail.last_price;
    p_detail.exchange = detail.exchange;
    p_detail.begin_open_interest = detail.open_interest;
    p_detail.open_interest = detail.open_interest;
    EXIT_FUNCTION;
}


bool RangeBarParser::check_out_time(const tick_detail_info &detail) {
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

bool RangeBarParser::is_auction_tick(const tick_detail_info &detail) {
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

void RangeBarParser::session_end(const string &end_minute) {
    ENTER_FUNCTION;
    if (TradeDate::isHolidays()) return;
    for (auto &[window, windows_cache]: windows_cache_map) {
        for (auto it = windows_cache.tick_map.begin(); it != windows_cache.tick_map.end();) {
            if (!InstrumentTradeConfig::IsNightOrLastEndTime(it->second.parse.code, end_minute)) {
                it++;
                continue;
            }
            auto end_time = TradeDate::get_minute_str(end_minute);
            if (it->second.parse.end_time == end_time) {
                windows_cache.tick_map.erase(it++);
                continue;
            }
            it->second.parse.end_time = end_time;
            calc_new_field(it->second);
            dump_to_db(it->second.parse);
            windows_cache.tick_map.erase(it++);
        }
    }
    if (parse_detail_db_cache != nullptr) {
        auto &db_thread = global_content::GetInstance().get_db_thread();
        db_thread.commit(RangeBarParser::dump_to_db_batch, parse_detail_db_cache);
        parse_detail_db_cache = nullptr;
    }
}

void RangeBarParser::new_parse_detail(const tick_detail_info &detail, int window, RangeBarCache &cache) {
    code_detail p_detail;
    p_detail.parse.window = window;
    fill_detail(detail, p_detail.parse);
    p_detail.parse.is_domain = domain_code_set.count(detail.code) == 1 ? 1 : 0;
    p_detail.parse.symbol = local_string::get_brief_code(detail.code);
    transform(p_detail.parse.symbol.begin(), p_detail.parse.symbol.end(),
              p_detail.parse.symbol.begin(), ::toupper);
    p_detail.last_pub_time = ec::Date();
    p_detail.range.reset_delta();
    volume_range_on_tick(detail, p_detail.range);
    cache.tick_map.emplace(detail.code, p_detail);
}

void RangeBarParser::on_tick(const tick_detail_info &detail) {
    ENTER_FUNCTION;
    if (check_out_time(detail)) {
        return;
    }
    if (is_auction_tick(detail)) {
        for (auto &[window, windows_cache]: windows_cache_map) {
            windows_cache.tick_map.erase(detail.code);
            new_parse_detail(detail, window, windows_cache);
        }
        return;
    }
/*    price_range_on_tick(detail);*/
    auto now = std::chrono::system_clock::now();
    m_tick_stamp_dur = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch());
    bool is_domain = all_domain_code_set.count(detail.code) != 0;
    bool publish_flag = m_publishCheck.check_and_update(detail.code) && is_domain;
    nlohmann::json j;
    for (auto &[window, windows_cache]: windows_cache_map) {
        auto threshold = windows_cache.m_code_price_threshold.get_code_threshold(detail.code);
        if (threshold == 0) {
            continue;
        }
        auto it = windows_cache.tick_map.find(detail.code);
        if (it == windows_cache.tick_map.end()) {
            new_parse_detail(detail, window, windows_cache);
        } else {
            update_parse_detail(detail, it->second.parse);
            volume_range_on_tick(detail, it->second.range);
            if (abs(detail.last_price - it->second.parse.open) >= threshold) {
                it->second.parse.end_time = TradeDate::get_minute_str(detail.update_time);
                calc_new_field(it->second);
                dump_to_db(it->second.parse);
                ///批量推送
//                if (it->second.parse.is_domain == 1)
                if (is_domain)
                    add_pub_detail(j, window, it->second.parse.to_json());
                fill_detail(detail, it->second.parse);
                it->second.last_pub_time = ec::Date();
            } else {
                if (publish_flag) {
                    auto result = it->second.range.get_delta();
                    it->second.parse._lift_volume = std::get<0>(result);
                    it->second.parse._hit_volume = std::get<1>(result);
                    it->second.parse._lift_OI_volume = std::get<2>(result);
                    it->second.parse._hit_OI_volume = std::get<3>(result);
                    it->second.parse._lift_open_OI = std::get<4>(result);
                    it->second.parse._lift_close_OI = std::get<5>(result);
                    it->second.parse._hit_open_OI = std::get<6>(result);
                    it->second.parse._hit_close_OI = std::get<7>(result);
                    it->second.parse.dur_sec = InstrumentTradeConfig::get_trade_time_dur_second
                            (detail.code,
                             it->second.parse.begin_time.substr(9),
                             detail.update_time);
                    auto data = it->second.parse.to_json();
                    ///批量推送接口
                    add_pub_detail(j, window, data);
                }
            }
        }
    }
    if (!j.empty()) {
        nlohmann::json j_detail;
        j_detail["code"] = detail.code;
        j_detail["exchange"] = detail.exchange;
        j_detail["detail"] = j;
        PublisherContain::GetInstance().publish("on_batch_volume_bar", j_detail);
    }
    EXIT_FUNCTION;
}

void RangeBarParser::add_pub_detail(nlohmann::json &data_list, int window, const nlohmann::json &data) {
    nlohmann::json j_detail;
    string period;
    if (window < 200) {
        period = fmt::format("{}m", window);
    } else {
        period = std::to_string(window);
    }
    j_detail["period"] = period;
    j_detail["data"] = data;
    data_list.push_back(j_detail);
}

void RangeBarParser::price_range_on_tick(const tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
    if (pDepthMarketData.ask_price == 0 || pDepthMarketData.bid_price == 0) {
        return;
    }
    auto it = m_price_range_map.find(pDepthMarketData.code);
    if (it == m_price_range_map.end()) {
        auto config = global_content::GetInstance().get_config();
        int price_range_threshold = 10;
        if (config.contains("price_range")) {
            price_range_threshold = config["price_range"].get<int>();
        }
        m_price_range_map.insert(std::make_pair(
                pDepthMarketData.code,
                price_range(pDepthMarketData.code, price_range_threshold)));
        it = m_price_range_map.find(pDepthMarketData.code);
    }
    it->second.fit((pDepthMarketData.ask_price + pDepthMarketData.bid_price) / 2, pDepthMarketData.update_time);
    EXIT_FUNCTION;
}

void RangeBarParser::volume_range_on_tick(const tick_detail_info &detail, range_delta &range) {
    ENTER_FUNCTION;
    range.fit(detail.code, detail.money, detail.volume, detail.open_interest, detail.ask_price,
              detail.bid_price, detail.update_time);
    EXIT_FUNCTION;
}

void RangeBarParser::calc_new_field(code_detail &detail) {
/*    auto it = m_price_range_map.find(detail.parse.code);
    if (it != m_price_range_map.end()) {
        detail.parse.p_range = local_string::Round(it->second.get_max_range(), 2);
        detail.parse.p_delta = local_string::Round(it->second.get_this_delta(), 2);
    }*/

    auto result = detail.range.get_and_reset_delta();
    detail.parse._lift_volume = std::get<0>(result);
    detail.parse._hit_volume = std::get<1>(result);
    detail.parse._lift_OI_volume = std::get<2>(result);
    detail.parse._hit_OI_volume = std::get<3>(result);
    detail.parse._lift_open_OI = std::get<4>(result);
    detail.parse._lift_close_OI = std::get<5>(result);
    detail.parse._hit_open_OI = std::get<6>(result);
    detail.parse._hit_close_OI = std::get<7>(result);
    detail.parse.dur_sec = InstrumentTradeConfig::get_trade_time_dur_second(detail.parse.code,
                                                                            detail.parse.begin_time.substr(9),
                                                                            detail.parse.end_time.substr(9));
};

typedef tick_module_contain<RangeBarParser> RangeBarParser_contain;

REGISTER(RangeBarParser_contain)
