//
// Created by admin、 on 2023/4/3.
//

#include <common/trade_context.h>
#include <bsoncxx/builder/stream/document.hpp>
#include <utils/local_string.h>
#include "mongo_subscriber.h"
#include "mongo_header.h"
#include "common/global_content.h"
#include "on_line_md.h"

//has_collection
unordered_set<std::string> mongodb_subscriber::get_code_list() {
    ENTER_FUNCTION_INFO;
    unordered_set<std::string> code_set;
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto database = conn->database("share_db");
    string max_trade_date;
    if (database.has_collection("day_bar")) {
        auto collection = database.collection("day_bar");
        mongocxx::pipeline pipe{};
        auto max_doc = make_document(kvp("$max", "$trade_date"));
        auto final_doc = make_document(kvp("_id", ""), kvp("max_trade_date", max_doc));
        pipe.group(final_doc.view());
        auto results = collection.aggregate(pipe, mongocxx::options::aggregate{});
        for (auto &column : results) {
            nlohmann::json column_json;
            ///现在只取基本类型的字段
            for (auto it : column) {
                string key = it.key().to_string();
                if (key == "max_trade_date") {
                    max_trade_date = it.get_value().get_string().value.to_string();
                }
            }
        }
        auto query_doc = make_document(kvp("trade_date", max_trade_date));
        auto query_column = make_document(kvp("code", 1));
        auto query_results = collection.find(query_doc.view());
        for (auto &column : query_results) {
            ///现在只取基本类型的字段
            for (auto it : column) {
                string key = it.key().to_string();
                if (key == "code") {
                    auto code = it.get_value().get_string().value.to_string();
                    if (code.size() == 5 || code.size() == 6) {
                        code_set.emplace(code);
                    }
                }
            }
        }
    }
    auto database_names = conn->list_database_names();
    if (!local_string::is_in_vector(string("wind_db"), database_names)) return code_set;
    auto wind_database = conn->database("wind_db");
    if (!wind_database.has_collection("daily_inst_info")) return code_set;
    auto inst_info_collection = wind_database.collection("daily_inst_info");
    auto inst_info_query_doc = make_document(kvp("trade_date", max_trade_date));
    auto inst_info_query_results = inst_info_collection.find(inst_info_query_doc.view());
    for (auto &column : inst_info_query_results) {
        ///现在只取基本类型的字段
        for (auto it : column) {
            string key = it.key().to_string();
            if (key == "code") {
                auto code = it.get_value().get_string().value.to_string();
                if (code.size() == 5 || code.size() == 6) {
                    code_set.emplace(code);
                }
            }
        }
    }
    SPDLOG_INFO("get code_set size:{}", code_set.size());
    EXIT_FUNCTION_INFO;
    return code_set;
}

void mongodb_subscriber::subscriber_init(on_line_md *md) {
    ENTER_FUNCTION_INFO;
    vector<string> code_list;
    auto code_set = get_code_list();
    for (auto &code :code_set) {
        code_list.push_back(code);
    }
    if (code_list.empty()) {
        CTP_ABORT("don't get the code list");
    }
    md->subscribe(code_list);
    EXIT_FUNCTION_INFO;
}
