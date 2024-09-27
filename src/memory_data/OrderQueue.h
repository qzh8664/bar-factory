//
// Created by admin、 on 2023/2/14.
//

#ifndef SIM_TRADER_SERVER_ORDER_QUEUE_H
#define SIM_TRADER_SERVER_ORDER_QUEUE_H

#include <ThostFtdcTraderApi.h>
#include "common_header.h"
#include "entity/OrderInfo.h"

/****************************************
 * 基本思路: 按照最优报价插入到列表中,
 * 行情来的时候,取前面的最优报价,不用遍历整个列表
 ****************************************/
struct OrderList {
    list<OrderInfo> m_sell_list;
    list<OrderInfo> m_buy_list;
};

class OrderQueue {
public:
    void on_tick(CThostFtdcDepthMarketDataField *DepthMarketData);

    void queue_order(const OrderInfo &order_info);

private:
    static void tick_deal(list<OrderInfo> &, CThostFtdcDepthMarketDataField *DepthMarketData);

    static void queue_order(const OrderInfo &order_info, list<OrderInfo> &list);

    void get_can_deal_order_list(OrderList &, CThostFtdcDepthMarketDataField *DepthMarketData);

    unordered_map<string, OrderList> m_order_queue_map;
    std::mutex m_lock;
};


#endif //SIM_TRADER_SERVER_ORDERQUEUE_H
