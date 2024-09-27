//
// Created by xyd on 2024/7/18.
//

#ifndef SIM_TRADER_SERVER_REDIS_CLIENT_H
#define SIM_TRADER_SERVER_REDIS_CLIENT_H

#include "hiredis/hiredis.h"
#include "common_header.h"
#include "spdlog/spdlog.h"

class RedisClient {
public:
    RedisClient(const string &host, int port, const string &password) {
        context = redisConnect(host.c_str(), port);
        if (context == nullptr || context->err) {
            if (context) {
                SPDLOG_ERROR("RedisClient Error: %s", context->errstr);
                redisFree(context);
                context = nullptr;
            } else {
                SPDLOG_ERROR("Connection error: can't allocate redis context");
            }
        }
        SPDLOG_ERROR("RedisClient connect success");
        if(!password.empty()) {
            // 发送认证信息
            auto *reply = (redisReply *) redisCommand(context, fmt::format("AUTH {}", password.c_str()).c_str());
            if (reply == nullptr) {
                SPDLOG_ERROR("Error executing AUTH command ");
                redisFree(context);
                context = nullptr;
                return;
            }
            if (reply->type != REDIS_REPLY_STATUS || strcmp(reply->str, "OK") != 0) {
                SPDLOG_ERROR("AUTH failed: type{} msg:{}", reply->type, reply->str);
                freeReplyObject(reply);
                redisFree(context);
                context = nullptr;
                return;
            }
        }
        redisEnableKeepAlive(context);
        SPDLOG_ERROR("RedisClient AUTH success");
    };

    ~RedisClient() {
        if (context != nullptr)
            redisFree(context);
    };

    void set(const string &key, const string &value) {
        if (context == nullptr) return;
        redisCommand(context, "SET %s %s", key.c_str(), value.c_str());
    };

    void del(const string &key) {
        if (context == nullptr) return;
        redisCommand(context, "DEL %s", key.c_str());
    };

    void hset(const string &key, const string &field, const string &value) {
        if (context == nullptr) return;
        redisCommand(context, "HSET %s %s %s", key.c_str(), field.c_str(), value.c_str());
    };

    void hdel(const string &key, const string &field) {
        if (context == nullptr) return;
        redisCommand(context, "HDEL %s %s", key.c_str(), field.c_str());
    };

    void hmset(const string &key, const unordered_map<string, string> &map) {
        ENTER_FUNCTION_INFO;
        if (context == nullptr) return;
        string buffer;
        for (auto &[key1, value]: map) {
            if(!buffer.empty()) buffer += " ";
            buffer += fmt::format("{} {}", key1, value);
        }
        SPDLOG_INFO("hmset key:{} buffer:{}", key, buffer);
        redisCommand(context, "HMSET %s %s", key.c_str(),buffer.c_str());
        EXIT_FUNCTION_INFO;
    };
private:
    redisContext *context{nullptr};

};


#endif //SIM_TRADER_SERVER_REDIS_CLIENT_H
