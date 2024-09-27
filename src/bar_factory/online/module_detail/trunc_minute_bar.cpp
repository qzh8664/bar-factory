//
// Created by admin、 on 2023/8/22.
//
#include "module/register.h"
#include "tick_common/TradeDate.h"
#include "tick_common/global_content.h"
#include "trunc_minute_bar.h"
#include "spdlog/spdlog.h"
#include "common_header.h"
#include "utils/mongo_tool.h"
#include "utils/InstrumentTradeConfig.h"
#include "utils/local_string.h"
#include "zmq_conn/zmq_adaptor.h"
#include "mongo_header.h"
#include "tick_common/domain_check.h"

#define TICK_SCHEME "share_db"
#define TICK_COLLECTION "fu_minbar"
#define DAY_BAR_COLLECTION "day_bar"
#define TICK_WINDOWS_COLLECTION "fu_windows_min_bar"

#include "tick_common/mong_sync.h"
#include "tick_common/BarTopic.h"

string get_minute_str(const string &tick_minute) {
    if (tick_minute > "20:00:00") {
        return fmt::format("{} {}:00",
                           TradeDate::getLastTradeDate().format("%Y%m%d"), tick_minute);
    } else if (tick_minute < "05:00:00") {
        return fmt::format("{} {}:00", TradeDate::GetMonringDay(), tick_minute);
    } else {
        return fmt::format("{} {}:00",
                           TradeDate::getTradeDate().format("%Y%m%d"), tick_minute);
    }
}


void trunc_minute_bar::struct_minute_bar_map() {
    string action_day = ec::Date().format("%Y%m%d");
    for (auto &it: last_bar_map) {
        auto code = it.first;
        TruncMinuteTickDetail detail;
        detail.code = code;
        detail.day = action_day;
        detail.exchange = InstrumentTradeConfig::GetExchange(detail.code);
        detail.open = it.second.close;
        detail.high = it.second.close;
        detail.low = it.second.close;
        detail.begin_volume = 0;
        detail.last_volume = 0;
        detail.open_interest = it.second.open_interest;
        detail.money = it.second.money;
        detail.is_init = true;
        auto begin_time = InstrumentTradeConfig::GetBeginTime(code);
        auto end_time = InstrumentTradeConfig::GetEndTime(code);
        auto kline_time_list = InstrumentTradeConfig::get_dur_trade_minute_str_v2
                (code, begin_time.substr(0, 5), end_time.substr(0, 5));
        for (auto &time: kline_time_list) {
            if (begin_time == time) continue;
            auto kline_it = minute_time_set.find(code);
            if (kline_it == minute_time_set.end()) {
                minute_time_set[code] = std::unordered_set<string>();
            }
            auto &temp_set = minute_time_set[code];
            temp_set.emplace(time.substr(0, 5));
        }
    }
}

bool trunc_minute_bar::check_out_time(const tick_detail_info &detail) {
    auto brief_code = common::get_brief_code(detail.code);
    if (((detail.update_time > "15:00:00" &&
          (brief_code != "T" || brief_code != "TL" || brief_code != "TS" || brief_code != "TF")) ||
         detail.update_time > "15:15:00") &&
        detail.update_time < "20:50:00") {
        return true;
    }
    if (detail.update_time > "03:00:00" && detail.update_time < "08:00:00") {
        return true;
    }
    return false;
}

void trunc_minute_bar::struct_minute_kline() {
    SPDLOG_INFO("struct struct_minute_kline BEGIN");
    for (auto &it: last_bar_map) {
        auto code = it.first;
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
    }
    SPDLOG_INFO("struct struct_minute_kline END");
}

void trunc_minute_bar::load_the_last_minute_bar() {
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
        last_bar.money = MONGO_TOOL::getBsonInt64Value(result["turnover"]);
        last_bar.close = MONGO_TOOL::getBsonDoubleValue(result["settle"]);
        last_bar_map.emplace(code, last_bar);
    }
    SPDLOG_INFO("load last_minute_bar size:{}", last_bar_map.size());
    EXIT_FUNCTION_INFO;
}

bool trunc_minute_bar::is_minute_time(const string &code, const string &tick_minute) {
    auto it = minute_time_set.find(code);
    if (it == minute_time_set.end()) {
        SPDLOG_ERROR("can't fond the code:{} in minute_time_set", code);
        return false;
    } else {
        return it->second.count(tick_minute) != 0;
    }
}

void trunc_minute_bar::fill_the_begin_end_time(const string &update_time, TruncMinuteTickDetail &detail) {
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

void clear_minute_info(TruncMinuteTickDetail &bar) {
    bar.begin_volume = bar.last_volume;
    bar.begin_money = bar.money;
    bar.open = bar.close;
    bar.high = bar.close;
    bar.low = bar.close;
}

void trunc_minute_bar::dump_all_to_db() {
    ENTER_FUNCTION_INFO;
    for (auto &[cycle, bar_map]: minute_bar_map) {
        for (auto &[code, bar]: bar_map) {
            if (cycle != 1) {
                if (!bar.begin_minute.empty() && !bar.end_minute.empty()) {
                    dump_to_db_batch(bar);
                } else {
                    SPDLOG_INFO("code:{} begin_minute:{} end_minute:{} is empty",
                                bar.code, bar.begin_minute, bar.end_minute);
                }
            }
        }
    }
    EXIT_FUNCTION_INFO;
};

void trunc_minute_bar::process_min_bar(const string &tick_minute) {
    ENTER_FUNCTION_INFO;
    try {
        if (tick_minute == "21:00" || tick_minute == "09:00") {
            return;
        }
        nlohmann::json final_publish_data;
        for (auto &[cycle, bar_map]: minute_bar_map) {
            nlohmann::json publish_data;
            for (auto &[code, bar]: bar_map) {
                nlohmann::json detail;
                ///防止有非交易时段的数据,比如延迟收到数据
/*                if (!is_minute_time(bar.code, tick_minute)) {
                    continue;
                }*/
                if (cycle == 1) {
                    auto is_session_end = InstrumentTradeConfig::IsSessionEndTime(bar.code,
                                                                                  fmt::format("{}:00", bar.cur_minute));
                    if (is_minute_time(bar.code, bar.cur_minute) && !is_session_end) {
                        publish_data[code] = bar.to_strategy_json();
                        SPDLOG_INFO("dump_to_db_batch code:{} cycle :{} cur_minute:{} date_time:{}",
                                    bar.code, cycle, bar.cur_minute, bar.date_time);
                        dump_to_db_batch(bar);
                    }
                    if (is_minute_time(bar.code, tick_minute)) {
                        auto night_end_time = InstrumentTradeConfig::GetNightEndTime(code);
                        if (tick_minute == night_end_time.substr(0, 5)) {
                            bar.cur_minute = "09:00";
                        } else {
                            bar.cur_minute = tick_minute;
                        }
                        bar.date_time = get_minute_str(bar.cur_minute);
                    } else {
                        bar.cur_minute = "";
                        bar.date_time = "";
                    }
                    clear_minute_info(bar);
                    SPDLOG_INFO("get code:{} cycle:{} cur_minute:{} date_time:{}",
                                bar.code, cycle, bar.cur_minute, bar.date_time);
                } else {
                    if (!InstrumentTradeConfig::compare_time(tick_minute,
                                                             bar.begin_minute,
                                                             bar.end_minute)) {
                        if (!bar.begin_minute.empty() && !bar.end_minute.empty()) {
                            publish_data[code] = bar.to_strategy_json();
                            SPDLOG_INFO("dump_to_db_batch code:{} cycle :{} begin_minute:{} end_minute:{} date_time:{}",
                                        bar.code, cycle, bar.begin_minute, bar.end_minute, bar.date_time);
                            dump_to_db_batch(bar);
                        }
                        fill_the_begin_end_time(tick_minute, bar);
                        SPDLOG_INFO("get code:{} cycle:{} begin_minute:{} end_minute:{} date_time:{}",
                                    bar.code, cycle, bar.begin_minute, bar.end_minute, bar.date_time);
                        bar.cur_minute = tick_minute;
                        clear_minute_info(bar);
                    }
                }
            }
            if(publish_data.empty()) continue;
            final_publish_data[to_string(cycle)] = publish_data;
        }
        nlohmann::json result;
        if (!final_publish_data.empty()) {
            result["data"] = final_publish_data;
            result["data_time"] = get_minute_str(tick_minute);
            PublisherContain::GetInstance().publish("on_trunc_minute_bar", result);
        }
    }
    catch (const std::exception &e) {
        SPDLOG_ERROR("trunc_minute_bar publish error:{}", e.what());
    }
    EXIT_FUNCTION_INFO;
}


void fill_minute_bar_struct(TruncMinuteTickDetail &bar_detail, const tick_detail_info &detail) {
    bar_detail.code = detail.code;
    bar_detail.day = detail.trade_day;
    bar_detail.exchange = detail.exchange;
    bar_detail.open = detail.last_price;
    bar_detail.high = detail.last_price;
    bar_detail.low = detail.last_price;
    bar_detail.begin_volume = detail.volume;
    bar_detail.last_volume = detail.volume;
    bar_detail.open_interest = detail.open_interest;
    bar_detail.begin_money = detail.money;
    bar_detail.money = detail.money;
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
    bar_detail.date_time = get_minute_str(bar_detail.cur_minute);
    bar_detail.symbol = local_string::get_brief_code(bar_detail.code);
    bar_detail.close = detail.last_price;
}

void trunc_minute_bar::on_tick(tick_detail_info &detail) {
    ENTER_FUNCTION;
    bool is_domain = false;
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
    auto now_minute_time = now_date_time.format("%H:%M");
    auto UpdateTime = now_minute_time;
    auto ahead_of_time = m_trunc_minute_ahead_of_time_second;
    if (now_minute_time == "22:59" || now_minute_time == "00:59" || now_minute_time == "14:59"
        || now_minute_time == "02:29") {
        ahead_of_time = m_end_time_ahead_of_time_second;
    }
    auto target_date_time = now_date_time.add(ahead_of_time, ec::Duration::Second);
    if (target_date_time.minute() % 5 == 0) {
        UpdateTime = target_date_time.format("%H:%M");
        if (now_minute_time != UpdateTime && UpdateTime == last_dump_time) {
            return;
        }
    }
    for (auto &[cycle, bar_map]: minute_bar_map) {
        auto it = bar_map.find(detail.code);
        if (it == bar_map.end()) {
            TruncMinuteTickDetail bar_detail;
            fill_minute_bar_struct(bar_detail, detail);
            bar_detail.is_init = false;
            bar_detail.window = cycle;
            bar_detail.is_domain = DomainCheck::get()->is_domain_code(detail.code) ? 1 : 0;
            if (cycle != 1) {
                fill_the_begin_end_time(fmt::format("{}:00", now_minute_time), bar_detail);
            }
            bar_map[detail.code] = bar_detail;
        } else {
            auto &bar_detail = it->second;
            auto last_price = detail.last_price;
            bar_detail.low = std::min(bar_detail.low, last_price);
            bar_detail.high = std::max(last_price, bar_detail.high);
            bar_detail.open_interest = detail.open_interest;
            bar_detail.last_volume = detail.volume;
            bar_detail.money = detail.money;
            bar_detail.close = last_price;
            if (bar_detail.date_time.empty() && cycle != 1) {
                fill_the_begin_end_time(fmt::format("{}:00", now_minute_time), bar_detail);
            }
            if (bar_detail.date_time.empty() && cycle == 1) {
                fill_the_begin_end_time(fmt::format("{}:00", now_minute_time), bar_detail);
                if (is_minute_time(bar_detail.code, UpdateTime)) {
                    auto night_end_time = InstrumentTradeConfig::GetNightEndTime(bar_detail.code);
                    if (UpdateTime == night_end_time.substr(0, 5)) {
                        bar_detail.cur_minute = "09:00";
                    } else {
                        bar_detail.cur_minute = UpdateTime;
                    }
                    bar_detail.date_time = get_minute_str(bar_detail.cur_minute);
                }
            }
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
        process_min_bar(UpdateTime);
        last_dump_time = UpdateTime;
        ///只针对TAC
        if (m_publishCheck.get_publish_interval() != 0 && UpdateTime == "10:15") {
            dump_all_to_db();
        }
    }
    ///更新后,再根据时间戳推送数据
    bool sub_flag = BarTopic::get()->is_subscribed(BarTopic::TopicType::TBar, detail.code);
    bool publish_flag = m_publishCheck.check_and_update(detail.code);
    if (publish_flag && sub_flag) {
        for (auto &[cycle, bar_map]: minute_bar_map) {
            auto it = bar_map.find(detail.code);
            if (it == bar_map.end())
                continue;
            auto &bar_detail = it->second;
//            SPDLOG_INFO("publish tick:{}", bar_detail.to_tac_json().dump());
            string topic_code;
            if (bar_detail.is_domain == 1) {
                topic_code = local_string::get_brief_code(bar_detail.code) + "888";
                PublisherContain::GetInstance().publish(
                        topic::format_min_topic(topic_code, bar_detail.exchange, bar_detail.window),
                        bar_detail.to_tac_json(topic_code));
            }
            PublisherContain::GetInstance().publish(
                    topic::format_min_topic(bar_detail.code, bar_detail.exchange, bar_detail.window),
                    bar_detail.to_tac_json(bar_detail.code));
        }
    }
    EXIT_FUNCTION;
}

void trunc_minute_bar::dump_to_db_batch(TruncMinuteTickDetail &detail) {
    ENTER_FUNCTION;
    mongocxx::options::replace replace_opt;
    replace_opt.upsert(true);
    auto builder = bsoncxx::builder::stream::document{};
    if (detail.date_time.size() < 16) {
        detail.date_time.append(":00");
    }
    auto date_time = ec::Date(detail.date_time, "%Y%m%d %H:%M:%S");
    std::chrono::milliseconds time_value = std::chrono::milliseconds
            (date_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    std::chrono::milliseconds now = std::chrono::milliseconds
            (ec::Date().stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    auto update_data_builder = bsoncxx::builder::stream::document{};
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
            << "money" << detail.money - detail.begin_money
            << "datetime" << bsoncxx::types::b_date(time_value)
            << "insert_time" << bsoncxx::types::b_date(now)
            << bsoncxx::builder::stream::finalize;
    auto conf = bsoncxx::builder::stream::document{} << "windows" << detail.window
                                                     << "trade_date"
                                                     << TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT)
                                                     << "code" << detail.code
                                                     << "datetime" << bsoncxx::types::b_date(time_value)
                                                     << bsoncxx::builder::stream::finalize;
    MongoSync::get()->replaceOneSync(TICK_WINDOWS_COLLECTION, conf, insert_data, replace_opt);
    if (detail.is_domain) {
        auto
                domain_insert_data = bsoncxx::builder::stream::document{}
                << "windows" << detail.window
                << "trade_date" << TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT)
                << "code" << fmt::format("{}888", detail.symbol)
                << "is_domain" << detail.is_domain
                << "open" << local_string::Round(detail.open, 2)
                << "high" << local_string::Round(detail.high, 2)
                << "low" << local_string::Round(detail.low, 2)
                << "close" << local_string::Round(detail.close, 2)
                << "volume" << detail.last_volume - detail.begin_volume
                << "open_interest" << detail.open_interest
                << "money" << detail.money - detail.begin_money
                << "datetime" << bsoncxx::types::b_date(time_value)
                << "insert_time" << bsoncxx::types::b_date(now)
                << bsoncxx::builder::stream::finalize;
        auto domain_conf = bsoncxx::builder::stream::document{} << "windows" << detail.window
                                                                << "trade_date"
                                                                << TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT)
                                                                << "code" << fmt::format("{}888", detail.symbol)
                                                                << "datetime" << bsoncxx::types::b_date(time_value)
                                                                << bsoncxx::builder::stream::finalize;
        MongoSync::get()->replaceOneSync(TICK_WINDOWS_COLLECTION,
                                         domain_conf, domain_insert_data, replace_opt);
    }
    EXIT_FUNCTION;
}

void trunc_minute_bar::Init() {
    load_the_last_minute_bar();
    struct_minute_kline();
    struct_minute_bar_map();
    m_trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");
    auto &config = global_content::GetInstance().get_config();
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

    if (config.contains("time_cycle_list")) {
        cycle_list.clear();
        for (auto &window: config["time_cycle_list"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            cycle_list.push_back(cycle);
        }
    }
    for (auto cycle: cycle_list) {
        minute_bar_map[cycle] = std::unordered_map<std::string, TruncMinuteTickDetail>();
    }
    if (config.contains("pub_interval")) {
        m_publishCheck.set_publish_interval(config["pub_interval"].get<int>());
    } else {
        m_publishCheck.set_publish_interval(0);
    }
    ///日终把数据入库
    global_content::GetInstance().AddTimer("3 20 15 * * * *",
                                           [this] { this->process_min_bar("15:15"); });
}

typedef tick_module_contain<trunc_minute_bar> trunc_minute_tick_contain;

REGISTER(trunc_minute_tick_contain)
