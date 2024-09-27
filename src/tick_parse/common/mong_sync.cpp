//
// Created by xyd on 2024/6/25.
//

#include "mong_sync.h"
#include "global_content.h"
#include "spdlog/spdlog.h"
void MongoSync::insertOneSync(const string collection_name, bsoncxx::document::value view) {

    _thread_pool.commit([collection_name, view]() { MongoSync::insertOne(collection_name, view); });
}

void MongoSync::insertManySync(const std::string &collection_name, const vector<bsoncxx::document::value> &view) {
    _thread_pool.commit([collection_name, view]() { MongoSync::insertMany(collection_name, view); });
}

void MongoSync::updateOneSync(const string &collection_name, const bsoncxx::document::value &filter,
                              const bsoncxx::document::value &update,
                              const mongocxx::options::update &options) {
    _thread_pool.commit([collection_name, filter, update, options]() {
        MongoSync::updateOne(collection_name, filter, update, options);
    });
}

void MongoSync::updateManySync(const string &collection_name, const bsoncxx::document::value &filter,
                               const bsoncxx::document::value &update,
                               const mongocxx::options::update &options) {
    _thread_pool.commit([collection_name, filter, update, options]() {
        MongoSync::updateOne(collection_name, filter, update, options);
    });
}

void MongoSync::insertOne(const string collection_name, bsoncxx::document::value view) {
    ENTER_FUNCTION;
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto data_bse = global_content::GetInstance().get_data_database();
    auto collection = conn->database(data_bse)
            .collection(collection_name);
    collection.insert_one(view.view());
}

void MongoSync::insertMany(const string &collection_name, const vector<bsoncxx::document::value> &view) {
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto data_bse = global_content::GetInstance().get_data_database();
    auto collection = conn->database(data_bse)
            .collection(collection_name);
    collection.insert_many(view);
}

void MongoSync::updateOne(const string &collection_name, const bsoncxx::document::value &filter,
                          const bsoncxx::document::value &update,
                          const mongocxx::options::update &options) {
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto data_bse = global_content::GetInstance().get_data_database();
    auto collection = conn->database(data_bse)
            .collection(collection_name);
    collection.update_one(filter.view(), update.view(), options);
}

void MongoSync::updateMany(const string &collection_name, const bsoncxx::document::value &filter,
                           const bsoncxx::document::value &update,
                           const mongocxx::options::update &options) {
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto data_bse = global_content::GetInstance().get_data_database();
    auto collection = conn->database(data_bse)
            .collection(collection_name);
    collection.update_many(filter.view(), update.view(), options);
}

void MongoSync::replaceOne(const string &collection_name, const bsoncxx::document::value &filter,
                           const bsoncxx::document::value &replace,
                           const mongocxx::options::replace &options ) {
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto data_bse = global_content::GetInstance().get_data_database();
    auto collection = conn->database(data_bse)
            .collection(collection_name);
    collection.replace_one(filter.view(), replace.view(), options);
}

void MongoSync::replaceOneSync(const string &collection_name, const bsoncxx::document::value &filter,
                               const bsoncxx::document::value &replace,
                               const mongocxx::options::replace &options) {
    _thread_pool.commit([ collection_name, filter, replace, options]() {
        MongoSync::replaceOne(collection_name, filter, replace, options);
    });
}
