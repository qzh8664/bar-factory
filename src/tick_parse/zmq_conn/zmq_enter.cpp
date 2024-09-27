//
// Created by xyd on 2024/6/19.
//

#include "zmq_enter.h"
#include "common_header.h"
#include "spdlog/spdlog.h"
#include "memory_data_cache/BarTopic.h"

int zmq_func::echo(const nlohmann::json &request, nlohmann::json &respond) {
    ENTER_FUNCTION_INFO;
    respond.push_back("hello world");
    EXIT_FUNCTION_INFO;
    return NO_ERROR;
}

int zmq_func::subscribe(const nlohmann::json &request, nlohmann::json &respond) {
    ENTER_FUNCTION_INFO;
    auto code_set = std::unordered_set<string>();

    BarTopic::TopicType topic_type;
    if (request.contains("topic_type")) {
        topic_type = request["topic_type"].get<BarTopic::TopicType>();
    }
    BarTopic::OperatorType operator_type;
    if (request.contains("operator_type")) {
        operator_type = request["operator_type"].get<BarTopic::OperatorType>();
    }
    if (topic_type == BarTopic::TopicType::SpreedTBar
        || topic_type == BarTopic::TopicType::SpreedVBar ||
        topic_type == BarTopic::TopicType::SpreedTick) {
        if (request.contains("code_list")) {
            std::unordered_set<topic::SpreedSymbol> spreed_symbol_set;
            for (auto &code_detail: request["code_list"]) {
                topic::SpreedSymbol spreed_symbol;
                if (code_detail.contains("first_leg_code")) {
                    spreed_symbol.first_leg_code = code_detail["first_leg_code"].get<string>();
                } else {
                    continue;
                }
                if (code_detail.contains("second_leg_code")) {
                    spreed_symbol.second_leg_code = code_detail["second_leg_code"].get<string>();
                } else {
                    continue;
                }
                if (code_detail.contains("first_redio")) {
                    spreed_symbol.first_redio = code_detail["first_redio"].get<int>();
                } else {
                    spreed_symbol.first_redio = 1;
                }
                if (code_detail.contains("second_redio")) {
                    spreed_symbol.second_redio = code_detail["second_redio"].get<int>();
                } else {
                    spreed_symbol.second_redio = 1;
                }
                spreed_symbol_set.insert(spreed_symbol);
            }
            if(!spreed_symbol_set.empty()) {
                BarTopic::get()->subscriber(topic_type, operator_type, spreed_symbol_set);
            }
        }
    } else {
        if (request.contains("code_list")) {
            for (auto &code: request["code_list"]) {
                code_set.insert(code.get<string>());
            }
        }
        BarTopic::get()->subscriber(topic_type, operator_type, code_set);
    }
    EXIT_FUNCTION_INFO;
    respond.push_back("success");
    return NO_ERROR;
}