//
// Created by admin、 on 2023/1/9.
//
#include <utils/system.h>
#include <utils/InstrumentTradeConfig.h>
#include <tick_up/common/global_content.h>
#include "common/csv.h"
#include "tick_csv.h"
#include "tick_csv_up.h"
#include "spdlog/spdlog.h"
#include "common/TradeDate.h"
#include "mongo_header.h"

#include<random>
#include<time.h>

#define BASE_DIR "/data1/tick_csv"
#define TICK_SCHEME "mddb"
#define TICK_COLLECTION "tick_data"
std::list<bsoncxx::document::value> g_detail_array;
static int64 up_count = 0;
static int64 time_delta = 0;
std::default_random_engine int_random;

void insert_to_db() {
    ENTER_FUNCTION;
    up_count += g_detail_array.size();
    if (up_count % 30000 == 0) {
        SPDLOG_INFO("tick_up count:{}", up_count);
    }
    if (g_detail_array.empty()) return;
    try {
        mongocxx::options::insert options;
        options.ordered(false);
        auto conn = global_content::GetInstance().GetMongodbConn();
        auto collection = conn->database(TICK_SCHEME)
                .collection(TICK_COLLECTION);
        collection.insert_many(g_detail_array, options);
    }
    catch (exception &e) {
        SPDLOG_ERROR("dump_to_db_batch error errmsg:{}", e.what());

    } catch (...) {
        SPDLOG_ERROR("dump_to_db_batch error");
    }
    g_detail_array.clear();
}

void dump_to_db(const tick_db &db) {
    auto builder = bsoncxx::builder::stream::document{};
    auto insert_data = builder
            << "trade_date" << db.TradingDay
            << "symbol" << db.InstrumentID
            << "datetime" << bsoncxx::types::b_date(std::chrono::milliseconds(db.time_stamp))
            << "exchange" << db.ExchangeID
            << "last_price" << db.LastPrice
            << "pre_settlement_price" << db.PreSettlementPrice
            << "pre_close_price" << db.PreClosePrice
            << "pre_open_interest" << db.PreOpenInterest
            << "open_price" << db.OpenPrice
            << "highest_price" << db.HighestPrice
            << "lowest_price" << db.LowestPrice
            << "volume" << db.Volume
            << "turnover" << db.Turnover
            << "open_interest" << db.OpenInterest
            << "close_price" << db.ClosePrice
            << "settlement_price" << db.SettlementPrice
            << "upper_limit_price" << db.UpperLimitPrice
            << "lower_limit_price" << db.LowerLimitPrice
            << "pre_delta" << db.PreDelta
            << "curr_delta" << db.CurrDelta
            << "bid_price1" << db.BidPrice1
            << "bid_volume1" << db.BidVolume1
            << "ask_price1" << db.AskPrice1
            << "ask_volume1" << db.AskVolume1
            << "bid_price2" << db.BidPrice2
            << "bid_volume2" << db.BidVolume2
            << "ask_price2" << db.AskPrice2
            << "ask_volume2" << db.AskVolume2
            << "bid_price3" << db.BidPrice3
            << "bid_volume3" << db.BidVolume3
            << "ask_price3" << db.AskPrice3
            << "ask_volume3" << db.AskVolume3
            << "bid_price4" << db.BidPrice4
            << "bid_volume4" << db.BidVolume4
            << "ask_price4" << db.AskPrice4
            << "ask_volume4" << db.AskVolume4
            << "bid_price5" << db.BidPrice5
            << "bid_volume5" << db.BidVolume5
            << "ask_price5" << db.AskPrice5
            << "ask_volume5" << db.AskVolume5
            << "average_price" << db.AveragePrice
            << bsoncxx::builder::stream::finalize;
    g_detail_array.push_back(insert_data);
    if (g_detail_array.size() >= 3000) {
        insert_to_db();
    }
}

void map_db(tick_db &db, const new_tick_csv &csv) {
    db.TradingDay = csv.TradingDay;
    db.InstrumentID = csv.InstrumentID;
    db.ExchangeID = InstrumentTradeConfig::GetExchange(db.InstrumentID);
    auto str_date_time = fmt::format("{} {}", csv.ActionDay, csv.UpdateTime);
    auto date_time = ec::Date(str_date_time, "%Y%m%d %H:%M:%S");
    db.time_stamp = date_time.stamp() * 1000l + csv.UpdateMillisec;
                    //+ 8 * 60 * 60 * 1000l;
    db.LastPrice = csv.LastPrice;
    db.PreSettlementPrice = csv.PreSettlementPrice;
    db.PreClosePrice = csv.PreClosePrice;
    db.PreOpenInterest = csv.PreOpenInterest;
    db.OpenPrice = csv.OpenPrice;
    db.HighestPrice = csv.HighestPrice;
    db.LowestPrice = csv.LowestPrice;
    db.Volume = csv.Volume;
    db.Turnover = csv.Turnover;
    db.OpenInterest = csv.OpenInterest;
    db.ClosePrice = csv.ClosePrice;
    db.SettlementPrice = csv.SettlementPrice;
    db.UpperLimitPrice = csv.UpperLimitPrice;
    db.LowerLimitPrice = csv.LowerLimitPrice;
    db.PreDelta = csv.PreDelta;
    db.CurrDelta = csv.CurrDelta;
    db.BidPrice1 = csv.BidPrice1;
    db.BidVolume1 = csv.BidVolume1;
    db.AskPrice1 = csv.AskPrice1;
    db.AskVolume1 = csv.AskVolume1;
    db.BidPrice2 = csv.BidPrice2;
    db.BidVolume2 = csv.BidVolume2;
    db.AskPrice2 = csv.AskPrice2;
    db.AskVolume2 = csv.AskVolume2;
    db.BidPrice3 = csv.BidPrice3;
    db.BidVolume3 = csv.BidVolume3;
    db.AskPrice3 = csv.AskPrice3;
    db.AskVolume3 = csv.AskVolume3;
    db.BidPrice4 = csv.BidPrice4;
    db.BidVolume4 = csv.BidVolume4;
    db.AskPrice4 = csv.AskPrice4;
    db.AskVolume4 = csv.AskVolume4;
    db.BidPrice5 = csv.BidPrice5;
    db.BidVolume5 = csv.BidVolume5;
    db.AskPrice5 = csv.AskPrice5;
    db.AskVolume5 = csv.AskVolume5;
    db.AveragePrice = csv.AveragePrice;
}

void map_db(tick_db &db, const old_tick_csv &csv) {
    db.TradingDay = csv.TradingDay;
    db.InstrumentID = csv.InstrumentID;
    db.ExchangeID = InstrumentTradeConfig::GetExchange(db.InstrumentID);
    auto str_date_time = fmt::format("{} {}", csv.ActionDay, csv.UpdateTime);
    auto date_time = ec::Date(str_date_time, "%Y%m%d %H:%M:%S");
    db.time_stamp = date_time.stamp() * 1000l + csv.UpdateMillisec;
                   // + 8 * 60 * 60 * 1000l;
    db.LastPrice = csv.LastPrice;
    db.PreSettlementPrice = csv.PreSettlementPrice;
    db.PreClosePrice = csv.PreClosePrice;
    db.PreOpenInterest = csv.PreOpenInterest;
    db.OpenPrice = csv.OpenPrice;
    db.HighestPrice = csv.HighestPrice;
    db.LowestPrice = csv.LowestPrice;
    db.Volume = csv.Volume;
    db.Turnover = csv.Turnover;
    db.OpenInterest = csv.OpenInterest;
    db.ClosePrice = csv.ClosePrice;
    db.SettlementPrice = csv.SettlementPrice;
    db.UpperLimitPrice = csv.UpperLimitPrice;
    db.LowerLimitPrice = csv.LowerLimitPrice;
    db.PreDelta = csv.PreDelta;
    db.CurrDelta = csv.CurrDelta;
    db.BidPrice1 = csv.BidPrice1;
    db.BidVolume1 = csv.BidVolume1;
    db.AskPrice1 = csv.AskPrice1;
    db.AskVolume1 = csv.AskVolume1;
    db.BidPrice2 = csv.BidPrice2;
    db.BidVolume2 = csv.BidVolume2;
    db.AskPrice2 = csv.AskPrice2;
    db.AskVolume2 = csv.AskVolume2;
    db.BidPrice3 = csv.BidPrice3;
    db.BidVolume3 = csv.BidVolume3;
    db.AskPrice3 = csv.AskPrice3;
    db.AskVolume3 = csv.AskVolume3;
    db.BidPrice4 = csv.BidPrice4;
    db.BidVolume4 = csv.BidVolume4;
    db.AskPrice4 = csv.AskPrice4;
    db.AskVolume4 = csv.AskVolume4;
    db.BidPrice5 = csv.BidPrice5;
    db.BidVolume5 = csv.BidVolume5;
    db.AskPrice5 = csv.AskPrice5;
    db.AskVolume5 = csv.AskVolume5;
    db.AveragePrice = csv.AveragePrice;
}

void process_new_tick(const string &trade_date) {
    string year = trade_date.substr(0, 4);
    auto file_path = fmt::format("{}/{}/tick_info_{}.csv", BASE_DIR, year, trade_date);
    if (!system_func::file_exists_check(file_path)) {
        SPDLOG_INFO("new csv file:{} not exist", file_path);
        return;
    }
    io::CSVReader<46> csv_reader(file_path);
    new_tick_csv tick;
    SPDLOG_INFO("begin to run import file:{} record size:{}", file_path, csv_reader.get_file_line());
    auto last_trade_day = TradeDate::getLastTradeDate().format("%Y%m%d");
    auto moning_date = TradeDate::GetMonringDay();
    csv_reader.next_line();
    while (true) {
        try {
            if (!csv_reader.read_row(tick.TradingDay,
                                     tick.ExchangeID,
                                     tick.LastPrice,
                                     tick.PreSettlementPrice,
                                     tick.PreClosePrice,
                                     tick.PreOpenInterest,
                                     tick.OpenPrice,
                                     tick.HighestPrice,
                                     tick.LowestPrice,
                                     tick.Volume,
                                     tick.Turnover,
                                     tick.OpenInterest,
                                     tick.ClosePrice,
                                     tick.SettlementPrice,
                                     tick.UpperLimitPrice,
                                     tick.LowerLimitPrice,
                                     tick.PreDelta,
                                     tick.CurrDelta,
                                     tick.UpdateTime,
                                     tick.UpdateMillisec,
                                     tick.BidPrice1,
                                     tick.BidVolume1,
                                     tick.AskPrice1,
                                     tick.AskVolume1,
                                     tick.BidPrice2,
                                     tick.BidVolume2,
                                     tick.AskPrice2,
                                     tick.AskVolume2,
                                     tick.BidPrice3,
                                     tick.BidVolume3,
                                     tick.AskPrice3,
                                     tick.AskVolume3,
                                     tick.BidPrice4,
                                     tick.BidVolume4,
                                     tick.AskPrice4,
                                     tick.AskVolume4,
                                     tick.BidPrice5,
                                     tick.BidVolume5,
                                     tick.AskPrice5,
                                     tick.AskVolume5,
                                     tick.AveragePrice,
                                     tick.ActionDay,
                                     tick.InstrumentID,
                                     tick.ExchangeInstID,
                                     tick.BandingUpperPrice,
                                     tick.BandingLowerPrice)) {
                SPDLOG_INFO("csv_reader to the end");
                break;
            }
        } catch (exception &e) {
            SPDLOG_ERROR("parase csv error errmsg:{}", e.what());
            continue;
        } catch (...) {
            SPDLOG_ERROR("parase csv error");
            continue;
        }
        tick.TradingDay = trade_date;
        if (tick.UpdateTime > "20:00") {
            tick.ActionDay = last_trade_day;
        } else if (tick.UpdateTime < "05:00") {
            tick.ActionDay = moning_date;
        } else {
            tick.ActionDay = trade_date;
        }
        tick_db db;
        map_db(db, tick);
        dump_to_db(db);
    }
}

void process_old_tick(const string &trade_date) {
    string year = trade_date.substr(0, 4);
    auto file_path = fmt::format("{}/{}/tick_his_info_{}.csv", BASE_DIR, year, trade_date);
    if (!system_func::file_exists_check(file_path)) {
        SPDLOG_INFO("old csv file:{} not exist", file_path);
        return;
    }
    io::CSVReader<44> csv_reader(file_path);
    old_tick_csv tick;
    SPDLOG_INFO("begin to run import file:{} record size:{}", file_path, csv_reader.get_file_line());
    auto last_trade_day = TradeDate::getLastTradeDate().format("%Y%m%d");
    auto moning_date = TradeDate::GetMonringDay();
    csv_reader.next_line();
    while (true) {
        try {
            if (!csv_reader.read_row(tick.TradingDay,
                                     tick.InstrumentID,
                                     tick.ExchangeID,
                                     tick.ExchangeInstID,
                                     tick.LastPrice,
                                     tick.PreSettlementPrice,
                                     tick.PreClosePrice,
                                     tick.PreOpenInterest,
                                     tick.OpenPrice,
                                     tick.HighestPrice,
                                     tick.LowestPrice,
                                     tick.Volume,
                                     tick.Turnover,
                                     tick.OpenInterest,
                                     tick.ClosePrice,
                                     tick.SettlementPrice,
                                     tick.UpperLimitPrice,
                                     tick.LowerLimitPrice,
                                     tick.PreDelta,
                                     tick.CurrDelta,
                                     tick.UpdateTime,
                                     tick.UpdateMillisec,
                                     tick.BidPrice1,
                                     tick.BidVolume1,
                                     tick.AskPrice1,
                                     tick.AskVolume1,
                                     tick.BidPrice2,
                                     tick.BidVolume2,
                                     tick.AskPrice2,
                                     tick.AskVolume2,
                                     tick.BidPrice3,
                                     tick.BidVolume3,
                                     tick.AskPrice3,
                                     tick.AskVolume3,
                                     tick.BidPrice4,
                                     tick.BidVolume4,
                                     tick.AskPrice4,
                                     tick.AskVolume4,
                                     tick.BidPrice5,
                                     tick.BidVolume5,
                                     tick.AskPrice5,
                                     tick.AskVolume5,
                                     tick.AveragePrice,
                                     tick.ActionDay)) {
                SPDLOG_INFO("csv_reader file_path:{} to the end", file_path);
                break;
            }
        } catch (exception &e) {
            SPDLOG_ERROR("parase csv error errmsg:{}", e.what());
            continue;
        } catch (...) {
            SPDLOG_ERROR("parase csv error");
            continue;
        }
        tick.TradingDay = trade_date;
        if (tick.UpdateTime > "20:00") {
            tick.ActionDay = last_trade_day;
        } else if (tick.UpdateTime < "05:00") {
            tick.ActionDay = moning_date;
        } else {
            tick.ActionDay = trade_date;
        }
        tick_db db;
        map_db(db, tick);
        dump_to_db(db);
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("please run as bar_csv_import {trade_day} example: 20230101\n");
        exit(-1);
    }
    string trade_day = argv[1];
    if (trade_day.size() != 8) {
        printf("please run as bar_csv_import {trade_day} example: 20230101\n");
        exit(-1);
    }
    global_content::GetInstance().init();
    auto common_uri = global_content::GetInstance().get_config()["mongodb"]["common_uri"].get<string>();
    InstrumentTradeConfig::Init(common_uri);
//    return 0;
    while (trade_day < "20230701") {
        TradeDate::SetTradeDate(trade_day);
        TradeDate::init();
        auto last_trade_day = TradeDate::getLastTradeDate();
        TradeDate::SetActionDay(last_trade_day.format("%Y%m%d"));
        auto moning_date = (last_trade_day +
                            ec::Duration(1, ec::Duration::Day)).format("%Y%m%d");
        TradeDate::SetMonringDay(moning_date);
        process_new_tick(trade_day);
        process_old_tick(trade_day);
        insert_to_db();
        trade_day = TradeDate::getNextTradeDate().format("%Y%m%d");
    }
    return 1;
}