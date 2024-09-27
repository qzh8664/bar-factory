//
// Created by admin、 on 2023/2/9.
//

#ifndef SIM_TRADER_SERVER_ACCOUNT_POSITION_H
#define SIM_TRADER_SERVER_ACCOUNT_POSITION_H

#include "mysql++/mysql++.h"
#include "common_header.h"
#include <mysql++/ssqls.h>
#include "AccountPositionDetail.h"
#include "nlohmann/json.hpp"
#include "common/mysql_batch_dump.h"

class t_position;

struct TradeInfo;
struct AccountPosition;

class Investor_cache;


struct AccountPosition {
    AccountPosition(const string &id, const string &instrument, const string &dir);

    explicit AccountPosition(t_position &info);

    static void load_account_position(const string &AccountID,
                                      unordered_map<string, std::shared_ptr<AccountPosition>> &position_map);

    void load_detail();

    nlohmann::json to_json();

    void get_append_modify_detail_list(list<AccountPositionDetail> &detail_list);

    void replace_dump_to_db();

    static void replace(const AccountPosition &info);

    static void dump_float_profit_to_db(unordered_map<string, std::shared_ptr<AccountPosition>> position_map);

    std::tuple<double, double> closePosition(int volume, float price);

    double CalcAvgPrice();

    void OpenPosition(const TradeInfo &trade_detail);

    bool CalcFloatProfit();

    int get_effect_position() const;

    inline void freeze(int Volume) {
        freeze_volume += Volume;
    }

    inline void unfreeze(int Volume) {
        freeze_volume -= Volume;
    }

    string account_id;
    string code;
    string direction;
    int volume;
    int freeze_volume;
    double margin_occupancy;
    double position_profit;
    double variable_profit;
    double avg_price;
    bool modify_flag;
    list<AccountPositionDetail> m_position_detail_list;
};
struct AccountPositionBase {
    static void replace_dump_list_to_db(list<AccountPositionBase> &pos_list);
    inline explicit AccountPositionBase(AccountPosition &pos) {
        account_id = pos.account_id;
        code = pos.code;
        direction = pos.direction;
        volume = pos.volume;
        freeze_volume = pos.freeze_volume;
        margin_occupancy = pos.margin_occupancy;
        avg_price = pos.avg_price;
        position_profit = pos.position_profit;
        variable_profit = pos.variable_profit;
    }

    string account_id;
    string code;
    string direction;
    int volume{};
    int freeze_volume{};
    double margin_occupancy{};
    double position_profit{};
    double variable_profit{};
    double avg_price{};
    bool modify_flag{};
};

#endif //SIM_TRADER_SERVER_ACCOUNT_POSITION_H
