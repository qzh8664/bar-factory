#ifndef JSQPY_CTP_H
#define JSQPY_CTP_H

#include <iostream>
#include <string>
#include "ThostFtdcUserApiStruct.h"
#include "utils/local_string.h"
#define ACCOUNT_KEY "user_account"
#define SESSION_ID_KEY "session_id"
#define FRONT_ID_KEY "front_id"
#define STRATEGY_ID "strategy_id"
#define ORDER_TYPE "order_type"
#define STRATEGY_LIST "strategy_id"
#define STRATEGY_ORDER_ID "strategy_order_id"
#define STRATEGY_SPLIT_ORDER_ID "strategy_split_order_id"

#include "nlohmann/json.hpp"
#include <limits>
#include <cfloat>


inline nlohmann::json parse_from(const CThostFtdcTradingAccountField *src) {
    nlohmann::json data;
    data["account_id"] = src->AccountID;
    data["pre_balance"] = src->PreBalance;
    data["available"] = src->Available;
    data["commission"] = src->Commission;
    data["margin"] = src->CurrMargin;
    data["close_profit"] = src->CloseProfit;
    data["position_profit"] = src->PositionProfit;

    data["balance"] = (src->PreBalance - src->PreCredit - src->PreMortgage +
                       src->Mortgage - src->Withdraw + src->Deposit +
                       src->CloseProfit + src->PositionProfit + src->CashIn -
                       src->Commission);
    return data;
}

inline nlohmann::json parse_from(CThostFtdcDepthMarketDataField *src) {
    nlohmann::json data;
//    data["datetime"] = ctp_app::strptimestamp(std::string(src->ActionDay) + src->UpdateTime, "%Y%m%d%H:%M:%S");
//    data["datetime"] = datetime + src->UpdateMillisec / 1000.0;
    data["code"] = src->InstrumentID;
    data["exchange"] = src->ExchangeID;
    data["last"] = local_string::Round(src->LastPrice,4);
    data["open"] = local_string::Round(src->OpenPrice,4);
    data["close"] = local_string::Round(src->ClosePrice,4);
    data["high"] = local_string::Round(src->HighestPrice,4);
    data["low"] = local_string::Round(src->LowestPrice,4);
    data["turnover"] = local_string::Round(src->Turnover,4);
    data["open_interest"] = local_string::Round(src->OpenInterest,4);
    data["settlement"] = src->SettlementPrice == DBL_MAX ? 0 : src->SettlementPrice;
    data["upper_limit"] = local_string::Round(src->UpperLimitPrice,4);
    data["lower_limit"] = local_string::Round(src->LowerLimitPrice,4);
    data["bid1"] = local_string::Round(src->BidPrice1,4);
    data["ask1"] = local_string::Round(src->AskPrice1,4);
    data["volume"] = local_string::Round(src->Volume,4);
    data["bsize1"] = local_string::Round(src->BidVolume1,4);
    data["asize1"] = local_string::Round(src->AskVolume1,4);
    return data;
}

#endif