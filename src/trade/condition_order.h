//
// Created by admin、 on 2023/3/23.
//

#ifndef SIM_TRADER_SERVER_CONDITION_ORDER_H
#define SIM_TRADER_SERVER_CONDITION_ORDER_H

#include <entity/OrderInfo.h>
#include <ThostFtdcUserApiStruct.h>
#include "common_header.h"
#include "entity/ConditionOrderInfo.h"

/***************************
 * 处理止盈止损单
 * *********************************/
struct ConditionOrderPrice {
    enum CONDITION_ORDER_TYPE {
        OPEN = 1,
        STOP = 2,
        TAKE_PROFIT = 3
    };
    std::string account_id;
    std::string condition_order_id;
    std::string direction;
    CONDITION_ORDER_TYPE order_type;
    double order_price;
    int order_ver;
};

class condition_order {
public:
    enum ORDER_LIST_TYPE {
        SELL = 1,
        BUY,
        BUY_STOP,
        BUY_TAKE_PROFIT,
        SELL_STOP,
        SELL_TAKE_PROFIT
    };
    typedef unordered_map<ORDER_LIST_TYPE, list<ConditionOrderPrice>> CODE_ORDER_CACHE;

    void on_tick(CThostFtdcDepthMarketDataField *DepthMarketData);

    void queue_order(ConditionOrderInfo &order_info);

    void queue_traded_order(ConditionOrderInfo &order_info);

private:
//    void open_end_add_condition_order(ConditionOrderInfo &order_info);

    static TradeInfo tick_deal(Investor_cache &user_cache, OrderInfo &order_info);

    void queue_order(ConditionOrderInfo &order_info,double order_price,
                     ConditionOrderPrice::CONDITION_ORDER_TYPE order_type);

    void process_order_info(CThostFtdcDepthMarketDataField *pDepthMarketData,
                            ORDER_LIST_TYPE list_type,
                            const ConditionOrderPrice &order_price);

    static void fill_order_info(const ConditionOrderInfo &condition_order_info, ORDER_LIST_TYPE type,
                                CThostFtdcDepthMarketDataField *pDepthMarketData, OrderInfo &order_info);

    void get_can_deal_order_list(CODE_ORDER_CACHE &, CThostFtdcDepthMarketDataField *DepthMarketData);

    unordered_map<string, CODE_ORDER_CACHE> m_order_queue_map;
    std::mutex m_lock;
};


#endif //SIM_TRADER_SERVER_CONDITION_ORDER_H
