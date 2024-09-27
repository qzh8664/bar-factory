//
// Created by xyd on 2024/5/23.
//

#include "common_module_detail/code_price_threshold.h"
#include "utils/InstrumentTradeConfig.h"
#include "local_string.h"
#include "tick_common/global_content.h"
#include "tick_common/TradeDate.h"
#include "tick_common/mongo_tool.h"
#include "mongo_header.h"

double CodePriceThreshold::get_code_threshold(const string &code) {
    auto brief_code = local_string::get_brief_code(code);
    auto brief_it = brief_code_threshold_map.find(brief_code);
    if (brief_it != brief_code_threshold_map.end()) {
        return std::get<1>(brief_it->second);
    }
    return 0;
}
bool CodePriceThreshold::load_from_config(int volume_bar_hold_size){
    bool is_found = false;
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database("share_db")
            .collection("price_threshold");
    try {
        auto cursor = collection.find(bsoncxx::builder::stream::document{} << "window"
                << volume_bar_hold_size<< bsoncxx::builder::stream::finalize);
        for (auto doc : cursor) {
            is_found = true;
            auto brief_code = doc["symbol"].get_string().value.to_string();
            auto threshold = doc["threshold"].get_double().value;
            brief_code_threshold_map[brief_code] = std::make_tuple(0, threshold);
        }
    }
    catch (...) {
        CTP_ABORT("code_volume_threshold::Init  error");
    }
    return is_found;
}
void CodePriceThreshold::Init(int window) {
    if(load_from_config(window))
        return;
    auto last_trade_date = TradeDate::getLastNTradeDate(5).format(DEFAULT_DATE_FORMAT);
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    string table_name = window == 1 ? "fu_minbar" : "fu_windows_min_bar";
    auto collection = conn->database("share_db")
            .collection(table_name);
    try {
        mongocxx::pipeline pipe{};
        bsoncxx::builder::basic::document match_builder{};
        bsoncxx::builder::basic::document trade_date_builder{};
        bsoncxx::builder::basic::document group_builder{};
        trade_date_builder.append(kvp("$gte", last_trade_date));
        trade_date_builder.append(kvp("$lt", trade_date));
        match_builder.append(kvp("trade_date", trade_date_builder));
        if (window != 1) {
            match_builder.append(kvp("windows", window));
        }
        group_builder.append(kvp("_id", "$code"));
        group_builder.append(kvp("all_high", make_document(kvp("$sum", "$high"))));
        group_builder.append(kvp("all_low", make_document(kvp("$sum", "$low"))));
        group_builder.append(kvp("count", make_document(kvp("$sum", 1))));
        group_builder.append(kvp("volume", make_document(kvp("$sum", "$volume"))));
        pipe.match(match_builder.view());
        pipe.group(group_builder.view());
        auto results = collection.aggregate(pipe, mongocxx::options::aggregate{});
        for (auto &doc: results) {
            auto code = doc["_id"].get_string().value.to_string();
            if (code.size() > 6) continue;
            auto tick_size = InstrumentTradeConfig::GetTickSize(code);
            auto all_high = MONGO_TOOL::getBsonInt64Value(doc["all_high"]);
            auto all_low = MONGO_TOOL::getBsonInt64Value(doc["all_low"]);
            auto count = MONGO_TOOL::getBsonInt64Value(doc["count"]);
            auto volume = MONGO_TOOL::getBsonInt64Value(doc["volume"]);
            if (count == 0) continue;
            auto threshold = static_cast<double>(all_high - all_low) / static_cast<double>(count);
            threshold =  static_cast<int>(std::ceil(threshold / tick_size)) * tick_size;
            threshold = local_string::Round(threshold,3);
            SPDLOG_INFO("get threshold :{} for code:{} all_high:{} all_low:{} count:{}",
                        threshold, code, all_high, all_low, count);
            auto brief_code = local_string::get_brief_code(code);
            auto it = brief_code_threshold_map.find(brief_code);
            if (it == brief_code_threshold_map.end()) {
                brief_code_threshold_map.emplace(brief_code, std::make_tuple(volume, threshold));
            } else {
                if (std::get<0>(it->second) < volume) {
                    it->second = std::make_tuple(volume, threshold);
                }
            }
        }
        auto collection_2 = conn->database("share_db")
                .collection("price_threshold");
        auto del_builder = bsoncxx::builder::stream::document{};
        collection_2.delete_many(del_builder << "window" << window<< bsoncxx::builder::stream::finalize);
        std::list<bsoncxx::document::value> detail_array;
        for (auto &it: brief_code_threshold_map) {
            auto builder = bsoncxx::builder::stream::document{};
            SPDLOG_INFO("get threshold :{} for brief_code:{} volume:{}",
                        std::get<1>(it.second), it.first, std::get<0>(it.second));
            auto insert_data = builder
                    << "symbol" << it.first
                    << "threshold" << std::get<1>(it.second)
                    << "window" << window
                    << bsoncxx::builder::stream::finalize;
            detail_array.push_back(insert_data);
        }
        collection_2.insert_many(detail_array);
    }
    catch (...) {
        CTP_ABORT("code_volume_threshold::Init  error");
    }
}