//
// Created by admin、 on 2023/2/14.
//

#include <dis_user/zmq_adaptor.h>
#include "OrderQueue.h"
#include "trade_context.h"
#include "InstrumentTradeConfig.h"
#include <cfloat>
#include <common/serialize_ctp.h>

void OrderQueue::tick_deal(list<OrderInfo> &order_list,
                           CThostFtdcDepthMarketDataField *pDepthMarketData) {
    ENTER_FUNCTION;
    for (auto &order_detail:order_list) {
        auto trade_price =
                order_detail.direction == TRADE_D_BUY ?
                pDepthMarketData->AskPrice1 : pDepthMarketData->BidPrice1;
        auto &user_cache = trade_context::GetInstance().get_user_cache(order_detail.account_id);
        if (user_cache.check_order_cancel(order_detail)) continue;
        order_detail.last_order_status = OrderInfo::InQueen;
        order_detail.order_status = OrderInfo::AllTraded;
        order_detail.trade_time = ec::Date().format();
        order_detail.trade_price = trade_price;
        user_cache.on_order_with_lock(order_detail);
        order_detail.update_dump_to_db();
        ///更新成交
        trade::gen_trade(user_cache, order_detail);
    }
    EXIT_FUNCTION;
}

void OrderQueue::on_tick(CThostFtdcDepthMarketDataField *pDepthMarketData) {
//    ENTER_FUNCTION;
    ///收盘后的行情过滤,和未开盘的行情
/*    if (pDepthMarketData->SettlementPrice != DBL_MAX
        || pDepthMarketData->ClosePrice != DBL_MAX
        || pDepthMarketData->Volume == 0) {
        nlohmann::json j;
        ctp::to_json(j, *pDepthMarketData);
        SPDLOG_WARN("OrderQueue::on_tick SettlementPrice:{} ClosePrice:{} Volume:{}", pDepthMarketData->SettlementPrice,
                    pDepthMarketData->ClosePrice, pDepthMarketData->Volume);
        return;
    }*/
    if (strncmp(pDepthMarketData->UpdateTime, "20:59", 5) == 0 ||
        strncmp(pDepthMarketData->UpdateTime, "08:59", 5) == 0) {
        pDepthMarketData->BidPrice1 = pDepthMarketData->LastPrice;
        pDepthMarketData->AskPrice1 = pDepthMarketData->LastPrice;
    }
    if (pDepthMarketData->BidPrice1 == DBL_MAX || pDepthMarketData->AskPrice1 == DBL_MAX
        || pDepthMarketData->BidPrice1 == 0 || pDepthMarketData->AskPrice1 == 0) {
        nlohmann::json j;
/*        ctp::to_json(j, *pDepthMarketData);
        SPDLOG_WARN("OrderQueue::on_tick 无效行情:{}", j.dump());*/
        return;
    }
    OrderList order_list;
    get_can_deal_order_list(order_list, pDepthMarketData);
    if (!order_list.m_sell_list.empty()) {
        SPDLOG_INFO("get m_sell_list size:{} ", order_list.m_sell_list.size());
        tick_deal(order_list.m_sell_list, pDepthMarketData);
    }
    if (!order_list.m_buy_list.empty()) {
        SPDLOG_INFO("get m_buy_list size:{} ", order_list.m_buy_list.size());
        tick_deal(order_list.m_buy_list, pDepthMarketData);
    }
//    EXIT_FUNCTION;
}

void OrderQueue::queue_order(const OrderInfo &order_info, list<OrderInfo> &order_list) {
    ENTER_FUNCTION_INFO;
    SPDLOG_INFO("begin order_list size:{}", order_list.size());
    if (order_list.empty()) {
        order_list.emplace_back(order_info);
        return;
    }
    auto order_iter = order_list.begin();
    for (; order_iter != order_list.end(); order_iter++) {
        if ((order_info.direction == TRADE_D_SELL
             && order_iter->order_price > order_info.order_price)
            || (order_info.direction == TRADE_D_BUY
                && order_iter->order_price < order_info.order_price)) {
            order_list.insert(order_iter, order_info);
            break;
        }
    }
    if (order_iter == order_list.end()) {
        order_list.emplace_back(order_info);
    }
    SPDLOG_INFO("end order_list size:{}", order_list.size());
    EXIT_FUNCTION_INFO;
}

void OrderQueue::queue_order(const OrderInfo &order_info) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(m_lock);
    auto it = m_order_queue_map.find(order_info.code);
    if (it == m_order_queue_map.end()) {
        m_order_queue_map.insert(std::make_pair(order_info.code, OrderList()));
        it = m_order_queue_map.find(order_info.code);
    }
    if (order_info.direction == TRADE_D_SELL) {
        queue_order(order_info, it->second.m_sell_list);
    } else if (order_info.direction == TRADE_D_BUY) {
        queue_order(order_info, it->second.m_buy_list);
    } else {

    }
    EXIT_FUNCTION;
}

void OrderQueue::get_can_deal_order_list(OrderList &order_list,
                                         CThostFtdcDepthMarketDataField *pDepthMarketData) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(m_lock);
    auto it = m_order_queue_map.find(pDepthMarketData->InstrumentID);
    if (it == m_order_queue_map.end()) {
        return;
    }
    auto order_iter = it->second.m_sell_list.begin();
    while (order_iter != it->second.m_sell_list.end()) {
        bool trade_flag;
        trade_flag = order_iter->direction == TRADE_D_SELL
                     && order_iter->order_price <= pDepthMarketData->BidPrice1
                     && pDepthMarketData->BidPrice1 != DBL_MAX;
        if (trade_flag) {
            ///更新报价
            order_list.m_sell_list.push_back(*order_iter);
            it->second.m_sell_list.erase(order_iter++);
            continue;
        } else {
            break;
        }
    }
    order_iter = it->second.m_buy_list.begin();
    while (order_iter != it->second.m_buy_list.end()) {
        bool trade_flag;
        trade_flag = order_iter->direction == TRADE_D_BUY
                     && order_iter->order_price >= pDepthMarketData->AskPrice1
                     && pDepthMarketData->AskPrice1 != 0
                     && pDepthMarketData->AskPrice1 != DBL_MAX;
        if (trade_flag) {
            ///更新报价
            order_list.m_buy_list.push_back(*order_iter);
            it->second.m_buy_list.erase(order_iter++);
            continue;
        } else {
            break;
        }
    }
    EXIT_FUNCTION;
}
