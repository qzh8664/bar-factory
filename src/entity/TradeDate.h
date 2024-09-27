//
// Created by admin、 on 2023/8/16.
//

#ifndef SIM_TRADER_SERVER_TRADEDATE_H
#define SIM_TRADER_SERVER_TRADEDATE_H
#include "common_header.h"

class TradeDate {
    static void update(const string &trade_date);

public:
    static void update_dump_to_db(const string &trade_date);
};


#endif //SIM_TRADER_SERVER_TRADEDATE_H
