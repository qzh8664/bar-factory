//
// Created by admin、 on 2021/11/23.
//

#ifndef JSQPY_ZMQ_ADAPTOR_H
#define JSQPY_ZMQ_ADAPTOR_H

#include "cppzmq/zmq.hpp"
#include "cppzmq/zmq_addon.hpp"
#include <string>
#include <utility>
#include "common_header.h"
#include "nlohmann/json.hpp"
#include <future>
#include <cppzmq/zmq.hpp>
#include <exception>
#include <spdlog/spdlog.h>

using namespace zmq;

class zmq_base {
public:

    zmq_base(string url, int zmq_type) : zmq_ype(zmq_type), url(std::move(url)) {
        std::cout << this->url.c_str() << std::endl;
    };

    void SendJsonMsg(const nlohmann::json &respond_msg);

    void SendJsonMsgWithLock(const nlohmann::json &respond_msg);

    void SendJsonMsg(const string &message_type, const nlohmann::json &respond_msg);

    void Init();

protected:
    int zmq_ype;
    string url;
    static context_t ctx;
    zmq::socket_t socket;
    std::mutex m_lock;
};

///ZMQ服务端
class zmq_server : public zmq_base {
public:
    using CALL_BACK_FUNC = std::function<void(const nlohmann::json &request, nlohmann::json &respond)>;
    ///回调函数自动注入器
public:
    explicit zmq_server(string url) : zmq_base(std::move(url), ZMQ_REP), is_run(false) {
        std::cout << "zmq_server init" << std::endl;
    };

    ///通过json消息通信,处理消息
    void run();

    void ReplyErrMsg(const string &err_msg);

    void Start();

    void Stop();

    void RegisterAll();

    inline void RegisterFunc(const string &func_name, CALL_BACK_FUNC func) {
        register_func_map[func_name] = std::move(func);
    }

    inline void wait() { thread_future.wait(); }

private:
    bool is_run{};
    std::unordered_map<string, CALL_BACK_FUNC> register_func_map;
    std::future<void> thread_future;
};

///ZMQ推送者
class zmq_Publisher : public zmq_base {
public:
    using CALL_BACK_FUNC = std::function<nlohmann::json *(const nlohmann::json &request)>;
    ///回调函数自动注入器
public:
    explicit zmq_Publisher(string url) : zmq_base(std::move(url), ZMQ_PUB) {
        std::cout << "zmq_server init" << std::endl;
    };
};

class PublisherContain {
public:
    inline void publish(const string &topic, const nlohmann::json &pub_msg) {
        try {
            nlohmann::json msg;
            msg["msg_type"] = topic;
            if (pub_msg.contains("account_id")) {
                msg["account_id"] = pub_msg["account_id"];
            } else if (pub_msg.contains("AccountId")) {
                msg["account_id"] = pub_msg["AccountId"];
            } else if (pub_msg.contains("AccountID")) {
                msg["account_id"] = pub_msg["AccountID"];
            }
            msg["data"] = pub_msg;
            Publisher.SendJsonMsgWithLock(msg);
        }
        catch (std::exception &e) {
            SPDLOG_ERROR("Publisher.SendJsonMsg error errmsg:{}", e.what());
        }
    }

    inline void Init() {
        Publisher.Init();
    }

    explicit PublisherContain(const string &url) : Publisher(url) {};

    static inline PublisherContain &GetInstance(const string &url = "") {
        static std::once_flag s_flag;
        std::call_once(s_flag, [&]() {
            instance_ = std::make_shared<PublisherContain>(url);
        });
        return *instance_;
    };
private:
    static std::shared_ptr<PublisherContain> instance_;
    zmq_Publisher Publisher;
};

#endif //JSQPY_BAR_ZMQ_ADAPTOR_H
