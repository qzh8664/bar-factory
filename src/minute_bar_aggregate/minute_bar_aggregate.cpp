//
// Created by admin、 on 2023/5/9.
//

#include "minute_bar_aggregate.h"
#include "common/global_content.h"
#include "common/mongo_header.h"
#include "mongocxx/pool.hpp"
#include "common/const_value.h"
#include "common/mongo_tool.h"
#include <fstream>
#include <utility>
#include <minute_bar_aggregate/common/TradeDate.h>
#include <utils/system.h>
#include <utils/local_string.h>
#include <utils/InstrumentTradeConfig.h>

#define TICK_SCHEME "share_db"
#define TICK_COLLECTION "fu_minbar"
#define TICK_WINDOWS_COLLECTION "fu_windows_min_bar"

void minute_bar_aggregate::process_minute_bar(const MinuteBar &minute_bar) {
    auto tail = minute_bar.code.substr(minute_bar.code.length() - 4, 4);
    if (tail == "8888" || tail == "9999") {
        return;
    }
    for (auto cycle :cycle_list) {
        auto it = last_minute_bar_cache.find(cycle);
        if (it == last_minute_bar_cache.end()) {
            last_minute_bar_cache.emplace(cycle, minute_bar);
            continue;
        }
        if (it->second.code != minute_bar.code) {
            last_minute_bar_cache[cycle] = minute_bar;
            continue;
        }
//        auto &cycle_time_set = g_cycle_map[cycle];
        try {
            auto &cycle_time_set = get_cycle_time_set(minute_bar.code, cycle);
            it->second.high = minute_bar.high > it->second.high ? minute_bar.high : it->second.high;
            it->second.low = minute_bar.low < it->second.low ? minute_bar.low : it->second.low;
            it->second.volume += minute_bar.volume;
            if (cycle_time_set.count(minute_bar.time) != 0) {
                it->second.cycle = cycle;
                it->second.close = minute_bar.close;
                it->second.open_int = minute_bar.open_int;
                it->second.money = minute_bar.money;
                it->second.time = minute_bar.time;
                it->second.date_time = minute_bar.date_time;
//                dump_to_file(cycle, it->second);
                dump_to_db(cycle, it->second);
                it->second = minute_bar;
                it->second.open = minute_bar.close;
                it->second.high = minute_bar.close;
                it->second.low = minute_bar.close;
                it->second.volume = 0;
            }
        } catch (ctp_app::CtpError &e) {
            SPDLOG_INFO("catch CtpError msg:{}", e.what());
        }
    }
}

void minute_bar_aggregate::load_minute_bar(const string &trade_date) {
//    switch_day(trade_date);
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    mongocxx::collection collection = conn->database("share_db")
            .collection("fu_minbar");
    auto cond_data = bsoncxx::builder::stream::document{}
            << "trade_date" << trade_date
            << finalize;
    auto order = document{} << "code" << 1 << "datetime" << 1 << finalize;
    auto field = document{} << "_id" << 0 << "jq_code" << 0 << finalize;
    mongocxx::options::find opts = mongocxx::options::find{};
    opts.sort(order.view()).projection(field.view());
    opts.allow_disk_use(true);
    auto result_list = collection.find(cond_data.view(), opts);
    MinuteBar minute_bar;
    for (auto &result:result_list) {

        minute_bar.code = result["code"].get_string().value.to_string();
        minute_bar.trade_date = result["trade_date"].get_string().value.to_string();
        minute_bar.date_time = result["datetime"].get_date().value;
        try {
            minute_bar.open = MONGO_TOOL::getBsonDoubleValue(result["open"]);
            minute_bar.close = MONGO_TOOL::getBsonDoubleValue(result["close"]);
            minute_bar.high = MONGO_TOOL::getBsonDoubleValue(result["high"]);
            minute_bar.low = MONGO_TOOL::getBsonDoubleValue(result["low"]);
            minute_bar.open_int = MONGO_TOOL::getBsonInt64Value(result["open_interest"]);
            minute_bar.volume = MONGO_TOOL::getBsonInt64Value(result["volume"]);
            minute_bar.time = MONGO_TOOL::getBsonInt64Value(result["time"]);
            minute_bar.money = MONGO_TOOL::getBsonInt64Value(result["money"]);
            if (result["date"].type() == bsoncxx::type::k_utf8) {
                minute_bar.date = stoi(result["date"].get_string().value.to_string());
            } else {
                minute_bar.date = MONGO_TOOL::getBsonInt64Value(result["date"]);
            }
            process_minute_bar(minute_bar);
        } catch (ctp_app::CtpError &e) {
            SPDLOG_ERROR("call process_minute_bar errmsg:{}", e.what());
        }
        catch (...) {
            SPDLOG_ERROR("call process_minute_bar un konw error");
        }
    }
    if (!m_bar_data_list.empty()) {
        dump_to_db_batch();
        m_bar_data_list.clear();
    }
}

void minute_bar_aggregate::delete_db_date(const string &trade_date) {
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection(TICK_WINDOWS_COLLECTION);
    auto builder = bsoncxx::builder::stream::document{};
    auto delete_data_builder = bsoncxx::builder::stream::document{};
    auto delete_conf = builder
            << "trade_date" << trade_date
            << bsoncxx::builder::stream::finalize;
    collection.delete_many(delete_conf.view());
}

void minute_bar_aggregate::dump_to_db_batch() {
    ENTER_FUNCTION;
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection(TICK_WINDOWS_COLLECTION);
    auto builder = bsoncxx::builder::stream::document{};
    std::list<bsoncxx::document::value> detail_array;
    try {
        for (auto &detail :m_bar_data_list) {
            auto update_data_builder = bsoncxx::builder::stream::document{};
            auto
                    insert_data = builder
                    << "windows" << detail.cycle
                    << "trade_date" << detail.trade_date
                    << "code" << detail.code
                    << "open" << local_string::Round(detail.open, 2)
                    << "high" << local_string::Round(detail.high, 2)
                    << "low" << local_string::Round(detail.low, 2)
                    << "close" << local_string::Round(detail.close, 2)
                    << "volume" << detail.volume
                    << "open_interest" << detail.open_int
                    << "money" << detail.money
                    << "datetime" << bsoncxx::types::b_date(detail.date_time)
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

void minute_bar_aggregate::dump_to_db(int cycle, const MinuteBar &minute_bar) {
    m_bar_data_list.push_back(minute_bar);
    if (m_bar_data_list.size() >= 1000) {
        dump_to_db_batch();
        m_bar_data_list.clear();
    }
}

void minute_bar_aggregate::dump_to_file(int cycle, const MinuteBar &minute_bar) {
    auto it = fd_map.find(cycle);
    if (it == fd_map.end()) return;
    auto &fd = it->second;
    auto buf = fmt::format("{},{},{},{},{},{},{},{},{},{},{}", minute_bar.code,
                           minute_bar.trade_date,
                           minute_bar.date_time.count(),
                           minute_bar.date,
                           minute_bar.time,
                           minute_bar.open,
                           minute_bar.close,
                           minute_bar.high,
                           minute_bar.low,
                           minute_bar.open_int,
                           minute_bar.volume);
    fd << buf << endl;
}

void minute_bar_aggregate::switch_day(const string &trade_date) {
    for (auto &fd:fd_map) {
        fd.second.close();
    }
    fd_map.clear();
    for (auto cycle :cycle_list) {
        auto file_path = fmt::format("{}/{}/minute_bar_{}.csv",
                                     base_dir,
                                     cycle,
                                     trade_date);
        fd_map[cycle] = std::ofstream();
        auto fd_it = fd_map.find(cycle);
        fd_it->second.open(file_path, ios::trunc);
    }
}

std::set<int> &minute_bar_aggregate::get_cycle_time_set(const string &code, int cycle) {
    return InstrumentTradeConfig::get_cycle_bar_time(code, cycle);
}

void minute_bar_aggregate::init() {
    auto &config = global_content::GetInstance().get_config();
    base_dir = config["base_dir"];
}

int main(int argc, char *argv[]) {
    std::string begin_day;
    if (argc != 2) {
        auto now = ec::Date();
        auto last_day = now + ec::Duration(-5, ec::Duration::Day);
        begin_day = last_day.format("%Y-%m-%d");
    } else {
        begin_day = argv[1];
    }
    global_content::GetInstance().init();
    TradeDate::init();
    auto common_uri = global_content::GetInstance().get_config()["mongodb"]["common_uri"].get<string>();
    InstrumentTradeConfig::Init(common_uri);
    auto str_v = InstrumentTradeConfig::get_trade_time_dur_second("rb2401", "09:00:02", "10:50:00");
    printf("%lld\n", str_v);
/*    auto str_v_W = InstrumentTradeConfig::get_cycle_bar_str_time("rb2401", 5);
    for (const auto &time : str_v_W) {
        printf("%s\n", time.c_str());
    }*/
    return 0 ;
    auto &cycle_time_set = InstrumentTradeConfig::get_all_cycle_time();
/*    auto conn = global_content::GetInstance().GetMongodbConn();
    mongocxx::collection collection = conn->database("share_db")
            .collection("cycle_time");
    for (auto &cycle_set: cycle_time_set) {
        auto symbol = cycle_set.first;
        for (auto &cycle_time : cycle_set.second) {
            for (auto &time : cycle_time.second) {
                auto log_data = document{}
                        << "cycle" << cycle_time.first
                        << "symbol" << symbol
                        << "time" << time
                        << finalize;
                collection.insert_one(log_data.view());
            }
        }
    }*/
    struct my_class {
        my_class(string basicString) : cc(std::move(basicString)) {};
        string cc;
    };
    std::unordered_map<string, my_class> aa;
    int count = 100;
    while (count-- > 0) {
        aa.emplace(std::to_string(count), my_class(std::to_string(count)));
    };
    for (auto it = aa.begin();it != aa.end();) {
        std::cout << it->second.cc << std::endl;
        aa.erase(it++);
    }
    return 0;
    auto &all_trade_date_list = TradeDate::GetAllDate();
    minute_bar_aggregate aggregate{};
    aggregate.init();
    for (auto &item: all_trade_date_list) {
        auto str_trade_date = item.format("%Y-%m-%d");
        if (str_trade_date >= begin_day && str_trade_date <= ec::Date().format("%Y-%m-%d")) {
            SPDLOG_INFO("load bar for trade_day:{}", str_trade_date);
            aggregate.delete_db_date(str_trade_date);
            aggregate.load_minute_bar(str_trade_date);
        }
    }
//    aggregate.load_minute_bar(begin_day);
    return 0;
}
