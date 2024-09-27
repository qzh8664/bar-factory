//
// Created by admin、 on 2021/11/24.
//

#ifndef JSQPY_ERROR_H
#define JSQPY_ERROR_H

#include "spdlog/spdlog.h"
#define CTP_ABORT(...) {SPDLOG_ERROR(__VA_ARGS__); \
            ctp_app::abort(__VA_ARGS__);}
namespace ctp_app {
    class CtpError : public std::runtime_error {
    public:
        explicit CtpError(const std::string &reason)
                : std::runtime_error(reason) {
        }
    };

    template<typename ...Args>
    void abort(Args &&...args) {
        throw CtpError(fmt::format(std::forward<Args>(args)...));
    }
}
#endif //JSQPY_ERROR_H
