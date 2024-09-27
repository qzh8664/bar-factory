//
// Created by admin、 on 2023/2/9.
//

#ifndef SIM_TRADER_SERVER_ACCOUNT_FUND_INFO_H
#define SIM_TRADER_SERVER_ACCOUNT_FUND_INFO_H

#include "mysql++/mysql++.h"
#include "common_header.h"
#include <mysql++/ssqls.h>

class t_account_fund_info;

struct AccountFundInfo {

    void fill(t_account_fund_info &info);

    void load();

    nlohmann::json to_json();

    void add_close_profit(double profit);

    void minus_commission(double fee);

    void add_margin_occupancy(double calc_margin_occupancy);

    void return_margin_occupancy(double calc_margin_occupancy);

    void set_position_profit(double position_profit);

    void add_frozen_margin_occupancy(double calc_margin_occupancy);

    void return_frozen_margin_occupancy(double calc_margin_occupancy);

    void insert_dump_to_db();

    static void replace_dump_list_to_db(const list<AccountFundInfo> &account_info_list);

    void replace_dump_to_db();

    static void insert(const AccountFundInfo &);

    static void replace(const AccountFundInfo &);

    string account_id;
    ///静态权益
    double static_fund;
    double pre_balance;
    ///动态权益
    double variable_fund;
    ///可用资金
    double available_funds;
    ///保证金占用
    double margin_occupancy;
    ///下单冻结保证金
    double frozen_margin_occupancy;
    ///持仓盈亏
    double position_profit;
    ///浮动盈亏
    double variable_profit;
    ///平仓盈亏
    double close_profit;
    ///当日手续费
    double commission;
};


#endif //SIM_TRADER_SERVER_ACCOUNT_FUND_INFO_H
