//
// Created by admin、 on 2022/11/30.
//

#include "code_process_base.h"
#include "common_header.h"
#include "spdlog/spdlog.h"
#include "ctp.h"
#include <exception>
#include <thread>
void code_process_base::process(const std::shared_ptr<CThostFtdcDepthMarketDataField> &pDepthMarketData,
                                int msg_id) {
    ENTER_FUNCTION;
    wait_the_last(msg_id);
    try {
        on_tick(pDepthMarketData);
    } catch (std::exception &e) {
        auto j = parse_from(pDepthMarketData.get());
        SPDLOG_ERROR("code_process_base::process error for {} err info:{}", j.dump(), e.what());
    }
    set_the_msg_no(msg_id);
    EXIT_FUNCTION;
}

void code_process_base::wait_the_last(int msg_id) const {
    ENTER_FUNCTION;
    while (msg_id != _last_msg_no + 1) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    EXIT_FUNCTION;
}

void code_process_base::set_the_msg_no(int msg_id) {
    ENTER_FUNCTION;
    _last_msg_no = msg_id;
    EXIT_FUNCTION;
}
