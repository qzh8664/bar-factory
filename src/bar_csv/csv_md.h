//
// Created by admin、 on 2023/1/9.
//

#ifndef CSV_MD_H
#define CSV_MD_H


#include "ThostFtdcMdApi.h"
#include "ctp.h"
#include <atomic>
#include <vector>
#include <unordered_set>
#include <utils/thread_pool.h>
#include <iostream>
#include <fstream>
#include <md/CtpConfig.h>
#include <common/md_base.h>
#include "nlohmann/json.hpp"


class csv_md : public CThostFtdcMdSpi,public md_base {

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

    void connect() override ;

    void subscribe(const std::vector<std::string> &codes) override;

    void join() override;

    void switch_csv_file(const string &trade_day);

public:
    csv_md(csv_md &&) = delete;

    csv_md(const csv_md &) = delete;

    csv_md(BAR::CtpConfig ctp_cfg);

    ~csv_md();
};


#endif //JSQPY_CSV_MD_H
