//
// Created by xyd on 2024/8/15.
//

#include "csv_volume_bar_tick_split.h"
#include <utils/date.h>
#include <utils/InstrumentTradeConfig.h>
#include <utils/local_string.h>
#include <module/register.h>
#include <utils/system.h>
#include "common/global_content.h"
#include "mongo_header.h"
#include "common/TradeDate.h"
#include "utils/process_lock.h"
#include "high_level_bar_composite.h"

#define VOLUME_BAR_DB "volume_bar_split_tick"
static std::shared_ptr<list<parse_detail>> static_db_date_list = nullptr;

void CsvVolumeBarTickSplit::init_csv_file() {
    auto trade_date = TradeDate::getTradeDate().format("%Y%m%d");
    string csv_file_path = "/data1/tick_csv/2023";
    std::string tick_info_path = fmt::format("{}/", csv_file_path);
    system_func::_sysmkdir(tick_info_path);
    SPDLOG_INFO("switch_csv_file new file_name:{}", trade_date);
}

void CsvVolumeBarTickSplit::Init() {
    ENTER_FUNCTION_INFO;
    SPDLOG_INFO("ENTER CsvVolumeBarTickSplit::Init");
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    std::vector<int> cycle_list;
    if (config.contains("volume_bar_hold_size")) {
        for (auto &window: config["volume_bar_hold_size"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            if(cycle == 1) continue;
            cycle_list.push_back(cycle);
        }
        m_bar_composite.set_window_list(cycle_list);
    }
    m_code_volume_threshold.Init(1);
    m_is_old_tick = TradeDate::getTradeDate().year() < 2020;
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

void CsvVolumeBarTickSplit::load_the_last_domain_code() {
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

bool CsvVolumeBarTickSplit::check_out_time(tick_detail_info &detail) {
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
    if (detail.update_time > "03:00:00" && detail.update_time < "08:59:00") {
        return true;
    }
    if (detail.update_time > "16:00:00" && detail.update_time < "20:59:00") {
        return true;
    }
    return false;
}

void CsvVolumeBarTickSplit::dump_to_db_batch(std::shared_ptr<list<parse_detail>> &db_date_list) {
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
//            transform(brief_code.begin(), brief_code.end(), brief_code.begin(), ::toupper);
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
            if (detail.volume - detail.begin_volume < 0) {
                SPDLOG_INFO("get detail.begin_volume  code:{},begin_time:{} date_end_time:{}",
                            detail.code, detail.volume, detail.begin_volume);
            }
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
                    << "volume" << detail.volume - detail.begin_volume
                    << "openint" << detail.open_interest - detail.begin_open_interest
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
    collection.insert_many(m_db_data_list_cache);
    EXIT_FUNCTION;
}

void CsvVolumeBarTickSplit::dump_to_db(parse_detail &detail,bool is_end) {
    ENTER_FUNCTION;
    try {
        if (static_db_date_list == nullptr) {
            static_db_date_list = std::make_shared<list<parse_detail>>();
        }
        m_db_data_list_cache.splice(m_db_data_list_cache.end(), bar_composite(detail,is_end));
        static_db_date_list->push_back(detail);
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

void CsvVolumeBarTickSplit::session_end(const string &end_minute) {
    ENTER_FUNCTION;
    ProcessLock lock;
    lock.try_lock();
    try {
        if (static_db_date_list == nullptr) {
            static_db_date_list = std::make_shared<list<parse_detail>>();
        }
        for (auto &[key, value]: tick_map) {
            auto end_time = TradeDate::get_minute_str(InstrumentTradeConfig::GetEndTime(value.parse.code));
            if (value.parse.end_time == end_time) {
                continue;
            }
            SPDLOG_INFO("session_end  code:{},volume:{} begin_volume:{}",
                        value.parse.code, value.parse.volume, value.parse.begin_volume);
            value.parse.end_time = end_time;
            calc_new_field(value);
            m_db_data_list_cache.splice(m_db_data_list_cache.end(), bar_composite(value.parse,true));
            static_db_date_list->push_back(value.parse);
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

void CsvVolumeBarTickSplit::update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail) {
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

void CsvVolumeBarTickSplit::fill_detail(const tick_detail_info &detail, parse_detail &p_detail) {
    ENTER_FUNCTION;
    p_detail.code = detail.code;
    p_detail.trade_day = detail.trade_day;
    p_detail.begin_volume = detail.volume;
    if (detail.update_time >= "20:59:00" && detail.update_time < "21:00:00") {
        p_detail.begin_time = TradeDate::get_minute_str("21:00:00");
    } else if (detail.update_time >= "08:59:00" && detail.update_time < "09:00:00") {
        p_detail.begin_time = TradeDate::get_minute_str("09:00:00");
    } else if (detail.update_time >= "09:29:00" && detail.update_time < "09:30:00" && detail.exchange == "CFFEX") {
        p_detail.begin_time = TradeDate::get_minute_str("09:30:00");
    } else {
        p_detail.begin_time = TradeDate::get_minute_str(detail.update_time);
    }
    p_detail.end_time = detail.update_time;
    p_detail.low = detail.last_price;
    p_detail.high = detail.last_price;
    p_detail.volume = detail.volume;
    p_detail.open = detail.last_price;
    p_detail.exchange = detail.exchange;
    p_detail.begin_open_interest = detail.open_interest;
    p_detail.open_interest = detail.open_interest;
    EXIT_FUNCTION;
}

bool CsvVolumeBarTickSplit::is_auction_tick(const tick_detail_info &detail) {
    auto it = begin_time_map.find(detail.code);
    if (it == begin_time_map.end()) {
        auto begin_time = InstrumentTradeConfig::GetBeginTime(detail.code);
        begin_time_map[detail.code] = begin_time;
        if ((detail.update_time == "09:29:00" && begin_time == "09:30:00") ||
            (detail.update_time >= "08:59:00" && it->second < "09:00:00")
            || (detail.update_time >= "20:59:00" && it->second < "21:00:00")) {
            return true;
        }
    } else {
        if ((detail.update_time == "09:29:00" && it->second == "09:30:00") ||
                (detail.update_time >= "08:59:00" && it->second < "09:00:00")
            || (detail.update_time >= "20:59:00" && it->second < "21:00:00")) {
            return true;
        }
    }
    return false;
}

///处理夜盘数据结束
bool CsvVolumeBarTickSplit::session_end_trunc(tick_detail_info &detail,
                                              const unordered_map<string, code_detail>::iterator &it) {
    auto hour = detail.update_time.at(1);
    auto last_hour = it->second.parse.end_time.at(1);
    if ((hour == '8' || hour == '9') and last_hour != '8' && last_hour != '9') {
        auto end_time = InstrumentTradeConfig::GetNightEndTime(detail.code);
        if (TradeDate::get_minute_str(end_time) < it->second.parse.begin_time) {
            auto tick_time = ec::Date(TradeDate::get_minute_str( it->second.parse.end_time), "%Y%m%d %H:%M:%S");
            while (tick_time.minute() % 30 != 0) {
                tick_time = tick_time.add(ec::Duration(1, ec::Duration::Minute));
            }
            tick_time.setSecond(0);
            it->second.parse.end_time = TradeDate::get_minute_str(tick_time.format("%H:%M:%S"));
        }else{
            it->second.parse.end_time = TradeDate::get_minute_str(end_time);
        }
        calc_new_field(it->second);
        dump_to_db(it->second.parse,true);
        return true;
    }
    return false;
}

void CsvVolumeBarTickSplit::on_tick(tick_detail_info &detail) {
    ENTER_FUNCTION;
    if (check_out_time(detail)) {
        return;
    }
    auto tick_hour = detail.update_time.at(1);
    if (tick_hour == '8' || tick_hour == '9') {
        auto it = tick_map.find(detail.code);
        if (it != tick_map.end()) {
            if (session_end_trunc(detail, it)) {
                tick_map.erase(detail.code);
            }
        }
    }
    if (m_is_old_tick && detail.exchange != "CFFEX") {
        detail.volume = detail.volume / 2;
        detail.money = detail.money / 2;
    }
    auto brief_code = local_string::get_brief_code(detail.code);
    auto threshold = m_code_volume_threshold.get_code_threshold(detail.code);
    if (threshold == 0) {
        SPDLOG_INFO("on_tick  threshold is zero continue");
        return;
    }
    auto it = tick_map.find(detail.code);
    ///暂时只算有集合竞价的,其他的不算
    if (it == tick_map.end()) {
        code_detail p_detail;
        p_detail.parse.window = 1;
        p_detail.parse.is_domain = domain_code_set.count(detail.code) == 1 ? 1 : 0;
        p_detail.parse.symbol = local_string::get_brief_code(detail.code);
        fill_detail(detail, p_detail.parse);
        volume_range_on_tick(detail, p_detail.range, 1);
        tick_map.emplace(detail.code, p_detail);
    } else {
        bool is_recall_tick = false;
        if (detail.volume - it->second.parse.begin_volume >= threshold) {
            auto new_tick_detail = detail;
            if(detail.volume - it->second.parse.begin_volume > threshold){
                is_recall_tick = true;
                new_tick_detail.volume = it->second.parse.begin_volume + threshold;
                new_tick_detail.open_interest = it->second.parse.open_interest +
                        (detail.open_interest - it->second.parse.open_interest)
                        * (new_tick_detail.volume - it->second.parse.volume) / (detail.volume - it->second.parse.volume);
                update_parse_detail(new_tick_detail, it->second.parse);
                volume_range_on_tick(new_tick_detail, it->second.range, 1);
            }else{
                update_parse_detail(detail, it->second.parse);
                volume_range_on_tick(detail, it->second.range, 1);
            }
            if (detail.update_time == "08:59:00" || detail.update_time == "20:59:00")
                return;
            it->second.parse.end_time = TradeDate::get_minute_str(detail.update_time);
            calc_new_field(it->second);
            dump_to_db(it->second.parse,false);
            fill_detail(new_tick_detail, it->second.parse);
            SPDLOG_INFO("begin_volume:{} threshold:{} volume:{}",it->second.parse.begin_volume,threshold,detail.volume);
            if(is_recall_tick){
                if (m_is_old_tick && detail.exchange != "CFFEX") {
                    detail.volume = detail.volume * 2;
                    detail.money = detail.money * 2;
                }
                on_tick(detail);
            }
        }else{
            update_parse_detail(detail, it->second.parse);
            volume_range_on_tick(detail, it->second.range, 1);
        }
    }
    EXIT_FUNCTION;
}

void CsvVolumeBarTickSplit::price_range_on_tick(const tick_detail_info &pDepthMarketData) {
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

void CsvVolumeBarTickSplit::volume_range_on_tick(const tick_detail_info &detail, range_delta &range, int window) {
    ENTER_FUNCTION;
    range.fit(detail.code, detail.money, detail.volume, detail.open_interest, detail.ask_price,
              detail.bid_price, detail.update_time);
    EXIT_FUNCTION;
}

void CsvVolumeBarTickSplit::calc_new_field(code_detail &detail) {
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
list<bsoncxx::document::value> CsvVolumeBarTickSplit::bar_composite(parse_detail &p_detail,bool is_end){
    ENTER_FUNCTION_INFO;
    OneMinuteBar bar;
    bar.code = p_detail.code;
    bar.date_time = p_detail.begin_time;
    bar.exchange = p_detail.exchange;
    bar.open = p_detail.open;
    bar.high = p_detail.high;
    bar.low = p_detail.low;
    bar.close = p_detail.close;
    bar.turnover = p_detail.money;
    bar.open_interest = p_detail.open_interest;
    bar.trade_day = p_detail.trade_day;
    bar.dur_sec = p_detail.dur_sec;
    bar.begin_time = p_detail.begin_time;
    bar.end_time = p_detail.end_time;
    bar.is_domain = p_detail.is_domain;
    bar.symbol = p_detail.symbol;
    bar.volume = p_detail.volume - p_detail.begin_volume;
    bar.turnover = p_detail.money;
    bar._lift_volume = p_detail._lift_volume;
    bar._hit_volume = p_detail._hit_volume;
    bar._lift_OI_volume = p_detail._lift_OI_volume;
    bar._hit_OI_volume = p_detail._hit_OI_volume;
    bar._lift_open_OI = p_detail._lift_open_OI;
    bar._lift_close_OI = p_detail._lift_close_OI;
    bar._hit_open_OI = p_detail._hit_open_OI;
    bar._hit_close_OI = p_detail._hit_close_OI;
    return m_bar_composite.on_one_minute_bar(bar,is_end);
}
typedef tick_module_contain<CsvVolumeBarTickSplit> CsvVolumeBarTickSplitContain;

REGISTER(CsvVolumeBarTickSplitContain)
