//
// Created by admin、 on 2021/11/23.
//

#include "zmq_adaptor.h"
#include "spdlog/spdlog.h"
#include "common/ctp_error.h"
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
void zmq_server::ReplyErrMsg(const string &err_msg) {
    ENTER_FUNCTION;
    nlohmann::json out_json;
    out_json["status"] = "err";
    out_json["reason"] = err_msg;
    SendJsonMsg(out_json);
    EXIT_FUNCTION;
}

void zmq_server::RegisterAll() {
    RegisterFunc("echo", zmq_func::echo);
    RegisterFunc("subscribe", zmq_func::subscribe);
}

void zmq_server::Start() {
    ENTER_FUNCTION;
    is_run = true;
    thread_future = std::async(std::launch::async,
                               [this] { return this->run(); });
    RegisterAll();
    EXIT_FUNCTION;
}

void zmq_server::Stop() {
    ENTER_FUNCTION;
    is_run = false;
    thread_future.wait();
    EXIT_FUNCTION;
}

void zmq_server::run() {
    ENTER_FUNCTION;
    std::cout << "run" << std::endl;
    while (is_run) {
        std::vector<zmq::message_t> msgs;
        auto ret = zmq::recv_multipart(socket, std::back_inserter(msgs), recv_flags::none);
        if (!ret.has_value()) continue;
        try {
            if (msgs.size() != 2) {
                ctp_app::abort("msg error,get the msgs size:{}", msgs.size());
            }
            string msg_type = msgs.begin()->to_string();
            string body = msgs[1].to_string();
            std::istringstream ss(body);
            auto in_put = nlohmann::json::from_msgpack(ss);
            if (in_put.empty()) {
                ctp_app::abort("parase msg error");
            }
            auto it = register_func_map.find(msg_type);
            if (it == register_func_map.end()) {
                ctp_app::abort("Don't find the handler function for msg_type:{}", msg_type);
            }
            nlohmann::json respond;
            auto args = in_put["args"];
            if (args.empty()) {
                it->second(respond, respond);
            } else {
                it->second(in_put["args"].at(0), respond);
            }
            nlohmann::json out_json;
            out_json["status"] = "ok";
            out_json["data"] = respond;
            SendJsonMsg(out_json);
        }
        catch (ctp_app::CtpError &e) {
            SPDLOG_ERROR("cat CtpError err_msg:{}", e.what());
            ReplyErrMsg(e.what());
        }
        catch (std::exception &e) {
            SPDLOG_ERROR("cat exception err_msg:{}", e.what());
            ReplyErrMsg(e.what());
        }
//        }
    }
    EXIT_FUNCTION;
}


