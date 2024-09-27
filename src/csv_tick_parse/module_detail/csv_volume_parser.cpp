//
// Created by admin、 on 2023/3/21.
//

#include <utils/date.h>
#include <utils/InstrumentTradeConfig.h>
#include <utils/local_string.h>
#include <module/register.h>
#include "csv_volume_parser.h"
#include "sql_entity/t_tick_volume_threshold_parser.h"
#include "common/global_content.h"
#include "mongo_header.h"
#include "common/TradeDate.h"

#define VOLUME_BAR_DB "volume_bar"
static std::shared_ptr<list<parse_detail>> static_db_date_list = nullptr;

void volume_parser::Init() {
    ENTER_FUNCTION_INFO;
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    if (config.contains("volume_bar_hold_size")) {
        for (auto &window :config["volume_bar_hold_size"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            windows_cache_map[cycle] = windows_cache();
            auto &cache = windows_cache_map[cycle];
            cache.m_code_volume_threshold.Init(cycle);
        }
    }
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
    EXIT_FUNCTION_INFO;
}

void volume_parser::load_the_last_domain_code() {
    ENTER_FUNCTION_INFO;
    auto trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database("share_db")
            .collection("dominate");
    auto cond_data = bsoncxx::builder::stream::document{}
            << finalize;
    auto results = collection.find(cond_data.view());
   /* mongocxx::pipeline pipe{};
    auto match_doc = make_document(kvp("trade_date", trade_date));
    pipe.match(match_doc.view());

    auto sort_doc = make_document(kvp("symbol", 1),kvp("volume", -1));
    pipe.sort(sort_doc.view());

    auto first_doc = make_document(kvp("$first", "$$ROOT"));
    auto final_doc = make_document(kvp("_id", "$symbol"), kvp("domain_day_bar", first_doc));
    pipe.group(final_doc.view());
    mongocxx::options::aggregate aggregate;
    aggregate.allow_disk_use(true);
    auto results = collection.aggregate(pipe, aggregate);*/
    for (auto &result : results) {
        auto symbol_list = result["data"];
        if (symbol_list.type() != bsoncxx::type::k_array) {
            SPDLOG_ERROR("init symbol_list error ,get data type error :{} ,not k_array", symbol_list.type());
            continue;
        }
        auto symbol_array = symbol_list.get_array();
        for (auto symbol_info :symbol_array.value){
            auto doc = symbol_info.get_document();
            auto std_code = doc.value["std_code"].get_string().value.to_string();
            auto start = doc.value["start"].get_string().value.to_string();
            string end;
            if(doc.value["end"].type() == bsoncxx::type::k_null){
                end = trade_date;
            }else{
                end = doc.value["end"].get_string().value.to_string();
            }
            if(trade_date >= start && trade_date <=end){
                domain_code_set.insert(std_code);
                break;
            }
        }
    }
    SPDLOG_INFO("load domain_code size:{}", domain_code_set.size());
    EXIT_FUNCTION_INFO;
}

bool volume_parser::check_out_time(tick_detail_info &detail) {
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

void volume_parser::dump_to_db_batch(std::shared_ptr<list<parse_detail>> &db_date_list) {
    ENTER_FUNCTION_INFO;
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database("share_db")
            .collection(VOLUME_BAR_DB);
    auto builder = bsoncxx::builder::stream::document{};
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    std::list<bsoncxx::document::value> detail_array;
    try {
        for (auto &detail :*db_date_list) {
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
                detail.end_time = code_str_end_time;
                date_end_time = ec::Date(detail.end_time, "%Y%m%d %H:%M:%S");
            }
            std::chrono::milliseconds end_time_value = std::chrono::milliseconds
                    (date_end_time.stamp() * 1000l
                     + 8 * 60 * 60 * 1000l);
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
                    << "is_domain" <<  is_domain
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

void volume_parser::dump_to_db(parse_detail &detail) {
    ENTER_FUNCTION;
    try {
        if (static_db_date_list == nullptr) {
            static_db_date_list = std::make_shared<list<parse_detail>>();
        }
        static_db_date_list->push_back(detail);
        if (static_db_date_list->size() >= 5000) {
            dump_to_db_batch(static_db_date_list);
            static_db_date_list->clear();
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

void volume_parser::session_end(const string &end_minute) {
    ENTER_FUNCTION;
    try {
        if (static_db_date_list == nullptr) {
            static_db_date_list = std::make_shared<list<parse_detail>>();
        }
        if (!static_db_date_list->empty()) {
            for (auto[key, windows_cache] :windows_cache_map)
                for (auto[key, value] :windows_cache.tick_map) {
                    auto threshold = windows_cache.m_code_volume_threshold.get_code_threshold(value.code);
                    auto end_time = TradeDate::get_minute_str(InstrumentTradeConfig::GetEndTime(value.code));
                    if (value.end_time == end_time) continue;
                    if (value.volume - value.begin_volume < threshold / 2) continue;
                    value.end_time = end_time;
                    static_db_date_list->push_back(value);
                }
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

void volume_parser::update_parse_detail(const tick_detail_info &detail, parse_detail &p_detail) {
    ENTER_FUNCTION;
    p_detail.low = detail.last_price > p_detail.low ? p_detail.low : detail.last_price;
    p_detail.high = detail.last_price > p_detail.high ? detail.last_price : p_detail.high;
    p_detail.close = detail.last_price;
    p_detail.end_time = TradeDate::get_minute_str(detail.update_time);
    p_detail.volume = detail.volume;
    p_detail.money = detail.money;
    p_detail.open_interest = detail.open_interest;
    EXIT_FUNCTION;
}

void volume_parser::fill_detail(const tick_detail_info &detail, parse_detail &p_detail) {
    ENTER_FUNCTION;
    p_detail.code = detail.code;
    p_detail.trade_day = detail.trade_day;
    if (detail.update_time == "20:59:00") {
        p_detail.begin_volume = 0;
        p_detail.begin_time = TradeDate::get_minute_str("21:00:00");
    } else if (detail.update_time == "08:59:00") {
        p_detail.begin_time = TradeDate::get_minute_str("09:00:00");
        p_detail.begin_volume = 0;
    } else {
        p_detail.begin_time = TradeDate::get_minute_str(detail.update_time);
        p_detail.begin_volume = detail.volume;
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

void volume_parser::on_tick(tick_detail_info &detail) {
    ENTER_FUNCTION;
    if (check_out_time(detail)) {
        return;
    }
    for (auto &[window, windows_cache]:windows_cache_map) {
        auto threshold = windows_cache.m_code_volume_threshold.get_code_threshold(detail.code);
        if (threshold == 0)
            continue;
        auto it = windows_cache.tick_map.find(detail.code);
        ///暂时只算有集合竞价的,其他的不算
        if (it == windows_cache.tick_map.end()) {
            if (detail.settle_price != 0) continue;
            parse_detail p_detail;
            p_detail.window = window;
            fill_detail(detail, p_detail);
            windows_cache.tick_map.emplace(detail.code, p_detail);
        } else {
            update_parse_detail(detail, it->second);
            if (detail.volume - it->second.begin_volume >= threshold) {
                dump_to_db(it->second);
                fill_detail(detail, it->second);
            }
        }
    }
    EXIT_FUNCTION;
}

/*typedef tick_module_contain<volume_parser> volume_parser_contain;

REGISTER(volume_parser_contain)*/
