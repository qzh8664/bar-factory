//
// Created by admin、 on 2023/2/9.
//

#include <utils/InstrumentTradeConfig.h>
#include <dis_user/zmq_adaptor.h>
#include "trade.h"
#include "FeeCalc.h"
#include "IdGenerate.h"
#include "trade_context.h"
#include "ctp.h"
#include "common/TradeDate.h"

void trade::init() {
    m_account_cache_map.reserve(MAX_USER_COUNT);
}

void trade::dump_user_cache() {
    list<AccountFundInfo> account_info_list;
    unordered_map<string, OrderInfo> order_map;
    list<TradeInfo> trade_list;
    list<AccountPositionBase> account_pos_list;
    list<AccountPositionDetail> account_pos_detail_list;
    vector<string> account_list;
    for (auto &item:m_account_cache_map) {
        account_list.push_back(item.first);
    }
    for (auto &account_id:account_list) {
        try {
            auto &user_cache = get_user_cache(account_id);
            user_cache.get_user_modify_detail(account_info_list,
                                                     order_map,
                                                     trade_list,
                                                     account_pos_list,
                                                     account_pos_detail_list);
        }
        catch (ctp_app::CtpError &e) {
            SPDLOG_ERROR("get user modify detail error for account_id:{}",account_id);
            continue;
        }

    }
    SPDLOG_INFO("dump_user_cache account_fund size:{} pos size:{} pos detail size:{} order size:{} trade_size:{}",
            account_info_list.size(),account_pos_list.size(),account_pos_detail_list.size(),
            order_map.size(),trade_list.size());
    AccountPositionDetail::replace_dump_list_to_db(account_pos_detail_list);
    AccountPositionBase::replace_dump_list_to_db(account_pos_list);
    TradeInfo::replace_dump_list_to_db(trade_list);
    OrderInfo::replace_dump_list_to_db(order_map);
    AccountFundInfo::replace_dump_list_to_db(account_info_list);
}

void trade::add_account(const nlohmann::json &account_detail) {
    ENTER_FUNCTION_INFO;
    auto account_id = account_detail["account_id"].get<std::string>();
    auto Fund = account_detail["fund"].get<double>();
    auto it = m_account_cache_map.find(account_id);
    if (it != m_account_cache_map.end()) {
        CTP_ABORT("账号:{}已存在", account_id);
    }
    m_account_cache_map.insert(std::make_pair(account_id, Investor_cache()));
    it = m_account_cache_map.find(account_id);
    if (it != m_account_cache_map.end()) {
        it->second.init_account(account_id, Fund);
    }
    EXIT_FUNCTION_INFO;
}

TradeInfo trade::gen_trade(Investor_cache &user_cache, OrderInfo &order_info) {
    TradeInfo trade_info;
    fill_trade(order_info, trade_info);
    user_cache.on_trade(trade_info);
    trade_info.insert_dump_to_db();
    MudServer::GetInstance().publish(order_info.account_id, "trade_info", trade_info.to_json());
    return trade_info;
};

/*void trade::calc_profit(Investor_cache &user_cache, CThostFtdcDepthMarketDataField *pDepthMarketData) {
    ENTER_FUNCTION;
    user_cache.on_tick(pDepthMarketData);
    ///每秒计算一次,并推送详情给用户
    if (m_second_chg.get_fit()) {
        user_cache.calc_account_profit();
        auto account_info = user_cache.get_account_info();
        ///TODO account_info广播
    }
    EXIT_FUNCTION;
}*/
void trade::test_tick(const nlohmann::json &order_detail) {
    ENTER_FUNCTION_INFO;
    CThostFtdcDepthMarketDataField DepthMarketData{};
    auto code = order_detail["code"].get<std::string>();
    auto update_time = order_detail["update_time"].get<std::string>();
    strcpy(DepthMarketData.InstrumentID, code.c_str());
    SPDLOG_INFO("get InstrumentID:{}", code);
    SPDLOG_INFO("get update_time:{}", update_time);
    strcpy(DepthMarketData.UpdateTime, update_time.c_str());
    DepthMarketData.BidPrice1 = order_detail["bid_price1"].get<double>();
    SPDLOG_INFO("get bid_price1:{}", DepthMarketData.BidPrice1);
    DepthMarketData.AskPrice1 = order_detail["ask_price1"].get<double>();
    SPDLOG_INFO("get ask_price1:{}", DepthMarketData.AskPrice1);
    DepthMarketData.SettlementPrice = order_detail["settle_price"].get<double>();
    SPDLOG_INFO("get SettlementPrice:{}", DepthMarketData.SettlementPrice);
    DepthMarketData.Volume = order_detail["volume"].get<int>();
    SPDLOG_INFO("get Volume:{}", DepthMarketData.Volume);
    DepthMarketData.ClosePrice = order_detail["close_price"].get<double>();
    SPDLOG_INFO("get ClosePrice:{}", DepthMarketData.ClosePrice);
    m_order_queue.on_tick(&DepthMarketData);
    m_condition_order_cache.on_tick(&DepthMarketData);
}

void trade::on_tick(CThostFtdcDepthMarketDataField *pDepthMarketData) {
/*    m_second_chg.fit();*/
    m_order_queue.on_tick(pDepthMarketData);
    m_condition_order_cache.on_tick(pDepthMarketData);
}

void trade::fill_trade(const OrderInfo &order_info,
                       TradeInfo &trade_info) {
    ENTER_FUNCTION;
    trade_info.account_id = order_info.account_id;
    trade_info.order_id = order_info.order_id;
    trade_info.order_ref = order_info.order_ref;
    trade_info.trade_id = IdGenerate::GetNextTradeSeq();
    trade_info.code = order_info.code;
    trade_info.trade_date = order_info.trade_date;
    trade_info.trade_time = order_info.trade_time;
    trade_info.Direction = order_info.direction;
    trade_info.offset_flag = order_info.offset_flag;
    trade_info.Price = order_info.trade_price;
    trade_info.Volume = order_info.volume;
    trade_info.commission = FeeCalc::CalcCommissionRate(trade_info);
    EXIT_FUNCTION;
}

void trade::query_account_profit_task() {
    ENTER_FUNCTION_INFO;
    vector<string> account_list;
    for (auto &item:m_account_cache_map) {
        account_list.push_back(item.first);
    }
    for (auto &account_id:account_list) {
        try {
            auto user_cache = get_user_cache(account_id);
            user_cache.calc_float_profit_and_dump();
        }
        catch (ctp_app::CtpError &e) {
            continue;
        }
    }

    EXIT_FUNCTION_INFO;
}

void trade::queen_order(Investor_cache &user_cache, OrderInfo &order_info) {
    auto now = ec::Date();
    if (order_info.order_id.empty()) {
        order_info.order_id = IdGenerate::GetNextOrderSeq();
    }
    order_info.order_time = now.format();
    order_info.last_order_status = OrderInfo::InQueen;
    order_info.trade_date = TradeDate::getTradeDate().format("%Y%m%d");
    order_info.order_status = OrderInfo::InQueen;
    user_cache.on_order_with_lock(order_info);
    m_order_queue.queue_order(order_info);
    user_cache.m_trade_account_info.replace_dump_to_db();
}

void trade::queen_condition_order(Investor_cache &user_cache, ConditionOrderInfo &condition_order_info) {
    auto now = ec::Date();
    condition_order_info.condition_order_id = IdGenerate::GetNextOrderSeq();
    condition_order_info.order_time = now.format();
    condition_order_info.trade_date = TradeDate::getTradeDate().format("%Y%m%d");
    if (condition_order_info.order_status == ConditionOrderInfo::NONE_ORDER_STATUS) {
        switch (condition_order_info.condition_type) {
            case ConditionOrderInfo::CLOSE_STOP:
                condition_order_info.order_status = ConditionOrderInfo::STOP_QUEEN;
                condition_order_info.last_order_status = ConditionOrderInfo::STOP_QUEEN;
                break;
            case ConditionOrderInfo::CLOSE_TAKE_PROFIT:
                condition_order_info.order_status = ConditionOrderInfo::TAKE_PROFIT_QUEEN;
                condition_order_info.last_order_status = ConditionOrderInfo::TAKE_PROFIT_QUEEN;
                break;
            case ConditionOrderInfo::CLOSE_TAKE_PROFIT_AND_STOP:
                condition_order_info.order_status = ConditionOrderInfo::STOP_AND_TAKE_PROFIT_QUEEN;
                condition_order_info.last_order_status = ConditionOrderInfo::STOP_AND_TAKE_PROFIT_QUEEN;
                break;
            default:
                break;
        }
    }
    m_condition_order_cache.queue_order(condition_order_info);
    user_cache.on_condition_order_with_lock(condition_order_info);
    condition_order_info.update_dump_to_db();
    user_cache.m_trade_account_info.replace_dump_to_db();
}

void trade::modify_queen_condition_order(Investor_cache &user_cache, ConditionOrderInfo &condition_order_info) {
    auto now = ec::Date();
    if (condition_order_info.order_status == ConditionOrderInfo::NONE_ORDER_STATUS) {
        switch (condition_order_info.condition_type) {
            case ConditionOrderInfo::CLOSE_STOP:
            case ConditionOrderInfo::OPEN_STOP:
                condition_order_info.order_status = ConditionOrderInfo::STOP_QUEEN;
                condition_order_info.last_order_status = ConditionOrderInfo::STOP_QUEEN;
                break;
            case ConditionOrderInfo::CLOSE_TAKE_PROFIT:
            case ConditionOrderInfo::OPEN_TAKE_PROFIT:
                condition_order_info.order_status = ConditionOrderInfo::TAKE_PROFIT_QUEEN;
                condition_order_info.last_order_status = ConditionOrderInfo::TAKE_PROFIT_QUEEN;
                break;
            case ConditionOrderInfo::CLOSE_TAKE_PROFIT_AND_STOP:
            case ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP:
                condition_order_info.order_status = ConditionOrderInfo::STOP_AND_TAKE_PROFIT_QUEEN;
                condition_order_info.last_order_status = ConditionOrderInfo::STOP_AND_TAKE_PROFIT_QUEEN;
                break;
            default:
                break;
        }
    }
    m_condition_order_cache.queue_order(condition_order_info);
    user_cache.update_condition_order_info(condition_order_info);
    user_cache.m_trade_account_info.replace_dump_to_db();
}

void
trade::condition_order_deal_immediately(Investor_cache &user_cache, ConditionOrderInfo &condition_order_info) {
    OrderInfo order_info;
    order_info.code = condition_order_info.code;
    order_info.account_id = condition_order_info.account_id;
    order_info.volume = condition_order_info.volume;
    order_info.direction = condition_order_info.direction;
    order_info.order_price = condition_order_info.order_price;
    order_info.offset_flag = TRADE_OF_OPEN;
    order_info.trade_price = order_info.order_price;
    auto trade_info = deal_immediately(user_cache, order_info);
    condition_order_info.open_trade_id = trade_info.trade_id;
    condition_order_info.open_trade_time = trade_info.trade_time;
    condition_order_info.open_trade_price = trade_info.Price;
}

TradeInfo trade::deal_immediately(Investor_cache &user_cache, OrderInfo &order_info) {
    auto now = ec::Date();
    order_info.order_price = trade_context::GetInstance().get_tick_price
            (order_info.code, order_info.direction);
    if (order_info.order_price == 0) {
        CTP_ABORT("market order no market price");
    }
    SPDLOG_INFO("get order_id:{}", order_info.order_id);
    if (order_info.order_id.empty()) {
        order_info.order_id = IdGenerate::GetNextOrderSeq();
    }
    order_info.order_time = now.format();
    order_info.last_order_status = OrderInfo::AllTraded;
    order_info.trade_time = order_info.order_time;
    order_info.trade_date = TradeDate::getTradeDate().format("%Y%m%d");
    order_info.trade_price = order_info.order_price;
    order_info.order_status = OrderInfo::AllTraded;
    order_info.frozen_margin_occupancy = 0;
    user_cache.on_order_with_lock(order_info);
    SPDLOG_INFO("get order_id:{}", order_info.order_id);
    ///更新成交
    return gen_trade(user_cache, order_info);
}

void trade::condition_order_verify(Investor_cache &user_cache, ConditionOrderInfo &order_info) {
    ENTER_FUNCTION;
    ///1.交易时段校验
    auto cur_time = ec::Date();
    if (!InstrumentTradeConfig::iSTradeTime(order_info.code, cur_time)) {
        CTP_ABORT("合约:{} 当前时间:{}非交易时段",
                  order_info.code, cur_time.format());
    }
    auto tick_detail = trade_context::GetInstance().get_tick_detail(order_info.code);
    if (order_info.order_type == PRICE_TYPE_LimitPrice && tick_detail.InstrumentID[0] != '\0') {
        ///校验价格是否超越
        if (tick_detail.UpperLimitPrice < order_info.order_price ||
            order_info.order_price < tick_detail.LowerLimitPrice) {
            CTP_ABORT("报价超过涨停/跌停价");
        }
        ///校验价格是否是最小报价单位的整数倍
        double PriceTick = trade_context::GetInstance().get_code_detail(order_info.code).PriceTick;
        if (fmod(order_info.order_price, PriceTick) > 0.000001) {
            CTP_ABORT("报价不是最小变动价位的整数倍");
        }
    }
    ///2.平仓校验仓位
    if (order_info.condition_type == ConditionOrderInfo::CLOSE_TAKE_PROFIT_AND_STOP
        || order_info.condition_type == ConditionOrderInfo::CLOSE_TAKE_PROFIT
        || order_info.condition_type == ConditionOrderInfo::CLOSE_STOP) {
        auto cur_pos = user_cache.get_effect_position
                (order_info.code, order_info.direction);
        SPDLOG_DEBUG("close pos  for code:{} direction:{} volume:{} cur_pos:{}",
                     order_info.code, order_info.direction, order_info.volume, cur_pos);
        if (order_info.volume > cur_pos) {
            CTP_ABORT("平仓手数大于已开仓手数合约:{} 方向:{} 手数:{} 当前仓位:{}",
                      order_info.code, order_info.direction, order_info.volume, cur_pos);
        }
    }
        ///3. 开仓校验保证金
    else if (order_info.condition_type == ConditionOrderInfo::OPEN_STOP
             || order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT
             || order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP) {
        auto margin_occupancy = FeeCalc::CalcMarginOccupancy(order_info.code, order_info.volume);
        auto trade_account_info = user_cache.get_trade_account_info();
        auto cur_float_profit = user_cache.get_cur_float_profit();
        if (margin_occupancy > trade_account_info.available_funds + cur_float_profit) {
            CTP_ABORT("可用保证金不足,需要保证金:{} 可用资金:{}",
                      margin_occupancy, trade_account_info.available_funds);
        }
    } else {
        CTP_ABORT("报价方式错误");
    }
    if (order_info.condition_type == ConditionOrderInfo::CLOSE_TAKE_PROFIT_AND_STOP
        || order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP) {
        if ((order_info.direction == TRADE_D_BUY && order_info.stop_price > order_info.take_profit_price)
            || (order_info.direction == TRADE_D_SELL && order_info.stop_price < order_info.take_profit_price)) {
            CTP_ABORT("止盈止损价格设置错误");
        }
    }
    ///校验止盈止损价
    if (order_info.take_profit_price > 1 && tick_detail.InstrumentID[0] != '\0') {
        if (tick_detail.UpperLimitPrice < order_info.take_profit_price ||
            order_info.take_profit_price < tick_detail.LowerLimitPrice) {
            CTP_ABORT("止盈价格设置错误,超过涨/跌停价格");
        }
    }
    if (order_info.stop_price > 1 && tick_detail.InstrumentID[0] != '\0') {
        if (tick_detail.UpperLimitPrice < order_info.stop_price ||
            order_info.stop_price < tick_detail.LowerLimitPrice) {
            CTP_ABORT("止损价格设置错误,超过涨/跌停价格");
        }
    }
    EXIT_FUNCTION;
}

void trade::order_verify(Investor_cache &user_cache, OrderInfo &order_info) {
    ENTER_FUNCTION;
    auto trade_status = trade_context::GetInstance().get_trade_status(order_info.code);
    SPDLOG_INFO("get trade_status:{}", trade_status);
    ///1.交易时段校验
    auto now_time = ec::Date();
    if (!InstrumentTradeConfig::iSTradeTime(order_info.code, now_time)
        && trade_status != THOST_FTDC_IS_AuctionOrdering
        && trade_status != THOST_FTDC_IS_Continous) {
        CTP_ABORT("合约:{} 当前非交易时段",
                  order_info.code);
    }
    ///校验价格是否超越
    auto tick_detail = trade_context::GetInstance().get_tick_detail(order_info.code);
    if (order_info.order_price != 0 && tick_detail.InstrumentID[0] != '\0') {
        if (tick_detail.UpperLimitPrice < order_info.order_price ||
            order_info.order_price < tick_detail.LowerLimitPrice) {
            CTP_ABORT("报价超过涨停/跌停价");
        }
    }
    ///校验价格是否是最小报价单位的整数倍
    double PriceTick = trade_context::GetInstance().get_code_detail(order_info.code).PriceTick;
    if (order_info.order_price != 0) {
        if (fmod(order_info.order_price + 0.00001, PriceTick) > 0.0001) {
            CTP_ABORT("报价不是最小变动价位的整数倍 order_price:{} PriceTick:{},value:{}", order_info.order_price, PriceTick,
                      fmod(order_info.order_price, PriceTick));
        }
    }
    ///2.平仓校验仓位
    if (order_info.offset_flag == TRADE_OF_CLOSE) {
        auto cur_pos = user_cache.get_effect_position
                (order_info.code, order_info.direction == TRADE_D_SELL ? TRADE_D_BUY : TRADE_D_SELL);
        SPDLOG_DEBUG("close pos  for code:{} direction:{} volume:{} cur_pos:{}",
                     order_info.code, order_info.direction, order_info.volume, cur_pos);
        if (order_info.volume > cur_pos) {
            CTP_ABORT("平仓手数大于已开仓手数合约:{} 方向:{} 手数:{} 当前仓位:{}",
                      order_info.code, order_info.direction, order_info.volume, cur_pos);
        }
    }
        ///3. 开仓校验保证金
    else if (order_info.offset_flag == TRADE_OF_OPEN) {
        auto margin_occupancy = FeeCalc::CalcMarginOccupancy(order_info.code, order_info.volume);
        auto trade_account_info = user_cache.get_trade_account_info();
        auto cur_float_profit = user_cache.get_cur_float_profit();
        if (margin_occupancy > trade_account_info.available_funds + cur_float_profit) {
            CTP_ABORT("可用保证金不足,需要保证金:{} 可用资金:{}",
                      margin_occupancy, trade_account_info.available_funds);
        }
    } else {
        CTP_ABORT("报价方式错误");
    }
    EXIT_FUNCTION;
}

void trade::modify_order_verify(Investor_cache &user_cache, OrderInfo &order_info) {
    ENTER_FUNCTION;
    ///1.交易时段校验
    auto now_time = ec::Date();
/*    if (!InstrumentTradeConfig::iSTradeTime(order_info.code, now_time)) {
        CTP_ABORT("合约:{} 当前非交易时段",
                  order_info.code);
    }*/
    ///校验价格是否超越
    auto tick_detail = trade_context::GetInstance().get_tick_detail(order_info.code);
    if (order_info.order_price != 0 && tick_detail.BidPrice1 != 0) {
        if (tick_detail.UpperLimitPrice < order_info.order_price ||
            order_info.order_price < tick_detail.LowerLimitPrice) {
            CTP_ABORT("报价超过涨停/跌停价");
        }
    }
    ///校验价格是否是最小报价单位的整数倍
    double PriceTick = trade_context::GetInstance().get_code_detail(order_info.code).PriceTick;
    if (order_info.order_price != 0) {
        if (fmod(order_info.order_price, PriceTick) > 0.000001) {
            CTP_ABORT("报价不是最小变动价位的整数倍");
        }
    }
    ///2.平仓校验仓位
    auto old_order_info = user_cache.get_order(order_info.order_id);
    int new_volume = order_info.volume - old_order_info.volume;
    if (old_order_info.offset_flag == TRADE_OF_CLOSE) {
        auto cur_pos = user_cache.get_effect_position
                (order_info.code, old_order_info.direction == TRADE_D_SELL ? TRADE_D_BUY : TRADE_D_SELL);
        SPDLOG_DEBUG("close pos  for code:{} direction:{} volume:{} cur_pos:{}",
                     order_info.code, old_order_info.direction, order_info.volume, cur_pos);
        if (new_volume > cur_pos) {
            CTP_ABORT("平仓手数大于已开仓手数合约:{} 方向:{} 手数:{} 当前仓位:{}",
                      order_info.code, old_order_info.direction, order_info.volume, cur_pos);
        }
    }
        ///3. 开仓校验保证金
    else if (old_order_info.offset_flag == TRADE_OF_OPEN) {
        auto margin_occupancy = FeeCalc::CalcMarginOccupancy(order_info.code, new_volume);
        auto trade_account_info = user_cache.get_trade_account_info();
        auto cur_float_profit = user_cache.get_cur_float_profit();
        if (margin_occupancy > trade_account_info.available_funds + cur_float_profit) {
            CTP_ABORT("可用保证金不足,需要保证金:{} 可用资金:{}",
                      margin_occupancy, trade_account_info.available_funds);
        }
    } else {
        CTP_ABORT("报价方式错误");
    }
    EXIT_FUNCTION;
}

void trade::session_end_cancel_all() {
    ENTER_FUNCTION_INFO;
    for (auto &item :m_account_cache_map) {
        auto &user_cache = item.second;
        user_cache.cancel_all_order();
    }
    EXIT_FUNCTION_INFO;
}

string trade::cancel_order(const nlohmann::json &cancel_detail) {
    ENTER_FUNCTION;
    auto AccountId = cancel_detail["account_id"].get<std::string>();
    auto order_id = cancel_detail["order_id"].get<std::string>();
    auto it = m_account_cache_map.find(AccountId);
    if (it == m_account_cache_map.end()) {
        CTP_ABORT("cat't find the user", AccountId);
    }
    auto &user_cache = it->second;
    return user_cache.cancel_order(order_id);
    EXIT_FUNCTION;
}

nlohmann::json trade::cancel_condition_order(const nlohmann::json &cancel_detail) {
    ENTER_FUNCTION;
    auto AccountId = cancel_detail["account_id"].get<std::string>();
    auto OrderId = cancel_detail["condition_order_id"].get<std::string>();
    auto it = m_account_cache_map.find(AccountId);
    if (it == m_account_cache_map.end()) {
        CTP_ABORT("cat't find the user", AccountId);
    }
    auto &user_cache = it->second;
    user_cache.cancel_condition_order(OrderId);
    EXIT_FUNCTION;
    return cancel_detail;
}

nlohmann::json trade::req_condition_order(const nlohmann::json &condition_order_detail) {
    auto now = ec::Date();
    ConditionOrderInfo order_info;
    order_info.open_trade_price = 0;
    auto AccountId = condition_order_detail["account_id"].get<std::string>();
    auto it = m_account_cache_map.find(AccountId);
    if (it == m_account_cache_map.end()) {
        account_load(AccountId);
        it = m_account_cache_map.find(AccountId);
        if (it == m_account_cache_map.end()) {
            CTP_ABORT("can't find the account:{}", AccountId);
        }
    }
    auto &user_cache = it->second;
    order_info.code = condition_order_detail["code"].get<std::string>();
    order_info.account_id = AccountId;
    order_info.direction = condition_order_detail["direct"].get<std::string>();
    order_info.volume = condition_order_detail["volume"].get<int>();
    if (order_info.volume <= 0) {
        CTP_ABORT("合约手数不能为负:{}", order_info.volume);
    }
    order_info.condition_type = static_cast<ConditionOrderInfo::CONDITION_TYPE>
    (condition_order_detail["condition_type"].get<int>());
    order_info.order_ver = 0;
    order_info.order_price = 0;
    order_info.take_profit_price = 0;
    order_info.stop_price = 0;
    if (order_info.condition_type == ConditionOrderInfo::OPEN_STOP
        || order_info.condition_type == ConditionOrderInfo::CLOSE_STOP) {
        order_info.stop_price = condition_order_detail["stop_price"].get<double>();
    } else if (order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT
               || order_info.condition_type == ConditionOrderInfo::CLOSE_TAKE_PROFIT) {
        order_info.take_profit_price = condition_order_detail["take_profit_price"].get<double>();
    } else if (order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP
               || order_info.condition_type == ConditionOrderInfo::CLOSE_TAKE_PROFIT_AND_STOP) {
        order_info.stop_price = condition_order_detail["stop_price"].get<double>();
        order_info.take_profit_price = condition_order_detail["take_profit_price"].get<double>();
    }
    ///报价校验
    condition_order_verify(user_cache, order_info);
    if (order_info.condition_type == ConditionOrderInfo::OPEN_STOP
        || order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP
        || order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT) {
        order_info.order_type = condition_order_detail["price_type"].get<std::string>();
        if (order_info.order_type == PRICE_TYPE_MarketPrice) {
            ///立刻达成成交
            order_info.last_order_status = ConditionOrderInfo::OPEN_TRADE;
            order_info.order_status = ConditionOrderInfo::OPEN_TRADE;
            condition_order_deal_immediately(user_cache, order_info);
            queen_condition_order(user_cache, order_info);
            user_cache.get_trade_account_info().replace_dump_to_db();
        } else if (order_info.order_type == PRICE_TYPE_LimitPrice) {
            ///如果价格合适,立刻成交,否则,放入到队列中
            auto tick_detail = trade_context::GetInstance().get_tick_detail(order_info.code);
            order_info.order_price = condition_order_detail["price"].get<double>();
            if (((order_info.direction == TRADE_D_BUY && order_info.order_price >= tick_detail.AskPrice1)
                 || (order_info.direction == TRADE_D_SELL && order_info.order_price <= tick_detail.BidPrice1))
                && tick_detail.InstrumentID[0] != '\0') {
                condition_order_deal_immediately(user_cache, order_info);
                order_info.last_order_status = ConditionOrderInfo::OPEN_TRADE;
                order_info.order_status = ConditionOrderInfo::OPEN_TRADE;
            } else {
                order_info.last_order_status = ConditionOrderInfo::OPEN_IN_QUEEN;
                order_info.order_status = ConditionOrderInfo::OPEN_IN_QUEEN;
            }
            queen_condition_order(user_cache, order_info);
            user_cache.get_trade_account_info().replace_dump_to_db();
        } else {
            CTP_ABORT("err PriceType:{}", order_info.order_type);
        }
    } else {
        order_info.order_status = ConditionOrderInfo::NONE_ORDER_STATUS;
        queen_condition_order(user_cache, order_info);
    }
    return order_info.to_json();
}

void trade::modify_condition_order_verify(Investor_cache &user_cache, ConditionOrderInfo &order_info) {
    ENTER_FUNCTION;
    ///1.交易时段校验
    auto cur_time = ec::Date();
    auto old_order_info = user_cache.get_condition_order(order_info.condition_order_id);
    if (old_order_info.condition_order_id.empty()) {
        CTP_ABORT("报价单{}未找到",
                  order_info.condition_order_id);
    }
    if (old_order_info.code != order_info.code) {
        CTP_ABORT("不能修改合约");
    }
    if (old_order_info.condition_type == ConditionOrderInfo::OPEN_STOP
        || old_order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT
        || old_order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP) {
        if (old_order_info.order_status != ConditionOrderInfo::OPEN_IN_QUEEN &&
            (old_order_info.order_price != order_info.order_price
             || old_order_info.volume != order_info.volume
             || old_order_info.order_type != order_info.order_type)) {
            CTP_ABORT("条件单:{}已经开仓,不能修改基本报价信息", order_info.condition_order_id);
        }
    }
/*    if (!InstrumentTradeConfig::iSTradeTime(order_info.code, cur_time)) {
        CTP_ABORT("合约:{} 当前时间:{}非交易时段",
                  order_info.code, cur_time.format());
    }*/
    auto tick_detail = trade_context::GetInstance().get_tick_detail(order_info.code);
    if (order_info.order_type == PRICE_TYPE_LimitPrice && tick_detail.BidPrice1 != 0) {
        ///校验价格是否超越
        if (tick_detail.UpperLimitPrice < order_info.order_price ||
            order_info.order_price < tick_detail.LowerLimitPrice) {
            CTP_ABORT("报价超过涨停/跌停价");
        }
        ///校验价格是否是最小报价单位的整数倍
        double PriceTick = trade_context::GetInstance().get_code_detail(order_info.code).PriceTick;
        if (fmod(order_info.order_price, PriceTick) > 0.000001) {
            CTP_ABORT("报价不是最小变动价位的整数倍");
        }
    }
    int new_volume = order_info.volume - old_order_info.volume;
    ///2.平仓校验仓位
    if (old_order_info.condition_type == ConditionOrderInfo::CLOSE_TAKE_PROFIT_AND_STOP
        || old_order_info.condition_type == ConditionOrderInfo::CLOSE_TAKE_PROFIT
        || old_order_info.condition_type == ConditionOrderInfo::CLOSE_STOP) {
        auto cur_pos = user_cache.get_effect_position
                (old_order_info.code, old_order_info.direction);
        SPDLOG_DEBUG("close pos  for code:{} direction:{} volume:{} cur_pos:{}",
                     order_info.code, old_order_info.direction, order_info.volume, cur_pos);
        if (new_volume > cur_pos) {
            CTP_ABORT("平仓手数大于已开仓手数合约:{} 方向:{} 手数:{} 当前仓位:{}",
                      order_info.code, old_order_info.direction, order_info.volume, cur_pos);
        }
    }
        ///3. 开仓校验保证金
    else if (old_order_info.condition_type == ConditionOrderInfo::OPEN_STOP
             || old_order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT
             || old_order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP) {
        auto margin_occupancy = FeeCalc::CalcMarginOccupancy(order_info.code, new_volume);
        auto trade_account_info = user_cache.get_trade_account_info();
        auto cur_float_profit = user_cache.get_cur_float_profit();
        if (margin_occupancy > trade_account_info.available_funds + cur_float_profit) {
            CTP_ABORT("可用保证金不足,需要保证金:{} 可用资金:{}",
                      margin_occupancy, trade_account_info.available_funds);
        }
    } else {
        CTP_ABORT("报价方式错误");
    }
    if (order_info.condition_type == ConditionOrderInfo::CLOSE_TAKE_PROFIT_AND_STOP
        || order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP) {
        if ((old_order_info.direction == TRADE_D_BUY && order_info.stop_price > order_info.take_profit_price)
            || (old_order_info.direction == TRADE_D_SELL && order_info.stop_price < order_info.take_profit_price)) {
            CTP_ABORT("止盈止损价格设置错误");
        }
    }
    ///校验止盈止损价
    if (order_info.take_profit_price > 1 && tick_detail.InstrumentID[0] != '\0') {
        if (tick_detail.UpperLimitPrice < order_info.take_profit_price ||
            order_info.take_profit_price < tick_detail.LowerLimitPrice) {
            CTP_ABORT("止盈价格设置错误,超过涨/跌停价格");
        }
    }
    if (order_info.stop_price > 1 && tick_detail.InstrumentID[0] != '\0') {
        if (tick_detail.UpperLimitPrice < order_info.stop_price ||
            order_info.stop_price < tick_detail.LowerLimitPrice) {
            CTP_ABORT("止损价格设置错误,超过涨/跌停价格");
        }
    }
    EXIT_FUNCTION;
}

nlohmann::json trade::modify_condition_order(const nlohmann::json &condition_order_detail) {
    auto now = ec::Date();
    ConditionOrderInfo order_info;
    order_info.open_trade_price = 0;
    auto AccountId = condition_order_detail["account_id"].get<std::string>();
    auto it = m_account_cache_map.find(AccountId);
    if (it == m_account_cache_map.end()) {
        account_load(AccountId);
        it = m_account_cache_map.find(AccountId);
        if (it == m_account_cache_map.end()) {
            CTP_ABORT("can't find the account:{}", AccountId);
        }
    }
    auto &user_cache = it->second;
    order_info.code = condition_order_detail["code"].get<std::string>();
    order_info.condition_order_id = condition_order_detail["condition_order_id"].get<std::string>();
    order_info.account_id = AccountId;
    order_info.volume = condition_order_detail["volume"].get<int>();
    if (order_info.volume <= 0) {
        CTP_ABORT("合约手数不能为负:{}", order_info.volume);
    }
    if (condition_order_detail.contains("price_type")) {
        order_info.order_type = condition_order_detail["price_type"].get<std::string>();
    }
    if (condition_order_detail.contains("price")) {
        order_info.order_price = condition_order_detail["price"].get<double>();
    }
    if (condition_order_detail.contains("stop_price")) {
        order_info.stop_price = condition_order_detail["stop_price"].get<double>();
    }
    if (condition_order_detail.contains("take_profit_price")) {
        order_info.take_profit_price = condition_order_detail["take_profit_price"].get<double>();
    }
    ///报价校验
    modify_condition_order_verify(user_cache, order_info);

    order_info = user_cache.modify_condition_order(order_info);
    if ((order_info.condition_type == ConditionOrderInfo::OPEN_STOP
         || order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP
         || order_info.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT)
        && order_info.order_status == ConditionOrderInfo::OPEN_IN_QUEEN) {
        if (order_info.order_type == PRICE_TYPE_MarketPrice) {
            ///立刻达成成交
            order_info.last_order_status = ConditionOrderInfo::OPEN_TRADE;
            order_info.order_status = ConditionOrderInfo::OPEN_TRADE;
            condition_order_deal_immediately(user_cache, order_info);
            ///释放冻结保证金 和冻结持仓
            user_cache.return_frozen_margin_occupancy(order_info);
            user_cache.on_freeze_pos(order_info);
            modify_queen_condition_order(user_cache, order_info);
            user_cache.get_trade_account_info().replace_dump_to_db();
        } else if (order_info.order_type == PRICE_TYPE_LimitPrice) {
            ///如果价格合适,立刻成交,否则,放入到队列中
            auto tick_detail = trade_context::GetInstance().get_tick_detail(order_info.code);
            SPDLOG_INFO("order direction:{} order_price :{} AskPrice1:{} BidPrice1:{}",
                        order_info.direction, order_info.order_price, tick_detail.AskPrice1,
                        tick_detail.BidPrice1);
            if (((order_info.direction == TRADE_D_BUY && order_info.order_price >= tick_detail.AskPrice1)
                 || (order_info.direction == TRADE_D_SELL && order_info.order_price <= tick_detail.BidPrice1))
                && tick_detail.InstrumentID[0] != '\0') {
                condition_order_deal_immediately(user_cache, order_info);
                ///释放冻结保证金 和冻结持仓
                user_cache.return_frozen_margin_occupancy(order_info);
                user_cache.on_freeze_pos(order_info);

                order_info.last_order_status = ConditionOrderInfo::OPEN_TRADE;
                order_info.order_status = ConditionOrderInfo::OPEN_TRADE;
            } else {
                order_info.last_order_status = ConditionOrderInfo::OPEN_IN_QUEEN;
                order_info.order_status = ConditionOrderInfo::OPEN_IN_QUEEN;
            }
            modify_queen_condition_order(user_cache, order_info);
            user_cache.get_trade_account_info().replace_dump_to_db();
        } else {
            CTP_ABORT("err PriceType:{}", order_info.order_type);
        }
    } else {
        order_info.order_status = ConditionOrderInfo::NONE_ORDER_STATUS;
        modify_queen_condition_order(user_cache, order_info);
    }
    user_cache.set_condition_order_status(order_info);
    return order_info.to_json();
}

nlohmann::json trade::req_order_insert(const nlohmann::json &order_detail) {
    ENTER_FUNCTION;
    auto now = ec::Date();
    OrderInfo order_info;
    order_info.trade_price = 0;
    auto AccountId = order_detail["account_id"].get<std::string>();
    auto PriceType = order_detail["price_type"].get<std::string>();
    auto it = m_account_cache_map.find(AccountId);
    if (it == m_account_cache_map.end()) {
        account_load(AccountId);
        it = m_account_cache_map.find(AccountId);
        if (it == m_account_cache_map.end()) {
            CTP_ABORT("can't find the account:{}", AccountId);
        }
    }
    auto &user_cache = it->second;
    order_info.order_ver = 0;
    order_info.code = order_detail["code"].get<std::string>();
    order_info.account_id = AccountId;
    order_info.direction = order_detail["direct"].get<std::string>();
    if (order_detail.contains("order_ref")) {
        order_info.order_ref = order_detail["order_ref"].get<std::string>();
    }
    order_info.direction = order_detail["direct"].get<std::string>();
    order_info.volume = order_detail["volume"].get<int>();
    if (order_info.volume <= 0) {
        CTP_ABORT("合约手数不能为负:{}", order_info.volume);
    }
    order_info.offset_flag = order_detail["offSet"].get<std::string>();
    if (PriceType == PRICE_TYPE_MarketPrice) {
        order_info.order_price = 0;
    } else {
        order_info.order_price = local_string::Round(order_detail["price"].get<float>(), 4);
    }
    ///报价校验
    order_verify(user_cache, order_info);
    if (PriceType == PRICE_TYPE_MarketPrice) {
        ///立刻达成成交
        deal_immediately(user_cache, order_info);
        user_cache.get_trade_account_info().replace_dump_to_db();
    } else if (PriceType == PRICE_TYPE_LimitPrice) {
        ///如果价格合适,立刻成交,否则,放入到队列中
        auto tick_detail = trade_context::GetInstance().get_tick_detail(order_info.code);
        SPDLOG_INFO("order direction:{} order_price :{} AskPrice1:{} BidPrice1:{}",
                    order_info.direction, order_info.order_price, tick_detail.AskPrice1,
                    tick_detail.BidPrice1);
        if (((order_info.direction == TRADE_D_BUY && order_info.order_price >= tick_detail.AskPrice1)
             || (order_info.direction == TRADE_D_SELL && order_info.order_price <= tick_detail.BidPrice1))
            && tick_detail.InstrumentID[0] != '\0'
            && tick_detail.AskPrice1 != DBL_MAX && tick_detail.BidPrice1 != DBL_MAX
            && tick_detail.AskPrice1 != 0 && tick_detail.BidPrice1 != 0) {
            deal_immediately(user_cache, order_info);
        } else {
            queen_order(user_cache, order_info);
        }
        user_cache.get_trade_account_info().replace_dump_to_db();
    } else {
        CTP_ABORT("err PriceType:{}", PriceType);
    }
    EXIT_FUNCTION;
    return order_info.to_json();
}

nlohmann::json trade::modify_order(const nlohmann::json &order_detail) {
    ENTER_FUNCTION;
    auto now = ec::Date();
    OrderInfo order_info;
    order_info.trade_price = 0;
    auto AccountId = order_detail["account_id"].get<std::string>();
    auto PriceType = order_detail["price_type"].get<std::string>();
    auto it = m_account_cache_map.find(AccountId);
    if (it == m_account_cache_map.end()) {
        account_load(AccountId);
        it = m_account_cache_map.find(AccountId);
        if (it == m_account_cache_map.end()) {
            CTP_ABORT("can't find the account:{}", AccountId);
        }
    }
    auto &user_cache = it->second;
    order_info.code = order_detail["code"].get<std::string>();
    order_info.account_id = AccountId;
    order_info.volume = order_detail["volume"].get<int>();
    if (order_info.volume <= 0) {
        CTP_ABORT("合约手数不能为负:{}", order_info.volume);
    }
    order_info.order_id = order_detail["order_id"].get<std::string>();
    if (PriceType == PRICE_TYPE_MarketPrice) {
        order_info.order_price = 0;
    } else {
        order_info.order_price = local_string::Round(order_detail["price"].get<float>(), 4);
    }
    ///报价校验
    modify_order_verify(user_cache, order_info);
    order_info = user_cache.modify_order(order_info);
    if (PriceType == PRICE_TYPE_MarketPrice) {
        ///立刻达成成交
        user_cache.return_frozen_margin_occupancy(order_info);
        deal_immediately(user_cache, order_info);
        user_cache.get_trade_account_info().replace_dump_to_db();
    } else if (PriceType == PRICE_TYPE_LimitPrice) {
        ///如果价格合适,立刻成交,否则,放入到队列中
        auto tick_detail = trade_context::GetInstance().get_tick_detail(order_info.code);
        SPDLOG_INFO("order direction:{} order_price :{} AskPrice1:{} BidPrice1:{}",
                    order_info.direction, order_info.order_price, tick_detail.AskPrice1,
                    tick_detail.BidPrice1);
        if (((order_info.direction == TRADE_D_BUY && order_info.order_price >= tick_detail.AskPrice1)
             || (order_info.direction == TRADE_D_SELL && order_info.order_price <= tick_detail.BidPrice1))
            && tick_detail.InstrumentID[0] != '\0') {
            user_cache.return_frozen_margin_occupancy(order_info);
            deal_immediately(user_cache, order_info);
        } else {
            queen_order(user_cache, order_info);
        }
        user_cache.get_trade_account_info().replace_dump_to_db();
    } else {
        CTP_ABORT("err PriceType:{}", PriceType);
    }
    EXIT_FUNCTION;
    return order_info.to_json();
}

void trade::account_load(const string &account_id) {
    ENTER_FUNCTION_INFO;
    SPDLOG_INFO("begin to load account:{}", account_id);
    auto it = m_account_cache_map.find(account_id);
    if (it != m_account_cache_map.end()) {
        return;
    }
    m_account_cache_map.insert(std::make_pair(account_id, Investor_cache()));
    try {
        it = m_account_cache_map.find(account_id);
        if (it != m_account_cache_map.end()) {
            it->second.load_account_cache(account_id);
        }
    } catch (ctp_app::CtpError &ex) {
        m_account_cache_map.erase(account_id);
        throw ex;
    }
    EXIT_FUNCTION_INFO;
}

Investor_cache &trade::get_user_cache(const string &account_id) {
    auto it = m_account_cache_map.find(account_id);
    if (it == m_account_cache_map.end()) {
        CTP_ABORT("账号:{} 未登录,请登录后再试", account_id);
    }
    return it->second;
}

void trade::load_add_un_deal_order(const OrderInfo &order_info) {
    ENTER_FUNCTION_INFO;
    m_order_queue.queue_order(order_info);
    EXIT_FUNCTION_INFO;
}

void trade::load_add_un_complete_condition_order(ConditionOrderInfo &order_info) {
    ENTER_FUNCTION_INFO;
    m_condition_order_cache.queue_order(order_info);
    EXIT_FUNCTION_INFO;
}

nlohmann::json trade::query_trade(const nlohmann::json &query_detail) {
    nlohmann::json result;
    auto account_id = query_detail["account_id"].get<std::string>();
    SPDLOG_INFO("begin to query_trade account:{}", account_id);
    auto &user_cache = get_user_cache(account_id);
/*    result["date"] = user_cache.QueryTradeInfo();
    result["account_id"] = account_id;
    result["msg_type"] = "trade_array";
    result["status"] = "ok";*/
    return user_cache.QueryTradeInfo();
}

nlohmann::json trade::query_order(const nlohmann::json &query_detail) {
    nlohmann::json result;
    auto account_id = query_detail["account_id"].get<std::string>();
    SPDLOG_INFO("begin to query_order account:{}", account_id);
    auto &user_cache = get_user_cache(account_id);
/*    result["date"] = user_cache.QueryOrderInfo();
    result["account_id"] = account_id;
    result["msg_type"] = "order_array";
    result["status"] = "ok";*/
    return user_cache.QueryOrderInfo();
}

nlohmann::json trade::query_condition_order(const nlohmann::json &query_detail) {
    nlohmann::json result;
    auto account_id = query_detail["account_id"].get<std::string>();
    SPDLOG_INFO("begin to query_order account:{}", account_id);
    auto &user_cache = get_user_cache(account_id);
    result["date"] = user_cache.QueryConditionOrderInfo();
    result["account_id"] = account_id;
    result["msg_type"] = "condition_order_array";
    result["status"] = "ok";
    return result;
}

nlohmann::json trade::query_position(const nlohmann::json &query_detail) {
    nlohmann::json result;
    auto account_id = query_detail["account_id"].get<std::string>();
    SPDLOG_INFO("begin to query_position account:{}", account_id);
    auto &user_cache = get_user_cache(account_id);
/*    result["date"] = user_cache.QueryPosition();
    result["account_id"] = account_id;
    result["msg_type"] = "position_info";
    result["status"] = "ok";*/
    return user_cache.QueryPosition();
}

nlohmann::json trade::query_account_info(const nlohmann::json &query_detail) {
    nlohmann::json result;
    auto account_id = query_detail["account_id"].get<std::string>();
    SPDLOG_INFO("begin to query_account_info account:{}", account_id);
    auto &user_cache = get_user_cache(account_id);
/*    user_cache.m_trade_account_info.position_profit = user_cache.get_cur_float_profit();
    user_cache.m_trade_account_info.replace_dump_to_db();*/
    auto account_info = user_cache.m_trade_account_info.to_json();
/*    account_info["position_profit"] = user_cache.get_cur_float_profit();*/
/*    result["date"] = account_info;
    result["account_id"] = account_id;
    result["msg_type"] = "account_info";
    result["status"] = "ok";*/
    return account_info;
}

nlohmann::json trade::query_margin_commission(const nlohmann::json &request) {
    nlohmann::json result, date;
    string code;
    if (request.contains("code")) {
        code = request["code"].get<string>();
    }
    if (code.empty()) {
        auto code_details = trade_context::GetInstance().get_all_code_detail();
        for (auto &item : code_details) {
            nlohmann::json j;
            j["code"] = item.second.InstrumentID;
            j["open_by_money"] = item.second.OpenRatioByMoney;
            j["close_by_money"] = item.second.CloseRatioByMoney;
            j["open_by_volume"] = item.second.OpenRatioByVolume;
            j["close_by_volume"] = item.second.CloseRatioByVolume;
            j["close_today_by_money"] = item.second.CloseTodayRatioByMoney;
            j["close_today_by_volume"] = item.second.CloseTodayRatioByVolume;
            date.push_back(j);
        }
    } else {
        auto &item = trade_context::GetInstance().get_code_detail(code);
        nlohmann::json j;
        j["code"] = item.InstrumentID;
        j["open_by_money"] = item.OpenRatioByMoney;
        j["close_by_money"] = item.CloseRatioByMoney;
        j["open_by_volume"] = item.OpenRatioByVolume;
        j["close_by_volume"] = item.CloseRatioByVolume;
        j["close_today_by_money"] = item.CloseTodayRatioByMoney;
        j["close_today_by_volume"] = item.CloseTodayRatioByVolume;
        date.push_back(j);
    }
/*    result["date"] = date;
    result["account_id"] = request["account_id"].get<std::string>();
    result["msg_type"] = "instrument_commission";
    result["status"] = "ok";*/
    return date;
}

nlohmann::json trade::query_instrument_margin(const nlohmann::json &request) {
    nlohmann::json result, date;
    string code;
    if (request.contains("code")) {
        code = request["code"].get<string>();
    }
    if (code.empty()) {
        auto code_details = trade_context::GetInstance().get_all_code_detail();
        for (auto &item : code_details) {
            nlohmann::json j;
            j["code"] = item.second.InstrumentID;
            j["margin_ratio"] = item.second.MarginRatioMoney;
            j["price_tick"] = item.second.PriceTick;
            j["volume_multiple"] = item.second.VolumeMultiple;
            date.push_back(j);
        }
    } else {
        auto &item = trade_context::GetInstance().get_code_detail(code);
        nlohmann::json j;
        j["code"] = item.InstrumentID;
        j["margin_ratio"] = item.MarginRatioMoney;
        j["price_tick"] = item.PriceTick;
        j["volume_multiple"] = item.VolumeMultiple;
        date.push_back(j);
    }
/*    result["account_id"] = request["account_id"].get<std::string>();
    result["date"] = date;
    result["msg_type"] = "instrument_margin";
    result["status"] = "ok";*/
    return date;
}

nlohmann::json trade::query_market_date(const nlohmann::json &request) {
    nlohmann::json result, date;
    auto market_data = trade_context::GetInstance().get_marke_data().get_data();
    for (auto &item : market_data) {
        auto j = parse_from(&item.second);
        date.push_back(j);
    }
/*    result["date"] = date;
    result["account_id"] = request["account_id"].get<std::string>();
    result["msg_type"] = "market_date";
    result["status"] = "ok";*/
    return date;
}

