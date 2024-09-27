//
// Created by admin、 on 2023/2/14.
//

#ifndef SIM_TRADER_SERVER_CODESETTLEINFO_H
#define SIM_TRADER_SERVER_CODESETTLEINFO_H


#include <common/ctp.h>

struct CodeSettleInfo {
    static void on_tick(CThostFtdcDepthMarketDataField *pDepthMarketData);

    static void replace(const CThostFtdcDepthMarketDataField &tick_info);
};


#endif //SIM_TRADER_SERVER_CODESETTLEINFO_H
