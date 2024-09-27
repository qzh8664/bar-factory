//
// Created by admin、 on 2021/11/23.
//

#include "zmq_adaptor.h"
#include "spdlog/spdlog.h"
#include <ctp_error.h>
#include <future>
#include "msgpack.hpp"
#include "zmq_enter.h"
context_t zmq_base::ctx;
std::shared_ptr<PublisherContain> PublisherContain::instance_;
void zmq_base::SendJsonMsg(const nlohmann::json &respond_msg) {
    ENTER_FUNCTION;
    zmq::message_t out_msg;
    auto msg =  nlohmann::json::to_msgpack(respond_msg);
    out_msg.rebuild(&msg.front(), msg.size());
    socket.send(std::move(out_msg));
    EXIT_FUNCTION;
}
void zmq_base::SendJsonMsg(const string &message_type, const nlohmann::json &respond_msg) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(m_lock);
//    if(message_type != "on_minute_bar" && message_type.substr(0,5) != "on_db")
//        SPDLOG_INFO("pub message_type:{} msg:{}",message_type,respond_msg.dump());
    vector<zmq::message_t> out_msg_array(2);
    out_msg_array[0].rebuild(message_type.c_str(),message_type.size());
    auto msg =  nlohmann::json::to_msgpack(respond_msg);
    out_msg_array[1].rebuild(&msg.front(), msg.size());
    zmq::send_multipart(socket,out_msg_array);
    EXIT_FUNCTION;
}
void zmq_base::Init() {
    socket = socket_t(ctx, zmq_ype);
    if (zmq_ype == ZMQ_PUB || zmq_ype == ZMQ_REP) {
        socket.bind(url.c_str());
    } else {
        socket.connect(url.c_str());
    }
}


