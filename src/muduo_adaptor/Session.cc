#include <sstream>
#include <nlohmann/json.hpp>
#include <common/ctp_error.h>
#include <common/common_header.h>
#include "Session.h"
#include "MudServer.h"
#include "msg_header.h"
#include <climits>
#include "trade_context.h"

#ifdef HAVE_TCMALLOC
#include <gperftools/malloc_extension.h>
#endif

using namespace muduo;
using namespace muduo::net;

void Session::onMessage(const muduo::net::TcpConnectionPtr &conn,
                        muduo::net::Buffer *buf,
                        muduo::Timestamp receiveTime) {
//    string request_buf = std::string(buf->peek(), buf->readableBytes());
///测试,过滤头部
    while (buf->readableBytes() >= kHeaderLen) {
        const void *data = buf->peek();
        const auto *msg_header = static_cast<const NtPkgHead *>(data); // SIGBUS
        /* const int32_t len = muduo::net::sockets::networkToHost32(msg_header->wLen);*/
        const int32_t len = msg_header->wLen;
        if (len > USHRT_MAX || len < 0 /*|| msg_header->bStartFlag != 0xFF*/) {
            SPDLOG_INFO("Invalid length:{} shutdown", len);
            conn->shutdown();
            break;
        } else if (buf->readableBytes() >= len + kHeaderLen) {
            buf->retrieve(kHeaderLen);
            muduo::string message(buf->peek(), len);
            processRequest(message);
            buf->retrieve(len);
        } else {
            break;
        }
    }
}

void Session::array_date_package_send(const nlohmann::json &respond, const string &msg_type) {
    nlohmann::json out_json, data;
    if (respond.is_null()) {
        out_json["total"] = 0;
        out_json["status"] = "ok";
        out_json["is_last"] = true;
        out_json["msg_type"] = msg_type;
        out_json["is_last"] = true;
        out_json["data"] = data;
        ReplyJsonMsg(out_json);
        return;
    }
    if (!respond.is_array()) return;
    int count = 0;
    int package_num = respond.size() / max_package_size + 1;
    out_json["total"] = package_num;
    out_json["status"] = "ok";
    out_json["is_last"] = false;
    out_json["msg_type"] = msg_type;
    for (auto &recode:respond) {
        count++;
        data.push_back(recode);
        if (data.size() >= max_package_size) {
            out_json["data"] = data;
            if (count == respond.size()) {
                out_json["is_last"] = true;
            }
            ReplyJsonMsg(out_json);
            data.clear();
        }
    }
    out_json["is_last"] = true;
    out_json["data"] = data;
    ReplyJsonMsg(out_json);
}

bool Session::processRequest(const string &request_buf) {
    string msg_type;
    nlohmann::json in_put_date;
    try {

//        std::istringstream ss(request_buf);
//        auto in_put = nlohmann::json::from_msgpack(ss);
//        nlohmann::json in_put;
//        in_put.pa
        SPDLOG_INFO("get msg:{}", request_buf);
        auto in_put = nlohmann::json::parse(request_buf);
        if (in_put.empty()) {
            CTP_ABORT("包解析错误");
        }
//        SPDLOG_INFO("get msg:{}", in_put.dump());
        if (!in_put.contains("msg_type")) {
            CTP_ABORT("包体中未找到消息类型");
        }
        msg_type = in_put["msg_type"].get<std::string>();
        if (msg_type == "logon") {
            if (in_put.contains("account_id")) {
                m_account_id = in_put["account_id"].get<std::string>();
                owner_->register_account_conn_cache(m_account_id, conn_);
            } else {
                CTP_ABORT("登录消息错误", msg_type);
            }
        } else if (msg_type == "logout") {
            nlohmann::json j;
            nlohmann::json pub_msg;
            pub_msg["msg_type"] = msg_type;
            pub_msg["account_id"] = m_account_id;
            j["account_id"] = m_account_id;
            pub_msg["data"] = j;
            SendRawMsg(pub_msg.dump());
            owner_->un_register_account_conn_cache(conn_);
        }
        if (msg_type != "add_account") {
//            auto account_id = in_put["account_id"].get<std::string>();
//            if (account_id != m_account_id) {
//                CTP_ABORT("操作用户错误");
//            }
        }
        nlohmann::json respond;
        in_put_date = in_put["data"];
        if (msg_type == "subscriber") {
            subscriber(in_put["data"]);
        } else if (msg_type == "un_subscriber") {
            un_subscriber(in_put["data"]);
        } else {
            auto &func = owner_->get_call_func(msg_type);
            if (!in_put.contains("data")) {
                func(in_put, respond);
            } else {
                func(in_put["data"], respond);
            }
        }
        ///成交和报价可能超限,做分包处理
        if (msg_type == "query_trade"
            || msg_type == "query_order"
            || msg_type == "query_condition_order"
            || msg_type == "query_market_date"
            || msg_type == "query_instrument_margin"
            || msg_type == "query_margin_commission"
            || msg_type == "query_position") {
            array_date_package_send(respond, msg_type);
        } else {
            nlohmann::json out_json;
            out_json["status"] = "ok";
            out_json["msg_type"] = msg_type;
            out_json["data"] = respond;
            ReplyJsonMsg(out_json);
        }
    }
    catch (ctp_app::CtpError &e) {
        SPDLOG_ERROR("catch CtpError err_msg:{}", e.what());
        ReplyJErrMsg(msg_type, e.what(), in_put_date);

    }
    catch (std::exception &e) {
        nlohmann::json out_json;
        SPDLOG_ERROR("catch exception err_msg:{} request_buf:{}", e.what(), request_buf);
        ReplyJErrMsg(msg_type, e.what(), out_json);
    }
    catch (...) {
        SPDLOG_ERROR("未知错误");
        ReplyJErrMsg(msg_type, "un know reason", nlohmann::json());
    }
    return true;
}

void Session::SendRawMsg(const string &msg) {
    ENTER_FUNCTION;
    send(StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
    EXIT_FUNCTION;
}

void Session::send(const muduo::StringPiece &message) {
    muduo::net::Buffer buf;
    m_common_msg_header.wLen = static_cast<int32_t>(message.size());
    buf.append(&m_common_msg_header, sizeof m_common_msg_header);
    buf.append(message.data(), message.size());
/*    int32_t be32 = muduo::net::sockets::hostToNetwork32(len);*/
/*    buf.prepend(&m_common_msg_header, sizeof m_common_msg_header);*/
    conn_->send(&buf);
}

void Session::ReplyJsonMsg(const nlohmann::json &respond_msg) {
    ENTER_FUNCTION;
//    auto msg = nlohmann::json::to_msgpack(respond_msg);
    auto msg = respond_msg.dump();
    send(StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
//    conn_->send(&msg.front(), msg.size());
    EXIT_FUNCTION;
}

void Session::ReplyJErrMsg(const string &msg_type, const string &err_msg,
                           const nlohmann::json &data) {
    ENTER_FUNCTION;
    nlohmann::json out_json;
    if (msg_type == "insert_order") {
        out_json["msg_type"] = "on_err_order_insert";
    } else {
        out_json["msg_type"] = msg_type;
    }
    out_json["status"] = "err";
    out_json["reason"] = err_msg;
    out_json["data"] = data;
    ReplyJsonMsg(out_json);
    EXIT_FUNCTION;
}

bool Session::is_subscriber(const string &code) {
    std::lock_guard<std::mutex> lock(m_session_lock);
    return subscriber_code_set.count(code) >= 1;
}

void Session::subscriber(const nlohmann::json &data) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(m_session_lock);
    if (!data.is_array()) return;
    for (auto &code_item :data) {
        if (!code_item.is_string()) continue;
        auto code = code_item.get<string>();
        if (!trade_context::GetInstance().is_code_exist(code)) continue;
        subscriber_code_set.insert(code);
    }
    EXIT_FUNCTION;
}

void Session::un_subscriber(const nlohmann::json &data) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(m_session_lock);
    if (!data.is_array()) return;
    for (auto &code_item :data) {
        if (!code_item.is_string()) continue;
        auto code = code_item.get<string>();
        subscriber_code_set.erase(code);
    }
    EXIT_FUNCTION;
}