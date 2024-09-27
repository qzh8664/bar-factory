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

    void SendJsonMsg(const string &message_type, const nlohmann::json &respond_msg);

    void Init();

protected:
    int zmq_ype;
    string url;
    static context_t ctx;
    zmq::socket_t socket;
    std::mutex m_lock;
};

//ZMQ推送者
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
        if (!inited) return;
        try {
/*            nlohmann::json msg;
            msg["args"].push_back(pub_msg);*/
            Publisher.SendJsonMsg(topic, pub_msg);
        }
        catch (std::exception &e) {
            SPDLOG_ERROR("Publisher.SendJsonMsg error errmsg:{}", e.what());
        }
    }

    inline void Init() {
        inited = true;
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
    bool inited = false;
    zmq_Publisher Publisher;
};

#endif //JSQPY_BAR_ZMQ_ADAPTOR_H
