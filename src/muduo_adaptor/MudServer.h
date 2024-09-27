//
// Created by admin、 on 2023/2/21.
//

#ifndef SIM_TRADER_SERVER_MUDSERVER_H
#define SIM_TRADER_SERVER_MUDSERVER_H

#include "Session.h"

#include "muduo/base/Mutex.h"
#include "muduo/net/TcpServer.h"

#include <array>
#include <unordered_map>
#include <unordered_set>
#include "common_header.h"
#include "nlohmann/json.hpp"

class MudServer {
public:
    using CALL_BACK_FUNC = std::function<void(const nlohmann::json &request, nlohmann::json &respond)>;

    MudServer(muduo::net::EventLoop *loop, uint16_t);

    static inline MudServer &GetInstance(muduo::net::EventLoop *loop = nullptr, uint16_t tcp_port = 0) {
        static std::once_flag s_flag;
        std::call_once(s_flag, [&]() {
            instance_ = std::make_shared<MudServer>(loop, tcp_port);
        });
        return *instance_;
    };

    ~MudServer();

    void setThreadNum(int threads) { server_.setThreadNum(threads); }

    void start();

    void stop();

    void publish(const string &account_id,const string & msg_type,const nlohmann::json &msg);

    void register_account_conn_cache(const string &account_id, const muduo::net::TcpConnectionPtr &conn);

    void un_register_account_conn_cache(const muduo::net::TcpConnectionPtr &conn);

    inline void RegisterFunc(const string &func_name, CALL_BACK_FUNC func) {
        register_func_map[func_name] = std::move(func);
    }

    void RegisterAll();

    CALL_BACK_FUNC &get_call_func(const string &func_name);

private:
    void onConnection(const muduo::net::TcpConnectionPtr &conn);

    muduo::net::EventLoop *loop_;  // not own
    mutable muduo::MutexLock mutex_;
    std::unordered_map<string, SessionPtr> sessions_ GUARDED_BY(mutex_);
    mutable muduo::MutexLock m_account_mutex;
    std::unordered_map<string, std::unordered_map<string, SessionPtr>> m_account_conn_cache;
    const static int kShards = 4096;
    // NOT guarded by mutex_, but here because server_ has to destructs before
    // sessions_
    muduo::net::TcpServer server_;
    std::unordered_map<string, CALL_BACK_FUNC> register_func_map;
    static std::shared_ptr<MudServer> instance_;
};


#endif //SIM_TRADER_SERVER_MUDSERVER_H
