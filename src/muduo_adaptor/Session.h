#ifndef MUDUO_EXAMPLES_MEMCACHED_SERVER_SESSION_H
#define MUDUO_EXAMPLES_MEMCACHED_SERVER_SESSION_H


#include <utility>

#include "muduo/base/Logging.h"
#include "muduo/net/TcpConnection.h"
#include "nlohmann/json.hpp"
#include "msg_header.h"
#include <unordered_set>

using muduo::string;

class MudServer;

class cmd_map {
public:
    inline void register_map(unsigned short cmd, const string &msg_type) {
        m_msg_type_to_cmd.emplace(msg_type, cmd);
        m_cmd_to_msg_type.emplace(cmd, msg_type);
    };

    inline string cmd_to_msg_type(unsigned short cmd) {
        auto it = m_cmd_to_msg_type.find(cmd);
        if (it != m_cmd_to_msg_type.end()) {
            return it->second;
        }
        return "";
    };

    inline unsigned short msg_type_to_cmd(const string &msg_type) {
        auto it = m_msg_type_to_cmd.find(msg_type);
        if (it != m_msg_type_to_cmd.end()) {
            return it->second;
        }
        return 0;
    };

private:
    unordered_map<string, unsigned short> m_msg_type_to_cmd;
    unordered_map<unsigned short, string> m_cmd_to_msg_type;
};

class Session : public std::enable_shared_from_this<Session>,
                muduo::noncopyable {
public:
    Session(MudServer *owner, muduo::net::TcpConnectionPtr conn)
            : owner_(owner),
              conn_(std::move(conn)),
              requestsProcessed_(0) {

        conn_->setMessageCallback(std::bind(&Session::onMessage, this,
                                            std::placeholders::_1,
                                            std::placeholders::_2,
                                            std::placeholders::_3));
        m_common_msg_header.bStartFlag = 0xFF;
        m_common_msg_header.bVer = '1';
        m_common_msg_header.bFrag = 0;
        m_common_msg_header.wSeq = 1;
    }

    ~Session() {
        LOG_INFO << "requests processed: " << requestsProcessed_
                 << " input buffer size: " << conn_->inputBuffer()->internalCapacity()
                 << " output buffer size: " << conn_->outputBuffer()->internalCapacity();
    }

    inline std::string get_conn_name() {
        return conn_->name();
    }

    inline std::string get_account_id() {
        return m_account_id;
    }

    void SendRawMsg(const string &msg);

    void send(const muduo::StringPiece &message);

    void ReplyJsonMsg(const nlohmann::json &respond_msg);

    void ReplyJErrMsg(const string& msg_type,const string &err_msg,const nlohmann::json &data);

    ///行情接口
    bool is_subscriber(const string &code);

    void subscriber(const nlohmann::json &data);

    void un_subscriber(const nlohmann::json &data);

private:

    void onMessage(const muduo::net::TcpConnectionPtr &conn,
                   muduo::net::Buffer *buf,
                   muduo::Timestamp);

    // returns true if finished a request
    bool processRequest(const string &request_buf);

    void array_date_package_send(const nlohmann::json &data, const string &);

    MudServer *owner_;
    muduo::net::TcpConnectionPtr conn_;
    string m_account_id;
    size_t requestsProcessed_;
    const static size_t kHeaderLen = sizeof(NtPkgHead);
    NtPkgHead m_common_msg_header = {};
    std::unordered_set<string> subscriber_code_set;
    const static size_t max_package_size = 20;
    std::mutex m_session_lock;
};

typedef std::shared_ptr<Session> SessionPtr;

#endif  // MUDUO_EXAMPLES_MEMCACHED_SERVER_SESSION_H
