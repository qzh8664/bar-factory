//
// Created by PC000 on 2021/7/27.
//

#include "trade_md.h"
#include <iostream>
#include <utility>
#include <utils/system.h>
#include <subscriber.h>
#include <fstream>
#include <utils/date.h>
#include <trade/IdGenerate.h>
#include <entity/CodeSettleInfo.h>
#include <common/serialize_ctp.h>
#include <entity/TradeDate.h>
#include "trade_context.h"
#include "dis_user/zmq_adaptor.h"

using namespace std;

trade_md::trade_md(BAR::CtpConfig ctp_cfg) : config_(std::move(ctp_cfg)) {
};

void trade_md::connect() {
    std::cout << "enter connect " << std::endl;
    string app_path = system_func::GetProcRunPath();
    string RunTimePath = fmt::format("{}/../runtime/", app_path);
    system_func::_sysmkdir(RunTimePath);
    api = CThostFtdcMdApi::CreateFtdcMdApi(RunTimePath.c_str());
    api->RegisterSpi(this);
    api->RegisterFront((char *) config_.uri.c_str());
    std::cout << (char *) config_.uri.c_str() << std::endl;
    api->Init();
    ///TODO
//    IdGenerate::init("20230214");
    std::cout << "end connect " << std::endl;
}


trade_md::~trade_md() {
    if (api) {
        api->Release();
        api = nullptr;
    }
}

void trade_md::subscribe(const std::vector<std::string> &codes) {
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
}

void trade_md::join() {
    api->Join();
}


// ===========================================================================
// spi
// ===========================================================================
void trade_md::OnFrontConnected() {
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

void trade_md::OnFrontDisconnected(int nReason) {
    SPDLOG_INFO("OnFrontDisconnected BEGIN");
    SPDLOG_INFO("OnFrontDisconnected END");
}

void
trade_md::OnRspUserLogin(CThostFtdcRspUserLoginField *pRspUserLogin, CThostFtdcRspInfoField *pRspInfo, int nRequestID,
                         bool bIsLast) {
    auto trade_day = api->GetTradingDay();
    m_trade_day = trade_day;
    if (strlen(trade_day) != 8) {
        SPDLOG_ERROR("not get the right trade_day");
        return;
    }
    TradeDate::update_dump_to_db(trade_day);
    trade_context::GetInstance().set_trade_day(trade_day);
    IdGenerate::init(trade_day);
    subscriber::subscriber_init();
    auto msg = fmt::format("inited time:{}", ec::Date().format());
    std::cout << msg << std::endl;
    SPDLOG_INFO("on_inited");
}

void
trade_md::OnRspSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo,
                             int nRequestID, bool bIsLast) {
    if (pRspInfo && pRspInfo->ErrorID != 0) {
        SPDLOG_ERROR("OnRspSubMarketData error ErrorID:{} ErrorMsg:{}", pRspInfo->ErrorID,
                     pRspInfo->ErrorMsg);
    }
    SPDLOG_TRACE("Instrument:{} subscriber success", pSpecificInstrument->InstrumentID);
}

void trade_md::OnRspUnSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument,
                                    CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast) {
    if (pRspInfo && pRspInfo->ErrorID != 0) {
        SPDLOG_ERROR("OnRspUnSubMarketData error ErrorID:{} ErrorMsg:{}", pRspInfo->ErrorID,
                     pRspInfo->ErrorMsg);
    }
}


void trade_md::OnRtnDepthMarketData(CThostFtdcDepthMarketDataField *pDepthMarketData) {
    ///TODO TEST BEGIN
/*    static unordered_set<string> pub_code_set = {"rb2305", "TA305", "m2305", "MA305", "FG305",
                                                 "i2305", "v2305", "hc2305", "SA305", "CF305",
                                                 "TA304", "c2305", "ag2306", "c2307", "RM305",
                                                 "pp2305", "MA304", "p2305", "SR305", "fu2305",
                                                 "y2305"};
    if (pub_code_set.count(pDepthMarketData->InstrumentID) != 0
        && pDepthMarketData->UpdateMillisec == 0) {
        nlohmann::json j;
        ctp::to_json(j, *pDepthMarketData);
        MudServer::GetInstance().publish(ALL_USER, "tick", j);
    }*/
    nlohmann::json j;
    ctp::to_json(j, *pDepthMarketData);
    MudServer::GetInstance().publish(SUBSCRIBER_PUB, "tick", j);
    ///END
    try {
        ///每日日终取结算数据 15 点有结算数据,结算数据入库
/*        if (pDepthMarketData->SettlementPrice != DBL_MAX
            && strncmp(pDepthMarketData->UpdateTime, "15", 2) == 0) {
            strncpy(pDepthMarketData->TradingDay, m_trade_day.c_str(), sizeof(pDepthMarketData->TradingDay) - 1);
            CodeSettleInfo::on_tick(pDepthMarketData);
        }*/
        trade_context::GetInstance().on_tick(pDepthMarketData);
    } catch (const ctp_app::CtpError &e) {
        cerr << "Error in OnRtnDepthMarketData: " << e.what() << endl;
        SPDLOG_ERROR("OnRtnDepthMarketData Error: {}", e.what());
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

void trade_md::Init() {
    connect();
}

