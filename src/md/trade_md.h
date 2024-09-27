//
// Created by admin、 on 2023/1/9.
//

#ifndef JSQPY_CSV_MD_H
#define JSQPY_CSV_MD_H


#include "ThostFtdcMdApi.h"
#include <atomic>
#include <vector>
#include <unordered_set>
#include <iostream>
#include <fstream>
#include <common/md_base.h>
#include "nlohmann/json.hpp"
#include "tick_parse/md/CtpConfig.h"

class trade_md : public CThostFtdcMdSpi, public md_base {

private:
    BAR::CtpConfig config_;
    CThostFtdcMdApi *api{nullptr};
    string m_trade_day;
    std::ofstream m_ofs;
private:

    void OnFrontConnected() override;

    void OnFrontDisconnected(int nReason) override;

    void OnRspUserLogin(CThostFtdcRspUserLoginField *pRspUserLogin, CThostFtdcRspInfoField *pRspInfo, int nRequestID,
                        bool bIsLast) override;

    void OnRspSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo,
                            int nRequestID, bool bIsLast) override;

    void OnRspUnSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo,
                              int nRequestID, bool bIsLast) override;

    void OnRtnDepthMarketData(CThostFtdcDepthMarketDataField *pDepthMarketData) override;

public:
    // public api
    void Init() override;

    void connect() override;

    void subscribe(const std::vector<std::string> &codes) override;

    void join() override;

public:
    trade_md(trade_md &&) = delete;

    trade_md(const trade_md &) = delete;

    explicit trade_md(BAR::CtpConfig ctp_cfg);

    ~trade_md();
};


#endif //JSQPY_CSV_MD_H
