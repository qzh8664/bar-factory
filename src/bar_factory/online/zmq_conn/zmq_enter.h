//
// Created by xyd on 2024/6/19.
//

#ifndef SIM_TRADER_SERVER_ZMQ_ENTER_H
#define SIM_TRADER_SERVER_ZMQ_ENTER_H

#include "nlohmann/json.hpp"
#include "common_header.h"

class zmq_func {
public:
///登录
    static int echo(const nlohmann::json &request, nlohmann::json &respond);
///行情订阅
    static int subscribe(const nlohmann::json &request, nlohmann::json &respond);
};


#endif //SIM_TRADER_SERVER_ZMQ_ENTER_H
