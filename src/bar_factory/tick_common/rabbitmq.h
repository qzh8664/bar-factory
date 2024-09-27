//
// Created by xyd on 2024/9/19.
//

#ifndef SIM_TRADER_SERVER_RABBITMQ_H
#define SIM_TRADER_SERVER_RABBITMQ_H

#include "common_header.h"
#include <amqpcpp.h>
#include <amqpcpp/linux_tcp.h>
#include "spdlog/spdlog.h"
#include "tick_common/global_content.h"
#include "utils/Singleton.h"

class RabbitTcpHandler : public AMQP::TcpHandler {
public:
    /**
     *  Method that is called by the AMQP library when a new connection
     *  is associated with the handler. This is the first call to your handler
     *  @param  connection      The connection that is attached to the handler
     */
    virtual void onAttached(AMQP::TcpConnection *connection) override {
        // @todo
        //  add your own implementation, for example initialize things
        //  to handle the connection.
    }

    /**
     *  Method that is called by the AMQP library when the TCP connection
     *  has been established. After this method has been called, the library
     *  still has take care of setting up the optional TLS layer and of
     *  setting up the AMQP connection on top of the TCP layer., This method
     *  is always paired with a later call to onLost().
     *  @param  connection      The connection that can now be used
     */
    virtual void onConnected(AMQP::TcpConnection *connection) override {
        SPDLOG_INFO("AMQ connected successfully");
    }

    /**
     *  Method that is called by the AMQP library when the login attempt
     *  succeeded. After this the connection is ready to use.
     *  @param  connection      The connection that can now be used
     */
    virtual void onReady(AMQP::TcpConnection *connection) override {
        SPDLOG_INFO("AMQ logon connected successfully");
        on_login_success_callback();
    }

    /**
     *  Method that is called by the AMQP library when a fatal error occurs
     *  on the connection, for example because data received from RabbitMQ
     *  could not be recognized, or the underlying connection is lost. This
     *  call is normally followed by a call to onLost() (if the error occured
     *  after the TCP connection was established) and onDetached().
     *  @param  connection      The connection on which the error occured
     *  @param  message         A human readable error message
     */
    virtual void onError(AMQP::TcpConnection *connection, const char *message) override {
        SPDLOG_INFO("AMQ error message:{}", message);
        //  add your own implementation, for example by reporting the error
        //  to the user of your program and logging the error
    }

    /**
     *  Method that is called when the AMQP protocol is ended. This is the
     *  counter-part of a call to connection.close() to graceful shutdown
     *  the connection. Note that the TCP connection is at this time still
     *  active, and you will also receive calls to onLost() and onDetached()
     *  @param  connection      The connection over which the AMQP protocol ended
     */
    virtual void onClosed(AMQP::TcpConnection *connection) override {
        SPDLOG_INFO("AMQ Closed");
        //  add your own implementation (probably not necessary, but it could
        //  be useful if you want to do some something immediately after the
        //  amqp connection is over, but do not want to wait for the tcp
        //  connection to shut down
    }

    /**
     *  Method that is called when the TCP connection was closed or lost.
     *  This method is always called if there was also a call to onConnected()
     *  @param  connection      The connection that was closed and that is now unusable
     */
    virtual void onLost(AMQP::TcpConnection *connection) override {
        SPDLOG_INFO("AMQ connection lost");
        //  add your own implementation (probably not necessary)
    }

    /**
     *  Final method that is called. This signals that no further calls to your
     *  handler will be made about the connection.
     *  @param  connection      The connection that can be destructed
     */
    virtual void onDetached(AMQP::TcpConnection *connection) override {
        SPDLOG_INFO("AMQ connection detached");
        //  add your own implementation, like cleanup resources or exit the application
    }

    /**
     *  Method that is called by the AMQP-CPP library when it wants to interact
     *  with the main event loop. The AMQP-CPP library is completely non-blocking,
     *  and only make "write()" or "read()" system calls when it knows in advance
     *  that these calls will not block. To register a filedescriptor in the
     *  event loop, it calls this "monitor()" method with a filedescriptor and
     *  flags telling whether the filedescriptor should be checked for readability
     *  or writability.
     *
     *  @param  connection      The connection that wants to interact with the event loop
     *  @param  fd              The filedescriptor that should be checked
     *  @param  flags           Bitwise or of AMQP::readable and/or AMQP::writable
     */
    virtual void monitor(AMQP::TcpConnection *connection, int fd, int flags) override {
        SPDLOG_INFO("AMQ connection monitor");
        //  add your own implementation, for example by adding the file
        //  descriptor to the main application event loop (like the select() or
        //  poll() loop). When the event loop reports that the descriptor becomes
        //  readable and/or writable, it is up to you to inform the AMQP-CPP
        //  library that the filedescriptor is active by calling the
        //  connection->process(fd, flags) method.
    }

    function<void()> on_login_success_callback;
};

class RabbitMQ : public Singleton<RabbitMQ> {
public:
    RabbitMQ() {
        auto config = global_content::GetInstance().get_config();
        if (!config.contains("pub_url")) {
            return;
        }
        if (!config.contains("rabbitmq_config")) {
            return;
        }
        auto rabbit_config = config["rabbitmq_config"];
        auto host = rabbit_config["host"].get<string>();
        auto port = rabbit_config["port"].get<int>();
        auto username = rabbit_config["username"].get<string>();
        auto password = rabbit_config["password"].get<string>();
        m_exchange = rabbit_config["exchange"].get<string>();
        auto url = fmt::format("amqp://{}:{}@{}:{}", username, password, host.c_str(), port);
        AMQP::Address address(url);
        m_rabbit_handler.on_login_success_callback = [this]() {
            init_success();
        };
        connection = std::make_shared<AMQP::TcpConnection>(&m_rabbit_handler, address);
        SPDLOG_INFO("rabbitmq url:{} hostname:{} port:{} vhost:{} password:{} initialized:{}", url, address.hostname(),
                    address.port(),
                    address.vhost(),        address.login().password(),     connection->initialized());
        channel = std::make_shared<AMQP::TcpChannel>(connection.get());
        channel->declareExchange(m_exchange, AMQP::ExchangeType::topic);
        SPDLOG_INFO("RabbitMQ init end");
    }

    void publish(const string &key, const string &msg) {
        if (!is_inited) return;
        channel->publish(m_exchange, key, msg);
    }

    void init_success() {
        is_inited = true;
    }

private:
    bool is_inited = false;
    std::shared_ptr<AMQP::TcpChannel> channel;
    std::shared_ptr<AMQP::TcpConnection> connection;
    RabbitTcpHandler m_rabbit_handler;
    string m_exchange;
};

#endif //SIM_TRADER_SERVER_RABBITMQ_H
