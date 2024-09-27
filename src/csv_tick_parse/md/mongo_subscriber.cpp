//
// Created by admin、 on 2023/4/3.
//

#include <common/trade_context.h>
#include <bsoncxx/builder/stream/document.hpp>
#include "mongo_subscriber.h"
#include "mongo_header.h"
#include "common/global_content.h"
#include "on_line_md.h"

vector<std::string> mongodb_subscriber::get_code_list() {
    ENTER_FUNCTION_INFO;
    vector<std::string> code_list;
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database("share_db")
            .collection("day_bar");
    mongocxx::pipeline pipe{};
    auto max_doc = make_document(kvp("$max", "$trade_date"));
    auto final_doc = make_document(kvp("_id", ""), kvp("max_trade_date", max_doc));
    pipe.group(final_doc.view());
    auto results = collection.aggregate(pipe, mongocxx::options::aggregate{});
    string max_trade_date;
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
    auto query_colume = make_document(kvp("code", 1));
    auto query_results = collection.find(query_doc.view());
    for (auto &column : query_results) {
        ///现在只取基本类型的字段
        for (auto it : column) {
            string key = it.key().to_string();
            if (key == "code") {
                auto code = it.get_value().get_string().value.to_string();
                if (code.size() == 5 || code.size() == 6) {
                    code_list.push_back(code);
                }
            }
        }
    }
    SPDLOG_INFO("get code_list size:{}", code_list.size());
    EXIT_FUNCTION_INFO;
    return code_list;
}

void mongodb_subscriber::subscriber_init(on_line_md * md) {
    ENTER_FUNCTION_INFO;
    auto code_list = get_code_list();
    if (code_list.empty()) {
        CTP_ABORT("don't get the code list");
    }
    md->subscribe(code_list);
    EXIT_FUNCTION_INFO;
}
