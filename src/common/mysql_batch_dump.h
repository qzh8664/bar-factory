//
// Created by admin、 on 2023/9/25.
//

#ifndef SIM_TRADER_SERVER_MYSQL_BATCH_DUMP_H
#define SIM_TRADER_SERVER_MYSQL_BATCH_DUMP_H

#include "common_header.h"
#include "spdlog/spdlog.h"
#include "date.h"

/*
template<class T>
class MysqlBatchDump {
public:
    bool replace_db(T &data) {
        insert_list.push_back(make_shared<T>(data));
    }

    bool insert_db(T &data) {
        replace_list.push_back(make_shared<T>(data));
        if(insert_list.size() > 100){
        }
    }
    virtual  void replace_batch_db(list<shared_ptr<T>> );
    virtual  void insert_batch_db(list<shared_ptr<T>> );
private:
    list<shared_ptr<T>> insert_list;
    list<shared_ptr<T>> replace_list;
};
*/

#endif //SIM_TRADER_SERVER_MYSQL_BATCH_DUMP_H
