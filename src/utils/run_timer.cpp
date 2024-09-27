//
// Created by admin、 on 2023/4/6.
//

#include "run_timer.h"
std::shared_ptr<run_timer> run_timer::instance_ = nullptr;
run_timer &run_timer::GetInstance() {
    static std::once_flag s_flag;
    std::call_once(s_flag, [&]() {
        instance_ = std::make_shared<run_timer>();
    });
    return *instance_;
}