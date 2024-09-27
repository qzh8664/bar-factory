//
// Created by admin、 on 2023/9/19.
//

#ifndef SIM_TRADER_SERVER_DAY_BAR_H
#define SIM_TRADER_SERVER_DAY_BAR_H

#include <tick_parse/common/tick_struct.h>
#include <nlohmann/json.hpp>
#include "common_header.h"

struct MarketSettleInfo {
    nlohmann::json to_simple_json();

    ///合约代码
    string InstrumentID;
    double pre_settle_price;
    double settle_price;
    double turnover;
    int Volume;
    int64_t open_int;
    double high;
    double low;
    double open;
    double close;
};

class day_bar {
public:
    void Init();

    void session_end(const string &end_minute){};
    void day_end();
    inline void trade_ahead_end(const string &end_minute){};
    void on_tick(tick_detail_info &pDepthMarketData);
private:
    unordered_map<string, MarketSettleInfo> MarketSettleDataMap;
    std::mutex m_lock;
};

#endif //SIM_TRADER_SERVER_DAY_BAR_H
