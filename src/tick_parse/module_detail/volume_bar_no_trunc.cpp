//
// Created by admin、 on 2023/3/21.
//

#include <utils/date.h>
#include <utils/InstrumentTradeConfig.h>
#include <utils/local_string.h>
#include <tick_parse/module/register.h>
#include <tick_parse/common/TradeDate.h>
#include <tick_parse/zmq_conn/zmq_adaptor.h>
#include "volume_bar_no_trunc.h"
#include "common/global_content.h"
#include "mongo_header.h"
#include "common/domain_check.h"
#include "common/mong_sync.h"
#define VOLUME_BAR_DB "volume_bar_2024"

void volume_bar_no_trunc::Init() {
    ENTER_FUNCTION_INFO;
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    if (config.contains("volume_bar_hold_size")) {
        for (auto &window: config["volume_bar_hold_size"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            if (cycle >= 200) continue;
            windows_cache_map[cycle] = windows_cache();
            auto &cache = windows_cache_map[cycle];
            cache.m_code_volume_threshold.Init(cycle);
        }
    }
    m_batch_size = 10;
    if (config.contains("batch_size")) {
        m_batch_size = config["batch_size"].get<int>();
    }
    EXIT_FUNCTION_INFO;
}


void volume_bar_no_trunc::dump_to_db_batch(parse_detail &detail) {
    ENTER_FUNCTION;
    auto builder = bsoncxx::builder::stream::document{};
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);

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
    MongoSync::get()->insertOneSync(VOLUME_BAR_DB, std::move(insert_data));
    EXIT_FUNCTION;
}

void volume_bar_no_trunc::dump_to_db(parse_detail &detail) {
    ENTER_FUNCTION;
    detail.is_domain = DomainCheck::get()->is_domain_code(detail.code) ? 1 : 0;
    detail.symbol = local_string::get_brief_code(detail.code);
    transform(detail.symbol.begin(), detail.symbol.end(), detail.symbol.begin(), ::toupper);
    PublisherContain::GetInstance().publish("on_no_trunc_volume_bar", detail.to_json());
    SPDLOG_INFO("on_no_trunc_volume_bar :{}", detail.to_json().dump());
    dump_to_db_batch(detail);
    EXIT_FUNCTION;
}

void volume_bar_no_trunc::update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail) {
    ENTER_FUNCTION;
    p_detail.low = detail.last_price > p_detail.low ? p_detail.low : detail.last_price;
    p_detail.high = detail.last_price > p_detail.high ? detail.last_price : p_detail.high;
    p_detail.close = detail.last_price;
    p_detail.volume = detail.volume;
    p_detail.money = detail.money;
    p_detail.open_interest = detail.open_interest;
    EXIT_FUNCTION;
}

void volume_bar_no_trunc::fill_detail(const tick_detail_info &detail, parse_detail &p_detail) {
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
    p_detail.up_limit_price = detail.UpperLimitPrice;
    p_detail.low_limit_price = detail.LowerLimitPrice;
    EXIT_FUNCTION;
}


bool volume_bar_no_trunc::check_out_time(const tick_detail_info &detail) {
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

bool volume_bar_no_trunc::is_auction_tick(const tick_detail_info &detail) {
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

void volume_bar_no_trunc::session_end(const string &end_minute) {
    ENTER_FUNCTION;
    /*if (TradeDate::isHolidays()) return;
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
        db_thread.commit(volume_bar_no_trunc::dump_to_db_batch, parse_detail_db_cache);
        parse_detail_db_cache = nullptr;
    }*/
}

void volume_bar_no_trunc::new_parse_detail(const tick_detail_info &detail, int window, windows_cache &cache) {
    code_detail p_detail;
    p_detail.parse.window = window;
    fill_detail(detail, p_detail.parse);
    p_detail.parse.is_domain = DomainCheck::get()->is_domain_code(detail.code) ? 1 : 0;
    p_detail.parse.symbol = local_string::get_brief_code(detail.code);
    transform(p_detail.parse.symbol.begin(), p_detail.parse.symbol.end(),
              p_detail.parse.symbol.begin(), ::toupper);
    p_detail.last_pub_time = ec::Date();
    p_detail.range.reset_delta();
    volume_range_on_tick(detail, p_detail.range);
    cache.tick_map.emplace(detail.code, p_detail);
}

void volume_bar_no_trunc::on_tick(const tick_detail_info &detail) {
    ENTER_FUNCTION;
    if (check_out_time(detail)) {
        return;
    }
    for (auto &[window, windows_cache]: windows_cache_map) {
        auto threshold = windows_cache.m_code_volume_threshold.get_code_threshold(detail.code);
        if (threshold == 0) {
            continue;
        }
        auto it = windows_cache.tick_map.find(detail.code);
        if (it == windows_cache.tick_map.end()) {
            new_parse_detail(detail, window, windows_cache);
        } else {
            update_parse_detail(detail, it->second.parse);
            volume_range_on_tick(detail, it->second.range);
            if (detail.volume - it->second.parse.begin_volume >= threshold) {
                it->second.parse.end_time = TradeDate::get_minute_str(detail.update_time);
                calc_new_field(it->second);
                dump_to_db(it->second.parse);
                fill_detail(detail, it->second.parse);
                it->second.last_pub_time = ec::Date();
            }
        }
    }
    EXIT_FUNCTION;
}

void volume_bar_no_trunc::volume_range_on_tick(const tick_detail_info &detail, range_delta &range) {
    ENTER_FUNCTION;
    range.fit(detail.code, detail.money, detail.volume, detail.open_interest, detail.ask_price,
              detail.bid_price, detail.update_time);

    EXIT_FUNCTION;
}

void volume_bar_no_trunc::calc_new_field(code_detail &detail) {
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

typedef tick_module_contain<volume_bar_no_trunc> volume_bar_no_trunc_contain;

REGISTER(volume_bar_no_trunc_contain)
