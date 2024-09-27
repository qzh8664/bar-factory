//
// Created by admin、 on 2023/11/6.
//
#include <csv_tick_parse/common/TradeDate.h>
#include <csv_tick_parse/module/register.h>
#include <utils/InstrumentTradeConfig.h>
#include "utils/tech.h"
#include "common/global_content.h"
#include "mongo_header.h"
#include "common/TradeDate.h"
#include "volume_imbalance.h"

bool volume_imbalance::check_and_calc_tick(volume_imbalance_detail &v_detail, tick_detail_info &detail) {
    auto volume_delta = detail.volume - v_detail.volume;
    if(abs(volume_delta) > 10000) return false;
    PRICE_DIRECT p_direct;
    auto last_mid_price = (v_detail.last_bid_price + v_detail.last_ask_price) / 2;
    if ((v_detail.last_bid_price < detail.bid_price && v_detail.last_ask_price < detail.ask_price)
        || last_mid_price < detail.last_price)
        p_direct = P_DIRECT_RAISE;
    else
        p_direct = P_DIRECT_DOWN;
//    v_detail.theta += volume_delta * (p_direct == P_DIRECT_RAISE ? 1 : -1);
    v_detail.tick_size += 1;
    v_detail.bv_mean = (v_detail.bv_mean * float(v_detail.tick_size - 1) + v_detail.theta) / (v_detail.tick_size);
//    SPDLOG_INFO("get theta:{} bv_mean_ema:{},bv_mean:{} p_direct:{}",
//                v_detail.theta,v_detail.bv_mean_ema,v_detail.bv_mean,p_direct);
    if (v_detail.is_ignore) {
        if (v_detail.tick_size >= 100) {
            v_detail.theta = 8000;
            v_detail.tick_size = 0;
            v_detail.bv_mean = 0;
            v_detail.is_ignore = false;
            return false;
        }
    } else {
        v_detail.theta += volume_delta * (p_direct == P_DIRECT_RAISE ? 1 : -1);
        SPDLOG_INFO("update_time :{} macd: is:{},theta:{} ",detail.update_time, v_detail.macd.fit(v_detail.theta),v_detail.theta);
/*        if (abs(float(v_detail.theta)) >= abs(v_detail.bv_mean_ema) * window) {
            v_detail.bv_mean_ema = tech::get_ema(v_detail.bv_mean, v_detail.bv_mean_ema, window);
            v_detail.theta = 0;
            v_detail.tick_size = 0;
            v_detail.bv_mean = 0;
            return true;
        }*/
    }
    v_detail.bv_mean_ema = tech::get_ema(v_detail.bv_mean, v_detail.bv_mean_ema, window);
    return false;
}

bool volume_imbalance::check_out_time(tick_detail_info &detail) {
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

void volume_imbalance::on_tick(tick_detail_info &detail) {
    ENTER_FUNCTION;
    if (check_out_time(detail)) {
        return;
    }
    auto it = volume_imbalance_map.find(detail.code);
    ///暂时只算有集合竞价的,其他的不算
    if (it == volume_imbalance_map.end()) {
        if (detail.settle_price != 0) return;
        volume_imbalance_detail p_detail;
        p_detail.is_ignore = true;
        p_detail.last_bid_price  = 0;
        p_detail.last_ask_price  = 0;
        p_detail.bv_mean  = 0;
        p_detail.tick_size  = 0;
        p_detail.bv_mean_ema  = 0;
        fill_detail(detail, p_detail);
        volume_imbalance_map.emplace(detail.code, p_detail);
    } else {
        volume_imbalance_detail &old_parse = it->second;
        update_parse_detail(detail, it->second);
        check_and_calc_tick(old_parse, detail);
        old_parse.volume = detail.volume;
        old_parse.last_ask_price = detail.ask_price;
        old_parse.last_bid_price = detail.bid_price;
    }
    EXIT_FUNCTION;
}

void volume_imbalance::session_end(const string &end_minute) {
    ENTER_FUNCTION_INFO;
    EXIT_FUNCTION_INFO;
}

void volume_imbalance::dump_to_db(volume_imbalance_detail &db_data) {

}

void volume_imbalance::dump_to_db_batch(std::shared_ptr<list<volume_imbalance_detail>> &db_date_list) {

}

void volume_imbalance::fill_db_data(const volume_imbalance_detail &detail) {

}

void volume_imbalance::load_the_last_domain_code() {
    ENTER_FUNCTION_INFO;
    auto trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database("share_db")
            .collection("dominate");
    auto cond_data = bsoncxx::builder::stream::document{}
            << finalize;
    auto results = collection.find(cond_data.view());
    for (auto &result : results) {
        auto symbol_list = result["data"];
        if (symbol_list.type() != bsoncxx::type::k_array) {
            SPDLOG_ERROR("init symbol_list error ,get data type error :{} ,not k_array", symbol_list.type());
            continue;
        }
        auto symbol_array = symbol_list.get_array();
        for (auto symbol_info :symbol_array.value) {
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
                break;
            }
        }
    }
    SPDLOG_INFO("load domain_code size:{}", domain_code_set.size());
    EXIT_FUNCTION_INFO;
}

void volume_imbalance::update_parse_detail(const tick_detail_info &detail, volume_imbalance_detail &p_detail) {
    p_detail.low = detail.last_price > p_detail.low ? p_detail.low : detail.last_price;
    p_detail.high = detail.last_price > p_detail.high ? detail.last_price : p_detail.high;
    p_detail.close = detail.last_price;
    p_detail.end_time = TradeDate::get_minute_str(detail.update_time);
    p_detail.money = detail.money;
    p_detail.open_interest = detail.open_interest;
}

void volume_imbalance::fill_detail(const tick_detail_info &detail, volume_imbalance_detail &p_detail) {

}

void volume_imbalance::Init() {

}

/*typedef tick_module_contain<volume_imbalance> volume_imbalance_contain;

REGISTER(volume_imbalance_contain)*/
