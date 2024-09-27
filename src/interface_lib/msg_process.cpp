//
// Created by admin、 on 2023/4/24.
//

#include "msg_process.h"
#include<random>

static double Round(double dVal, short iPlaces) {
    double dRetval;
    double dMod = 0.0000001;
    if (dVal < 0.0) dMod = -0.0000001;
    dRetval = dVal;
    dRetval += (5.0 / pow(10.0, iPlaces + 1.0));
    dRetval *= pow(10.0, iPlaces);
    dRetval = floor(dRetval + dMod);
    dRetval /= pow(10.0, iPlaces);
    return (dRetval);
}

void json_date_assignment(const nlohmann::json &j, const string &key, bool &value) {
    if (j.contains(key) && !j.is_null()) {
        if (!j[key].is_null())
            value = j[key].get<bool>();
        else
            value = false;
    } else {
        value = false;
    }
}

void json_date_assignment(const nlohmann::json &j, const string &key, double &value) {
    if (j.contains(key) && !j.is_null()) {
        if (!j[key].is_null())
            value = Round(j[key].get<double>(), 4);
        else
            value = 0;
    } else {
        value = 0;
    }
}

void json_date_assignment(const nlohmann::json &j, const string &key, int64 &value) {
    if (j.contains(key) && !j.is_null()) {
        if (!j[key].is_null())
            value = j[key].get<int64>();
        else
            value = 0;
    } else {
        value = 0;
    }
}

void json_date_assignment(const nlohmann::json &j, const string &key, int32_t &value) {
    if (j.contains(key)) {
        if (!j[key].is_null())
            value = j[key].get<int32_t>();
        else value = 0;
    } else {
        value = 0;
    }
}

void json_date_assignment(const nlohmann::json &j, const string &key, char &value) {
    if (j.contains(key)) {
        if (!j[key].is_null())
            value = j[key].get<string>().c_str()[0];
        else value = '0';
    } else {
        value = '0';
    }
}

void json_date_assignment(const nlohmann::json &j, const string &key, string &value) {
    if (j.contains(key)) {
        if (!j[key].is_null())
            value = j[key].get<string>();
        else value = "";
    } else {
        value = "";
    }
}

void json_date_assignment(const nlohmann::json &j, const string &key, char *value, int32_t length) {
    if (j.contains(key) && !j.is_null()) {
        strncpy(value, j[key].get<string>().c_str(), length);
    }
}

#define JSON_ASSIGNMENT_STRING(X, Y, Z) json_date_assignment(X,Y,Z,sizeof(Z)-1)

/*void msg_process::json_parse(CThostFtdcDepthMarketDataField &ori, const nlohmann::json &j) {
    nlohmann::json data;
//    data["datetime"] = ctp_app::strptimestamp(std::string(src->ActionDay) + src->UpdateTime, "%Y%m%d%H:%M:%S");
//    data["datetime"] = datetime + src->UpdateMillisec / 1000.0;
    JSON_ASSIGNMENT_STRING(j, "code", ori.InstrumentID);
    JSON_ASSIGNMENT_STRING(j, "exchange", ori.ExchangeID);
    json_date_assignment(j, "last", ori.LastPrice);
    json_date_assignment(j, "open", ori.OpenPrice);
    json_date_assignment(j, "close", ori.ClosePrice);
    json_date_assignment(j, "high", ori.HighestPrice);
    json_date_assignment(j, "low", ori.LowestPrice);
    json_date_assignment(j, "turnover", ori.Turnover);
    json_date_assignment(j, "open_interest", ori.OpenInterest);
    json_date_assignment(j, "settlement", ori.SettlementPrice);
    json_date_assignment(j, "upper_limit", ori.UpperLimitPrice);
    json_date_assignment(j, "lower_limit", ori.LowerLimitPrice);
    json_date_assignment(j, "bid1", ori.BidPrice1);
    json_date_assignment(j, "ask1", ori.AskPrice1);
    json_date_assignment(j, "volume", ori.Volume);
    json_date_assignment(j, "bsize1", ori.BidVolume1);
    json_date_assignment(j, "asize1", ori.AskVolume1);
}*/

void msg_process::json_parse(CThostFtdcInputOrderField &ori, const nlohmann::json &j) {
    auto off_set = j["offSet"].get<string>();
    if (off_set == TRADE_OF_OPEN) {
        ori.CombOffsetFlag[0] = THOST_FTDC_OF_Open;
    } else {
        ori.CombOffsetFlag[0] = THOST_FTDC_OF_Close;
    }
    json_date_assignment(j, "volume", ori.VolumeTotalOriginal);
    JSON_ASSIGNMENT_STRING(j, "account_id", ori.UserID);
    JSON_ASSIGNMENT_STRING(j, "code", ori.InstrumentID);
    JSON_ASSIGNMENT_STRING(j, "order_ref", ori.OrderRef);
    auto direct = j["direct"].get<string>();
    if (direct == TRADE_D_BUY) {
        ori.Direction = THOST_FTDC_D_Buy;
    } else {
        ori.Direction = THOST_FTDC_D_Sell;
    }
    json_date_assignment(j, "price", ori.LimitPrice);
}

void msg_process::json_parse(CThostFtdcOrderField &ori, const nlohmann::json &j) {

/*    JSON_ASSIGNMENT_STRING(j, "broker_id", ori.BrokerID);
    JSON_ASSIGNMENT_STRING(j, "investor_id", ori.InvestorID);*/
    JSON_ASSIGNMENT_STRING(j, "code", ori.InstrumentID);
    JSON_ASSIGNMENT_STRING(j, "order_ref", ori.OrderRef);
    JSON_ASSIGNMENT_STRING(j, "account_id", ori.UserID);
    json_date_assignment(j, "price_type", ori.OrderPriceType);
    auto direct = j["direct"].get<string>();
    if (direct == TRADE_D_BUY) {
        ori.Direction = THOST_FTDC_D_Buy;
    } else {
        ori.Direction = THOST_FTDC_D_Sell;
    }
    auto off_set = j["offSet"].get<string>();
    if (off_set == TRADE_OF_OPEN) {
        ori.CombOffsetFlag[0] = THOST_FTDC_OF_Open;
    } else {
        ori.CombOffsetFlag[0] = THOST_FTDC_OF_Close;
    }
    SPDLOG_INFO("3");
    ori.CombHedgeFlag[0] = THOST_FTDC_HF_Speculation;
    json_date_assignment(j, "order_price", ori.LimitPrice);
    json_date_assignment(j, "volume", ori.VolumeTotalOriginal);
    ori.ContingentCondition = THOST_FTDC_CC_Immediately;
    ori.MinVolume = 1;
    json_date_assignment(j, "volume", ori.VolumeTotalOriginal);
    ori.StopPrice = 0;
    ori.ForceCloseReason = THOST_FTDC_ORDT_Normal;
    ori.IsAutoSuspend = false;
    JSON_ASSIGNMENT_STRING(j, "order_id", ori.OrderLocalID);
    JSON_ASSIGNMENT_STRING(j, "exchange_id", ori.ExchangeID);
    JSON_ASSIGNMENT_STRING(j, "exchange_id", ori.ExchangeInstID);
    int order_status;
    json_date_assignment(j, "order_status", order_status);
    if (order_status == 1) {
        ori.OrderStatus = THOST_FTDC_OST_AllTraded;
    } else if (order_status == 2 || order_status == 4) {
        ori.OrderStatus = THOST_FTDC_OST_Canceled;
    } else if (order_status == 3) {
        ori.OrderStatus = THOST_FTDC_OST_NoTradeQueueing;
    }
    ori.OrderSubmitStatus = THOST_FTDC_OSS_InsertSubmitted;
    JSON_ASSIGNMENT_STRING(j, "trade_date", ori.TradingDay);
    JSON_ASSIGNMENT_STRING(j, "order_id", ori.OrderSysID);
    ori.OrderSource = THOST_FTDC_OSRC_Participant;
    ori.OrderType = THOST_FTDC_ORDT_Normal;
    json_date_assignment(j, "volume", ori.VolumeTraded);
    json_date_assignment(j, "volume", ori.VolumeTotal);
    JSON_ASSIGNMENT_STRING(j, "order_time", ori.InsertDate);
    JSON_ASSIGNMENT_STRING(j, "order_time", ori.InsertTime);
    JSON_ASSIGNMENT_STRING(j, "order_time", ori.ActiveTime);
    JSON_ASSIGNMENT_STRING(j, "order_time", ori.SuspendTime);
    JSON_ASSIGNMENT_STRING(j, "order_time", ori.UpdateTime);
    JSON_ASSIGNMENT_STRING(j, "account_id", ori.AccountID);
    SPDLOG_INFO("6");
}

void msg_process::json_parse(CThostFtdcTradeField &ori, const nlohmann::json &j) {
    JSON_ASSIGNMENT_STRING(j, "account_id", ori.UserID);
    JSON_ASSIGNMENT_STRING(j, "trade_id", ori.TradeID);
    JSON_ASSIGNMENT_STRING(j, "order_ref", ori.OrderRef);
    JSON_ASSIGNMENT_STRING(j, "code", ori.InstrumentID);
    JSON_ASSIGNMENT_STRING(j, "trade_date", ori.TradeDate);
    JSON_ASSIGNMENT_STRING(j, "trade_time", ori.TradeTime);
    auto direct = j["Direction"].get<string>();
    if (direct == TRADE_D_BUY) {
        ori.Direction = THOST_FTDC_D_Buy;
    } else {
        ori.Direction = THOST_FTDC_D_Sell;
    }
    auto off_set = j["offset_flag"].get<string>();
    if (off_set == TRADE_OF_OPEN) {
        ori.OffsetFlag = THOST_FTDC_OF_Open;
    } else {
        ori.OffsetFlag = THOST_FTDC_OF_Close;
    }
    json_date_assignment(j, "Price", ori.Price);
    json_date_assignment(j, "volume", ori.Volume);
}

void msg_process::json_parse(CThostFtdcDepthMarketDataField &ori, const nlohmann::json &j) {
    JSON_ASSIGNMENT_STRING(j, "code", ori.InstrumentID);
    JSON_ASSIGNMENT_STRING(j, "exchange", ori.ExchangeID);
    json_date_assignment(j, "last", ori.LastPrice);
    json_date_assignment(j, "open", ori.OpenPrice);
    json_date_assignment(j, "close", ori.ClosePrice);
    json_date_assignment(j, "high", ori.HighestPrice);
    json_date_assignment(j, "low", ori.LowestPrice);
    json_date_assignment(j, "turnover", ori.Turnover);
    json_date_assignment(j, "open_interest", ori.OpenInterest);
    json_date_assignment(j, "settlement", ori.SettlementPrice);
    json_date_assignment(j, "upper_limit", ori.UpperLimitPrice);
    json_date_assignment(j, "lower_limit", ori.LowerLimitPrice);
    json_date_assignment(j, "bid1", ori.BidPrice1);
    json_date_assignment(j, "ask1", ori.AskPrice1);
    json_date_assignment(j, "volume", ori.Volume);
    json_date_assignment(j, "bsize1", ori.BidVolume1);
    json_date_assignment(j, "asize1", ori.AskVolume1);
}

void msg_process::json_parse(CThostFtdcInvestorPositionField &ori, const nlohmann::json &j) {
    JSON_ASSIGNMENT_STRING(j, "code", ori.InstrumentID);
    json_date_assignment(j, "margin_occupancy", ori.UseMargin);
    auto direct = j["direction"].get<string>();
    if (direct == TRADE_D_BUY) {
        ori.PosiDirection = THOST_FTDC_PD_Long;
    } else {
        ori.PosiDirection = THOST_FTDC_PD_Short;
    }
    ori.PositionProfit = 0;
    json_date_assignment(j, "avg_price", ori.OpenCost);
    if (ori.PosiDirection == THOST_FTDC_PD_Long) {
        json_date_assignment(j, "freeze_volume", ori.LongFrozen);
        ori.ShortFrozen = 0;
    } else {
        ori.LongFrozen = 0;
        json_date_assignment(j, "freeze_volume", ori.ShortFrozen);
    }
    ori.PositionDate = THOST_FTDC_PSD_Today;
    json_date_assignment(j, "volume", ori.Position);
    ori.CloseVolume = 0;
    ori.YdPosition = 0;
}

void msg_process::json_parse(CThostFtdcTradingAccountField &ori, const nlohmann::json &j) {
    JSON_ASSIGNMENT_STRING(j, "account_id", ori.AccountID);
    json_date_assignment(j, "pre_balance", ori.PreBalance);
    json_date_assignment(j, "available_funds", ori.Available);
    json_date_assignment(j, "commission", ori.Commission);
    json_date_assignment(j, "margin_occupancy", ori.CurrMargin);
    json_date_assignment(j, "close_profit", ori.CloseProfit);
    json_date_assignment(j, "position_profit", ori.PositionProfit);
    ori.PreCredit = 0;
    ori.PreMortgage = 0;
    ori.Mortgage = 0;
    ori.Withdraw = 0;
    ori.Deposit = 0;
    ori.CashIn = 0;
}

void msg_process::json_parse(CThostFtdcInstrumentField &ori, const nlohmann::json &j) {
    JSON_ASSIGNMENT_STRING(j, "code", ori.InstrumentID);
    JSON_ASSIGNMENT_STRING(j, "exchange_id", ori.ExchangeID);
    json_date_assignment(j, "volume_multiple", ori.VolumeMultiple);
    json_date_assignment(j, "price_tick", ori.PriceTick);
    ori.IsTrading = true;
    ///市价单最大下单量
    ori.MaxMarketOrderVolume = 1000;
    ///市价单最小下单量
    ori.MinMarketOrderVolume = 1;
    ///限价单最大下单量
    ori.MaxLimitOrderVolume = 1000;
    ///限价单最小下单量
    ori.MinLimitOrderVolume = 1;
    json_date_assignment(j, "margin_ratio", ori.ShortMarginRatio);
    json_date_assignment(j, "margin_ratio", ori.LongMarginRatio);
}

void msg_process::json_parse(CThostFtdcInstrumentMarginRateField &ori, const nlohmann::json &j) {
    JSON_ASSIGNMENT_STRING(j, "code", ori.InstrumentID);
    ori.LongMarginRatioByVolume = 0;
    ori.ShortMarginRatioByVolume = 0;
    json_date_assignment(j, "margin_ratio", ori.LongMarginRatioByMoney);
    json_date_assignment(j, "margin_ratio", ori.ShortMarginRatioByMoney);

}

void msg_process::json_parse(CThostFtdcInstrumentCommissionRateField &ori, const nlohmann::json &j) {
    JSON_ASSIGNMENT_STRING(j, "code", ori.InstrumentID);
    json_date_assignment(j, "open_by_money", ori.OpenRatioByMoney);
    json_date_assignment(j, "open_by_volume", ori.OpenRatioByVolume);
    json_date_assignment(j, "close_by_money", ori.CloseRatioByMoney);
    json_date_assignment(j, "close_by_volume", ori.CloseRatioByVolume);
    json_date_assignment(j, "close_today_by_money", ori.CloseTodayRatioByMoney);
    json_date_assignment(j, "close_today_by_volume", ori.CloseTodayRatioByVolume);
}

void msg_process::json_parse(CThostFtdcInvestorPositionDetailField &ori, const nlohmann::json &j) {
    JSON_ASSIGNMENT_STRING(j, "code", ori.InstrumentID);
    JSON_ASSIGNMENT_STRING(j, "trade_id", ori.TradeID);
    JSON_ASSIGNMENT_STRING(j, "trade_date", ori.OpenDate);
    JSON_ASSIGNMENT_STRING(j, "code", ori.InstrumentID);
    auto direct = j["direction"].get<string>();
    if (direct == TRADE_D_BUY) {
        ori.Direction = THOST_FTDC_D_Buy;
    } else {
        ori.Direction = THOST_FTDC_D_Sell;
    }
    json_date_assignment(j, "volume", ori.Volume);
    json_date_assignment(j, "position_price", ori.PositionProfitByTrade);
    json_date_assignment(j, "close_volume", ori.CloseVolume);
    json_date_assignment(j, "close_profit", ori.CloseProfitByTrade);
}

void msg_process::on_query_Order(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcOrderField ori{};
    CThostFtdcRspInfoField RspInfo{};
    RspInfo.ErrorID = 0;
    bool bIsLast;
    int count = 0;
    for (auto &order :respond) {
        count++;
        bIsLast = count == respond.size();
        json_parse(ori, order);
        m_pSpi->OnRspQryOrder(&ori, &RspInfo, 0, bIsLast);
    }
    EXIT_FUNCTION_INFO;
}

void msg_process::on_order(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcOrderField ori{};
    json_parse(ori, respond);
    ori.SessionID = m_session_id;
    ori.FrontID = m_front_id;
    m_pSpi->OnRtnOrder(&ori);
    ENTER_FUNCTION_INFO;
}

void msg_process::on_trade(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcTradeField ori{};
    json_parse(ori, respond);
    m_pSpi->OnRtnTrade(&ori);
    EXIT_FUNCTION_INFO;
}

void msg_process::on_query_trade(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcTradeField ori{};
    CThostFtdcRspInfoField RspInfo{};
    RspInfo.ErrorID = 0;
    bool bIsLast;
    int count = 0;
    for (auto &order :respond) {
        count++;
        bIsLast = count == respond.size();
        json_parse(ori, order);
        m_pSpi->OnRspQryTrade(&ori, &RspInfo, 0, bIsLast);
    }
    EXIT_FUNCTION_INFO;
}

void msg_process::on_position_detail_info(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcRspInfoField RspInfo{};
    bool bIsLast;
    CThostFtdcInvestorPositionDetailField ori{};
    if (respond.is_null()) {
        m_pSpi->OnRspQryInvestorPositionDetail(&ori, &RspInfo, 0, bIsLast);
        return;
    }
    auto status = ext_parm["status"].get<string>();
    if (status == "ok")
        RspInfo.ErrorID = 0;
    else {
        RspInfo.ErrorID = -1;
        m_pSpi->OnRspQryInvestorPositionDetail(&ori, &RspInfo, 0, true);
        return;
    }
    int count = 0;
    for (auto &position :respond) {
        auto &detail_list = position["detail"];
        count++;
        int detail_count = 0;
        for (auto &detail:detail_list) {
            detail_count++;
            json_parse(ori, detail);
            bIsLast = count == respond.size() && detail_count == detail_list.size();
            m_pSpi->OnRspQryInvestorPositionDetail(&ori, &RspInfo, 0, bIsLast);
        }
    }
    ENTER_FUNCTION_INFO;
}

void msg_process::on_position_info(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    SPDLOG_INFO("on_position_info:{}", respond.dump());
    CThostFtdcRspInfoField RspInfo{};
    bool bIsLast;
    CThostFtdcInvestorPositionField ori{};
    if (respond.is_null()) {
        m_pSpi->OnRspQryInvestorPosition(&ori, &RspInfo, 0, bIsLast);
        return;
    }
    auto status = ext_parm["status"].get<string>();
    if (status == "ok")
        RspInfo.ErrorID = 0;
    else {
        RspInfo.ErrorID = -1;
        m_pSpi->OnRspQryInvestorPosition(&ori, &RspInfo, 0, true);
        return;
    }
    bool is_last;
    json_date_assignment(ext_parm, "is_last", is_last);
    int count = 0;
    for (auto &order :respond) {
        count++;
        json_parse(ori, order);
        bIsLast = count == respond.size() && is_last;
        m_pSpi->OnRspQryInvestorPosition(&ori, &RspInfo, 0, bIsLast);
    }
    EXIT_FUNCTION_INFO;
}

void msg_process::on_account_info(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcRspInfoField RspInfo{};
    auto status = ext_parm["status"].get<string>();
    if (status == "ok")
        RspInfo.ErrorID = 0;
    else
        RspInfo.ErrorID = -1;
    CThostFtdcTradingAccountField ori{};
    json_parse(ori, respond);
    m_pSpi->OnRspQryTradingAccount(&ori, &RspInfo, 0, true);
    ENTER_FUNCTION_INFO;
}

void msg_process::on_market_info(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcRspInfoField RspInfo{};
    CThostFtdcDepthMarketDataField ori{};
    auto status = ext_parm["status"].get<string>();
    if (status == "ok")
        RspInfo.ErrorID = 0;
    else {
        RspInfo.ErrorID = -1;
        m_pSpi->OnRspQryDepthMarketData(&ori, &RspInfo, 0, true);
        return;
    }
    int count = 0;
    bool bIsLast;
    for (auto &order :respond) {
        count++;
        json_parse(ori, order);
        bIsLast = count == respond.size();
        m_pSpi->OnRspQryDepthMarketData(&ori, &RspInfo, 0, bIsLast);
    }
    ENTER_FUNCTION_INFO;
}

void msg_process::on_instrument_commission(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcRspInfoField RspInfo{};
    CThostFtdcInstrumentCommissionRateField ori{};
    auto status = ext_parm["status"].get<string>();
    bool is_last;
    json_date_assignment(ext_parm, "is_last", is_last);
    if (status == "ok")
        RspInfo.ErrorID = 0;
    else {
        RspInfo.ErrorID = -1;
        m_pSpi->OnRspQryInstrumentCommissionRate(&ori, &RspInfo, 0, true);
        return;
    }
    int count = 0;
    bool bIsLast;
    for (auto &order :respond) {
        count++;
        json_parse(ori, order);
        bIsLast = count == respond.size() && is_last;
        m_pSpi->OnRspQryInstrumentCommissionRate(&ori, &RspInfo, 0, bIsLast);
    }
    ENTER_FUNCTION_INFO;
}

void msg_process::on_instrument_margin(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcRspInfoField RspInfo{};
    CThostFtdcInstrumentField ori{};
    bool is_last;
    json_date_assignment(ext_parm, "is_last", is_last);
    auto status = ext_parm["status"].get<string>();
    if (status == "ok")
        RspInfo.ErrorID = 0;
    else {
        RspInfo.ErrorID = -1;
        m_pSpi->OnRspQryInstrument(&ori, &RspInfo, 0, true);
        return;
    }
    int count = 0;
    bool bIsLast;
    for (auto &order :respond) {
        count++;
        json_parse(ori, order);
        bIsLast = count == respond.size() && is_last;
        m_pSpi->OnRspQryInstrument(&ori, &RspInfo, 0, bIsLast);
    }
    EXIT_FUNCTION_INFO;
}

void msg_process::on_dis_connect(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    m_pSpi->OnFrontDisconnected(0);
    ENTER_FUNCTION_INFO;
};

void msg_process::on_connect(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    m_pSpi->OnFrontConnected();
    ENTER_FUNCTION_INFO;
};

void msg_process::on_order_cancel(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcRspInfoField RspInfo{};
    auto status = ext_parm["status"].get<string>();
    if (status == "ok")
        RspInfo.ErrorID = 0;
    else
        RspInfo.ErrorID = -1;
    CThostFtdcInputOrderActionField InputOrderAction{};
    InputOrderAction.SessionID = m_session_id;
    InputOrderAction.FrontID = m_front_id;
    InputOrderAction.RequestID = 0;
    JSON_ASSIGNMENT_STRING(respond, "order_ref", InputOrderAction.OrderRef);
    JSON_ASSIGNMENT_STRING(respond, "order_id", InputOrderAction.OrderSysID);
    m_pSpi->OnRspOrderAction(&InputOrderAction, &RspInfo, 0, true);
    ENTER_FUNCTION_INFO;
}

void msg_process::on_logon(const nlohmann::json &j, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    ASSERT_JSON_KEY(j, "trade_date");
    CThostFtdcRspInfoField RspInfo{};
    CThostFtdcRspUserLoginField ori{};
    auto status = ext_parm["status"].get<string>();
    if (status == "ok")
        RspInfo.ErrorID = 0;
    else {
        RspInfo.ErrorID = -1;
        m_pSpi->OnRspUserLogin(&ori, &RspInfo, 0, true);
        return;
    }
    std::default_random_engine e(static_cast<unsigned int>(time(nullptr)));
    std::uniform_int_distribution<unsigned> u(0, 10000);
    int count = 0;
    m_session_id = u(e);
    m_front_id = u(e);
    m_trade_date = j["trade_date"].get<string>();
    ori.FrontID = m_front_id;
    ori.SessionID = m_session_id;
    m_pSpi->OnRspUserLogin(&ori, &RspInfo, 0, true);
    ENTER_FUNCTION_INFO;
};

void msg_process::on_logout(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcRspInfoField RspInfo{};
    auto status = ext_parm["status"].get<string>();
    if (status == "ok")
        RspInfo.ErrorID = 0;
    else
        RspInfo.ErrorID = -1;
    CThostFtdcUserLogoutField ori{};
    JSON_ASSIGNMENT_STRING(respond, "account_id", ori.UserID);
    m_pSpi->OnRspUserLogout(&ori, &RspInfo, 0, true);
    ENTER_FUNCTION_INFO;
};

void msg_process::on_authenticate(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    SPDLOG_INFO("get msg respond:{},status:{}", respond.dump(), ext_parm.dump());
    CThostFtdcRspInfoField RspInfo{};
    RspInfo.ErrorID = 0;
    CThostFtdcRspAuthenticateField ori{};
    JSON_ASSIGNMENT_STRING(respond, "account_id", ori.UserID);
    SPDLOG_INFO("begin call:OnRspAuthenticate");
    m_pSpi->OnRspAuthenticate(&ori, &RspInfo, 0, true);
    ENTER_FUNCTION_INFO;
};

void msg_process::on_order_insert(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    SPDLOG_INFO("on_order_insert respond:{}", respond.dump());
    CThostFtdcRspInfoField RspInfo{};
    RspInfo.ErrorID = 0;
    CThostFtdcInputOrderField ori{};
    JSON_ASSIGNMENT_STRING(respond, "account_id", ori.UserID);
    json_parse(ori, respond);
    m_pSpi->OnRspOrderInsert(&ori, &RspInfo, 0, true);
    ENTER_FUNCTION_INFO;
}

void msg_process::on_err_order_insert(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    SPDLOG_INFO("on_err_order_insert date: {}", respond.dump());
    CThostFtdcRspInfoField RspInfo{};
    RspInfo.ErrorID = -1;
    CThostFtdcInputOrderField ori{};
    JSON_ASSIGNMENT_STRING(respond, "account_id", ori.UserID);
    json_parse(ori, respond);
    m_pSpi->OnErrRtnOrderInsert(&ori, &RspInfo);
    ENTER_FUNCTION_INFO;
}

void msg_process::on_instrument_status(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    auto code_status = respond["status"].get<string>();
    CThostFtdcInstrumentStatusField ori{};
    ori.InstrumentStatus = code_status.c_str()[0];
    auto code_list = respond["code_list"];
    if (!code_list.is_array()) return;
    for (auto &code_info:code_list) {
        JSON_ASSIGNMENT_STRING(code_info, "code", ori.InstrumentID);
        JSON_ASSIGNMENT_STRING(code_info, "exchange", ori.ExchangeID);
        JSON_ASSIGNMENT_STRING(code_info, "exchange", ori.ExchangeInstID);
        ori.EnterReason = THOST_FTDC_IER_Automatic;
        m_pSpi->OnRtnInstrumentStatus(&ori);
    }
    EXIT_FUNCTION_INFO;
}

void msg_process::on_settle_info_confirm(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcSettlementInfoConfirmField ori{};
    CThostFtdcRspInfoField RspInfo{};
    RspInfo.ErrorID = 0;
    JSON_ASSIGNMENT_STRING(respond, "account_id", ori.AccountID);
    JSON_ASSIGNMENT_STRING(respond, "confirm_date", ori.ConfirmDate);
    JSON_ASSIGNMENT_STRING(respond, "confirm_time", ori.ConfirmTime);
    m_pSpi->OnRspSettlementInfoConfirm(&ori, &RspInfo, 0, true);
    EXIT_FUNCTION_INFO;
}

msg_process::CALL_BACK_FUNC &msg_process::get_call_func(const string &func_name) {
    auto it = call_back_func_map.find(func_name);
    if (it == call_back_func_map.end()) {
        CTP_ABORT("消息类型错误 for msg_type:{}", func_name);
    }
    return it->second;
}

void msg_process::query_market_date(const nlohmann::json &respond, const nlohmann::json &ext_parm) {
    ENTER_FUNCTION_INFO;
    CThostFtdcDepthMarketDataField ori{};
    CThostFtdcRspInfoField RspInfo{};
    bool is_last;
    json_date_assignment(ext_parm, "is_last", is_last);
    RspInfo.ErrorID = 0;
    if (respond.is_array()) {
        int count = 0;
        bool bIsLast;
        for (auto &order :respond) {
            count++;
            bIsLast = count == respond.size() && is_last;
            json_parse(ori, order);
            m_pSpi->OnRspQryDepthMarketData(&ori, &RspInfo, 0, bIsLast);
        }
    } else {
        json_parse(ori, respond);
        m_pSpi->OnRspQryDepthMarketData(&ori, &RspInfo, 0, true);
    }
    EXIT_FUNCTION_INFO;
}

void msg_process::RegisterAll() {
    RegisterFunc("order_info",
                 std::bind(&msg_process::on_order, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("trade_info",
                 std::bind(&msg_process::on_trade, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("account_info",
                 std::bind(&msg_process::on_account_info, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("market_date",
                 std::bind(&msg_process::on_market_info, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("logon",
                 std::bind(&msg_process::on_logon, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("logout",
                 std::bind(&msg_process::on_logout, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("CONNECT",
                 std::bind(&msg_process::on_connect, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("DIS_CONNECT",
                 std::bind(&msg_process::on_dis_connect, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("authenticate",
                 std::bind(&msg_process::on_authenticate, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("insert_order",
                 std::bind(&msg_process::on_order_insert, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("on_err_order_insert",
                 std::bind(&msg_process::on_err_order_insert, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("cancel_order",
                 std::bind(&msg_process::on_order_cancel, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("instrument_status",
                 std::bind(&msg_process::on_instrument_status, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("settle_info_confirm",
                 std::bind(&msg_process::on_settle_info_confirm, this, std::placeholders::_1, std::placeholders::_2));
    /// 查询返回包处理
    RegisterFunc("query_market_date",
                 std::bind(&msg_process::query_market_date, this, std::placeholders::_1, std::placeholders::_2));
    /* RegisterFunc("position_info",
                  std::bind(&msg_process::on_position_info, this, std::placeholders::_1, std::placeholders::_2));*/
    RegisterFunc("query_position",
                 std::bind(&msg_process::on_position_info, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("query_position_detail",
                 std::bind(&msg_process::on_position_detail_info, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("query_margin_commission",
                 std::bind(&msg_process::on_instrument_commission, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("query_instrument_margin",
                 std::bind(&msg_process::on_instrument_margin, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("query_trade",
                 std::bind(&msg_process::on_query_trade, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("query_order",
                 std::bind(&msg_process::on_query_Order, this, std::placeholders::_1, std::placeholders::_2));
    RegisterFunc("query_account",
                 std::bind(&msg_process::on_account_info, this, std::placeholders::_1, std::placeholders::_2));
}

void msg_process::process_msg(const nlohmann::json &respond) {
    try {
        ASSERT_JSON_KEY(respond, "data");
        ASSERT_JSON_KEY(respond, "status");
        ASSERT_JSON_KEY(respond, "msg_type");
        auto date = respond["data"];
        auto msg_type = respond["msg_type"].get<string>();
        auto func = get_call_func(msg_type);
        if (msg_type == "query_position") {
            SPDLOG_DEBUG("process_msg msg_type:{} msg:{}", msg_type, respond.dump());
        }
        func(date, respond);
    } catch (ctp_app::CtpError &e) {
        SPDLOG_ERROR("process_msg catch  err msg:{} from respond:{}", e.what(), respond.dump());
    } catch (...) {
        SPDLOG_ERROR("process_msg catch unknow err msg from respond:{}", respond.dump());
    }
}
