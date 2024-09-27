//
// Created by PC000 on 2021/7/9.
//

#ifndef JSQPY_COMMON_HEADER_H
#define JSQPY_COMMON_HEADER_H

#include <unordered_map>
#include <unordered_set>
#include <map>
#include <iostream>
#include <vector>
#include <list>
#include <string>
#include <mutex>
#include "common.h"
#include "spdlog/spdlog.h"
#include "ctp_error.h"

#define ENTER_FUNCTION SPDLOG_TRACE("enter function {}",__FUNCTION__)
#define EXIT_FUNCTION SPDLOG_TRACE("exit function {}",__FUNCTION__)
#define ENTER_FUNCTION_INFO SPDLOG_INFO("enter function {}",__FUNCTION__)
#define EXIT_FUNCTION_INFO SPDLOG_INFO("exit function {}",__FUNCTION__)
#define DEFAULT_DATE_FORMAT "%Y-%m-%d"
#define NO_SEP_DATE_FORMAT "%Y%m%d"

using std::string;
using std::vector;
using std::list;
using std::unordered_map;
using std::unordered_set;
using std::map;
using std::mutex;
///报价方向
#define TRADE_D_SELL "SELL"
#define TRADE_D_BUY  "BUY"
///报价标识
#define TRADE_OF_OPEN  "OPEN"
#define TRADE_OF_CLOSE  "CLOSE"
#define TRADE_OF_CLOSE_TODAY  "CLOSE_TODAY"
#define TRADE_OF_CLOSE_YESTERDAY  "CLOSE_YESTERDAY"
#define PRICE_TYPE_LimitPrice "limit_price"
#define PRICE_TYPE_MarketPrice "market_price"
#define ALL_USER "ALL_USER_FOR_PUB_ADMIN"
#define SUBSCRIBER_PUB "PUB_FOR_SUBSCRIBER"
#define MAX_USER_COUNT 10000
#define NO_ERROR 0
enum PRICE_DIRECT{
    P_DIRECT_NONE,
    P_DIRECT_RAISE,
    P_DIRECT_DOWN
};

#define ASSERT_JSON_KEY(JSON_OBJ,KEY) {    \
     if(!JSON_OBJ.contains(KEY)){ \
        ctp_app::abort("func:{},{} key is not exits",__FUNCTION__,KEY); \
    }}
#endif //JSQPY_COMMON_HEADER_H
