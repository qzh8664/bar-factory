//
// Created by admin、 on 2023/3/21.
//

#include <utils/date.h>
#include <utils/InstrumentTradeConfig.h>
#include <utils/local_string.h>
#include <tick_parse/module/register.h>
#include <tick_parse/common/TradeDate.h>
#include <tick_parse/zmq_conn/zmq_adaptor.h>
#include "volume_parser.h"
#include "common/global_content.h"
#include "mongo_header.h"
#include "common/domain_check.h"
#include "memory_data_cache/BarTopic.h"
#include "common/mong_sync.h"

#define VOLUME_BAR_DB "volume_bar"

nlohmann::json parse_detail::to_json() {
    nlohmann::json j;
    j["code"] = code;
    j["trade_date"] = trade_day;
    j["begin_time"] = fmt::format("{}.{}", begin_time, begin_millisecond);
    j["end_time"] = fmt::format("{}.{}", end_time, end_millisecond);
    j["exchange"] = exchange;
    j["open"] = open;
    j["close"] = close;
    j["high"] = high;
    j["low"] = low;
    j["open_interest"] = open_interest - begin_open_interest;
    j["volume"] = volume - begin_volume;
    j["turnover"] = money;
    j["symbol"] = symbol;
    j["is_domain"] = is_domain;
    j["window"] = window;
    j["dur_sec"] = dur_sec;
    j["lift_volume"] = _lift_volume;
    j["hit_volume"] = _hit_volume;
    j["lift_OI_volume"] = _lift_OI_volume;
    j["hit_OI_volume"] = _hit_OI_volume;
    j["lift_open_OI"] = _lift_open_OI;
    j["lift_close_OI"] = _lift_close_OI;
    j["hit_open_OI"] = _hit_open_OI;
    j["hit_close_OI"] = _hit_close_OI;
    j["low_limit_price"] = low_limit_price;
    j["up_limit_price"] = up_limit_price;
    return j;
}

nlohmann::json parse_detail::to_tac_json() {
    nlohmann::json j;
    j["code"] = code;
    if (begin_time.size() == 17) {
        j["time"] = ec::Date(begin_time, "%Y%m%d %H:%M:%S").stamp();
    }
    j["open"] = open;
    j["close"] = close;
    j["high"] = high;
    j["low"] = low;
    j["volume"] = volume - begin_volume;
    j["window"] = window;
    j["dur_sec"] = dur_sec;
    j["lift_volume"] = _lift_volume;
    j["hit_volume"] = _hit_volume;
    j["lift_OI_volume"] = _lift_OI_volume;
    j["hit_OI_volume"] = _hit_OI_volume;
    j["lift_open_OI"] = _lift_open_OI;
    j["lift_close_OI"] = _lift_close_OI;
    j["hit_open_OI"] = _hit_open_OI;
    j["hit_close_OI"] = _hit_close_OI;
    j["low_limit_price"] = low_limit_price;
    j["up_limit_price"] = up_limit_price;
    return j;
}

void volume_parser::Init() {
    ENTER_FUNCTION_INFO;
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    std::vector<int> cycle_list;
    if (config.contains("volume_bar_hold_size")) {
        for (auto &window: config["volume_bar_hold_size"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            windows_cache_map[cycle] = windows_cache();
            auto &cache = windows_cache_map[cycle];
            cache.m_code_volume_threshold.Init(cycle);
            cycle_list.push_back(cycle);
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
    dump_volume_threshold_to_db();
    EXIT_FUNCTION_INFO;
}

void volume_parser::dump_to_db_batch(parse_detail &detail) {
    ENTER_FUNCTION;
    auto builder = bsoncxx::builder::stream::document{};
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    auto update_data_builder = bsoncxx::builder::stream::document{};
    auto date_begin_time = ec::Date(detail.begin_time, "%Y%m%d %H:%M:%S");
    std::chrono::milliseconds begin_time_value = std::chrono::milliseconds
            (date_begin_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l + detail.begin_millisecond);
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
             + 8 * 60 * 60 * 1000l + detail.end_millisecond);
    auto insert_data = builder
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
    if (detail.is_domain == 1) {
        auto domain_insert_data = bsoncxx::builder::stream::document{}
                << "code" << fmt::format("{}888", local_string::get_brief_code(detail.code))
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
        MongoSync::get()->insertOneSync(VOLUME_BAR_DB, std::move(domain_insert_data));
    }
    EXIT_FUNCTION;
}

void volume_parser::dump_to_db(parse_detail &detail) {
    ENTER_FUNCTION;
    detail.is_domain = DomainCheck::get()->is_domain_code(detail.code) ? 1 : 0;
    detail.symbol = local_string::get_brief_code(detail.code);
    transform(detail.symbol.begin(), detail.symbol.end(), detail.symbol.begin(), ::toupper);
    auto pub_msg = detail.to_json();
    pub_msg["tick_micro_stamp"] = m_tick_stamp_dur.count();
    PublisherContain::GetInstance().publish("on_volume_bar", pub_msg);
    SPDLOG_INFO("on_volume_bar :{}", pub_msg.dump());
    dump_to_db_batch(detail);
    EXIT_FUNCTION;
}

void volume_parser::trade_ahead_end(const string &end_minute) {
    ENTER_FUNCTION;
    EXIT_FUNCTION;
}

void volume_parser::update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail) {
    ENTER_FUNCTION;
    p_detail.low = detail.last_price > p_detail.low ? p_detail.low : detail.last_price;
    p_detail.high = detail.last_price > p_detail.high ? detail.last_price : p_detail.high;
    p_detail.close = detail.last_price;
    p_detail.volume = detail.volume;
    p_detail.money = detail.money;
    p_detail.open_interest = detail.open_interest;
    p_detail.end_millisecond = detail.millisecond;
    EXIT_FUNCTION;
}

void volume_parser::fill_detail(const tick_detail_info &detail, parse_detail &p_detail) {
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
    p_detail.begin_millisecond = detail.millisecond;
    EXIT_FUNCTION;
}


bool volume_parser::check_out_time(const tick_detail_info &detail) {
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

bool volume_parser::is_auction_tick(const tick_detail_info &detail) {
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

void volume_parser::session_end(const string &end_minute) {
    ENTER_FUNCTION_INFO;
    std::lock_guard lock(m_mutex);
    if (TradeDate::isHolidays()) {
        SPDLOG_INFO("is holiday return");
        return;
    }
    for (auto &[window, windows_cache]: windows_cache_map) {
        for (auto it = windows_cache.tick_map.begin(); it != windows_cache.tick_map.end();) {
            if (!InstrumentTradeConfig::IsNightOrLastEndTime(it->second.parse.code, end_minute)) {
                it++;
                continue;
            }
            auto threshold = windows_cache.m_code_volume_threshold.get_code_threshold(it->second.parse.code);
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
    EXIT_FUNCTION_INFO;
}

void volume_parser::new_parse_detail(const tick_detail_info &detail, int window, windows_cache &cache) {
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

void volume_parser::on_tick(const tick_detail_info &detail) {
    ENTER_FUNCTION;
    std::lock_guard lock(m_mutex);
    if (check_out_time(detail)) {
        return;
    }
    auto now_date_time = ec::Date();
    ///非盘中的数据过滤
    if ((detail.update_time < "20:59" && detail.update_time > "16:00")
        || (detail.update_time < "08:59" && detail.update_time >= "03:00")) {
        return;
    }
    ///日盘过滤夜盘的TICK,防止影响夜盘数据
    if (now_date_time.hour() >= 8 && now_date_time.hour() < 20) {
        if (detail.update_time > "20:00" || detail.update_time < "08:00") {
            return;
        }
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
    bool is_domain = DomainCheck::get()->is_his_domain_code(detail.code);
    bool publish_flag = m_publishCheck.check_and_update(detail.code) && is_domain;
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
                ///批量推送
                fill_detail(detail, it->second.parse);
                it->second.last_pub_time = ec::Date();
            } else {
                if (publish_flag
                    && BarTopic::get()->is_subscribed(BarTopic::TopicType::VBar, it->second.parse.code)) {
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
                    nlohmann::json pub_j;
                    pub_j["data"] = it->second.parse.to_tac_json();
                    if (window < 200) {
                        pub_j["period"] = fmt::format("{}m", window);
                    } else {
                        pub_j["period"] = std::to_string(window);
                    }
                    pub_j["msgType"] = 2;
                    pub_j["symbolName"] = fmt::format("{}.{}.VOL_BAR.{}m", it->second.parse.exchange,
                                                      it->second.parse.code, window);
                    PublisherContain::GetInstance().publish
                            (topic::format_volume_topic(detail.code, detail.exchange, window), pub_j);
                    if (it->second.parse.is_domain) {
                        auto sub_code = fmt::format("{}888", local_string::get_brief_code(it->second.parse.code));
                        pub_j["symbolName"] = fmt::format("{}.{}.VOL_BAR.{}m", it->second.parse.exchange,
                                                          sub_code, window);
                        PublisherContain::GetInstance().publish
                                (topic::format_volume_topic(sub_code, detail.exchange, window), pub_j);
                    }
                }
            }
        }
    }
    EXIT_FUNCTION;
}


void volume_parser::price_range_on_tick(const tick_detail_info &pDepthMarketData) {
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

void volume_parser::volume_range_on_tick(const tick_detail_info &detail, range_delta &range) {
    ENTER_FUNCTION;
    range.fit(detail.code, detail.money, detail.volume, detail.open_interest, detail.ask_price,
              detail.bid_price, detail.update_time);
    /*auto it = _volume_range_map.find(detail.code);
    if (it == _volume_range_map.end()) {
        auto config = global_content::GetInstance().get_config();
        unordered_map<int, range_delta> range_delta_map;
        for (auto &[window, temp] :windows_cache_map) {
            range_delta_map.insert(std::make_pair(
                    window,
                    range_delta()));
        }
        _volume_range_map.insert(std::make_pair(
                detail.code,
                range_delta_map));
        it = _volume_range_map.find(detail.code);
    }
    for (auto &[key, value]:it->second) {
        value.fit(detail.code,detail.money, detail.volume, detail.open_interest,
                detail.ask_price ,detail.bid_price,detail.update_time);*/
    /*       if (detail.code == "rb2403" && key == 100) {
               auto volume_delta = 0;
               auto result = value.get_delta();
               auto lift_volume = std::get<0>(result);
               auto hit_volume = std::get<1>(result);
               auto lift_OI_volume = std::get<2>(result);
               auto hit_OI_volume = std::get<3>(result);
               auto temp = windows_cache_map.find(key);
               if (temp != windows_cache_map.end()) {
                   auto sub_it = temp->second.tick_map.find(detail.code);
                   if (sub_it != temp->second.tick_map.end()) {
                       auto &old_parse = it->second;
                       volume_delta = detail.volume - sub_it->second.begin_volume;
                   }
               }
               SPDLOG_INFO(
                       "get_detail code:{},time:{} volume_delta:{} lift_volume:{} hit_volume:{} lift_OI_volume:{} hit_OI_volume:{}",
                       detail.code, detail.update_time, volume_delta, lift_volume, hit_volume, lift_OI_volume,
                       hit_OI_volume);
           }*/
//    }
    EXIT_FUNCTION;
}

void volume_parser::calc_new_field(code_detail &detail) {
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

void volume_parser::dump_volume_threshold_to_db() {
    ENTER_FUNCTION_INFO;
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database("share_db")
            .collection("volume_bar_threshold");
    std::list<bsoncxx::document::value> detail_array;
    auto trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");
    mongocxx::options::replace replace_opt;
    replace_opt.upsert(true);
    for (auto &[key, value]: windows_cache_map) {
        if (key > 150) continue;
        for (auto &[code, threshold]:
                value.m_code_volume_threshold.brief_code_threshold_map) {
            auto builder = bsoncxx::builder::stream::document{};
            auto conf = bsoncxx::builder::stream::document{}
                    << "code" << code
                    << "trade_date" << trade_date
                    << "window" << fmt::format("{}m", key)
                    << bsoncxx::builder::stream::finalize;
            auto insert_data = bsoncxx::builder::stream::document{}
                    << "code" << code
                    << "trade_date" << trade_date
                    << "window" << fmt::format("{}m", key)
                    << "threshold" << int(threshold)
                    << bsoncxx::builder::stream::finalize;
            collection.replace_one(conf.view(), insert_data.view(), replace_opt);
        }
    }
    EXIT_FUNCTION_INFO;
}
typedef tick_module_contain<volume_parser> volume_parser_contain;

REGISTER(volume_parser_contain)
