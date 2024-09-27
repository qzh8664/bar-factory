//
// Created by admin、 on 2022/12/19.
//

#ifndef CTP_TRADE_INVESTOR_CACHE_H
#define CTP_TRADE_INVESTOR_CACHE_H

#include <unordered_map>
#include <nlohmann/json.hpp>
#include <ThostFtdcUserApiStruct.h>
#include <entity/ConditionOrderInfo.h>
#include "entity/AccountFundInfo.h"
#include "entity/AccountPosition.h"
#include "entity/OrderInfo.h"
#include "entity/TradeInfo.h"

class Investor_cache {
///查询接口
public:
    ///查询成交信息
    nlohmann::json QueryTradeInfo();

    ///查询报价信息
    nlohmann::json QueryOrderInfo();

    nlohmann::json QueryPosition();

    ///查询报价信息
    nlohmann::json QueryConditionOrderInfo();

    int get_effect_position(const string &code, const string &direct) const;

///响应接口
///账户信息
    AccountFundInfo m_trade_account_info;
public:
    bool check_close_volume(OrderInfo &trade_list);

    ///计算保证金,增加或者减少仓位,计算平仓盈亏等
    void on_trade(TradeInfo &trade_detail);

    void on_trade_open(TradeInfo &trade_detail);

    void on_trade_close(TradeInfo &trade_detail);

    ///平仓仓位冻结,保证金冻结 仓位释放,保证金释放
    void on_order(OrderInfo order_detail);

    ///平仓仓位冻结,保证金冻结 仓位释放,保证金释放
    void on_condition_order(ConditionOrderInfo &condition_order_detail);

    void on_freeze_pos(ConditionOrderInfo &condition_order_detail);

    ///平仓仓位冻结,保证金冻结 仓位释放,保证金释放
    void update_condition_order_info(ConditionOrderInfo &condition_order_detail);

    void on_order_with_lock(OrderInfo &order_detail);

    void on_condition_order_with_lock(ConditionOrderInfo &condition_order_detail);

    void set_condition_order(ConditionOrderInfo &condition_order_detail);

    ConditionOrderInfo get_condition_order(const string &condition_order_id);

    OrderInfo get_order(const string &order_id);

    ///校验报价是否被撤销
    inline bool check_order_cancel(const OrderInfo &order_info) {
        auto it = m_un_trade_order.find(order_info.order_id);
        if (it == m_un_trade_order.end()) return true;
        SPDLOG_INFO("new ver:{} old ver:{}", order_info.order_ver, it->second.order_ver);
        return order_info.order_ver != it->second.order_ver;
    };

//    void on_tick(CThostFtdcDepthMarketDataField *pDepthMarketData);

    inline AccountFundInfo &get_trade_account_info() {
        return m_trade_account_info;
    }

    void return_frozen_margin_occupancy(const OrderInfo &order_info);

    void return_frozen_margin_occupancy(const ConditionOrderInfo &order_info);

    ///撤销所有报价
    void cancel_all_order();

    void cancel_condition_order(const string &order_id);

    void set_condition_order_status(ConditionOrderInfo &condition_order_detail);

    ConditionOrderInfo modify_condition_order(ConditionOrderInfo &condition_order_detail);

    OrderInfo modify_order(OrderInfo &order_detail);

    void calc_modify_condition_order(ConditionOrderInfo &old_condition_order_detail, int new_volume);

    void calc_modify_order(OrderInfo &old_order_detail, int new_volume);

    string cancel_order(const string &order_id);

    void load_account_cache(const string &account_id);

    void init_account(const string &account_id, double fund);

    inline static string get_position_map_key(const char *code, const char *direct) {
        return fmt::format("{}-{}", code, direct);
    }

    double get_cur_float_profit();

    void calc_float_profit_and_dump();

    /*******
     * 增加定时批量DUMP数据到MYSQL数据库
     * *****/
    void get_user_modify_detail(list<AccountFundInfo> &account_info_list,
                                unordered_map<string, OrderInfo> &order_map,
                                list<TradeInfo> &trade_list,
                                list<AccountPositionBase> &account_pos_list,
                                list<AccountPositionDetail> &account_pos_detail_list);

    void get_position_modify_detail(list<AccountPositionBase> &account_pos_list,
                                    list<AccountPositionDetail> &account_pos_detail_list);

public:
    unordered_map<string, std::shared_ptr<AccountPosition>> m_position_map;
    unordered_map<string, OrderInfo> m_un_trade_order;
    list<OrderInfo> m_traded_order;
    list<TradeInfo> m_trade_list;
    unordered_map<string, OrderInfo> m_temp_traded_order;
    list<TradeInfo> m_temp_trade_list;
    list<ConditionOrderInfo> m_complete_condition_order;
    unordered_map<string, ConditionOrderInfo> un_complete_condition_order;
    std::shared_ptr<std::mutex> m_user_lock = std::make_shared<std::mutex>();
};


#endif //CTP_TRADE_INVESTOR_CACHE_H
