//
// Created by admin、 on 2023/2/10.
//
///检查时间秒是否变化,一秒计算一次行情统计及行情变化推送
#ifndef SIM_TRADER_SERVER_SECOND_CHG_H
#define SIM_TRADER_SERVER_SECOND_CHG_H

#include "common_header.h"
#include "date.h"

class SecondChg {
public:
    SecondChg() : second(0) {};

    inline void fit() {
        auto cur_seconds = ec::Time().seconds();
        if (cur_seconds != second) {
            second = cur_seconds;
            fit_result = true;
        }
        fit_result = false;
    }

    inline bool get_fit() const {
        return fit_result;
    }

private:
    bool fit_result;
    int32_t second;
};

#endif //SIM_TRADER_SERVER_SECOND_CHG_H
