//
// Created by admin、 on 2023/4/3.
//

#include "common/trade_context.h"
#include "bsoncxx/builder/stream/document.hpp"
#include "utils/local_string.h"
#include "mongo_subscriber.h"
#include "mongo_header.h"
#include "tick_common/global_content.h"
#include "on_line_md.h"
#include "common/TradeDate.h"
//has_collection
unordered_set<std::string> mongodb_subscriber::get_code_list() {
    ENTER_FUNCTION_INFO;
    unordered_set<std::string> code_set;
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database("share_db")
            .collection("code_detail");
    auto cond_data = bsoncxx::builder::stream::document{}
            << bsoncxx::builder::stream::finalize;
    auto query_results = collection.find(cond_data.view());
    for (auto &column : query_results) {
        if(column["expired"]){
            if(column["expired"].get_bool()) continue;
        }
        ///现在只取基本类型的字段
        for (auto &it : column) {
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
    ///非交易日不去订阅行情
    if(!TradeDate::isHolidays()) {
        md->subscribe(code_list);
    }
    EXIT_FUNCTION_INFO;
}
