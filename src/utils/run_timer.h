//
// Created by admin、 on 2023/4/6.
//

#ifndef SIM_TRADER_SERVER_RUN_TIMER_H
#define SIM_TRADER_SERVER_RUN_TIMER_H

#include<chrono>
#include <string>
#include <utility>
#include <vector>
#include <tuple>
#include "common_header.h"

typedef std::chrono::high_resolution_clock Clock;
#define RESET_RUN_TIMER run_timer::GetInstance().reset();
#define ADD_RUN_TIMER time_ceil ceil(__FUNCTION__);
#define LOG_TIMER { auto str = run_timer::GetInstance().to_string(); if(!str.empty()) SPDLOG_INFO(str);}

class run_timer {
public:
    static run_timer &GetInstance();

    inline void update_run_time(const std::string &name, int64_t dur) {
        func_run_time_array.emplace_back(name, dur);
    }

    inline void reset() {
        func_run_time_array.clear();
    }

    inline std::string to_string() {
        std::string result;
        for (auto &it: func_run_time_array) {
            auto str = fmt::format("{}:{} ", std::get<0>(it), std::get<1>(it));
            result += str;
        }
        return result;
    }

private:
    static std::shared_ptr<run_timer> instance_;
    std::vector<std::tuple<std::string, int64_t>> func_run_time_array;
};

class time_ceil {
public:
    explicit time_ceil(std::string name) : ceil_name(std::move(name)) {
        begin_time = Clock::now();
    }

    virtual ~time_ceil() {
        auto end_time = Clock::now();
        auto dur = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - begin_time).count();
        run_timer::GetInstance().update_run_time(ceil_name, double(dur) * std::chrono::nanoseconds::period::num /
                                                            std::chrono::nanoseconds::period::den * 1000000000);
    }

private:
    std::string ceil_name;
    Clock::time_point begin_time;
};


#endif //SIM_TRADER_SERVER_RUN_TIMER_H
