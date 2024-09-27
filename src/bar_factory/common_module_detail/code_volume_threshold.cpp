//
// Created by admin、 on 2023/3/21.
//

#include "tick_common/TradeDate.h"
#include "tick_up/common/mongo_tool.h"
#include "utils/InstrumentTradeConfig.h"
#include "common_module_detail/code_volume_threshold.h"
#include "local_string.h"
#include "tick_common/global_content.h"
#include "sql_entity/t_code_volume_threshold.h"
#include "tick_common/mongo_tool.h"
#include "mongo_header.h"

int code_volume_threshold::get_code_threshold(const string &brief_code) {
    auto brief_it = brief_code_threshold_map.find(brief_code);
    if (brief_it != brief_code_threshold_map.end()) {
        return brief_it->second;
    }
    return 0;
}

void code_volume_threshold::Init(int window) {
    auto last_trade_date = TradeDate::getLastNTradeDate(5).format(DEFAULT_DATE_FORMAT);
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database("share_db")
            .collection("day_bar");
    try {
        mongocxx::pipeline pipe{};
        bsoncxx::builder::basic::document match_builder{};
        bsoncxx::builder::basic::document trade_date_builder{};
        bsoncxx::builder::basic::document group_builder{};
        trade_date_builder.append(kvp("$gte", last_trade_date));
        trade_date_builder.append(kvp("$lt", trade_date));
        match_builder.append(kvp("trade_date", trade_date_builder));
        group_builder.append(kvp("_id", "$code"));
        group_builder.append(kvp("all_volume", make_document(kvp("$sum", "$volume"))));
        group_builder.append(kvp("count", make_document(kvp("$sum", 1))));
        pipe.match(match_builder.view());
        pipe.group(group_builder.view());
        auto results = collection.aggregate(pipe, mongocxx::options::aggregate{});
        for (auto &doc: results) {
            auto code = doc["_id"].get_string().value.to_string();
            if (code.size() > 6) continue;
            if (window >= 200) {
                brief_code_threshold_map.emplace(code, window);
                continue;
            }
            auto begin_time = InstrumentTradeConfig::GetBeginTime(code);
            auto end_time = InstrumentTradeConfig::GetEndTime(code);
            auto kline_time_list = InstrumentTradeConfig::get_dur_trade_minute_str
                    (code, begin_time.substr(0, 5), end_time.substr(0, 5));
            auto volume_bar_hold_size = kline_time_list.size() / window;
            auto all_volume = MONGO_TOOL::getBsonInt64Value(doc["all_volume"]);
            auto count = MONGO_TOOL::getBsonInt64Value(doc["count"]);
            if (count == 0 || volume_bar_hold_size == 0) continue;
            auto threshold = int(all_volume / count / volume_bar_hold_size);
/*            if (trade_date < "2020-01-01") {
                threshold = threshold * 2;
            }*/
            if (threshold >= 1) {
                brief_code_threshold_map.emplace(code, threshold);
            }
        }
    }
    catch (...) {
        CTP_ABORT("code_volume_threshold::Init  error}");
    }
}

