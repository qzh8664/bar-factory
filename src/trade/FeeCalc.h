//
// Created by admin、 on 2023/2/10.
//

#ifndef SIM_TRADER_SERVER_FEECALC_H
#define SIM_TRADER_SERVER_FEECALC_H

#include "common_header.h"
class TradeInfo;
class AccountPosition;
class FeeCalc {
public:
    static double CalcCommissionRate(const TradeInfo& trade_info);

    static double CalcMarginOccupancy(const std::string &code, int volume);
};



#endif //SIM_TRADER_SERVER_FEECALC_H
