//
// Created by admin、 on 2022/12/21.
//

#ifndef JSQPY_MYSQLCONNECTPOOL_H
#define JSQPY_MYSQLCONNECTPOOL_H

#include <utility>
#include "mysql++/mysql++.h"

class MysqlConnectPool : public mysqlpp::ConnectionPool {
public:
    MysqlConnectPool(string url, string user,
                     string password, int port, string db_name) :
            conns_in_use_(0),
            db_(std::move(db_name)),
            server_(std::move(url)),
            user_(std::move(user)),
            password_(std::move(password)),
            port_(port) {
    }

    // The destructor.  We _must_ call ConnectionPool::clear() here,
    // because our superclass can't do it for us.
    ~MysqlConnectPool() override {
        clear();
    }

    // Do a simple form of in-use connection limiting: wait to return
    // a connection until there are a reasonably low number in use
    // already.  Can't do this in create() because we're interested in
    // connections actually in use, not those created.  Also note that
    // we keep our own count; ConnectionPool::size() isn't the same!
    mysqlpp::Connection *grab() override {
        while (conns_in_use_ > 8) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        ++conns_in_use_;
        return mysqlpp::ConnectionPool::grab();
    }

    // Other half of in-use conn count limit
    void release(const mysqlpp::Connection *pc) override {
        mysqlpp::ConnectionPool::release(pc);
        --conns_in_use_;
    }

protected:
    // Superclass overrides
    mysqlpp::Connection *create() override {
        return new mysqlpp::Connection(
                db_.empty() ? 0 : db_.c_str(),
                server_.empty() ? 0 : server_.c_str(),
                user_.empty() ? 0 : user_.c_str(),
                password_.empty() ? "" : password_.c_str(),
                port_);
    }

    void destroy(mysqlpp::Connection *cp) override {
        delete cp;
    }

    unsigned int max_idle_time() override {
        // Set our idle time at an example-friendly 3 seconds.  A real
        // pool would return some fraction of the server's connection
        // idle timeout instead.
        return 3;
    }

private:
    // Number of connections currently in use
    unsigned int conns_in_use_;

    // Our connection parameters
    std::string db_, server_, user_, password_;
    int port_;
};

#endif //JSQPY_MYSQLCONNECTPOOL_H
