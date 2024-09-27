#include <zmq_conn/zmq_enter.h>
#include "MudServer.h"
#include "muduo/base/Atomic.h"
#include "muduo/base/Logging.h"
#include "muduo/net/EventLoop.h"
#include <ctp_error.h>

using namespace muduo;
using namespace muduo::net;

std::shared_ptr<MudServer> MudServer::instance_;

MudServer::MudServer(muduo::net::EventLoop *loop, uint16_t tcp_port)
        : loop_(loop),
          server_(loop, InetAddress(tcp_port), "sim_trader_server") {
//    server_.setConnectionCallback([this](auto &&PH1) { onConnection(PH1); });
    server_.setConnectionCallback(std::bind(&MudServer::onConnection, this, std::placeholders::_1));
}

MudServer::~MudServer() = default;

void MudServer::start() {
    MudServer::RegisterAll();
    sessions_.reserve(MAX_USER_COUNT);
    m_account_conn_cache.reserve(MAX_USER_COUNT);
    server_.start();
}

void MudServer::stop() {
    loop_->runAfter(3.0, [this] { loop_->quit(); });
}

MudServer::CALL_BACK_FUNC &MudServer::get_call_func(const string &func_name) {
    auto it = register_func_map.find(func_name);
    if (it == register_func_map.end()) {
        CTP_ABORT("消息类型错误 for msg_type:{}", func_name);
    }
    return it->second;
}

void MudServer::RegisterAll() {
/*    std::mem_fun(&func_enter::echo);*/
    RegisterFunc("echo", zmq_func::echo);

    ///报价相关
    RegisterFunc("insert_match_smart_order", zmq_func::insert_match_smart_order);
    RegisterFunc("insert_order", zmq_func::insert_order);
    RegisterFunc("cancel_order", zmq_func::cancel_order);
    RegisterFunc("modify_order", zmq_func::modify_order);
    ///条件单
    RegisterFunc("req_condition_order", zmq_func::req_condition_order);
    RegisterFunc("cancel_condition_order", zmq_func::cancel_condition_order);
    RegisterFunc("query_condition_order", zmq_func::query_condition_order);
    RegisterFunc("modify_condition_order", zmq_func::modify_condition_order);
    ///权益相关
    RegisterFunc("add_account", zmq_func::add_account);
    RegisterFunc("account_load", zmq_func::account_load);
    ///查询
    RegisterFunc("query_account", zmq_func::query_account);
    RegisterFunc("query_position", zmq_func::query_position);
    RegisterFunc("query_position_detail", zmq_func::query_position);
    RegisterFunc("query_trade", zmq_func::query_trade);
    RegisterFunc("query_order", zmq_func::query_order);

    RegisterFunc("logon", zmq_func::logon);
    RegisterFunc("test_tick", zmq_func::test_tick);
    RegisterFunc("settle_info_confirm", zmq_func::settle_info_confirm);
    RegisterFunc("authenticate", zmq_func::authenticate);

    RegisterFunc("query_market_date", zmq_func::query_market_date);
    RegisterFunc("query_instrument_margin", zmq_func::query_instrument_margin);
    RegisterFunc("query_margin_commission", zmq_func::query_margin_commission);
}

void MudServer::publish(const string &account_id, const string &msg_type, const nlohmann::json &msg) {
    ENTER_FUNCTION;
    MutexLockGuard lock(m_account_mutex);
    nlohmann::json pub_msg;
    pub_msg["status"] = "ok";
    pub_msg["msg_type"] = msg_type;
    pub_msg["account_id"] = account_id;
    pub_msg["data"] = msg;
//    auto raw_msg = nlohmann::json::to_msgpack(pub_msg);
    auto raw_msg = pub_msg.dump();
    if (account_id == ALL_USER) {
        for (auto &account_item :m_account_conn_cache) {
            for (auto &account_conn :account_item.second) {
                account_conn.second->SendRawMsg(raw_msg);
            }
        }
    } else if (account_id == SUBSCRIBER_PUB) {
        auto code = msg["InstrumentID"].get<string>();
        for (auto &account_item :m_account_conn_cache) {
            for (auto &account_conn :account_item.second) {
                if (account_conn.second->is_subscriber(code)) {
                    account_conn.second->SendRawMsg(raw_msg);
                }
            }
        }
    } else {
        auto account_it = m_account_conn_cache.find(account_id);
        if (account_it != m_account_conn_cache.end()) {
            for (auto &it:account_it->second) {
                it.second->SendRawMsg(raw_msg);
            }
        }
    }
    EXIT_FUNCTION;
}

void MudServer::register_account_conn_cache(const string &account_id, const muduo::net::TcpConnectionPtr &conn) {
    MutexLockGuard lock(m_account_mutex);
    auto session_it = sessions_.find(conn->name());
    if (session_it != sessions_.end()) {
        auto account_it = m_account_conn_cache.find(account_id);
        if (account_it == m_account_conn_cache.end()) {
            m_account_conn_cache.insert(
                    std::make_pair(account_id, std::unordered_map<string, SessionPtr>()));
            account_it = m_account_conn_cache.find(account_id);
        }
        account_it->second.insert(std::make_pair(session_it->second->get_conn_name(), session_it->second));
    }
}

void MudServer::un_register_account_conn_cache(const muduo::net::TcpConnectionPtr &conn) {
    MutexLockGuard lock(m_account_mutex);
    auto it = sessions_.find(conn->name());
    if (it == sessions_.end()) return;
    auto account_id = it->second->get_account_id();
    auto account_it = m_account_conn_cache.find(account_id);
    if (account_it != m_account_conn_cache.end()) {
        account_it->second.erase(conn->name());
        if (account_it->second.empty()) {
            m_account_conn_cache.erase(account_it);
        }
    }
}

void MudServer::onConnection(const TcpConnectionPtr &conn) {
    if (conn->connected()) {
        SessionPtr session(new Session(this, conn));
        MutexLockGuard lock(mutex_);
        assert(sessions_.find(conn->name()) == sessions_.end());
        sessions_[conn->name()] = session;
    } else {
        {
            un_register_account_conn_cache(conn);
        }
        MutexLockGuard lock(mutex_);
        auto it = sessions_.find(conn->name());
        assert(it != sessions_.end());
        sessions_.erase(conn->name());
    }
}
