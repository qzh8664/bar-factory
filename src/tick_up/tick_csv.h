//
// Created by admin、 on 2023/1/9.
//

#ifndef TICK_CSV_H
#define TICK_CSV_H

struct tick_db {
    std::string TradingDay;
    std::string InstrumentID;
    std::string ExchangeID;
    int64 time_stamp;
    double LastPrice;
    double PreSettlementPrice;
    double PreClosePrice;
    double PreOpenInterest;
    double OpenPrice;
    double HighestPrice;
    double LowestPrice;
    int64 Volume;
    double Turnover;
    double OpenInterest;
    double ClosePrice;
    double SettlementPrice;
    double UpperLimitPrice;
    double LowerLimitPrice;
    double PreDelta;
    double CurrDelta;
    double BidPrice1;
    int64 BidVolume1;
    double AskPrice1;
    int64 AskVolume1;
    double BidPrice2;
    int64 BidVolume2;
    double AskPrice2;
    int64 AskVolume2;
    double BidPrice3;
    int64 BidVolume3;
    double AskPrice3;
    int64 AskVolume3;
    double BidPrice4;
    int64 BidVolume4;
    double AskPrice4;
    int64 AskVolume4;
    double BidPrice5;
    int64 BidVolume5;
    double AskPrice5;
    int64 AskVolume5;
    double AveragePrice;
};

struct old_tick_csv {
    std::string TradingDay;
    std::string InstrumentID;
    std::string ExchangeID;
    std::string ExchangeInstID;
    double LastPrice;
    double PreSettlementPrice;
    double PreClosePrice;
    double PreOpenInterest;
    double OpenPrice;
    double HighestPrice;
    double LowestPrice;
    int64 Volume;
    double Turnover;
    double OpenInterest;
    double ClosePrice;
    double SettlementPrice;
    double UpperLimitPrice;
    double LowerLimitPrice;
    double PreDelta;
    double CurrDelta;
    std::string UpdateTime;
    int UpdateMillisec;
    double BidPrice1;
    int64 BidVolume1;
    double AskPrice1;
    int64 AskVolume1;
    double BidPrice2;
    int64 BidVolume2;
    double AskPrice2;
    int64 AskVolume2;
    double BidPrice3;
    int64 BidVolume3;
    double AskPrice3;
    int64 AskVolume3;
    double BidPrice4;
    int64 BidVolume4;
    double AskPrice4;
    int64 AskVolume4;
    double BidPrice5;
    int64 BidVolume5;
    double AskPrice5;
    int64 AskVolume5;
    double AveragePrice;
    std::string ActionDay;
};
struct new_tick_csv {
    ///交易日
    std::string TradingDay;
    ///交易所代码
    std::string ExchangeID;
    ///最新价
    double LastPrice;
    ///上次结算价
    double PreSettlementPrice;
    ///昨收盘
    double PreClosePrice;
    ///昨持仓量
    double PreOpenInterest;
    ///今开盘
    double OpenPrice;
    ///最高价
    double HighestPrice;
    ///最低价
    double LowestPrice;
    ///数量
    int Volume;
    ///成交金额
    double Turnover;
    ///持仓量
    double OpenInterest;
    ///今收盘
    double ClosePrice;
    ///本次结算价
    double SettlementPrice;
    ///涨停板价
    double UpperLimitPrice;
    ///跌停板价
    double LowerLimitPrice;
    ///昨虚实度
    double PreDelta;
    ///今虚实度
    double CurrDelta;
    ///最后修改时间
    std::string UpdateTime;
    ///最后修改毫秒
    int UpdateMillisec;
    ///申买价一
    double BidPrice1;
    ///申买量一
    int BidVolume1;
    ///申卖价一
    double AskPrice1;
    ///申卖量一
    int AskVolume1;
    ///申买价二
    double BidPrice2;
    ///申买量二
    int BidVolume2;
    ///申卖价二
    double AskPrice2;
    ///申卖量二
    int AskVolume2;
    ///申买价三
    double BidPrice3;
    ///申买量三
    int BidVolume3;
    ///申卖价三
    double AskPrice3;
    ///申卖量三
    int AskVolume3;
    ///申买价四
    double BidPrice4;
    ///申买量四
    int BidVolume4;
    ///申卖价四
    double AskPrice4;
    ///申卖量四
    int AskVolume4;
    ///申买价五
    double BidPrice5;
    ///申买量五
    int BidVolume5;
    ///申卖价五
    double AskPrice5;
    ///申卖量五
    int AskVolume5;
    ///当日均价
    double AveragePrice;
    ///业务日期
    std::string ActionDay;
    ///合约代码
    std::string InstrumentID;
    ///合约在交易所的代码
    std::string ExchangeInstID;
    ///上带价
    double BandingUpperPrice;
    ///下带价
    double BandingLowerPrice;
};

#endif //
