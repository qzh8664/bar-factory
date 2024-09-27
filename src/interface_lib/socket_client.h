//
// Created by admin、 on 2023/4/21.
//

#ifndef SIM_TRADER_SERVER_SOCKET_CLIENT_H
#define SIM_TRADER_SERVER_SOCKET_CLIENT_H

#include "muduo/base/Logging.h"
#include "muduo/base/Mutex.h"
#include "muduo/net/EventLoopThread.h"
#include "muduo/net/TcpClient.h"

#include <iostream>
#include <stdio.h>
#include <unistd.h>
#include <sstream>
#include "nlohmann/json.hpp"
#include "code_common.h"
#include "muduo_adaptor/msg_header.h"

class socket_client : muduo::noncopyable {
public:
    typedef std::function<void(const muduo::string &message)> StringMessageCallback;

    socket_client(StringMessageCallback call_back, muduo::net::EventLoop *loop,
                  const muduo::net::InetAddress &serverAddr);

    inline void connect() {
        client_.connect();
    }

    inline void disconnect() {
        client_.disconnect();
    }


    void onMessage(const muduo::net::TcpConnectionPtr &conn,
                   muduo::net::Buffer *buf, muduo::Timestamp receiveTime);

    inline void write(const muduo::StringPiece &message) {
        muduo::MutexLockGuard lock(mutex_);
        if (connection_) {
            send(get_pointer(connection_), message);
        }
    }

private:
    void send(muduo::net::TcpConnection *conn,
              const muduo::StringPiece &message);

    inline void onConnection(const muduo::net::TcpConnectionPtr &conn) {
        SPDLOG_INFO("{}->{} is {}", conn->localAddress().toIpPort(),
                    conn->peerAddress().toIpPort(), (conn->connected() ? "UP" : "DOWN"));
        nlohmann::json respond;
        respond["data"] = "ok";
        respond["status"] = "ok";
        if (conn->connected()) {
            respond["msg_type"] = "CONNECT";
            connection_ = conn;
        } else {
            connection_.reset();
            respond["msg_type"] = "DIS_CONNECT";
        }
        _cb(respond.dump());
    }

    muduo::net::TcpClient client_;
    StringMessageCallback _cb;
    muduo::MutexLock mutex_;
    const static size_t kHeaderLen = sizeof(NtPkgHead);
    muduo::net::TcpConnectionPtr connection_ GUARDED_BY(mutex_);
};


#endif //SIM_TRADER_SERVER_SOCKET_CLIENT_H
