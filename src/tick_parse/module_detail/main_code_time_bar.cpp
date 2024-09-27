//
// Created by admin、 on 2023/3/21.
//
#include "zmq_conn/zmq_adaptor.h"
#include <utils/InstrumentTradeConfig.h>
#include <utils/local_string.h>
#include <module/register.h>
#include <utils/system.h>
#include "main_code_time_bar.h"
#include "common/global_content.h"
#include "mongo_header.h"
#include "common/TradeDate.h"
#include "utils/process_lock.h"
#include "memory_data_cache/BarTopic.h"
#include "common/mong_sync.h"
#include "common/domain_check.h"

#define TIME_BAR_DB "fu_windows_min_bar"

static double format_price(const string &code, const double price) {
    auto tick_size = InstrumentTradeConfig::GetTickSize(code);
    return local_string::Round(std::floor(price / tick_size) * tick_size, 3);
}

void main_code_time_bar::Init() {
    ENTER_FUNCTION_INFO;
    SPDLOG_INFO("ENTER main_code_time_bar::Init");
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    if (config.contains("time_cycle_list")) {
        cycle_list.clear();
        for (auto &window: config["time_cycle_list"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            cycle_list.push_back(cycle);
        }
    }
    for (auto cycle: cycle_list) {
        windows_cache_map[cycle] = std::unordered_map<std::string, MainCodeDetail>();
    }
    if (config.contains("pub_interval")) {
        m_publishCheck.set_publish_interval(config["pub_interval"].get<int>());
    } else {
        m_publishCheck.set_publish_interval(0);
    }
    global_content::GetInstance().AddTimer("3 15 15 * * * *",
                                           [this] { this->process_minute_bar("15:15"); });
    global_content::GetInstance().AddTimer("3 15 10 * * * *",
                                           [this] { this->dump_all_to_db(); });
    EXIT_FUNCTION_INFO;
}


bool main_code_time_bar::check_out_time(const tick_detail_info &detail) {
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

bool main_code_time_bar::is_minute_time(const string &code, const string &tick_minute) {
    auto it = minute_time_set.find(code);
    if (it == minute_time_set.end()) {
        struct_minute_kline(code);
        it = minute_time_set.find(code);
        if (it == minute_time_set.end()) {
            SPDLOG_WARN("is_minute_time for code:{} not found the config", code);
            return false;
        }
    }
    return it->second.count(tick_minute) != 0;
}

void main_code_time_bar::dump_all_to_db() {
    ENTER_FUNCTION_INFO;
    std::lock_guard lock(m_mutex);
    for (auto &[cycle, bar_map]: windows_cache_map) {
        for (auto &[code, bar]: bar_map) {
            if (cycle != 1){
                if (!bar.domain_code_parse.begin_minute.empty() && !bar.domain_code_parse.end_minute.empty()) {
                    calc_main_code_bar(bar);
                    dump_to_db_batch(bar.calc_parse);
                }
            }
        }
    }
    EXIT_FUNCTION_INFO;
};

void main_code_time_bar::process_minute_bar(const string &tick_minute) {
    ENTER_FUNCTION_INFO;
    try {
        if (tick_minute == "21:00" || tick_minute == "09:00") {
            return;
        }
        for (auto &[cycle, bar_map]: windows_cache_map) {
            for (auto &[code, bar]: bar_map) {
                nlohmann::json detail;
                ///防止有非交易时段的数据,比如延迟收到数据
                if (!is_minute_time(bar.domain_code_parse.code, tick_minute)) {
                    continue;
                }
                if (cycle == 1) {
                    auto is_session_end = InstrumentTradeConfig::IsSessionEndTime(bar.domain_code_parse.code,
                                                                                  fmt::format("{}:00",
                                                                                              bar.domain_code_parse.cur_minute));
                    if (is_minute_time(bar.domain_code_parse.code, bar.domain_code_parse.cur_minute) &&
                        !is_session_end) {
                        calc_main_code_bar(bar);
                        SPDLOG_INFO("dump_to_db_batch code:{} cycle :{} cur_minute:{} date_time:{}",
                                    bar.domain_code_parse.code, cycle, bar.domain_code_parse.cur_minute,
                                    bar.domain_code_parse.date_time);
                        dump_to_db_batch(bar.calc_parse);
                    }
                    auto night_end_time = InstrumentTradeConfig::GetNightEndTime(code);
                    if (tick_minute == night_end_time.substr(0, 5)) {
                        bar.domain_code_parse.cur_minute = "09:00";
                    } else {
                        bar.domain_code_parse.cur_minute = tick_minute;
                    }
                    bar.domain_code_parse.date_time = TradeDate::get_minute_str(bar.domain_code_parse.cur_minute);
                    bar.domain_code_parse.date_time.append(":00");
                    reset_main_code_bar(bar);
                } else {
                    if (!InstrumentTradeConfig::compare_time(tick_minute,
                                                             bar.domain_code_parse.begin_minute,
                                                             bar.domain_code_parse.end_minute)) {
                        if (!bar.domain_code_parse.begin_minute.empty() && !bar.domain_code_parse.end_minute.empty()) {
                            calc_main_code_bar(bar);
                            dump_to_db_batch(bar.calc_parse);
                        }
                        fill_the_begin_end_time(tick_minute, bar.domain_code_parse);
                        reset_main_code_bar(bar);
                    }
                }
            }
        }
    }
    catch (const std::exception &e) {
        SPDLOG_ERROR("trunc_minute_bar publish error:{}", e.what());
    }
    EXIT_FUNCTION_INFO;
}

void main_code_time_bar::dump_to_db_batch(TruncMinuteTickDetail &detail) {
    ENTER_FUNCTION_INFO;
    mongocxx::options::replace replace_opt;
    replace_opt.upsert(true);
    auto builder = bsoncxx::builder::stream::document{};
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    auto brief_code = local_string::get_brief_code(detail.code);
    transform(brief_code.begin(), brief_code.end(), brief_code.begin(), ::toupper);
    auto update_data_builder = bsoncxx::builder::stream::document{};
    auto date_time = ec::Date(detail.date_time, "%Y%m%d %H:%M:%S");
    std::chrono::milliseconds time_value = std::chrono::milliseconds
            (date_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    std::chrono::milliseconds now = std::chrono::milliseconds
            (ec::Date().stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    int is_domain = DomainCheck::get()->is_domain_code(detail.code);
    auto
            insert_data = builder
            << "windows" << detail.window
            << "trade_date" << TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT)
            << "code" << detail.code
            << "is_domain" << detail.is_domain
            << "open" << local_string::Round(detail.open, 2)
            << "high" << local_string::Round(detail.high, 2)
            << "low" << local_string::Round(detail.low, 2)
            << "close" << local_string::Round(detail.close, 2)
            << "volume" << detail.last_volume - detail.begin_volume
            << "open_interest" << detail.open_interest
            << "money" << detail.money
            << "datetime" << bsoncxx::types::b_date(time_value)
            << "insert_time" << bsoncxx::types::b_date(now)
            << bsoncxx::builder::stream::finalize;
    auto conf = bsoncxx::builder::stream::document{} << "windows" << detail.window
                                                     << "trade_date"
                                                     << TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT)
                                                     << "code" << detail.code
                                                     << "datetime" << bsoncxx::types::b_date(time_value)
                                                     << bsoncxx::builder::stream::finalize;
    MongoSync::get()->replaceOneSync(TIME_BAR_DB, conf, insert_data,replace_opt);
    EXIT_FUNCTION;
}

void main_code_time_bar::dump_to_db(TruncMinuteTickDetail &detail) {
    ENTER_FUNCTION;
    try {
        nlohmann::json j;
        j["data"] = detail.to_json();
        j["period"] = fmt::format("m{}", detail.window);
        j["symbolName"] = fmt::format("{}.{}.VOL_BAR.m{}", detail.exchange, detail.code, detail.window);
        auto topic = fmt::format("{}.{}.VOL_BAR", detail.exchange, detail.code);
        PublisherContain::GetInstance().publish(topic, j);
        dump_to_db_batch(detail);
    }
    catch (const mysqlpp::BadQuery &er) {
        SPDLOG_ERROR("insert error: {}", er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("mysqlpp::Exception Error: {}", er.what());
    }
    catch (const std::exception &er) {
        SPDLOG_ERROR("  std::exception Error: {}", er.what());
    }
    EXIT_FUNCTION;
}

void main_code_time_bar::session_end(const string &end_minute) {
    ENTER_FUNCTION;
    EXIT_FUNCTION;
}

void main_code_time_bar::update_parse_detail(const tick_detail_info &detail, TruncMinuteTickDetail &p_detail) {
    ENTER_FUNCTION;
    p_detail.low = std::min(detail.last_price, p_detail.low);
    p_detail.high = std::max(detail.last_price, p_detail.high);
    p_detail.close = detail.last_price;
    p_detail.last_volume = detail.volume;
    p_detail.money = detail.money;
    p_detail.open_interest = detail.open_interest;
    EXIT_FUNCTION;
}

void main_code_time_bar::fill_detail(const tick_detail_info &detail, TruncMinuteTickDetail &bar_detail) {
    ENTER_FUNCTION;
    bar_detail.code = detail.code;
    bar_detail.day = detail.trade_day;
    bar_detail.begin_volume = detail.volume;
    bar_detail.last_volume = detail.volume;
    auto cur_min = detail.update_time.substr(0, 5);
    if (cur_min == "20:59") {
        bar_detail.cur_minute = "21:00";
    } else if (cur_min == "08:59") {
        bar_detail.cur_minute = "09:00";
    } else if (cur_min == "09:29" && *bar_detail.code.begin() == 'I') {
        bar_detail.cur_minute = "09:30";
    } else {
        bar_detail.cur_minute = cur_min;
    }
    bar_detail.low = bar_detail.close == 0 ? detail.last_price : bar_detail.close;
    bar_detail.high = bar_detail.close == 0 ? detail.last_price : bar_detail.close;
    bar_detail.open = bar_detail.close == 0 ? detail.last_price : bar_detail.close;
    bar_detail.close = detail.last_price;
    bar_detail.exchange = detail.exchange;
    bar_detail.open_interest = detail.open_interest;
    bar_detail.date_time = TradeDate::get_minute_str(bar_detail.cur_minute);
    bar_detail.date_time.append(":00");
    EXIT_FUNCTION;
}

void main_code_time_bar::fill_the_begin_end_time(const string &update_time, TruncMinuteTickDetail &detail) {
    auto time_tuple =
            InstrumentTradeConfig::get_cycle_bar_begin_end_time(detail.code,
                                                                detail.window,
                                                                update_time);
    auto begin_minute = std::get<0>(time_tuple);
    auto end_minute = std::get<1>(time_tuple);
    if (begin_minute.empty() || end_minute.empty()) {
        detail.begin_minute = "";
        detail.end_minute = "";
        detail.date_time = "";
        return;
    }
    detail.begin_minute = begin_minute;
    detail.end_minute = end_minute;
    detail.date_time = TradeDate::get_minute_str(detail.begin_minute);
    detail.date_time.append(":00");
}

void main_code_time_bar::clear_detail(TruncMinuteTickDetail &detail) {
    ENTER_FUNCTION;
    detail.begin_volume = detail.last_volume;
    detail.low = detail.close;
    detail.high = detail.close;
    detail.open = detail.close;
    detail.close = detail.close;
    EXIT_FUNCTION;
}

void main_code_time_bar::struct_minute_kline(const string &code) {
    SPDLOG_INFO("struct struct_minute_kline BEGIN");
    auto begin_time = InstrumentTradeConfig::GetBeginTime(code);
    auto end_time = InstrumentTradeConfig::GetEndTime(code);
    auto kline_time_list = InstrumentTradeConfig::get_dur_trade_minute_str
            (code, begin_time.substr(0, 5), end_time.substr(0, 5));
    for (auto &time: kline_time_list) {
        auto kline_it = minute_time_set.find(code);
        if (kline_it == minute_time_set.end()) {
            minute_time_set[code] = std::unordered_set<string>();
        }
        auto &temp_set = minute_time_set[code];
        auto tmp_time = time == string("10:15:00") ? "10:30:00" : time;
        temp_set.emplace(tmp_time.substr(0, 5));
    }
    SPDLOG_INFO("struct struct_minute_kline END");
}

bool main_code_time_bar::is_auction_tick(const tick_detail_info &detail) {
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

///处理夜盘数据结束

void main_code_time_bar::calc_main_code_bar(MainCodeDetail &detail) {
    ENTER_FUNCTION;
    if (detail.calc_parse.date_time.empty()) {
        detail.calc_parse = detail.domain_code_parse;
        detail.calc_parse.open = 0;
        detail.calc_parse.code = fmt::format("{}999", common::get_brief_code(detail.domain_code_parse.code));
    }
    detail.calc_parse.begin_minute = detail.domain_code_parse.begin_minute;
    detail.calc_parse.end_minute = detail.domain_code_parse.end_minute;
    detail.calc_parse.cur_minute = detail.domain_code_parse.cur_minute;
    detail.calc_parse.date_time = detail.domain_code_parse.date_time;
    auto &parse = detail.calc_parse;
    parse.code = fmt::format("{}999", common::get_brief_code(detail.domain_code_parse.code));
    parse.begin_volume = detail.domain_code_parse.begin_volume;
    parse.last_volume = detail.domain_code_parse.last_volume;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse.begin_volume += code_detail.begin_volume;
        parse.last_volume += code_detail.last_volume;
    }
    parse.open_interest =
            detail.domain_code_parse.open_interest;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse.open_interest += code_detail.open_interest;
    }
    parse.money =
            detail.domain_code_parse.money;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse.money += code_detail.money;
    }
    if (parse.open == 0) {
        parse.open = detail.domain_code_parse.open;
        auto open_volume = detail.domain_code_parse.open * detail.domain_code_parse.open_interest;
        for (auto &[code, code_detail]: detail.other_code_parse) {
            open_volume += code_detail.open * code_detail.open_interest;
        }
        if (parse.open_interest != 0) {
            parse.open = format_price(detail.calc_parse.code, open_volume / double(parse.open_interest));
        }
    }
    parse.close = detail.domain_code_parse.close;
    auto close_volume = detail.domain_code_parse.close * detail.domain_code_parse.open_interest;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        close_volume += code_detail.close * code_detail.open_interest;
    }

    if (parse.open_interest != 0) {
        parse.close = format_price(detail.calc_parse.code, close_volume / double(parse.open_interest));
    }
    parse.low = detail.domain_code_parse.low;
    auto low_volume = detail.domain_code_parse.low * detail.domain_code_parse.open_interest;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        low_volume += code_detail.low * code_detail.open_interest;
    }
    if (parse.open_interest != 0) {
        parse.low = format_price(detail.calc_parse.code, low_volume / double(parse.open_interest));
    }

    parse.high = detail.domain_code_parse.high;
    auto high_volume = detail.domain_code_parse.high * detail.domain_code_parse.open_interest;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        high_volume += code_detail.high * code_detail.open_interest;
    }
    if (parse.open_interest != 0) {
        parse.high = format_price(detail.calc_parse.code, high_volume / double(parse.open_interest));
    }
    EXIT_FUNCTION;
}

void main_code_time_bar::reset_main_code_bar(MainCodeDetail &detail) {
    detail.calc_parse.open = detail.calc_parse.close;
    clear_detail(detail.domain_code_parse);
    for (auto &[code, code_detail]: detail.other_code_parse) {
        clear_detail(code_detail);
    }
}

void main_code_time_bar::on_tick(tick_detail_info &detail) {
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
    auto UpdateTime = now_date_time.format("%H:%M");
    bool is_domain = DomainCheck::get()->is_domain_code(detail.code);
    auto brief_code = local_string::get_brief_code(detail.code);
    if (is_auction_tick(detail)) {
        if (is_domain) {
            for (auto &[window, windows_cache]: windows_cache_map) {
                auto it = windows_cache.find(brief_code);
                windows_cache.erase(brief_code);
            }
        }
        return;
    }
    nlohmann::json tick_j;
    for (auto &item: windows_cache_map) {
        auto &window = item.first;
        auto &windows_cache = item.second;
        auto it = windows_cache.find(brief_code);
        ///暂时只算有集合竞价的,其他的不算
        if (it == windows_cache.end()) {
            windows_cache[brief_code] = MainCodeDetail();
            if (detail.settle_price != 0) continue;
            if (is_domain) {
                auto &_detail = windows_cache[brief_code].domain_code_parse;
                _detail.window = window;
                fill_detail(detail, _detail);
                if (item.first != 1) {
                    fill_the_begin_end_time(detail.update_time, _detail);
                }
            } else {
                TruncMinuteTickDetail p_detail;
                p_detail.window = window;
                fill_detail(detail, p_detail);
                windows_cache[brief_code].other_code_parse.emplace(detail.code, p_detail);
            }
        } else {
            if (!is_domain) {
                auto other_it = it->second.other_code_parse.find(detail.code);
                if (other_it == it->second.other_code_parse.end()) {
                    TruncMinuteTickDetail p_detail;
                    p_detail.window = window;
                    fill_detail(detail, p_detail);
                    windows_cache[brief_code].other_code_parse.emplace(detail.code, p_detail);
                } else {
                    update_parse_detail(detail, other_it->second);
                }
                continue;
            }
            if (it->second.domain_code_parse.date_time.empty()) {
                auto &_detail = windows_cache[brief_code].domain_code_parse;
                _detail.window = window;
                fill_detail(detail, _detail);
                if (item.first != 1) {
                    fill_the_begin_end_time(detail.update_time, _detail);
                }
                continue;
            } else {
                update_parse_detail(detail, it->second.domain_code_parse);
            }

            update_parse_detail(detail, it->second.domain_code_parse);
        }
    }
    ///等第一分钟之后再处理数据
    if (last_dump_time.empty()) {
        last_dump_time = UpdateTime;
        return;
    }
    if (UpdateTime > last_dump_time ||
        (UpdateTime != last_dump_time && UpdateTime == "00:00")) {
        SPDLOG_INFO("publish UpdateTime:{} last_dump_time:{}", UpdateTime, last_dump_time);
        process_minute_bar(UpdateTime);
        last_dump_time = UpdateTime;
    }
    ///更新后,再根据时间戳推送数据
    if (!is_domain) return;
    bool sub_flag = BarTopic::get()->is_subscribed(BarTopic::TopicType::ContactTbar, detail.code);
    bool publish_flag = m_publishCheck.check_and_update(detail.code);
    if (publish_flag && sub_flag) {
        for (auto &[cycle, bar_map]: windows_cache_map) {
            auto it = bar_map.find(brief_code);
            if (it == bar_map.end())
                continue;
            auto &bar_detail = it->second;
            calc_main_code_bar(bar_detail);
            PublisherContain::GetInstance().publish(
                    topic::format_min_topic(bar_detail.calc_parse.code,
                                            bar_detail.calc_parse.exchange, bar_detail.calc_parse.window),
                    bar_detail.calc_parse.to_tac_json(bar_detail.calc_parse.code));
        }
    }
    EXIT_FUNCTION;
}

void main_code_time_bar::price_range_on_tick(const tick_detail_info &pDepthMarketData) {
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

typedef tick_module_contain<main_code_time_bar> main_code_time_bar_contain;

REGISTER(main_code_time_bar_contain)
