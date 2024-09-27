//
// Created by admin、 on 2023/9/19.
//
#include <algorithm>
#include <bsoncxx/document/value.hpp>
#include <bsoncxx/builder/stream/document.hpp>
#include <utils/InstrumentTradeConfig.h>
#include <tick_parse/common/global_content.h>
#include "day_bar.h"
#include <module/register.h>
#include <utils/local_string.h>
#include <cfloat>

#define PRICE_CHECK(PRICE) (PRICE == DBL_MAX? 0 : PRICE)

void fillSettleInfo(tick_detail_info &pDepthMarketData, MarketSettleInfo &settle_info) {
    settle_info.InstrumentID = pDepthMarketData.code;
    settle_info.pre_settle_price = pDepthMarketData.pre_settle_price;
    settle_info.settle_price = pDepthMarketData.settle_price;
    settle_info.turnover = pDepthMarketData.money;
    settle_info.Volume = pDepthMarketData.volume;
    settle_info.open_int = pDepthMarketData.open_interest;
    settle_info.high = pDepthMarketData.high;
    settle_info.low = pDepthMarketData.low;
    settle_info.open = pDepthMarketData.open;
    settle_info.close = pDepthMarketData.close;
}

void day_bar::on_tick(tick_detail_info &pDepthMarketData) {
    if (strncmp(pDepthMarketData.update_time.c_str(), "15", 2) != 0 &&
        strncmp(pDepthMarketData.update_time.c_str(), "14:59", 5) != 0) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_lock);
    auto it = MarketSettleDataMap.find(pDepthMarketData.code);
    if (it == MarketSettleDataMap.end()) {
        auto &MarketData = MarketSettleDataMap[pDepthMarketData.code];
        fillSettleInfo(pDepthMarketData, MarketData);
    } else {
        fillSettleInfo(pDepthMarketData, it->second);
    }
}

void day_bar::Init() {
    MarketSettleDataMap.clear();
    ///等待中金所结算完成, 15:30:00
    global_content::GetInstance().AddTimer("0 30 15 * * * *",
                                           [this] { this->day_end(); });
}

void day_bar::day_end() {
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(global_content::GetInstance().get_data_database())
            .collection("day_bar");
    std::list<bsoncxx::document::value> detail_array;
    auto trade_date = ec::Date().format("%Y-%m-%d");
    for (auto &[code, detail]: MarketSettleDataMap) {
        auto symbol = common::get_brief_code(detail.InstrumentID);
        std::transform(symbol.begin(), symbol.end(), symbol.begin(), ::toupper);
        auto conf = bsoncxx::builder::stream::document{}
                << "code" << detail.InstrumentID
                << "trade_date" << trade_date
                << bsoncxx::builder::stream::finalize;
        auto exchange = InstrumentTradeConfig::GetExchange(detail.InstrumentID);
       /* if (exchange == "CFFEX") {
            auto multiplier = InstrumentTradeConfig::GetMultiplier(detail.InstrumentID);
            detail.settle_price = local_string::Round(detail.turnover / double(detail.Volume) / multiplier, 4);
        } else*/ if (exchange == "CZCE")
            detail.settle_price = local_string::Round(detail.turnover / double(detail.Volume), 4);
        if (detail.settle_price == DBL_MAX)
            continue;
        auto insert = bsoncxx::builder::stream::document{}
                << "close" << local_string::Round(PRICE_CHECK(detail.close), 4)
                << "code" << detail.InstrumentID
                << "exchange"
                << InstrumentTradeConfig::GetExchange(detail.InstrumentID)
                << "high" << local_string::Round(PRICE_CHECK(detail.high), 4)
                << "low" << local_string::Round(PRICE_CHECK(detail.low), 4)
                << "open" << local_string::Round(PRICE_CHECK(detail.open), 4)
                << "openint" << detail.open_int
                << "pre_settle" << local_string::Round(detail.pre_settle_price, 4)
                << "settle" << local_string::Round(detail.settle_price, 4)
                << "std_code" <<local_string::code_to_czcz_code(detail.InstrumentID)
                << "symbol" << symbol
                << "trade_date" << trade_date
                << "turnover" << detail.turnover
                << "volume" << detail.Volume
                << bsoncxx::builder::stream::finalize;
        mongocxx::options::replace replace_opt;
        replace_opt.upsert(true);
        collection.replace_one(conf.view(), insert.view(), replace_opt);
    }
}

typedef tick_module_contain<day_bar> day_bar_contain;

REGISTER(day_bar_contain)