//
// Created by admin、 on 2022/12/19.
//

#ifndef JSQPY_TEST_TICK_FILE_H
#define JSQPY_TEST_TICK_FILE_H

#endif //JSQPY_TEST_TICK_FILE_H

#include "float.h"

#define PRICE_CHECK(PRICE) (PRICE == DBL_MAX? 0 : PRICE)

inline string format_tick(CThostFtdcDepthMarketDataField *pDepthMarketData) {
    return fmt::format(
            "{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}",
            pDepthMarketData->TradingDay,
            pDepthMarketData->ExchangeID,
            ///最新价
            pDepthMarketData->LastPrice,
            ///上次结算价
            pDepthMarketData->PreSettlementPrice,
            ///昨收盘
            pDepthMarketData->PreClosePrice,
            ///昨持仓量
            pDepthMarketData->PreOpenInterest,
            ///今开盘
            pDepthMarketData->OpenPrice,
            ///最高价
            PRICE_CHECK(pDepthMarketData->HighestPrice),
            ///最低价
            PRICE_CHECK(pDepthMarketData->LowestPrice),
            ///数量
            pDepthMarketData->Volume,
            ///成交金额
            pDepthMarketData->Turnover,
            ///持仓量
            pDepthMarketData->OpenInterest,
            ///今收盘
            PRICE_CHECK(pDepthMarketData->ClosePrice),
            ///本次结算价
            PRICE_CHECK(pDepthMarketData->SettlementPrice),
            ///涨停板价
            pDepthMarketData->UpperLimitPrice,
            ///跌停板价
            pDepthMarketData->LowerLimitPrice,
            ///昨虚实度
            PRICE_CHECK(pDepthMarketData->PreDelta),
            ///今虚实度
            PRICE_CHECK(pDepthMarketData->CurrDelta),
            ///最后修改时间
            pDepthMarketData->UpdateTime,
            ///最后修改毫秒
            pDepthMarketData->UpdateMillisec,
            ///申买价一
            PRICE_CHECK(pDepthMarketData->BidPrice1),
            ///申买量一
            pDepthMarketData->BidVolume1,
            ///申卖价一
            PRICE_CHECK(pDepthMarketData->AskPrice1),
            ///申卖量一
            pDepthMarketData->AskVolume1,
            ///申买价二
            PRICE_CHECK(pDepthMarketData->BidPrice2),
            ///申买量二
            pDepthMarketData->BidVolume2,
            ///申卖价二
            PRICE_CHECK(pDepthMarketData->AskPrice2),
            ///申卖量二
            pDepthMarketData->AskVolume2,
            ///申买价三
            PRICE_CHECK(pDepthMarketData->BidPrice3),
            ///申买量三
            pDepthMarketData->BidVolume3,
            ///申卖价三
            PRICE_CHECK(pDepthMarketData->AskPrice3),
            ///申卖量三
            pDepthMarketData->AskVolume3,
            ///申买价四
            PRICE_CHECK(pDepthMarketData->BidPrice4),
            ///申买量四
            pDepthMarketData->BidVolume4,
            ///申卖价四
            PRICE_CHECK(pDepthMarketData->AskPrice4),
            ///申卖量四
            pDepthMarketData->AskVolume4,
            ///申买价五
            PRICE_CHECK(pDepthMarketData->BidPrice5),
            ///申买量五
            pDepthMarketData->BidVolume5,
            ///申卖价五
            PRICE_CHECK(pDepthMarketData->AskPrice5),
            ///申卖量五
            pDepthMarketData->AskVolume5,
            ///当日均价
            PRICE_CHECK(pDepthMarketData->AveragePrice),
            ///业务日期
            pDepthMarketData->ActionDay,
            ///合约代码
            pDepthMarketData->InstrumentID,
            ///合约在交易所的代码
            pDepthMarketData->ExchangeInstID,
            ///上带价
            pDepthMarketData->BandingUpperPrice,
            ///下带价
            pDepthMarketData->BandingLowerPrice);
}

inline void put_head(std::ofstream &ofs) {
    ofs << "TradingDay,"
           "ExchangeID,"
           "LastPrice,"
           "PreSettlementPrice,"
           "PreClosePrice,"
           "PreOpenInterest,"
           "OpenPrice,"
           "HighestPrice,"
           "LowestPrice,"
           "Volume,"
           "Turnover,"
           "OpenInterest,"
           "ClosePrice,"
           "SettlementPrice,"
           "UpperLimitPrice,"
           "LowerLimitPrice,"
           "PreDelta,"
           "CurrDelta,"
           "UpdateTime,"
           "UpdateMillisec,"
           "BidPrice1,"
           "BidVolume1,"
           "AskPrice1,"
           "AskVolume1,"
           "BidPrice2,"
           "BidVolume2,"
           "AskPrice2,"
           "AskVolume2,"
           "BidPrice3,"
           "BidVolume3,"
           "AskPrice3,"
           "AskVolume3,"
           "BidPrice4,"
           "BidVolume4,"
           "AskPrice4,"
           "AskVolume4,"
           "BidPrice5,"
           "BidVolume5,"
           "AskPrice5,"
           "AskVolume5,"
           "AveragePrice,"
           "ActionDay,"
           "InstrumentID,"
           "ExchangeInstID,"
           "BandingUpperPrice,"
           "BandingLowerPrice" << endl;
}