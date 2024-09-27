//
// Created by admin、 on 2023/3/21.
//

#include <utils/date.h>
#include <utils/InstrumentTradeConfig.h>
#include <utils/local_string.h>
#include <module/register.h>
#include <utils/system.h>
#include "main_code_volume_bar.h"
#include "tick_common/global_content.h"
#include "mongo_header.h"
#include "tick_common/TradeDate.h"
#include "utils/process_lock.h"

#define VOLUME_BAR_DB "main_code_volume_bar"
static std::shared_ptr<list<parse_detail>> static_db_date_list = nullptr;

void csv_main_code_volume_bar::init_csv_file() {
    auto trade_date = TradeDate::getTradeDate().format("%Y%m%d");
    string csv_file_path = "/data1/tick_csv/2023";
    std::string tick_info_path = fmt::format("{}/", csv_file_path);
    system_func::_sysmkdir(tick_info_path);
    SPDLOG_INFO("switch_csv_file new file_name:{}", trade_date);
}

void csv_main_code_volume_bar::Init() {
    ENTER_FUNCTION_INFO;
    SPDLOG_INFO("ENTER csv_main_code_volume_bar::Init");
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    if (config.contains("volume_bar_hold_size")) {
        for (auto &window: config["volume_bar_hold_size"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            windows_cache_map[cycle] = windows_cache();
            auto &cache = windows_cache_map[cycle];
            cache.m_code_volume_threshold.Init(cycle);
        }
    }
    m_is_old_tick = TradeDate::getTradeDate().year() < 2020;
    m_batch_size = 10;
    if (config.contains("batch_size")) {
        m_batch_size = config["batch_size"].get<int>();
    }
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database("share_db")
            .collection(VOLUME_BAR_DB);
    auto builder = bsoncxx::builder::stream::document{};
    auto delete_conf = builder
            << "trade_date" << TradeDate::getTradeDate().format("%Y-%m-%d")
            << bsoncxx::builder::stream::finalize;
    collection.delete_many(delete_conf.view());
    load_the_last_domain_code();
    init_csv_file();
    EXIT_FUNCTION_INFO;
}

void csv_main_code_volume_bar::load_the_last_domain_code() {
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

bool csv_main_code_volume_bar::check_out_time(tick_detail_info &detail) {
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

void csv_main_code_volume_bar::dump_to_db_batch(std::shared_ptr<list<parse_detail>> &db_date_list) {
    ENTER_FUNCTION_INFO;
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database("share_db")
            .collection(VOLUME_BAR_DB);
    auto builder = bsoncxx::builder::stream::document{};
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    std::list<bsoncxx::document::value> detail_array;
    try {
        for (auto &detail: *db_date_list) {
            if (detail.end_time.size() < 15 || detail.begin_time.size() < 15) {
                continue;
            }
            auto brief_code = local_string::get_brief_code(detail.code);
            transform(brief_code.begin(), brief_code.end(), brief_code.begin(), ::toupper);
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
                detail.end_time = InstrumentTradeConfig::GetEndTime(code_str_end_time);
                date_end_time = ec::Date(detail.end_time, "%Y%m%d %H:%M:%S");
            }
            if (detail.end_time.size() < 15 || detail.begin_time.size() < 15) {
                continue;
            }
            std::chrono::milliseconds end_time_value = std::chrono::milliseconds
                    (date_end_time.stamp() * 1000l
                     + 8 * 60 * 60 * 1000l);
            if (begin_time_value.count() < 0 || end_time_value.count() < 0) {
                SPDLOG_INFO("get begin_time_value:{} end_time_value:{},code:{},begin_time:{} date_end_time:{}",
                            begin_time_value.count(), end_time_value.count(),
                            detail.code, detail.begin_time, detail.end_time);
            }
/*            if (detail.volume - detail.begin_volume < 0) {
                SPDLOG_INFO("get detail.begin_volume  code:{},begin_time:{} date_end_time:{}",
                            detail.code, detail.volume, detail.begin_volume);
            }*/
            int is_domain = domain_code_set.count(detail.code) == 1 ? 1 : 0;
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
                    << "volume" << detail.volume
                    << "openint" << detail.open_interest
                    << "turnover" << detail.money
                    << "window" << detail.window
                    << "symbol" << brief_code
                    << "is_domain" << is_domain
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
    EXIT_FUNCTION;
}

void csv_main_code_volume_bar::dump_to_db(parse_detail &detail) {
    ENTER_FUNCTION;
    try {
        if (static_db_date_list == nullptr) {
            static_db_date_list = std::make_shared<list<parse_detail>>();
        }
        static_db_date_list->push_back(detail);
/*        if (static_db_date_list->size() >= 5000) {
            dump_to_db_batch(static_db_date_list);
            static_db_date_list->clear();
        }*/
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

void csv_main_code_volume_bar::session_end(const string &end_minute) {
    ENTER_FUNCTION;
    ProcessLock lock;
    lock.try_lock();
    try {
        if (static_db_date_list == nullptr) {
            static_db_date_list = std::make_shared<list<parse_detail>>();
        }
        for (auto &[cycle, windows_cache]: windows_cache_map)
            for (auto &[key, value]: windows_cache.tick_map) {
                auto end_time = TradeDate::get_minute_str(
                        InstrumentTradeConfig::GetEndTime(value.domain_code_parse.parse.code));
                if (value.domain_code_parse.parse.end_time == end_time) {
                    continue;
                }
                SPDLOG_INFO("session_end  code:{},volume:{} begin_volume:{}",
                            value.domain_code_parse.parse.code, value.domain_code_parse.parse.volume,
                            value.domain_code_parse.parse.begin_volume);
                value.domain_code_parse.parse.end_time = end_time;
                calc_new_field(value.domain_code_parse);
                calc_main_code_bar(value);
                static_db_date_list->push_back(value.calc_parse);
            }
        if (!static_db_date_list->empty()) {
            dump_to_db_batch(static_db_date_list);
            static_db_date_list->clear();
            static_db_date_list = nullptr;
        }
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

void csv_main_code_volume_bar::update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail) {
    ENTER_FUNCTION;
    p_detail.low = detail.last_price > p_detail.low ? p_detail.low : detail.last_price;
    p_detail.high = detail.last_price > p_detail.high ? detail.last_price : p_detail.high;
    p_detail.close = detail.last_price;
    p_detail.volume = detail.volume;
    p_detail.money = detail.money;
    p_detail.end_time = detail.update_time;
    p_detail.open_interest = detail.open_interest;
    EXIT_FUNCTION;
}

void csv_main_code_volume_bar::fill_detail(const tick_detail_info &detail, parse_detail &p_detail) {
    ENTER_FUNCTION;
    p_detail.code = detail.code;
    p_detail.trade_day = detail.trade_day;
    p_detail.begin_volume = p_detail.volume;
    if (detail.update_time == "20:59:00") {
        p_detail.begin_time = TradeDate::get_minute_str("21:00:00");
    } else if (detail.update_time == "08:59:00") {
        p_detail.begin_time = TradeDate::get_minute_str("09:00:00");
    } else {
        p_detail.begin_time = TradeDate::get_minute_str(detail.update_time);
    }
    p_detail.end_time = detail.update_time;
    p_detail.low = p_detail.close == 0 ? detail.last_price : p_detail.close;
    p_detail.high = p_detail.close == 0 ? detail.last_price : p_detail.close;
    p_detail.volume = p_detail.close == 0 ? detail.volume : p_detail.volume;
    p_detail.open = p_detail.close == 0 ? detail.last_price : p_detail.close;
    p_detail.close = detail.last_price;
    p_detail.exchange = detail.exchange;
    p_detail.begin_open_interest = p_detail.open_interest;
    EXIT_FUNCTION;
}

bool csv_main_code_volume_bar::is_auction_tick(const tick_detail_info &detail) {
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
void csv_main_code_volume_bar::session_end_trunc(tick_detail_info &detail,
                                                 main_code_detail &main_code_detail) {
    auto hour = detail.update_time.at(1);
    auto last_hour = main_code_detail.domain_code_parse.parse.end_time.at(1);
    if ((hour == '8' || hour == '9') and last_hour != '8' && last_hour != '9') {
        auto end_time = InstrumentTradeConfig::GetNightEndTime(detail.code);
        calc_new_field(main_code_detail.domain_code_parse);
        calc_main_code_bar(main_code_detail);
        dump_to_db(main_code_detail.calc_parse);
        return;
    }
}

void csv_main_code_volume_bar::calc_main_code_bar(main_code_detail &detail) {
    ENTER_FUNCTION;
    int64_t all_volume;
    if (detail.calc_parse.begin_time.empty()) {
        detail.calc_parse = detail.domain_code_parse.parse;
        detail.calc_parse.code = fmt::format("{}999", common::get_brief_code(detail.domain_code_parse.parse.code));
    }
    detail.calc_parse.begin_time = detail.domain_code_parse.parse.begin_time;
    detail.calc_parse.end_time = detail.domain_code_parse.parse.end_time;
    detail.calc_parse.dur_sec = detail.domain_code_parse.parse.dur_sec;
    auto &parse = detail.calc_parse;
    parse.code = fmt::format("{}999", common::get_brief_code(detail.domain_code_parse.parse.code));
    all_volume = detail.domain_code_parse.parse.volume;
    parse.volume = detail.domain_code_parse.parse.volume - detail.domain_code_parse.parse.begin_volume;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse.volume += code_detail.parse.volume - code_detail.parse.begin_volume;
        all_volume += code_detail.parse.volume;
    }
/*    if(parse.code == "rb.999"){
        SPDLOG_INFO("get parse.volume:{} domain_volume:{}", parse.volume,detail.domain_code_parse.parse.volume - detail.domain_code_parse.parse.begin_volume);
    }*/
    parse.open_interest =
            detail.domain_code_parse.parse.open_interest - detail.domain_code_parse.parse.begin_open_interest;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse.open_interest += code_detail.parse.open_interest - code_detail.parse.begin_open_interest;
    }
    if (parse.open == 0) {
        parse.open = detail.domain_code_parse.parse.open;
        auto open_volume = detail.domain_code_parse.parse.open *
                           (detail.domain_code_parse.parse.volume);
        for (auto &[code, code_detail]: detail.other_code_parse) {
            open_volume += code_detail.parse.open * (code_detail.parse.volume);
        }
        if (parse.volume != 0) {
            parse.open = open_volume / all_volume;
        }
    }
    parse.close = detail.domain_code_parse.parse.close;
    auto close_volume = detail.domain_code_parse.parse.close *
                        (detail.domain_code_parse.parse.volume);
    for (auto &[code, code_detail]: detail.other_code_parse) {
        close_volume += code_detail.parse.close * (code_detail.parse.volume);;
    }
    if (parse.volume != 0) {
        parse.close = close_volume / all_volume;
    }

    parse.low = detail.domain_code_parse.parse.low;
    auto low_volume = detail.domain_code_parse.parse.low *
                      (detail.domain_code_parse.parse.volume);
    for (auto &[code, code_detail]: detail.other_code_parse) {
        low_volume += code_detail.parse.low * (code_detail.parse.volume );;
    }
    if (parse.volume != 0) {
        parse.low = low_volume / all_volume;
    }

    parse.high = detail.domain_code_parse.parse.high;
    auto high_volume = detail.domain_code_parse.parse.high *
                       (detail.domain_code_parse.parse.volume);
    for (auto &[code, code_detail]: detail.other_code_parse) {
        high_volume += code_detail.parse.high * (code_detail.parse.volume);;
    }
    if (parse.volume != 0) {
        parse.high = high_volume / all_volume;
    }
    parse._hit_volume = detail.domain_code_parse.parse._hit_volume;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse._hit_volume += code_detail.parse._hit_volume;
    }
    parse._lift_volume = detail.domain_code_parse.parse._lift_volume;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse._lift_volume += code_detail.parse._lift_volume;
    }
    parse._hit_OI_volume = detail.domain_code_parse.parse._hit_OI_volume;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse._hit_OI_volume += code_detail.parse._hit_OI_volume;
    }
    parse._lift_OI_volume = detail.domain_code_parse.parse._lift_OI_volume;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse._lift_OI_volume += code_detail.parse._lift_OI_volume;
    }
    parse._hit_close_OI = detail.domain_code_parse.parse._hit_close_OI;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse._hit_close_OI += code_detail.parse._hit_close_OI;
    }
    parse._lift_close_OI = detail.domain_code_parse.parse._lift_close_OI;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse._lift_close_OI += code_detail.parse._lift_close_OI;
    }
    parse._hit_open_OI = detail.domain_code_parse.parse._hit_open_OI;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse._hit_open_OI += code_detail.parse._hit_open_OI;
    }
    parse._lift_open_OI = detail.domain_code_parse.parse._lift_open_OI;
    for (auto &[code, code_detail]: detail.other_code_parse) {
        parse._lift_open_OI += code_detail.parse._lift_open_OI;
    }
    EXIT_FUNCTION;
}

void csv_main_code_volume_bar::reset_main_code_bar(main_code_detail &detail, tick_detail_info &tick_detail) {
    fill_detail(tick_detail, detail.domain_code_parse.parse);
    if(detail.domain_code_parse.parse.begin_volume == 0){
        detail.domain_code_parse.parse.begin_volume = tick_detail.volume;
    }
    detail.domain_code_parse.range.reset_delta();
    for (auto &[code, code_detail]: detail.other_code_parse) {
        fill_detail(tick_detail, code_detail.parse);
        code_detail.range.reset_delta();
    }
}

void csv_main_code_volume_bar::on_tick(tick_detail_info &detail) {
    ENTER_FUNCTION;
    if (check_out_time(detail)) {
        return;
    }
    bool is_domain = domain_code_set.count(detail.code) == 1;
    auto brief_code = local_string::get_brief_code(detail.code);
    if (is_auction_tick(detail)) {
        if (is_domain) {
            for (auto &[window, windows_cache]: windows_cache_map) {
                auto it = windows_cache.tick_map.find(brief_code);
                if (it != windows_cache.tick_map.end()) {
                    session_end_trunc(detail, it->second);
/*                    reset_main_code_bar(it->second, detail);*/
                }
                windows_cache.tick_map.erase(brief_code);
            }
        }
        return;
    }
    if (m_is_old_tick) {
        detail.volume = detail.volume / 2;
        detail.money = detail.money / 2;
    }
    for (auto &item: windows_cache_map) {
        auto &window = item.first;
        auto &windows_cache = item.second;
        auto it = windows_cache.tick_map.find(brief_code);
        ///暂时只算有集合竞价的,其他的不算
        if (it == windows_cache.tick_map.end()) {
            windows_cache.tick_map[brief_code] = main_code_detail();
            if (detail.settle_price != 0) continue;
            if (is_domain) {
                auto &_detail = windows_cache.tick_map[brief_code].domain_code_parse;
                _detail.parse.window = window;
                fill_detail(detail, _detail.parse);
                if(_detail.parse.begin_volume == 0){
                    _detail.parse.begin_volume = detail.volume;
                    _detail.parse.begin_open_interest = detail.open_interest;
                }
                volume_range_on_tick(detail, _detail.range, window);
            } else {
                code_detail p_detail;
                p_detail.parse.window = window;
                fill_detail(detail, p_detail.parse);
                if(p_detail.parse.begin_volume == 0){
                    p_detail.parse.begin_volume = detail.volume;
                    p_detail.parse.begin_open_interest = detail.open_interest;
                }
                volume_range_on_tick(detail, p_detail.range, window);
                windows_cache.tick_map[brief_code].other_code_parse.emplace(detail.code, p_detail);
            }
        } else {
            if (!is_domain) {
                auto other_it = it->second.other_code_parse.find(detail.code);
                if (other_it == it->second.other_code_parse.end()) {
                    it->second.other_code_parse[detail.code] = code_detail();
                    it->second.other_code_parse[detail.code].parse.window = window;
                    fill_detail(detail, it->second.other_code_parse[detail.code].parse);
                    if(it->second.other_code_parse[detail.code].parse.begin_volume == 0){
                        it->second.other_code_parse[detail.code].parse.begin_volume = detail.volume;
                        it->second.other_code_parse[detail.code].parse.begin_open_interest = detail.open_interest;
                    }
                    volume_range_on_tick(detail, it->second.other_code_parse[detail.code].range, window);
                } else {
                    update_parse_detail(detail, other_it->second.parse);
                    volume_range_on_tick(detail, other_it->second.range, window);
                }
                continue;
            }
            if (it->second.domain_code_parse.parse.begin_time.empty()) {
                auto &_detail = windows_cache.tick_map[brief_code].domain_code_parse;
                _detail.parse.window = window;
                fill_detail(detail, _detail.parse);
                if(_detail.parse.begin_volume == 0){
                    _detail.parse.begin_volume = detail.volume;
                    _detail.parse.begin_open_interest = detail.open_interest;
                }
                volume_range_on_tick(detail, _detail.range, window);
                continue;
            }
            auto threshold = windows_cache.m_code_volume_threshold.get_code_threshold(detail.code);
            if (threshold == 0)
                continue;
            ///处理夜间数据的截断
/*            SPDLOG_INFO("into main process");*/
            auto hour = detail.update_time.at(1);
            auto last_hour = it->second.domain_code_parse.parse.end_time.at(1);
            if (((hour == '8' || hour == '9') and last_hour != '8' && last_hour != '9')
                || detail.update_time == "08:59:00" || detail.update_time == "20:59:00") {
                auto end_time = InstrumentTradeConfig::GetNightEndTime(detail.code);
                it->second.domain_code_parse.parse.end_time = TradeDate::get_minute_str(end_time);
                calc_new_field(it->second.domain_code_parse);
                 calc_main_code_bar(it->second);
                dump_to_db(it->second.calc_parse);
                windows_cache.tick_map.erase(it);
                windows_cache.tick_map[brief_code] = main_code_detail();
                auto &_detail = windows_cache.tick_map[brief_code].domain_code_parse;
                _detail.parse.window = window;
                fill_detail(detail, _detail.parse);
                if(_detail.parse.begin_volume == 0){
                    _detail.parse.begin_volume = detail.volume;
                    _detail.parse.begin_open_interest = detail.open_interest;
                }
                volume_range_on_tick(detail, _detail.range, window);
                continue;
            }
            ///end
            update_parse_detail(detail, it->second.domain_code_parse.parse);
            volume_range_on_tick(detail, it->second.domain_code_parse.range, window);
            if (detail.volume - it->second.domain_code_parse.parse.begin_volume >= threshold) {
                if (detail.update_time == "08:59:00" || detail.update_time == "20:59:00")
                    continue;
                it->second.domain_code_parse.parse.end_time = TradeDate::get_minute_str(detail.update_time);
                calc_new_field(it->second.domain_code_parse);
                calc_main_code_bar(it->second);
                dump_to_db(it->second.calc_parse);
                it->second.calc_parse.open = it->second.calc_parse.close;
                reset_main_code_bar(it->second, detail);
            }
        }
    }
    EXIT_FUNCTION;
}

void csv_main_code_volume_bar::price_range_on_tick(const tick_detail_info &pDepthMarketData) {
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

void csv_main_code_volume_bar::volume_range_on_tick(const tick_detail_info &detail, range_delta &range, int window) {
    ENTER_FUNCTION;
    range.fit(detail.code, detail.money, detail.volume, detail.open_interest, detail.ask_price,
              detail.bid_price, detail.update_time);
    EXIT_FUNCTION;
}

void csv_main_code_volume_bar::calc_new_field(code_detail &detail) {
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

void csv_main_code_volume_bar::dump_volume_threshold_to_db() {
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

typedef tick_module_contain<csv_main_code_volume_bar> csv_main_code_volume_bar_contain;

REGISTER(csv_main_code_volume_bar_contain)
