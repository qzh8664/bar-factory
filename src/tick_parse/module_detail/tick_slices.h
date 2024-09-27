//
// Created by admin、 on 2023/9/14.
//

#ifndef SIM_TRADER_SERVER_TICK_SLICES_H
#define SIM_TRADER_SERVER_TICK_SLICES_H

#include <tick_parse/common/tick_struct.h>
#include "common_header.h"
#include <nlohmann/json.hpp>

struct MarketDataInfo {
    nlohmann::json to_simple_json();

    ///合约代码
    string InstrumentID;
    double LastPrice;
    ///申买价一
    double BidPrice1;
    ///申卖价一
    double AskPrice1;
    ///数量
    int Volume;
};

class tick_slices {
public:
    void Init();

    inline void session_end(const string &end_minute) {};

    void StartThread();

    void StopThread();

    void on_tick(tick_detail_info &pDepthMarketData);

    static void Thread(tick_slices *self);

    void GenerateTickSlices(int fixed_time_config);
    inline void trade_ahead_end(const string &end_minute){};
private:
    unordered_map<string, MarketDataInfo> MarketDataMap;
    bool thread_run_flag;
    std::future<void> thread_future;
    std::mutex m_lock;
};


#endif //SIM_TRADER_SERVER_TICK_SLICES_H
