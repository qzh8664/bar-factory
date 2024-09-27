//
// Created by admin、 on 2023/4/21.
//

#include "socket_client.h"

#include <utility>

socket_client::socket_client(StringMessageCallback call_back, muduo::net::EventLoop *loop,
                             const muduo::net::InetAddress &serverAddr)
        : client_(loop, serverAddr, "socket_client"), _cb(std::move(call_back)) {
    client_.setConnectionCallback(
            std::bind(&socket_client::onConnection, this, std::placeholders::_1));
    client_.setMessageCallback(
            std::bind(&socket_client::onMessage, this, std::placeholders::_1, std::placeholders::_2,
                      std::placeholders::_3));
    client_.enableRetry();
}

void socket_client::onMessage(const muduo::net::TcpConnectionPtr &conn,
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
            _cb(message);    //调回调函数
            buf->retrieve(len);    //移动可读缓冲首地址
        } else {
            break;
        }
    }
}

void socket_client::send(muduo::net::TcpConnection *conn,
                         const muduo::StringPiece &message) {
    muduo::net::Buffer buf;
    NtPkgHead head;
    head.bStartFlag = 0xFF;
    head.wLen = static_cast<int32_t>(message.size());
    buf.append(&head, sizeof head);
    buf.append(message.data(), message.size());
    conn->send(&buf);
}