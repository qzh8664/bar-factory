//
// Created by xyd on 2024/6/25.
//

#ifndef SIM_TRADER_SERVER_MONG_SYNC_H
#define SIM_TRADER_SERVER_MONG_SYNC_H

#include "common_header.h"
#include "utils/thread_pool.h"
#include "mongo_header.h"
#include "Singleton.h"

class MongoSync : public Singleton<MongoSync> {
public:
    MongoSync() = default;

    ~MongoSync() = default;

    static void insertOne(const string collection_name, bsoncxx::document::value view);

    static void insertMany(const string &collection_name, const vector<bsoncxx::document::value> &view);

    static void updateOne(const string &collection_name, const bsoncxx::document::value &filter,
                   const bsoncxx::document::value &update,
                   const mongocxx::options::update &options = mongocxx::options::update());

    static void updateMany(const string &collection_name, const bsoncxx::document::value &filter,
                    const bsoncxx::document::value &update,
                    const mongocxx::options::update &options = mongocxx::options::update());

    void insertOneSync(const string collection_name, bsoncxx::document::value view);

    void insertManySync(const string &collection_name, const vector<bsoncxx::document::value> &view);

    void updateOneSync(const string &collection_name, const bsoncxx::document::value &filter,
                       const bsoncxx::document::value &update,
                       const mongocxx::options::update &options = mongocxx::options::update());

    void updateManySync(const string &collection_name, const bsoncxx::document::value &filter,
                        const bsoncxx::document::value &update,
                        const mongocxx::options::update &options = mongocxx::options::update());
    static void replaceOne(const string &collection_name, const bsoncxx::document::value &filter,
                   const bsoncxx::document::value &replace,
                   const mongocxx::options::replace &options = mongocxx::options::replace());
    void replaceOneSync(const string &collection_name, const bsoncxx::document::value &filter,
                        const bsoncxx::document::value &replace,
                        const mongocxx::options::replace &options = mongocxx::options::replace());

private:
    ThreadPool _thread_pool{1};
};

#endif //SIM_TRADER_SERVER_MONG_SYNC_H
