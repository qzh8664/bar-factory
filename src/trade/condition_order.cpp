//
// Created by admin、 on 2023/3/23.
//

#include <common/trade_context.h>
#include "condition_order.h"
#include "IdGenerate.h"
#include <cfloat>

/*void condition_order::open_end_add_condition_order(ConditionOrderInfo &order_info) {
    switch (order_info.condition_type) {
        case ConditionOrderInfo::OPEN_STOP: {
            queue_order(order_info.account_id,order_info.code, order_info.condition_order_id,
                        order_info.stop_price, order_info.direction,
                        ConditionOrderPrice::STOP);
            order_info.order_status = ConditionOrderInfo::STOP_QUEEN;
            break;
        }
        case ConditionOrderInfo::OPEN_TAKE_PROFIT: {
            queue_order(order_info.account_id,order_info.code, order_info.condition_order_id,
                        order_info.take_profit_price, order_info.direction,
                        ConditionOrderPrice::TAKE_PROFIT);
            order_info.order_status = ConditionOrderInfo::TAKE_PROFIT_QUEEN;
            break;
        }
        case ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP: {
            queue_order(order_info.account_id,order_info.code, order_info.condition_order_id,
                        order_info.stop_price, order_info.direction,
                        ConditionOrderPrice::STOP);
            queue_order(order_info.account_id,order_info.code, order_info.condition_order_id,
                        order_info.take_profit_price, order_info.direction,
                        ConditionOrderPrice::TAKE_PROFIT);
            order_info.order_status = ConditionOrderInfo::STOP_AND_TAKE_PROFIT_QUEEN;
            break;
        }
        default:
            break;
    }
}*/

void condition_order::fill_order_info(const ConditionOrderInfo &condition_order_info,
                                      ORDER_LIST_TYPE list_type,
                                      CThostFtdcDepthMarketDataField *pDepthMarketData,
                                      OrderInfo &order_info) {
    order_info.order_id = IdGenerate::GetNextOrderSeq();
    order_info.order_time = pDepthMarketData->UpdateTime;
    order_info.trade_time = pDepthMarketData->UpdateTime;
    order_info.code = condition_order_info.code;
    order_info.order_status = OrderInfo::AllTraded;
    order_info.last_order_status = OrderInfo::AllTraded;
    order_info.account_id = condition_order_info.account_id;
    order_info.volume = condition_order_info.volume;
    switch (list_type) {
        case BUY:
        case SELL: {
            order_info.direction = condition_order_info.direction;
            order_info.order_price = condition_order_info.order_price;
            order_info.offset_flag = TRADE_OF_OPEN;
            break;
        }
        case BUY_TAKE_PROFIT:
        case SELL_TAKE_PROFIT:
            order_info.direction = condition_order_info.direction == TRADE_D_SELL ? TRADE_D_BUY : TRADE_D_SELL;
            order_info.order_price = condition_order_info.take_profit_price;
            order_info.offset_flag = TRADE_OF_CLOSE;
            break;
        case SELL_STOP:
        case BUY_STOP:
            order_info.direction = condition_order_info.direction == TRADE_D_SELL ? TRADE_D_BUY : TRADE_D_SELL;
            order_info.order_price = condition_order_info.stop_price;
            order_info.offset_flag = TRADE_OF_CLOSE;
            break;
    }
    order_info.order_price =
            order_info.direction == TRADE_D_BUY ?
            pDepthMarketData->AskPrice1 : pDepthMarketData->BidPrice1;
    order_info.trade_price = order_info.order_price;
    order_info.trade_date = condition_order_info.trade_date;
    order_info.order_ver = 0;
}

void condition_order::process_order_info(CThostFtdcDepthMarketDataField *pDepthMarketData,
                                         ORDER_LIST_TYPE list_type,
                                         const ConditionOrderPrice &order_price) {
    OrderInfo order_detail;
    try {
        auto &user_cache = trade_context::GetInstance().get_user_cache(order_price.account_id);
        auto condition_order_info = user_cache.get_condition_order(order_price.condition_order_id);
        ///原成交已撤销或者修改后成交
        SPDLOG_INFO("process_order_info condition_order_id :{}", order_price.condition_order_id);
        if (condition_order_info.condition_order_id.empty())
            return;
        ///原成交已修改,跳过处理
        if (condition_order_info.order_ver != order_price.order_ver) {
            SPDLOG_INFO("oiro condition_order_id :{} ver: new:{} old:{}", order_price.condition_order_id,
                        condition_order_info.order_ver, order_price.order_ver);
            return;
        }
        SPDLOG_INFO("process condition_order_id :{} ver: new:{} old:{}", order_price.condition_order_id,
                    condition_order_info.order_ver, order_price.order_ver);
        fill_order_info(condition_order_info, list_type, pDepthMarketData, order_detail);
        auto trade_info = tick_deal(user_cache, order_detail);
        SPDLOG_INFO("trade_info:{}",trade_info.to_json().dump());
        switch (list_type) {
            case SELL:
            case BUY:
                condition_order_info.order_status = ConditionOrderInfo::OPEN_TRADE;
                user_cache.on_condition_order_with_lock(condition_order_info);
                condition_order_info.last_order_status = condition_order_info.order_status;
                queue_traded_order(condition_order_info);
                condition_order_info.open_trade_time = pDepthMarketData->UpdateTime;
                condition_order_info.open_trade_price = trade_info.Price;
                condition_order_info.open_trade_id = trade_info.trade_id;
                break;
            case SELL_STOP:
            case BUY_TAKE_PROFIT:
            case SELL_TAKE_PROFIT:
            case BUY_STOP:
                if (list_type == SELL_STOP || list_type == BUY_STOP)
                    condition_order_info.order_status = ConditionOrderInfo::STOP_TRADE;
                else {
                    condition_order_info.order_status = ConditionOrderInfo::TAKE_PROFIT_TRADE;
                }
                condition_order_info.close_trade_time = pDepthMarketData->UpdateTime;
                condition_order_info.close_trade_price = trade_info.Price;
                condition_order_info.close_trade_id = trade_info.trade_id;
                break;
        }
        user_cache.on_condition_order_with_lock(condition_order_info);
    } catch (...) {
        SPDLOG_INFO("process_order_info catch some un know exception");
        return;
    }
}

void condition_order::on_tick(CThostFtdcDepthMarketDataField *pDepthMarketData) {
    ///收盘后的行情过滤,和未开盘的行情
    if (pDepthMarketData->SettlementPrice != DBL_MAX
        || pDepthMarketData->ClosePrice != DBL_MAX
        || pDepthMarketData->Volume == 0) {
        return;
    }
    CODE_ORDER_CACHE code_order_cache;
    get_can_deal_order_list(code_order_cache, pDepthMarketData);
    for (auto &order_cache :code_order_cache) {
        auto &order_list = order_cache.second;
        for (auto &order_it :order_list) {
            process_order_info(pDepthMarketData, order_cache.first, order_it);
        }
    }
}

void condition_order::queue_traded_order(ConditionOrderInfo &order_info) {
    std::lock_guard<std::mutex> lock(m_lock);
    switch (order_info.condition_type) {
        case ConditionOrderInfo::OPEN_STOP:
            queue_order(order_info,
                        order_info.stop_price,
                        ConditionOrderPrice::STOP);
            order_info.order_status = ConditionOrderInfo::STOP_QUEEN;
            break;
        case ConditionOrderInfo::OPEN_TAKE_PROFIT:
            queue_order(order_info,
                        order_info.take_profit_price,
                        ConditionOrderPrice::TAKE_PROFIT);
            order_info.order_status = ConditionOrderInfo::TAKE_PROFIT_QUEEN;
            break;
        case ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP:
            queue_order(order_info,
                        order_info.stop_price,
                        ConditionOrderPrice::STOP);
            queue_order(order_info,
                        order_info.take_profit_price,
                        ConditionOrderPrice::TAKE_PROFIT);
            order_info.order_status = ConditionOrderInfo::STOP_AND_TAKE_PROFIT_QUEEN;
            break;
        default:
            break;
    }
}

void condition_order::queue_order(ConditionOrderInfo &order_info) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(m_lock);
    switch (order_info.condition_type) {
        case ConditionOrderInfo::OPEN_STOP:
            if (order_info.order_status == ConditionOrderInfo::OPEN_TRADE
                || order_info.order_status == ConditionOrderInfo::STOP_QUEEN) {
                queue_order(order_info,
                            order_info.stop_price,
                            ConditionOrderPrice::STOP);
                order_info.order_status = ConditionOrderInfo::STOP_QUEEN;
            } else {
                queue_order(order_info,
                            order_info.order_price,
                            ConditionOrderPrice::OPEN);
                order_info.order_status = ConditionOrderInfo::OPEN_IN_QUEEN;
            }
            break;
        case ConditionOrderInfo::OPEN_TAKE_PROFIT:
            if (order_info.order_status == ConditionOrderInfo::OPEN_TRADE
                || order_info.order_status == ConditionOrderInfo::TAKE_PROFIT_QUEEN) {
                queue_order(order_info,
                            order_info.take_profit_price,
                            ConditionOrderPrice::TAKE_PROFIT);
                order_info.order_status = ConditionOrderInfo::TAKE_PROFIT_QUEEN;
            } else {
                queue_order(order_info,
                            order_info.order_price,
                            ConditionOrderPrice::OPEN);
                order_info.order_status = ConditionOrderInfo::OPEN_IN_QUEEN;
            }
        case ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP:
            if (order_info.order_status == ConditionOrderInfo::OPEN_TRADE
                || order_info.order_status == ConditionOrderInfo::STOP_AND_TAKE_PROFIT_QUEEN) {
                queue_order(order_info,
                            order_info.stop_price,
                            ConditionOrderPrice::STOP);
                queue_order(order_info,
                            order_info.take_profit_price,
                            ConditionOrderPrice::TAKE_PROFIT);
                order_info.order_status = ConditionOrderInfo::STOP_AND_TAKE_PROFIT_QUEEN;
            } else {
                queue_order(order_info,
                            order_info.order_price,
                            ConditionOrderPrice::OPEN);
                order_info.order_status = ConditionOrderInfo::OPEN_IN_QUEEN;
            }
            break;
        case ConditionOrderInfo::CLOSE_STOP:
            queue_order(order_info,
                        order_info.stop_price,
                        ConditionOrderPrice::STOP);
            break;
        case ConditionOrderInfo::CLOSE_TAKE_PROFIT:
            queue_order(order_info, order_info.take_profit_price,
                        ConditionOrderPrice::TAKE_PROFIT);
            break;
        case ConditionOrderInfo::CLOSE_TAKE_PROFIT_AND_STOP:
            queue_order(order_info,
                        order_info.stop_price,
                        ConditionOrderPrice::STOP);
            queue_order(order_info,
                        order_info.take_profit_price,
                        ConditionOrderPrice::TAKE_PROFIT);
            break;
        default:
            break;
    }
    EXIT_FUNCTION;
}

TradeInfo condition_order::tick_deal(Investor_cache &user_cache, OrderInfo &order_info) {
    user_cache.on_order_with_lock(order_info);
    order_info.update_dump_to_db();
    return trade::gen_trade(user_cache, order_info);
}

void condition_order::queue_order(ConditionOrderInfo &order_info, double order_price,
                                  ConditionOrderPrice::CONDITION_ORDER_TYPE order_type) {
    ENTER_FUNCTION;
    SPDLOG_INFO("queue order id:{} ver:{} status:{} price:{} type:{}", order_info.condition_order_id,
                order_info.order_ver,
                order_info.order_status,
                order_price, order_type);
    ORDER_LIST_TYPE list_type;
    auto it = m_order_queue_map.find(order_info.code);
    if (it == m_order_queue_map.end()) {
        m_order_queue_map.insert(std::make_pair(order_info.code, CODE_ORDER_CACHE()));
        it = m_order_queue_map.find(order_info.code);
        it->second.emplace(ORDER_LIST_TYPE::BUY, list<ConditionOrderPrice>());
        it->second.emplace(ORDER_LIST_TYPE::SELL, list<ConditionOrderPrice>());
        it->second.emplace(ORDER_LIST_TYPE::BUY_STOP, list<ConditionOrderPrice>());
        it->second.emplace(ORDER_LIST_TYPE::SELL_STOP, list<ConditionOrderPrice>());
        it->second.emplace(ORDER_LIST_TYPE::BUY_TAKE_PROFIT, list<ConditionOrderPrice>());
        it->second.emplace(ORDER_LIST_TYPE::SELL_TAKE_PROFIT, list<ConditionOrderPrice>());
    }
    if (order_info.direction == TRADE_D_BUY && order_type == ConditionOrderPrice::OPEN) {
        list_type = ORDER_LIST_TYPE::BUY;
    } else if (order_info.direction == TRADE_D_SELL && order_type == ConditionOrderPrice::OPEN) {
        list_type = ORDER_LIST_TYPE::SELL;
    } else if (order_info.direction == TRADE_D_BUY && order_type == ConditionOrderPrice::STOP) {
        list_type = ORDER_LIST_TYPE::BUY_STOP;
    } else if (order_info.direction == TRADE_D_SELL && order_type == ConditionOrderPrice::STOP) {
        list_type = ORDER_LIST_TYPE::SELL_STOP;
    } else if (order_info.direction == TRADE_D_BUY && order_type == ConditionOrderPrice::TAKE_PROFIT) {
        list_type = ORDER_LIST_TYPE::BUY_TAKE_PROFIT;
    } else if (order_info.direction == TRADE_D_SELL && order_type == ConditionOrderPrice::TAKE_PROFIT) {
        list_type = ORDER_LIST_TYPE::SELL_TAKE_PROFIT;
    }

    ConditionOrderPrice condition_order_price;
    condition_order_price.account_id = order_info.account_id;
    condition_order_price.order_price = order_price;
    condition_order_price.condition_order_id = order_info.condition_order_id;
    condition_order_price.order_type = order_type;
    condition_order_price.direction = order_info.direction;
    condition_order_price.order_ver = order_info.order_ver;
    auto code_order_cache_it = it->second.find(list_type);
    if (code_order_cache_it == it->second.end()) {
        it->second.emplace(list_type, list<ConditionOrderPrice>());
        code_order_cache_it = it->second.find(list_type);
    }
    auto &order_list = code_order_cache_it->second;
    if (order_list.empty()) {
        order_list.emplace_back(condition_order_price);
        return;
    }
    auto order_iter = order_list.begin();
    bool pos_find_flag = false;
    for (; order_iter != order_list.end(); order_iter++) {
        switch (list_type) {
            case SELL:
            case SELL_STOP:
            case BUY_TAKE_PROFIT:
                if (order_price < order_iter->order_price) {
                    pos_find_flag = true;
                }
                break;
            case BUY:
            case SELL_TAKE_PROFIT:
            case BUY_STOP:
                if (order_price > order_iter->order_price) {
                    pos_find_flag = true;
                }
                break;
        }
        if (pos_find_flag) {
            order_list.emplace(order_iter, condition_order_price);
            break;
        }
    }
    if (order_iter == order_list.end()) {
        order_list.emplace_back(condition_order_price);
    }
    EXIT_FUNCTION_INFO;
}

void condition_order::get_can_deal_order_list(CODE_ORDER_CACHE &order_cache,
                                              CThostFtdcDepthMarketDataField *pDepthMarketData) {
    std::lock_guard<std::mutex> lock(m_lock);
    auto it = m_order_queue_map.find(pDepthMarketData->InstrumentID);
    if (it == m_order_queue_map.end()) {
        return;
    }
    for (auto &order_item:it->second) {
        auto &order_list = order_item.second;
        auto list_type = order_item.first;
        auto order_iter = order_list.begin();
        while (order_iter != order_list.end()) {
            bool trade_flag = false;
            switch (list_type) {
                case SELL:
                case BUY_TAKE_PROFIT:
                    if (order_iter->order_price <= pDepthMarketData->BidPrice1) {
                        trade_flag = true;
                    }
                    break;
                case SELL_STOP:
                    if (order_iter->order_price <= pDepthMarketData->AskPrice1) {
                        trade_flag = true;
                    }
                    break;
                case BUY:
                case SELL_TAKE_PROFIT:
                    if (order_iter->order_price >= pDepthMarketData->AskPrice1) {
                        trade_flag = true;
                    }
                    break;
                case BUY_STOP:
                    if (order_iter->order_price >= pDepthMarketData->BidPrice1) {
                        trade_flag = true;
                    }
                    break;
            }
            if (trade_flag) {
                ///更新报价
                auto cache_it = order_cache.find(list_type);
                if (cache_it == order_cache.end()) {
                    order_cache.emplace(list_type, list<ConditionOrderPrice>());
                    cache_it = order_cache.find(list_type);
                }
                cache_it->second.push_back(*order_iter);
                order_list.erase(order_iter++);
                continue;
            } else {
                break;
            }
        }
    }
}

