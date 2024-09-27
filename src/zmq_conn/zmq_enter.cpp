//
// Created by admin、 on 2021/11/25.
//
#include "trade_context.h"
#include <spdlog/spdlog.h>
#include <ctp_error.h>
#include <common/TradeDate.h>
#include "zmq_enter.h"

#define ENTER_FUNC_TRACE_ENTER {SPDLOG_TRACE("enter func:{} request:{}", __FUNCTION__,request.dump());}
#define EXIT_FUNC_TRACE_ENTER {SPDLOG_TRACE("exit func:{} respond:{}", __FUNCTION__,respond.dump());}
#define ENTER_FUNC_ENTER {SPDLOG_INFO("enter func:{} request:{}", __FUNCTION__,request.dump());}
#define EXIT_FUNC_ENTER {SPDLOG_INFO("exit func:{} respond:{}", __FUNCTION__,respond.dump());}
#define ASSERT_REQUEST_KEY(KEY) {    \
     if(!request.contains(KEY)){ \
        ctp_app::abort("func:{},{} key is not exits",__FUNCTION__,KEY); \
    }}

void zmq_func::echo(const nlohmann::json &request, nlohmann::json &respond) {
    ENTER_FUNC_ENTER
    respond.push_back("hello world");
    EXIT_FUNC_ENTER
}


void zmq_func::insert_match_smart_order(const nlohmann::json &request, nlohmann::json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("volume")
    ASSERT_REQUEST_KEY("code")

    EXIT_FUNC_ENTER
}

void zmq_func::modify_order(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    ASSERT_REQUEST_KEY("code")
    ASSERT_REQUEST_KEY("order_id")
    ASSERT_REQUEST_KEY("price_type")
    ASSERT_REQUEST_KEY("volume")
    auto PriceType = request["price_type"].get<std::string>();
    if (PriceType != PRICE_TYPE_LimitPrice && PriceType != PRICE_TYPE_MarketPrice) {
        CTP_ABORT("错误的价格类型:{}", PriceType);
    }
    auto &trade = trade_context::GetInstance().get_trade();
    respond = trade.modify_order(request);
    EXIT_FUNC_ENTER
}

void zmq_func::insert_order(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    ASSERT_REQUEST_KEY("code")
    ASSERT_REQUEST_KEY("direct")
    ASSERT_REQUEST_KEY("offSet")
    ASSERT_REQUEST_KEY("price_type")
    ASSERT_REQUEST_KEY("volume")
    auto Direct = request["direct"].get<std::string>();
    auto OffSet = request["offSet"].get<std::string>();
    auto PriceType = request["price_type"].get<std::string>();
    if (Direct != TRADE_D_BUY && Direct != TRADE_D_SELL) {
        CTP_ABORT("错误的买卖方向:{}", Direct);
    } else if (OffSet != TRADE_OF_CLOSE && OffSet != TRADE_OF_OPEN) {
        CTP_ABORT("错误的报单类型:{}", OffSet);
    } else if (PriceType != PRICE_TYPE_LimitPrice && PriceType != PRICE_TYPE_MarketPrice) {
        CTP_ABORT("错误的价格类型:{}", PriceType);
    }
    auto &trade = trade_context::GetInstance().get_trade();
    respond = trade.req_order_insert(request);
    EXIT_FUNC_ENTER
}
static void authenticate(const json &request, nlohmann::json &respond){
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    auto account_id = request["account_id"].get<string>();
    nlohmann::json ret;
    ret["account_id"] = account_id;
    MudServer::GetInstance().publish(account_id, "on_authenticate", ret);
    respond = request;
    EXIT_FUNC_ENTER
}
void zmq_func::cancel_order(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    ASSERT_REQUEST_KEY("order_id")
    auto &trade = trade_context::GetInstance().get_trade();
    respond = request;
    respond["order_ref"] = trade.cancel_order(request);
    EXIT_FUNC_ENTER
}

void zmq_func::req_condition_order(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    ASSERT_REQUEST_KEY("code")
    ASSERT_REQUEST_KEY("direct")
    ASSERT_REQUEST_KEY("volume")
    ASSERT_REQUEST_KEY("condition_type")
    auto condition_type = request["condition_type"].get<int>();
    auto Direct = request["direct"].get<std::string>();
    auto volume = request["volume"].get<int>();
    if (Direct != TRADE_D_BUY && Direct != TRADE_D_SELL) {
        CTP_ABORT("错误的买卖方向:{}", Direct);
    } else if (condition_type > 6 || condition_type < 1) {
        CTP_ABORT("错误的止盈止损类型:{}", condition_type);
    } else if (volume < 0) {
        CTP_ABORT("错误的报单手数量:{}", volume);
    }
    if (condition_type == ConditionOrderInfo::OPEN_STOP
        || condition_type == ConditionOrderInfo::CLOSE_STOP) {
        ASSERT_REQUEST_KEY("stop_price")
    } else if (condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT
               || condition_type == ConditionOrderInfo::CLOSE_TAKE_PROFIT) {
        ASSERT_REQUEST_KEY("take_profit_price")
    } else if (condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP
               || condition_type == ConditionOrderInfo::CLOSE_TAKE_PROFIT_AND_STOP) {
        ASSERT_REQUEST_KEY("stop_price")
        ASSERT_REQUEST_KEY("take_profit_price")
    }
    if (condition_type == ConditionOrderInfo::OPEN_STOP
        || condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT
        || condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP) {
        ASSERT_REQUEST_KEY("price_type")
        auto price_type = request["price_type"].get<std::string>();
        if (price_type != PRICE_TYPE_LimitPrice && price_type != PRICE_TYPE_MarketPrice) {
            CTP_ABORT("错误的价格类型:{}", price_type);
        }
    }
    auto &trade = trade_context::GetInstance().get_trade();
    respond = trade.req_condition_order(request);
    EXIT_FUNC_ENTER
}

void zmq_func::modify_condition_order(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    ASSERT_REQUEST_KEY("condition_order_id")
    ASSERT_REQUEST_KEY("code")
    ASSERT_REQUEST_KEY("volume")
    auto &trade = trade_context::GetInstance().get_trade();
    respond = trade.modify_condition_order(request);
    EXIT_FUNC_ENTER
}

void zmq_func::cancel_condition_order(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    ASSERT_REQUEST_KEY("condition_order_id")
    auto &trade = trade_context::GetInstance().get_trade();
    respond = trade.cancel_condition_order(request);
    EXIT_FUNC_ENTER
}

void zmq_func::query_position(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    auto &trade = trade_context::GetInstance().get_trade();
    respond = trade.query_position(request);
    EXIT_FUNC_ENTER
}

void zmq_func::query_account(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    respond = trade_context::GetInstance().get_trade().query_account_info(request);
    EXIT_FUNC_ENTER
}

void zmq_func::query_trade(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    respond = trade_context::GetInstance().get_trade().query_trade(request);
    EXIT_FUNC_ENTER
}

void zmq_func::query_order(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    respond = trade_context::GetInstance().get_trade().query_order(request);
    EXIT_FUNC_ENTER
}

void zmq_func::query_condition_order(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    respond = trade_context::GetInstance().get_trade().query_condition_order(request);
    EXIT_FUNC_ENTER
}

void zmq_func::add_account(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    ASSERT_REQUEST_KEY("fund")
    auto &trade = trade_context::GetInstance().get_trade();
    trade.add_account(request);
    respond = request;
    EXIT_FUNC_ENTER
}

void zmq_func::logon(const json &request, nlohmann::json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    auto &trade = trade_context::GetInstance().get_trade();
    auto AccountId = request["account_id"].get<std::string>();
    trade.account_load(AccountId);
    respond = request;
    respond["trade_date"] = TradeDate::getTradeDate().format("%Y%m%d");
    EXIT_FUNC_ENTER
}

void zmq_func::account_load(const json &request, nlohmann::json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("account_id")
    auto &trade = trade_context::GetInstance().get_trade();
    auto AccountId = request["account_id"].get<std::string>();
    trade.account_load(AccountId);
    respond = request;
    EXIT_FUNC_ENTER
}

void zmq_func::test_tick(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("code")
    ASSERT_REQUEST_KEY("update_time")
    ASSERT_REQUEST_KEY("bid_price1")
    ASSERT_REQUEST_KEY("ask_price1")
    auto &trade = trade_context::GetInstance().get_trade();
    trade.test_tick(request);
    respond = request;
    EXIT_FUNC_ENTER
}

void zmq_func::query_margin_commission(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("code")
    auto &trade = trade_context::GetInstance().get_trade();
    respond = trade::query_margin_commission(request);
//    EXIT_FUNC_ENTER
}

void zmq_func::query_instrument_margin(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    ASSERT_REQUEST_KEY("code")
    auto &trade = trade_context::GetInstance().get_trade();
    respond =     trade::query_instrument_margin(request);;
/*    EXIT_FUNC_ENTER*/
}

void zmq_func::query_market_date(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    auto &trade = trade_context::GetInstance().get_trade();
    respond = trade::query_market_date(request);;
//    EXIT_FUNC_ENTER
}
void zmq_func::authenticate(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    respond = request;
    return;
    EXIT_FUNC_ENTER
}
void zmq_func::settle_info_confirm(const json &request, json &respond) {
    ENTER_FUNC_ENTER
    respond = request;
    return;
    EXIT_FUNC_ENTER
}
