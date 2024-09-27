//
// Created by admin、 on 2023/4/3.
//

#ifndef SIM_TRADER_SERVER_MONGO_SUBSCRIBER_H
#define SIM_TRADER_SERVER_MONGO_SUBSCRIBER_H


#include "common_header.h"
class on_line_md;
class mongodb_subscriber {
public:

    static unordered_set<std::string> get_code_list();

    static void subscriber_init(on_line_md *md);
};


#endif //SIM_TRADER_SERVER_MONGO_SUBSCRIBER_H
