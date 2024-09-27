//
// Created by admin、 on 2022/12/6.
//

#include "subscriber.h"
#include "common_header.h"
#include "spdlog/spdlog.h"
#include "common/trade_context.h"
/*#include "mongo_header.h"*/
#include <chrono>
#include <iostream>
#include "occi.h"
#include "local_string.h"
#include "mysql++/mysql++.h"
#include "mysql++/ssqls.h"

using namespace oracle::occi;

vector<std::string> subscriber::get_code_list() {
    ENTER_FUNCTION_INFO;
    return trade_context::GetInstance().get_code_list();
    EXIT_FUNCTION_INFO;
}

void subscriber::subscriber_init() {
    ENTER_FUNCTION_INFO;
    auto code_list = get_code_list();
    trade_context::GetInstance().md->subscribe(code_list);
    EXIT_FUNCTION_INFO;
}
