//
// Created by admin、 on 2023/2/9.
//

#ifndef SIM_TRADER_SERVER_ACCOUNTP_OSITION_DETAIL_H
#define SIM_TRADER_SERVER_ACCOUNTP_OSITION_DETAIL_H

#include "mysql++/mysql++.h"
#include "common_header.h"
#include <mysql++/ssqls.h>
#include "nlohmann/json.hpp"
class AccountPosition;

class t_position_detail;


struct AccountPositionDetail {
    enum POSITION_STATUS {
        ACTIVE = 1,
        CLOSE = 0
    };

    nlohmann::json to_json();

    AccountPositionDetail() = default;

    static void load_detail(const AccountPosition &account_pos,
                            list<AccountPositionDetail> &m_position_detail_list);

    explicit AccountPositionDetail(t_position_detail &info);

    static void insert(const AccountPositionDetail &detail);

    void insert_dump_to_db();

    static void replace_dump_list_to_db(const list<AccountPositionDetail> &detail_list);

    void replace_dump_to_db();

    string account_id;
    string trade_id;
    string trade_date;
    string time;
    string code;
    string direction;
    int volume{};
    float position_price{};
    int close_volume{};
    double close_profit{};
    POSITION_STATUS status;
    bool modify_flag;
};


#endif //SIM_TRADER_SERVER_ACCOUNTP_OSITION_DETAIL_H
