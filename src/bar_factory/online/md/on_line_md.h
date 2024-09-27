//
// Created by admin、 on 2023/1/9.
//

#ifndef on_line_md_H
#define on_line_md_H


#include "ThostFtdcMdApi.h"
#include "ctp.h"
#include <atomic>
#include <vector>
#include <unordered_set>
#include "utils/thread_pool.h"
#include <iostream>
#include <fstream>
#include "md/CtpConfig.h"
#include "common/md_base.h"
#include "nlohmann/json.hpp"

class tick_detail_info;
class on_line_md : public CThostFtdcMdSpi,public md_base {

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
    void store_the_settle_info(CThostFtdcDepthMarketDataField *pDepthMarketData);
    void switch_csv_file(const string &trade_day);

public:
    on_line_md(on_line_md &&) = delete;

    on_line_md(const on_line_md &) = delete;

    on_line_md(BAR::CtpConfig ctp_cfg);
    void set_code_update_time_times_t(tick_detail_info &detail);
    bool check_out_of_time(tick_detail_info &detail);
    ~on_line_md();
    std::unordered_map<string,std::tuple<string,int>> code_tick_update_time_times;
    string m_trade_date;
    string m_split_trade_date;
    bool m_module_init_flag;
};


#endif //JSQPY_on_line_md_H
