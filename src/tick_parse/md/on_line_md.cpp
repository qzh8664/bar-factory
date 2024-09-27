//
// Created by PC000 on 2021/7/27.
//

#include "on_line_md.h"
#include <iostream>
#include <utility>
#include <utils/system.h>
#include <fstream>
#include <utils/date.h>
#include <md/CtpConfig.h>
#include <tick_parse/common/TradeDate.h>
#include <tick_parse/common/tick_struct.h>
#include <utils/InstrumentTradeConfig.h>
#include <tick_parse/module/class_factory.h>
#include <tick_parse/common/global_content.h>
#include "spdlog/spdlog.h"
#include "trade_context.h"
#include "mongo_subscriber.h"
#include "mongo_header.h"
#include <tick_parse/common/tick_csv_format.h>
#include "common/domain_check.h"

using namespace std;

on_line_md::on_line_md(BAR::CtpConfig ctp_cfg) : config_(std::move(ctp_cfg)), m_module_init_flag(false) {
};

void on_line_md::connect() {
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


on_line_md::~on_line_md() {
    if (api) {
        api->Release();
        api = nullptr;
    }
}

void on_line_md::subscribe(const std::vector<std::string> &codes) {
    std::vector<char *> buffer;
    for (auto &code: codes) {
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

void on_line_md::join() {
    api->Join();
}


// ===========================================================================
// spi
// ===========================================================================
void on_line_md::OnFrontConnected() {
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

void on_line_md::OnFrontDisconnected(int nReason) {
    SPDLOG_INFO("OnFrontDisconnected BEGIN");
    SPDLOG_INFO("OnFrontDisconnected END");
}

bool is_effect_module(const string &module_name) {
    auto &module_set = global_content::GetInstance().get_module_list();
    auto it = module_set.find(module_name);
    return !(it == module_set.end());
}

void
on_line_md::OnRspUserLogin(CThostFtdcRspUserLoginField *pRspUserLogin, CThostFtdcRspInfoField *pRspInfo, int nRequestID,
                           bool bIsLast) {
    ENTER_FUNCTION_INFO;
    string trade_day = api->GetTradingDay();
    if (trade_day.size() != 8) {
        trade_day = ec::Date().format("%Y%m%d");
    }
    TradeDate::SetTradeDate(trade_day);
    if (m_trade_date != trade_day) {
        m_trade_date = trade_day;
        if (!m_trade_date.empty()) {
            switch_csv_file(m_trade_date);
        }
    }
    m_split_trade_date = ec::Date(m_trade_date, "%Y%m%d").format("%Y-%m-%d");
    TradeDate::init();
    DomainCheck::get()->Init();
    if (!m_module_init_flag) {
        auto obj_list = ClassFactory::get_instance_list();
        for (const auto &obj: obj_list) {
            SPDLOG_INFO("check module {}", obj->get_module_name());
            if (!is_effect_module(obj->get_module_name())) {
                continue;
            }
            obj->Init();
        }
        m_module_init_flag = true;
    }
    mongodb_subscriber::subscriber_init(this);
    auto last_trade_day = TradeDate::getLastTradeDate();
    TradeDate::SetActionDay(last_trade_day.format("%Y%m%d"));
    auto moning_date = (last_trade_day +
                        ec::Duration(1, ec::Duration::Day)).format("%Y%m%d");
    TradeDate::SetMonringDay(moning_date);
    auto msg = fmt::format("inited time:{}", ec::Date().format());
    cout << msg << endl;
    SPDLOG_INFO("on_inited");
}

void
on_line_md::OnRspSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo,
                               int nRequestID, bool bIsLast) {
    if (pRspInfo && pRspInfo->ErrorID != 0) {
        SPDLOG_ERROR("OnRspSubMarketData error ErrorID:{} ErrorMsg:{}", pRspInfo->ErrorID,
                     pRspInfo->ErrorMsg);
    }
    SPDLOG_TRACE("Instrument:{} subscriber success", pSpecificInstrument->InstrumentID);
}

void on_line_md::OnRspUnSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument,
                                      CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast) {
    if (pRspInfo && pRspInfo->ErrorID != 0) {
        SPDLOG_ERROR("OnRspUnSubMarketData error ErrorID:{} ErrorMsg:{}", pRspInfo->ErrorID,
                     pRspInfo->ErrorMsg);
    }
}


void on_line_md::store_the_settle_info(CThostFtdcDepthMarketDataField *pDepthMarketData) {
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database("share_db")
            .collection("day_bar");
    auto builder = bsoncxx::builder::stream::document{};
    auto symbol = common::get_brief_code(pDepthMarketData->InstrumentID);
    transform(symbol.begin(), symbol.end(), symbol.begin(), ::toupper);
    auto conf = bsoncxx::builder::stream::document{}
            << "code" << pDepthMarketData->InstrumentID
            << "trade_date" << m_split_trade_date
            << bsoncxx::builder::stream::finalize;
    auto insert = builder << "close" << PRICE_CHECK(pDepthMarketData->ClosePrice)
                          << "code" << pDepthMarketData->InstrumentID
                          << "exchange" << InstrumentTradeConfig::GetExchange(pDepthMarketData->InstrumentID)
                          << "high" << PRICE_CHECK(pDepthMarketData->HighestPrice)
                          << "low" << PRICE_CHECK(pDepthMarketData->LowestPrice)
                          << "open" << PRICE_CHECK(pDepthMarketData->OpenPrice)
                          << "openint" << pDepthMarketData->OpenInterest
                          << "pre_settle" << pDepthMarketData->PreSettlementPrice
                          << "settle" << pDepthMarketData->SettlementPrice
                          << "std_code" << pDepthMarketData->InstrumentID
                          << "symbol" << symbol
                          << "trade_date" << m_split_trade_date
                          << "turnover" << PRICE_CHECK(pDepthMarketData->Turnover)
                          << "volume" << pDepthMarketData->Volume
                          << bsoncxx::builder::stream::finalize;
    mongocxx::options::replace replace_opt;
    replace_opt.upsert(true);
    collection.replace_one(conf.view(), insert.view(), replace_opt);
}

void on_line_md::switch_csv_file(const string &trade_day) {
    return;
    auto year = trade_day.substr(0, 4);
    auto csv_file_path = global_content::GetInstance().get_config()["csv_file_path"].get<string>();
    std::string tick_info_path = fmt::format("{}/{}/", csv_file_path, year);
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
bool on_line_md::check_out_of_time(tick_detail_info &detail){
    if(detail.update_time >"02:40:00" && detail.update_time < "08:59:00"){
        return true;
    }
    if(detail.update_time > "15:15:00" && detail.update_time < "20:59:00"){
        return true;
    }
    if(detail.update_time > "15:00:00" && detail.update_time < "20:59:00" && detail.exchange != "CFFEX"){
        return true;
    }
    return false;
}
void on_line_md::set_code_update_time_times_t(tick_detail_info &detail) {
    if (detail.exchange != "CZCE") return;
    if (code_tick_update_time_times.find(detail.code) == code_tick_update_time_times.end()) {
        code_tick_update_time_times[detail.code] = std::make_tuple(detail.update_time, 0);
        detail.millisecond = 0;
    }else{
        if (std::get<0>(code_tick_update_time_times[detail.code]) == detail.update_time) {
            if(std::get<1>(code_tick_update_time_times[detail.code])<500){
                std::get<1>(code_tick_update_time_times[detail.code]) += 500;
            }else {
                std::get<1>(code_tick_update_time_times[detail.code]) += 100;
            }
            detail.millisecond = std::get<1>(code_tick_update_time_times[detail.code]) ;
        } else {
            code_tick_update_time_times[detail.code] = std::make_tuple(detail.update_time, 0);
            detail.millisecond = 0;
        }
    }
}

void on_line_md::OnRtnDepthMarketData(CThostFtdcDepthMarketDataField *pDepthMarketData) {
    tick_detail_info detail;
    if (m_trade_date.empty()) return;
    try {
        ///每日日终取结算数据 15 点有结算数据,结算数据入库
        detail.trade_day = m_trade_date;
        detail.code = pDepthMarketData->InstrumentID;
        detail.update_time = pDepthMarketData->UpdateTime;
        detail.volume = pDepthMarketData->Volume;
        detail.millisecond = pDepthMarketData->UpdateMillisec;
        detail.open_interest = pDepthMarketData->OpenInterest;
        detail.last_price = pDepthMarketData->LastPrice;
        detail.money = pDepthMarketData->Turnover;
        if (pDepthMarketData->SettlementPrice == DBL_MAX) {
            detail.settle_price = 0;
        } else {
            detail.settle_price = pDepthMarketData->SettlementPrice;
        }
        detail.pre_open_interest = pDepthMarketData->PreOpenInterest;
        detail.bid_price = PRICE_CHECK(pDepthMarketData->BidPrice1);
        detail.bid_volume = PRICE_CHECK(pDepthMarketData->BidVolume1);
        detail.ask_price = PRICE_CHECK(pDepthMarketData->AskPrice1);
        detail.ask_volume = PRICE_CHECK(pDepthMarketData->AskVolume1);
        detail.open = pDepthMarketData->OpenPrice;
        detail.close = pDepthMarketData->ClosePrice;
        detail.high = pDepthMarketData->HighestPrice;
        detail.low = pDepthMarketData->LowestPrice;
        detail.LowerLimitPrice = pDepthMarketData->LowerLimitPrice;
        detail.UpperLimitPrice = pDepthMarketData->UpperLimitPrice;
        detail.pre_settle_price = pDepthMarketData->PreSettlementPrice;
        if (detail.volume == 0) return;
        detail.exchange = InstrumentTradeConfig::GetExchange(detail.code);
        if(check_out_of_time(detail)) return;
        if (detail.update_time > "20:00") {
            detail.action_day = TradeDate::getLastTradeDate().format("%Y%m%d");
        } else if (detail.update_time < "05:00") {
            detail.action_day = TradeDate::GetMonringDay();
        } else {
            detail.action_day = TradeDate::getTradeDate().format("%Y%m%d");;
        }
        set_code_update_time_times_t(detail);
        TradeDate::SetActionDay(detail.action_day);
        auto tick_data = ec::Date(fmt::format("{} {}", detail.action_day, detail.update_time),
                                  "%Y%m%d %H:%M:%S");
        if (abs(tick_data.diff(ec::Date(), ec::Duration::Second)) > 30) {
            SPDLOG_INFO("get the invalid tick action_day:{} update_time:{} code:{}",
                        detail.action_day, detail.update_time, detail.code);
            return;
        }
        auto obj_list = ClassFactory::get_instance_list();
        for (const auto &obj: obj_list) {
            if (!is_effect_module(obj->get_module_name())) {
                continue;
            }
            obj->on_tick(detail);
        }
//        m_ofs << format_tick(pDepthMarketData) << std::endl;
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

void on_line_md::Init() {
    connect();
}

