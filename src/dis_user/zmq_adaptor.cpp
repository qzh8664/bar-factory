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
    auto msg = nlohmann::json::to_msgpack(respond_msg);
    out_msg.rebuild(&msg.front(), msg.size());
    socket.send(std::move(out_msg),send_flags::dontwait);
    EXIT_FUNCTION;
}

void zmq_base::SendJsonMsgWithLock(const nlohmann::json &respond_msg) {
    ENTER_FUNCTION;
    zmq::message_t out_msg;
    auto msg = nlohmann::json::to_msgpack(respond_msg);
    if(respond_msg["msg_type"] != "tick"){
        SPDLOG_INFO("pub msg:{}", respond_msg.dump());
    }
    out_msg.rebuild(&msg.front(), msg.size());
    {
        std::lock_guard<std::mutex> lock(m_lock);
        socket.send(std::move(out_msg),send_flags::dontwait);
    }
    EXIT_FUNCTION;
}

void zmq_base::SendJsonMsg(const string &message_type, const nlohmann::json &respond_msg) {
    ENTER_FUNCTION;
    if (message_type != "on_tick" && message_type.substr(0, 5) != "on_db")
        SPDLOG_INFO("pub message_type:{} msg:{}", message_type, respond_msg.dump());
    vector<zmq::message_t> out_msg_array(2);
    out_msg_array[0].rebuild(message_type.c_str(), message_type.size());
    auto msg = nlohmann::json::to_msgpack(respond_msg);
    out_msg_array[1].rebuild(&msg.front(), msg.size());
    {
        std::lock_guard<std::mutex> lock(m_lock);
        zmq::send_multipart(socket, out_msg_array);
    }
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
/*    std::mem_fun(&func_enter::echo);*/
    RegisterFunc("echo", zmq_func::echo);

    ///报价相关
    RegisterFunc("insert_match_smart_order", zmq_func::insert_match_smart_order);
    RegisterFunc("insert_order", zmq_func::insert_order);
    RegisterFunc("cancel_order", zmq_func::cancel_order);
    ///权益相关
    RegisterFunc("add_account", zmq_func::add_account);
    RegisterFunc("account_load", zmq_func::account_load);
    RegisterFunc("add_strategy_fund", zmq_func::add_strategy_fund);
    ///查询
    RegisterFunc("query_account", zmq_func::query_account);
    RegisterFunc("query_position", zmq_func::query_position);
    RegisterFunc("query_trade", zmq_func::query_trade);
    RegisterFunc("query_order", zmq_func::query_order);
}

void zmq_server::Start() {
    ENTER_FUNCTION;
    is_run = true;
    thread_future = std::async(std::launch::async,
                               [this] { return this->run(); });
    RegisterAll();
/*    func_enter::Init();*/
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
        /*     std::vector<zmq::message_t> msgs;
             zmq::message_t msg;
             auto result = zmq::recv_multipart(socket, std::back_inserter(msgs));*/
        zmq::message_t msg;
        try {
            socket.recv(msg);
            string date = msg.to_string();
            SPDLOG_INFO("msg:size:{} {} ",date,date.size());
            std::istringstream ss(date);
            auto in_put = nlohmann::json::from_msgpack(ss);
            if (in_put.empty()) {
                CTP_ABORT("包解析错误");
            }
            SPDLOG_INFO("get msg:{}", in_put.dump());
            if (!in_put.contains("msg_type")) {
                CTP_ABORT("包体中未找到消息类型");
            }
            auto msg_type = in_put["msg_type"].get<std::string>();
            auto it = register_func_map.find(msg_type);
            if (it == register_func_map.end()) {
                CTP_ABORT("消息类型错误 for msg_type:{}", msg_type);
            }
            nlohmann::json respond;
            if (!in_put.contains("data")) {
                it->second(in_put, respond);
            } else {
                it->second(in_put["data"], respond);
            }
            nlohmann::json out_json;
            out_json["status"] = "ok";
            out_json["data"] = respond;
            SendJsonMsg(out_json);
        }
        catch (ctp_app::CtpError &e) {
            SPDLOG_ERROR("catch CtpError err_msg:{}", e.what());
            ReplyErrMsg(e.what());
        }
        catch (std::exception &e) {
            SPDLOG_ERROR("catch exception err_msg:{}", e.what());
            ReplyErrMsg(e.what());
        }
        catch (...) {
            SPDLOG_ERROR("未知错误");
            ReplyErrMsg("未知错误");
        }
//        }
    }
    EXIT_FUNCTION;
}

