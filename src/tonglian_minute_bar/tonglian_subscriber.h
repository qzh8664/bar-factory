//
// Created by admin、 on 2023/6/8.
//

#ifndef SIM_TRADER_SERVER_TONGLIAN_SUBSCRIBER_H
#define SIM_TRADER_SERVER_TONGLIAN_SUBSCRIBER_H

#include "common_header.h"
#include "mdl_api.h"
#include "MdlMessageHandler.h"

class tonglian_subscriber {
public:
    void subscriber();

private:
    datayes::mdl::IOManagerPtr m_IOManager;
    datayes::mdl::SubscriberPtr m_sub;
    MdlMessageHandler m_handler;
};


#endif //SIM_TRADER_SERVER_TONGLIAN_SUBSCRIBER_H
