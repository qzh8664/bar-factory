//
// Created by xyd on 2024/8/27.
//

#ifndef SIM_TRADER_SERVER_DUMP_TO_CSV_H
#define SIM_TRADER_SERVER_DUMP_TO_CSV_H

#include <fstream>
#include "common_header.h"
#include "tick_common/tick_struct.h"

class dump_to_csv {
public:
    void Init();
    void on_tick(tick_detail_info &pDepthMarketData);
    inline void session_end(const string &end_minute) {};
    inline void trade_ahead_end(const string &end_minute) {};
private:
    std::ofstream m_ofs;
};


#endif //SIM_TRADER_SERVER_DUMP_TO_CSV_H
