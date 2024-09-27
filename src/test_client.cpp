//
// Created by admin、 on 2023/2/21.
//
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

using namespace muduo;
using namespace muduo::net;

class LengthHeaderCodec : muduo::noncopyable {
public:
    typedef std::function<void(const muduo::net::TcpConnectionPtr &,
                               const muduo::string &message,
                               muduo::Timestamp)> StringMessageCallback;

    explicit LengthHeaderCodec(const string &account_id, const StringMessageCallback &cb)
            : messageCallback_(cb), m_account_id(account_id) {
    }

    void onMessage(const muduo::net::TcpConnectionPtr &conn,
                   muduo::net::Buffer *buf, muduo::Timestamp receiveTime) {
        while (buf->readableBytes() >= kHeaderLen) // kHeaderLen == 4	小于四字节不构成一条消息
        {
            // FIXME: use Buffer::peekInt32()
            const void *data = buf->peek();//获取可读缓冲区首地址
            const auto *be32 = static_cast<const NtPkgHead *>(data); // SIGBUS
            const int32_t len = be32->wLen;//网络字节序转为32位
            if (len < 0) {
                conn->shutdown();  // FIXME: disable reading
                break;
            } else if (buf->readableBytes() >= len + kHeaderLen) {
                buf->retrieve(kHeaderLen);    //获取包头
                muduo::string message(buf->peek(), len);//获取包体,根据len的长度获取
                onMessage_1(conn, message, receiveTime);    //把消息发送给每一个客端
                buf->retrieve(len);    //移动可读缓冲首地址
            } else {
                break;
            }
        }
    }

    static int get_rand(int x) {
        int index = 1 + (int) (x * float(rand()) / (RAND_MAX));
        return index;
    }

    void on_pos_info(const muduo::net::TcpConnectionPtr &conn, const nlohmann::json &data) {
        nlohmann::json order_msg, send_j;
        order_msg["PriceType"] = "market_price";
        order_msg["OffSet"] = "CLOSE";
        auto freeze_volume = data["freeze_volume"].get<int>();
        auto volume = data["volume"].get<int>();;
        auto account_id = data["account_id"].get<string>();
        auto direction = data["direction"].get<string>();
        auto code = data["code"].get<string>();
        auto order_direct = direction == "BUY" ? "SELL" : "BUY";
        if (volume - freeze_volume <= 0) {
            return;
        }
        order_msg["account_id"] = account_id;
        order_msg["Code"] = code;
        order_msg["Direct"] = order_direct;
        order_msg["Volume"] = get_rand(volume - freeze_volume);
        send_j["msg_type"] = "insert_order";
        send_j["account_id"] = account_id;
        send_j["data"] = order_msg;
        auto msg = nlohmann::json::to_msgpack(send_j);
        auto string_msg = StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size());
        send(get_pointer(conn), string_msg);
    }

    double get_fit_price(const nlohmann::json &tick_info,
                         const string &code, const string &direction) {
        auto price_tick = get_code_price_tick(code);
        if (direction == "SELL") {
            return tick_info["BidPrice1"].get<double>() + 2 * price_tick;
        } else {
            return tick_info["AskPrice1"].get<double>() - 2 * price_tick;
        }
    }

    void on_tick(const muduo::net::TcpConnectionPtr &conn, const nlohmann::json &data) {
        nlohmann::json order_msg, send_j;
        auto UpdateTime = data["UpdateTime"].get<string>();
        auto second = UpdateTime.substr(6, 2);
        if (second != "00" and second != "30") {
            return;
        }
        auto code = data["InstrumentID"].get<string>();
        order_msg["PriceType"] = "limit_price";
        order_msg["OffSet"] = "OPEN";
        order_msg["Volume"] = 5;
        order_msg["account_id"] = m_account_id;
        order_msg["Code"] = code;
        for (auto &direct:vector<string>({"BUY", "SELL"})) {
            order_msg["Direct"] = direct;
            order_msg["Price"] = get_fit_price(data, code, direct);
            send_j["msg_type"] = "insert_order";
            send_j["account_id"] = m_account_id;
            send_j["data"] = order_msg;
            auto msg = nlohmann::json::to_msgpack(send_j);
            auto string_msg = StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size());
            send(get_pointer(conn), string_msg);
        }
    }

    void onMessage_1(const muduo::net::TcpConnectionPtr &conn,
                     const muduo::string &request_buf,
                     muduo::Timestamp receiveTime) {
        std::istringstream ss(request_buf);
        try {
            auto in_put = nlohmann::json::from_msgpack(ss);
            if (in_put.empty()) {
                LOG_INFO << "包解析错误";
            }

            auto msg_type = in_put["msg_type"];
            if (msg_type == "position_info") {
/*                on_pos_info(conn, in_put["data"]);
                LOG_INFO << "get msg:" << in_put.dump();*/
            } else if (msg_type == "tick") {
                LOG_INFO << in_put["data"].dump();
                //on_tick(conn, in_put["data"]);
            } else if (msg_type == "account_info") {
                LOG_INFO << "get msg:" << in_put.dump();
            }
        }
        catch (...) {
            LOG_INFO << "catch exception";
        }
    }

    // FIXME: TcpConnectionPtr
    void send(muduo::net::TcpConnection *conn,
              const muduo::StringPiece &message) {
        muduo::net::Buffer buf;
        NtPkgHead head;
        head.bStartFlag = 0xFF;
        head.wLen = static_cast<int32_t>(message.size());
        buf.append(&head, sizeof head);
        buf.append(message.data(), message.size());
/*        head.wLen = static_cast<int32_t>(message.size());
        buf.prepend(&head, sizeof head);*/
        conn->send(&buf);
    }

private:
    StringMessageCallback messageCallback_;
    string m_account_id = "10001";
    const static size_t kHeaderLen = sizeof(NtPkgHead);
};

class ChatClient : noncopyable {
public:
    ChatClient(const string &account_id, EventLoop *loop, const InetAddress &serverAddr)
            : client_(loop, serverAddr, "ChatClient"), m_account_id(account_id),
              codec_(account_id, std::bind(&ChatClient::onStringMessage, this, _1, _2, _3)) {
        client_.setConnectionCallback(
                std::bind(&ChatClient::onConnection, this, _1));
        client_.setMessageCallback(
                std::bind(&LengthHeaderCodec::onMessage, &codec_, _1, _2, _3));
        client_.enableRetry();
    }

    void connect() {
        client_.connect();
    }

    void disconnect() {
        client_.disconnect();
    }

    void write(const StringPiece &message) {
        MutexLockGuard lock(mutex_);
        if (connection_) {
            codec_.send(get_pointer(connection_), message);
        }
    }

/*    void write(const std::vector<uint8_t> &msg) {
        MutexLockGuard lock(mutex_);
        if (connection_) {
            codec_.send(&msg.front(), msg.size());
        }
    }*/
    string m_account_id;
private:
    void onConnection(const TcpConnectionPtr &conn) {
        LOG_INFO << conn->localAddress().toIpPort() << " -> "
                 << conn->peerAddress().toIpPort() << " is "
                 << (conn->connected() ? "UP" : "DOWN");

        MutexLockGuard lock(mutex_);
        if (conn->connected()) {
            connection_ = conn;
        } else {
            connection_.reset();
        }
    }

    void onStringMessage(const TcpConnectionPtr &,
                         const string &message,
                         Timestamp) {
        printf("<<< %s\n", message.c_str());
    }

    TcpClient client_;
    LengthHeaderCodec codec_;
    MutexLock mutex_;
    TcpConnectionPtr connection_ GUARDED_BY(mutex_);
};

void send_query_trade(std::shared_ptr<ChatClient> &client) {
    nlohmann::json j, data;
    j["msg_type"] = "query_trade";
    data["account_id"] = "10001";
    j["data"] = data;
    j["account_id"] = "10001";
    j["account_id"] = client->m_account_id;
    j["data"]["account_id"] = client->m_account_id;
    auto msg = nlohmann::json::to_msgpack(j);
    client->write(StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
};

void send_logon(std::shared_ptr<ChatClient> &client) {
    nlohmann::json j, data;
    j["msg_type"] = "logon";
    data["account_id"] = "10001";
    j["data"] = data;
    j["account_id"] = "10001";
    j["account_id"] = client->m_account_id;
    j["data"]["account_id"] = client->m_account_id;
    auto msg = nlohmann::json::to_msgpack(j);
    client->write(StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
};

void send_subscriber(std::shared_ptr<ChatClient> &client) {
    nlohmann::json j, data;
    j["msg_type"] = "subscriber";
    data.push_back("rb2305");
    data.push_back("rb2305222");
    data.push_back("i2305");
    j["data"] = data;
    j["account_id"] = "10001";
    j["account_id"] = client->m_account_id;
    auto msg = nlohmann::json::to_msgpack(j);
    client->write(StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
};

int main(int argc, char *argv[]) {
    const int max_user_count = 5;
    const int max_re_connect = 30;
    bool exit_flag = false;
    if (argc > 1) {
        uint16_t port = static_cast<uint16_t>(atoi(argv[1]));
        InetAddress serverAddr("127.0.0.1", port);
        std::array<std::shared_ptr<EventLoopThread>, max_user_count> loop_list;
        std::array<std::shared_ptr<ChatClient>, max_user_count> client_list;
        for (int i = 1; i <= max_user_count; i++) {
            auto account_id = fmt::format("{}", 10000 + i);
            auto loopThread = std::make_shared<EventLoopThread>();
            auto account = std::make_shared<ChatClient>
                    (account_id, loopThread->startLoop(), serverAddr);
            account->connect();
            loop_list[i - 1] = loopThread;
            client_list[i - 1] = account;
        }
        for (int i = 0; i < max_user_count; i++) {
            send_logon(client_list[i]);
            send_subscriber(client_list[i]);
            send_query_trade(client_list[i]);
        }
        std::string line;
        while (!exit_flag) {
            CurrentThread::sleepUsec(2000 * 1000);
            /*srand((unsigned) time(0));
            auto re_connect = max_re_connect;
            list<int> re_connect_list;
            while (re_connect-- >= 0) {
                auto index = LengthHeaderCodec::get_rand(max_user_count);
                auto &client = client_list[index];
                client->disconnect();
                std::cout << "get index:" << index<< std::endl;
                re_connect_list.push_back(index);
            }
            CurrentThread::sleepUsec(2000 * 1000);
            for (auto index:re_connect_list) {
                auto &client = client_list[index];
                std::cout << "get index:" << index<< std::endl;
                client->connect();
            }
            CurrentThread::sleepUsec(1000 * 1000);
            for (auto index:re_connect_list) {
                auto &client = client_list[index];
                send_logon(client);
            }*/
        }
        for (auto &it :client_list) {
            it->disconnect();
        }
        CurrentThread::sleepUsec(1000 * 1000);  // wait for disconnect, see ace/logging/client.cc
    } else {
        printf("Usage: %s  port\n", argv[0]);
    }
}