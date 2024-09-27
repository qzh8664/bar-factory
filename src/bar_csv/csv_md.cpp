//
// Created by PC000 on 2021/7/27.
//

#include "csv_md.h"
#include <iostream>
#include <utility>
#include <utils/system.h>
#include <fstream>
#include <utils/date.h>
#include <md/CtpConfig.h>
#include "spdlog/spdlog.h"
#include "trade_context.h"
#include "tick_csv_format.h"
#include "mongo_subscriber.h"
#include "app_context.h"

using namespace std;

csv_md::csv_md(BAR::CtpConfig ctp_cfg) : config_(std::move(ctp_cfg)) {
};

void csv_md::connect() {
    std::cout << "enter connect " << std::endl;
    string app_path = system_func::GetProcRunPath();
    string app_name = system_func::GetExeName();
    string RunTimePath = fmt::format("{}/runtime_{}/", app_path, app_name);
    system_func::_sysmkdir(RunTimePath);
    api = CThostFtdcMdApi::CreateFtdcMdApi(RunTimePath.c_str());
    api->RegisterSpi(this);
    api->RegisterFront((char *) config_.uri.c_str());
    std::cout << (char *) config_.uri.c_str() << std::endl;
    api->Init();
    std::cout << "end connect " << std::endl;
    return;
}


csv_md::~csv_md() {
    if (api) {
        api->Release();
        api = nullptr;
    }
}

void csv_md::subscribe(const std::vector<std::string> &codes) {
    std::vector<char *> buffer;
    for (auto &code:codes) {
        buffer.push_back((char *) code.c_str());
    }
    if (buffer.empty()) return;
    SPDLOG_INFO("subcriber:{} ,size:{}", codes[0].c_str(), buffer.size());
    auto ret = api->SubscribeMarketData(buffer.data(), buffer.size());
    if (ret != 0) {
        SPDLOG_ERROR("ReqUserLogin ERROR ret_id:{}", ret);
    }
    return;
}

void csv_md::join() {
    api->Join();
}

void csv_md::switch_csv_file(const string &trade_day) {
    auto year = trade_day.substr(0, 4);
    auto csv_file_path = app_context::GetInstance().config["csv_file_path"].get<string>();
    std::string tick_info_path = fmt::format("{}/{}/",csv_file_path,year);
    system_func::_sysmkdir(tick_info_path);
    string tick_info_file = fmt::format("{}/tick_info_{}.csv", tick_info_path, trade_day);
    if (m_ofs.is_open()) {
        m_ofs.flush();
        m_ofs.close();
    }
    auto file_exists_flag = system_func::file_exists_check(tick_info_file);
    m_ofs.open(tick_info_file, ios::app);
    if (!file_exists_flag) {
        put_head(m_ofs);
    }
    SPDLOG_INFO("switch_csv_file new file_name:{}", trade_day);
}

// ===========================================================================
// spi
// ===========================================================================
void csv_md::OnFrontConnected() {
    // make a login request
    std::cout << "connect!" << std::endl;
    SPDLOG_INFO("OnFrontConnected");
    CThostFtdcReqUserLoginField req{0};
    strncpy(req.BrokerID, config_.broker.c_str(), sizeof(req.BrokerID));
    strncpy(req.UserID, config_.user.c_str(), sizeof(req.BrokerID));
    strncpy(req.Password, config_.password.c_str(), sizeof(req.BrokerID));
    int ret = api->ReqUserLogin(&req, 0);
    if (ret != 0) {
        SPDLOG_ERROR("ReqUserLogin ERROR");
    }
}

void csv_md::OnFrontDisconnected(int nReason) {
    SPDLOG_INFO("OnFrontDisconnected BEGIN");
    SPDLOG_INFO("OnFrontDisconnected END");
}

void
csv_md::OnRspUserLogin(CThostFtdcRspUserLoginField *pRspUserLogin, CThostFtdcRspInfoField *pRspInfo, int nRequestID,
                       bool bIsLast) {
    auto trade_day = api->GetTradingDay();
    if (m_trade_day != trade_day) {
        m_trade_day = trade_day;
        if (!m_trade_day.empty()) {
            switch_csv_file(m_trade_day);
        }
    }
    mongodb_subscriber::subscriber_init();
    auto msg = fmt::format("inited time:{}", ec::Date().format());
    cout << msg << endl;
    SPDLOG_INFO("on_inited");
}

void
csv_md::OnRspSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo,
                           int nRequestID, bool bIsLast) {
    if (pRspInfo && pRspInfo->ErrorID != 0) {
        SPDLOG_ERROR("OnRspSubMarketData error ErrorID:{} ErrorMsg:{}", pRspInfo->ErrorID,
                     pRspInfo->ErrorMsg);
    }
    SPDLOG_INFO("Instrument:{} subscriber success", pSpecificInstrument->InstrumentID);
}

void csv_md::OnRspUnSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument,
                                  CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast) {
    if (pRspInfo && pRspInfo->ErrorID != 0) {
        SPDLOG_ERROR("OnRspUnSubMarketData error ErrorID:{} ErrorMsg:{}", pRspInfo->ErrorID,
                     pRspInfo->ErrorMsg);
    }
}


void csv_md::OnRtnDepthMarketData(CThostFtdcDepthMarketDataField *pDepthMarketData) {
    auto now = ec::Date();
    if(now.hour()  >=1 && now.hour() <= 22){
        auto tick_data = ec::Date(fmt::format("{} {}", now.format("%Y%m%d"),
                                  pDepthMarketData->UpdateTime),
                                  "%Y%m%d %H:%M:%S");
        if (abs(tick_data.diff(now, ec::Duration::Second)) > 30) {
            SPDLOG_INFO("get the invalid tick action_day:{} update_time:{} code:{}",
                        pDepthMarketData->ActionDay, pDepthMarketData->UpdateTime,
                        pDepthMarketData->InstrumentID);
            return;
        }
    }
    try {
        m_ofs << format_tick(pDepthMarketData) << std::endl;
    }
    catch (const std::exception &er) {
        // Catch-all for any other MySQL++ exceptions
        cerr << "Error in OnRtnDepthMarketData: " << er.what() << endl;
        SPDLOG_ERROR("OnRtnDepthMarketData Error: {}", er.what());
    }
    catch (...) {
        SPDLOG_ERROR("OnRtnDepthMarketData some unknow Error");
    }
}

void csv_md::Init() {
    connect();
}

