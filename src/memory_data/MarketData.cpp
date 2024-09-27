//
// Created by admin、 on 2023/2/9.
//

#include "MarketData.h"

/*void MarketData::fill_tick_detail(tick_detail &tick,
                                  CThostFtdcDepthMarketDataField &DepthMarketData) {
    tick.TradingDay = DepthMarketData.TradingDay;
    tick.ExchangeID = DepthMarketData.ExchangeID;
    tick.LastPrice = DepthMarketData.LastPrice;
    tick.PreSettlementPrice = DepthMarketData.PreSettlementPrice;
    tick.PreClosePrice = DepthMarketData.PreClosePrice;
    tick.PreOpenInterest = DepthMarketData.PreOpenInterest;
    tick.OpenPrice = DepthMarketData.OpenPrice;
    tick.HighestPrice = DepthMarketData.HighestPrice;
    tick.LowestPrice = DepthMarketData.LowestPrice;
    tick.Volume = DepthMarketData.Volume;
    tick.Turnover = DepthMarketData.Turnover;
    tick.OpenInterest = DepthMarketData.OpenInterest;
    tick.ClosePrice = DepthMarketData.ClosePrice;
    tick.SettlementPrice = DepthMarketData.SettlementPrice;
    tick.UpperLimitPrice = DepthMarketData.UpperLimitPrice;
    tick.LowerLimitPrice = DepthMarketData.LowerLimitPrice;
    tick.UpdateTime = DepthMarketData.UpdateTime;
    tick.BidPrice1 = DepthMarketData.BidPrice1;
    tick.BidVolume1 = DepthMarketData.BidVolume1;
    tick.AskPrice1 = DepthMarketData.AskPrice1;
    tick.AskVolume1 = DepthMarketData.AskVolume1;
    tick.ActionDay = DepthMarketData.ActionDay;
    tick.InstrumentID = DepthMarketData.InstrumentID;
}*/

void MarketData::on_tick(CThostFtdcDepthMarketDataField *DepthMarketData) {
//    ENTER_FUNCTION;
    auto it = tick_detail_map.find(DepthMarketData->InstrumentID);
    if (it == tick_detail_map.end()) {
        {
            std::lock_guard<std::mutex> lock(m_lock);
            tick_detail_map.insert(std::make_pair(DepthMarketData->InstrumentID, *DepthMarketData));
        }
    } else {
        it->second = *DepthMarketData;
    }
//    EXIT_FUNCTION;
}

/*void MarketData::set_tick_detail(tick_detail &tick) {
    std::lock_guard<std::mutex> lock(m_lock);
    auto it = tick_detail_map.find(tick.InstrumentID);
    if (it == tick_detail_map.end()) {
        tick_detail_map.insert(std::make_pair(tick.InstrumentID, tick));
    } else {
        it->second = tick;
    }
}*/

/*
void MarketData::set_tick_detail(std::unordered_map<string, tick_detail>::iterator it,
                                 CThostFtdcDepthMarketDataField &DepthMarketData) {
    std::lock_guard<std::mutex> lock(m_lock);
    fill_tick_detail(it->second, DepthMarketData);
}
*/

CThostFtdcDepthMarketDataField MarketData::get_tick_detail(const string &code) {
    std::lock_guard<std::mutex> lock(m_lock);
    auto it = tick_detail_map.find(code);
    if (it == tick_detail_map.end()) {
        CThostFtdcDepthMarketDataField field{};
        return field;
    }
    return it->second;

}

double MarketData::get_tick_price(const string &code, const string &direct) {
    std::lock_guard<std::mutex> lock(m_lock);
    auto it = tick_detail_map.find(code);
    if (it == tick_detail_map.end()) {
        return 0;
    }
    return it->second.LastPrice;
//    return direct == TRADE_D_SELL ? it->second.BidPrice1 : it->second.AskPrice1;
}

void MarketData::clear() {
    std::lock_guard<std::mutex> lock(m_lock);
    tick_detail_map.clear();
}

void MarketData::Init() {
    std::lock_guard<std::mutex> lock(m_lock);
    tick_detail_map.reserve(1000);
}
