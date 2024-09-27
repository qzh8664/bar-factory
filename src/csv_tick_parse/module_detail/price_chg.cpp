//
// Created by admin、 on 2023/4/7.
//

#include <module/register.h>
#include <utils/InstrumentTradeConfig.h>
#include <common/global_content.h>
#include <utils/local_string.h>
#include <common/TradeDate.h>
#include "price_chg.h"
#include "mongo_header.h"
#include "sql_entity/t_price_chg.h"
#include "utils/tech.h"
#define TICK_SCHEME "ctp_data"
#define TICK_COLLECTION "price_chg"

/*
typedef tick_module_contain<price_chg> price_chg_contain;

REGISTER(price_chg_contain)
*/

void price_chg::Init() {
    auto &config = global_content::GetInstance().get_config();
    m_price_chg_map.reserve(1000);
    ///实时处理的不删除,批量文件处理的才删除
    if (!config.contains(("md_account"))) {
        auto conn = global_content::GetInstance().GetMongodbConn();
        auto collection = conn->database(TICK_SCHEME)
                .collection(TICK_COLLECTION);
        auto builder = bsoncxx::builder::stream::document{};
        auto delete_conf = builder
                << "trade_date" << TradeDate::getTradeDate().format("%Y%m%d")
                << bsoncxx::builder::stream::finalize;
        collection.delete_many(delete_conf.view());
    }
    m_batch_size = 10;
    if (config.contains("batch_size")) {
        m_batch_size = config["batch_size"].get<int>();
    }
}

void price_chg::process_chg(price_chg_detail &chg_detail,
                            const tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
    chg_db db_info;
    db_info.price_direct = chg_detail.bid_price < pDepthMarketData.bid_price ? "UP" : "DOWN";
    db_info.trade_date = pDepthMarketData.trade_day;
    db_info.code = pDepthMarketData.code;
    db_info.update_time = pDepthMarketData.update_time;
    db_info.bid_price = pDepthMarketData.bid_price;
    db_info.ask_price = pDepthMarketData.ask_price;
    db_info.max_bid_volume = 0, db_info.max_ask_volume = 0, db_info.chg_times = 0;
    double last_bid_price = chg_detail.bid_price, last_ask_price = chg_detail.ask_price;
    db_info.volume = pDepthMarketData.volume - chg_detail.dur_info.begin()->volume;
    db_info.dur_sec = InstrumentTradeConfig::get_trade_time_dur_second(chg_detail.code,
                                                                       chg_detail.update_time,
                                                                       pDepthMarketData.update_time);
    double volume_ask_count = 0, volume_bid_count = 0;
    int last_volume = 0;
    for (auto &detail :chg_detail.dur_info) {
        db_info.max_bid_volume = detail.bid_volume > db_info.max_bid_volume
                                 ? detail.bid_volume : db_info.max_bid_volume;
        db_info.max_ask_volume = detail.ask_volume > db_info.max_ask_volume
                                 ? detail.ask_volume : db_info.max_ask_volume;
        if (last_bid_price != detail.bid_price && last_ask_price != detail.ask_price) {
            last_bid_price = detail.bid_price;
            last_ask_price = detail.ask_price;
            db_info.chg_times += 1;
        }
        if (last_bid_price < detail.bid_price || last_ask_price < detail.ask_price) {
            db_info.v_delta += detail.volume - last_volume;
        } else if (last_bid_price > detail.bid_price || last_ask_price > detail.ask_price) {
            db_info.v_delta -= detail.volume - last_volume;
        }
        if (last_volume != 0) {
            if (detail.bid_price == detail.last_price) {
                volume_bid_count += detail.volume - last_volume;
            } else if (detail.ask_price == detail.last_price) {
                volume_ask_count += detail.volume - last_volume;
            }
        }
        last_volume = detail.volume;
    }
    db_info.price = local_string::Round(volume_bid_count / (volume_bid_count + volume_ask_count), 2);
    db_info.chg_times += 1;
    get_range_detail(db_info);
    dump_to_db(db_info);
    EXIT_FUNCTION;
}

void price_chg::on_tick( tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
    if (pDepthMarketData.open_interest < 500000)
        return;
    price_range_on_tick(pDepthMarketData);
    auto it = m_price_chg_map.find(pDepthMarketData.code);
    if (it == m_price_chg_map.end()) {
        m_price_chg_map.insert(std::make_pair(pDepthMarketData.code, price_chg_detail{}));
        it = m_price_chg_map.find(pDepthMarketData.code);
        auto &chg_detail = it->second;
        chg_detail.trade_date = pDepthMarketData.trade_day;
        chg_detail.update_time = pDepthMarketData.update_time;
        chg_detail.code = pDepthMarketData.code;
        chg_detail.bid_price = pDepthMarketData.bid_price;
        chg_detail.ask_price = pDepthMarketData.ask_price;
        chg_detail.price = pDepthMarketData.last_price;
        chg_detail.dur_info.emplace_back(pDepthMarketData);
        return;
    } else {
        auto tick_size = InstrumentTradeConfig::GetTickSize(it->first);
        auto &chg_detail = it->second;
        if (abs(chg_detail.bid_price - pDepthMarketData.bid_price) >= 3 * tick_size
            && abs(chg_detail.ask_price - pDepthMarketData.ask_price) >= 3 * tick_size) {
            process_chg(chg_detail, pDepthMarketData);

            chg_detail.update_time = pDepthMarketData.update_time;
            chg_detail.bid_price = pDepthMarketData.bid_price;
            chg_detail.ask_price = pDepthMarketData.ask_price;
            chg_detail.price = pDepthMarketData.last_price;
            chg_detail.dur_info.clear();
            chg_detail.dur_info.emplace_back(pDepthMarketData);
        } else {
            chg_detail.dur_info.emplace_back(pDepthMarketData);
        }
    }
    EXIT_FUNCTION;
}

void price_chg::session_end(const string &end_minute) {
    if (!db_date_list.empty()) {
        dump_to_mysql_batch();
        db_date_list.clear();
    }
}

void price_chg::dump_to_mysql_batch() {
    ENTER_FUNCTION;
    std::list<t_price_chg> detail_array;
    for (auto &detail :db_date_list) {
        detail_array.emplace_back(detail.trade_date,
                                  detail.code,
                                  detail.price_direct,
                                  detail.update_time,
                                  detail.bid_price,
                                  detail.dur_sec,
                                  detail.chg_times,
                                  detail.max_bid_volume,
                                  detail.max_ask_volume,
                                  detail.price_range,
                                  detail.price_delta,
                                  detail.volume,
                                  detail.v_delta);
    }
    auto mysql_pool = global_content::GetInstance().get_mysql_pool();
    mysqlpp::ScopedConnection conn(*mysql_pool, true);
    mysqlpp::Query query = conn->query();
    query.replace(detail_array.begin(), detail_array.end());
    query.execute();
}

void price_chg::dump_to_db_batch() {
    ENTER_FUNCTION;
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection(TICK_COLLECTION);
    std::list<bsoncxx::document::value> detail_array;
    for (auto &detail :db_date_list) {
        auto builder = bsoncxx::builder::stream::document{};
        auto insert_data = builder << "trade_date" << detail.trade_date
                                   << "code" << detail.code
                                   << "code" << detail.code
                                   << "up_time" << detail.update_time
                                   << "bid_price" << detail.bid_price
                                   << "chg_times" << detail.chg_times
                                   << "dur_sec" << detail.dur_sec
                                   << "max_bv" << detail.max_bid_volume
                                   << "max_av" << detail.max_ask_volume
                                   << "volume" << detail.volume
                                   << "direct" << detail.price_direct
                                   << "range" << detail.price_range
                                   << "delta" << detail.price_delta
                                   << bsoncxx::builder::stream::finalize;
        detail_array.push_back(insert_data);
    }
    collection.insert_many(detail_array);
    EXIT_FUNCTION;
}

void price_chg::dump_to_db(chg_db &detail) {
    ENTER_FUNCTION;
    db_date_list.emplace_back(detail);
    if (db_date_list.size() >= m_batch_size) {
        dump_to_mysql_batch();
        db_date_list.clear();
    }
    EXIT_FUNCTION;
}

void price_chg::price_range_on_tick(const tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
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

void price_chg::get_range_detail(chg_db &db) {
    auto it = m_price_range_map.find(db.code);
    if (it != m_price_range_map.end()) {
        price_range &detail = it->second;
        db.price_range = detail.get_max_range();
        db.price_delta = detail.get_this_delta();

    }
}
