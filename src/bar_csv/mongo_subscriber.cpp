//
// Created by admin、 on 2023/4/3.
//

#include <common/trade_context.h>
#include <bsoncxx/builder/stream/document.hpp>
#include "mongo_subscriber.h"
#include "mongo_header.h"
#include "app_context.h"

vector<std::string> mongodb_subscriber::get_code_list() {
    ENTER_FUNCTION_INFO;
    vector<std::string> code_list;
    auto conn = app_context::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database("share_db")
            .collection("code_detail");
    auto cond_data = bsoncxx::builder::stream::document{}
            << bsoncxx::builder::stream::finalize;
    auto query_results = collection.find(cond_data.view());
    for (auto &column : query_results) {
        ///现在只取基本类型的字段
        for (auto &it : column) {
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

void mongodb_subscriber::subscriber_init() {
    ENTER_FUNCTION_INFO;
    auto code_list = get_code_list();
    if (code_list.empty()) {
        CTP_ABORT("don't get the code list");
    }
    app_context::GetInstance().md->subscribe(code_list);
    EXIT_FUNCTION_INFO;
}
