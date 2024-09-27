//
// Created by admin、 on 2023/2/9.
//

#ifndef SIM_TRADER_SERVER_MARKETDATA_H
#define SIM_TRADER_SERVER_MARKETDATA_H

#include <ThostFtdcUserApiStruct.h>
#include "common_header.h"
#include <unordered_map>

struct tick_detail {
    ///业务日期
    std::string ActionDay;
    ///合约代码
    std::string InstrumentID;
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
    ///最后修改时间
    std::string UpdateTime;
    ///申买价一
    double BidPrice1;
    ///申买量一
    int BidVolume1;
    ///申卖价一
    double AskPrice1;
    ///申卖量一
    int AskVolume1;
};

class MarketData {
public:
    void on_tick(CThostFtdcDepthMarketDataField *DepthMarketData);

    CThostFtdcDepthMarketDataField get_tick_detail(const string &code);

    double get_tick_price(const string &code, const string &direct);

    inline std::unordered_map<string, CThostFtdcDepthMarketDataField> get_data() {
        return tick_detail_map;
    };

    void clear();

    void Init();

private:
/*    static void fill_tick_detail(tick_detail &tick,
                                 CThostFtdcDepthMarketDataField &DepthMarketData);

    void set_tick_detail(tick_detail &tick);

    void set_tick_detail(std::unordered_map<string, tick_detail>::iterator,
                         CThostFtdcDepthMarketDataField &DepthMarketData);*/

private:
    std::unordered_map<string, CThostFtdcDepthMarketDataField> tick_detail_map;
    std::mutex m_lock;
};


#endif //SIM_TRADER_SERVER_MARKETDATA_H
