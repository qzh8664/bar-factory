//
// Created by xyd on 2024/6/24.
//

#ifndef SIM_TRADER_SERVER_SPREED_TICK_PUBLISH_H
#define SIM_TRADER_SERVER_SPREED_TICK_PUBLISH_H

#include "tick_common/tick_struct.h"
#include "common_header.h"
#include "common_module_detail/CodePublishCheck.h"
#include "nlohmann/json.hpp"
#include "tick_common/spreed_struct.h"

class spreed_tick_publish {
public:
    void Init();

    inline void session_end(const string &end_minute) {};

    void on_tick(tick_detail_info &pDepthMarketData);

    inline void trade_ahead_end(const string &end_minute) {};
private:
    unordered_map<topic::SpreedSymbol, spreed_tick> code_to_speed_tick_map;
    unordered_map<string, unordered_set<topic::SpreedSymbol>> code_to_speed_code_map;
    unordered_map<topic::SpreedSymbol, speed_code_config> speed_code_config_map;
    CodePublishCheck m_publishCheck{3};
    TimePublishCheck m_redis_tick_check{1};
};


#endif //SIM_TRADER_SERVER_SPREED_TICK_PUBLISH_H
