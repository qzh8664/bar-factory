//
// Created by admin、 on 2023/4/3.
//

#ifndef SIM_TRADER_SERVER_MONGO_SUBSCRIBER_H
#define SIM_TRADER_SERVER_MONGO_SUBSCRIBER_H


#include "common_header.h"

class mongodb_subscriber {
public:

    static vector<std::string> get_code_list();

    static void subscriber_init();
};


#endif //SIM_TRADER_SERVER_MONGO_SUBSCRIBER_H
