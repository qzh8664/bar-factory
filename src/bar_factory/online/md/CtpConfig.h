//
// Created by admin、 on 2021/11/25.
//

#ifndef JSQPY_CTPCONFIG_H
#define JSQPY_CTPCONFIG_H

#include "common_header.h"
#include "nlohmann/json.hpp"

namespace BAR {
    class CtpConfig {
    public:
        explicit CtpConfig(nlohmann::json &yaml_config) {
            auto AccountNode = yaml_config["md_account"];
            broker = AccountNode["broker"].get<std::string>();
            user = AccountNode["user"].get<std::string>();
            password = AccountNode["password"].get<std::string>();
            uri = AccountNode["uri"].get<std::string>();
        }
        std::string broker;
        std::string user;
        std::string password;
        std::string uri;
    };
}


#endif //JSQPY_CTPCONFIG_H
