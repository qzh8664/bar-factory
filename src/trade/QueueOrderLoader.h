//
// Created by admin、 on 2023/2/27.
//

#ifndef SIM_TRADER_SERVER_QUEUE_ORDER_LOADER_H
#define SIM_TRADER_SERVER_QUEUE_ORDER_LOADER_H

#include <string>
#include <vector>
class QueueOrderLoader {
public:
    static void queue_order_load();
    static std::vector<std::string> get_queue_order_account_list();
};


#endif //SIM_TRADER_SERVER_QUEUEORDERLOADER_H
