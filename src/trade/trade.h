//
// Created by admin、 on 2023/2/9.
//

#ifndef SIM_TRADER_SERVER_TRADE_H
#define SIM_TRADER_SERVER_TRADE_H

#include <memory_data/Investor_cache.h>
#include <memory_data/OrderQueue.h>
#include "common_header.h"
#include "second_chg.h"
#include "condition_order.h"

struct ConditionOrderInfo;

class trade {
public:
    void init();

    ///查询接口
    nlohmann::json query_trade(const nlohmann::json &query_detail);

    ///查询报单
    nlohmann::json query_order(const nlohmann::json &query_detail);

    ///查询条件单
    nlohmann::json query_condition_order(const nlohmann::json &query_detail);

    ///查询持仓
    nlohmann::json query_position(const nlohmann::json &query_detail);

    ///查询账户信息
    nlohmann::json query_account_info(const nlohmann::json &query_detail);

    static nlohmann::json query_margin_commission(const nlohmann::json &request);

    static nlohmann::json query_instrument_margin(const nlohmann::json &request);

    static nlohmann::json query_market_date(const nlohmann::json &request);

    ///增加用户接口
    void add_account(const nlohmann::json &account_detail);

    ///动态加载用户,每天只加载登录用户
    void account_load(const string &account_id);

    ///条件单报价接口
    nlohmann::json req_condition_order(const nlohmann::json &condition_order_detail);

    ///条件单修改接口
    nlohmann::json modify_condition_order(const nlohmann::json &condition_order_detail);

    ///修改校验
    static void modify_condition_order_verify(Investor_cache &user_cache, ConditionOrderInfo &order_info);

    ///修改入列接口
    void modify_queen_condition_order(Investor_cache &user_cache, ConditionOrderInfo &condition_order_info);

    ///报价接口
    nlohmann::json req_order_insert(const nlohmann::json &order_detail);

    ///报单修改接口
    nlohmann::json modify_order(const nlohmann::json &order_detail);

    ///报单修改校验
    void modify_order_verify(Investor_cache &user_cache, OrderInfo &order_info);

    void session_end_cancel_all();

    string cancel_order(const nlohmann::json &cancel_detail);

    nlohmann::json cancel_condition_order(const nlohmann::json &cancel_detail);

    ///根据行情,核算盈亏,比对报价价格,可以成交的则成交
    void on_tick(CThostFtdcDepthMarketDataField *pDepthMarketData);

    void test_tick(const nlohmann::json &order_detail);

    ///生成成交
    static TradeInfo gen_trade(Investor_cache &user_cache, OrderInfo &order_info);

    Investor_cache &get_user_cache(const string &account_id);

    void load_add_un_deal_order(const OrderInfo &order_info);

    void load_add_un_complete_condition_order(ConditionOrderInfo &order_info);
    void query_account_profit_task();
    void dump_user_cache();
private:

    ///报价校验
    static void order_verify(Investor_cache &user_cache, OrderInfo &order_info);

    ///条件单校验
    static void condition_order_verify(Investor_cache &user_cache, ConditionOrderInfo &order_info);

    ///报价立刻成交
    static TradeInfo deal_immediately(Investor_cache &user_cache, OrderInfo &order_info);

    static void
    condition_order_deal_immediately(Investor_cache &user_cache, ConditionOrderInfo &condition_order_info);

    void queen_condition_order(Investor_cache &user_cache, ConditionOrderInfo &condition_order_info);

    ///报价进入队列
    void queen_order(Investor_cache &user_cache, OrderInfo &order_info);

    ///根据行情计算用户盈亏
//    void calc_profit(Investor_cache &user_cache, CThostFtdcDepthMarketDataField *pDepthMarketData);

    static void fill_trade(const OrderInfo &order_info, TradeInfo &trade_info);

    unordered_map<string, Investor_cache> m_account_cache_map;
    OrderQueue m_order_queue;
    condition_order m_condition_order_cache;
    SecondChg m_second_chg;
};


#endif //SIM_TRADER_SERVER_TRADE_H
