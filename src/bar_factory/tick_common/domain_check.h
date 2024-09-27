//
// Created by xyd on 2024/6/20.
//

#ifndef SIM_TRADER_SERVER_DOMAIN_CHECK_H
#define SIM_TRADER_SERVER_DOMAIN_CHECK_H

#include "common_header.h"
#include "utils/Singleton.h"
#include <unordered_set>
#include "tick_common/global_content.h"
#include "tick_common/TradeDate.h"
#include "utils/mongo_tool.h"
#include "mongo_header.h"

class DomainCheck : public Singleton<DomainCheck> {
public:
    inline bool is_domain_code(const string &code) {
        return domain_code_set.find(code) != domain_code_set.end();
    }

    inline string get_domain_code(const string &symbol) {
        auto it = domain_map.find(symbol);
        if(it == domain_map.end()){
            return "";
        }
        return it->second;
    }
    inline bool is_his_domain_code(const string &code) {
        return his_domain_code_set.find(code) != his_domain_code_set.end();
    }

    void Init() {
        load_the_last_domain_code();
    }

private:
    inline void load_the_last_domain_code() {
        ENTER_FUNCTION_INFO;
        auto trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");
        auto conn = global_content::GetInstance().GetMongoCommonDbConn();
        auto collection = conn->database("share_db")
                .collection("dominate");
        auto cond_data = bsoncxx::builder::stream::document{}
                << finalize;
        auto results = collection.find(cond_data.view());
        for (auto &result: results) {
            auto symbol = result["symbol"].get_string().value.to_string();
            auto symbol_list = result["data"];
            if (symbol_list.type() != bsoncxx::type::k_array) {
                SPDLOG_ERROR("init symbol_list error ,get data type error :{} ,not k_array", symbol_list.type());
                continue;
            }
            auto symbol_array = symbol_list.get_array();
            for (const auto& symbol_info: symbol_array.value) {
                auto doc = symbol_info.get_document();
                auto std_code = doc.value["std_code"].get_string().value.to_string();
                auto start = doc.value["start"].get_string().value.to_string();
                string end;
                if (doc.value["end"].type() == bsoncxx::type::k_null) {
                    end = trade_date;
                } else {
                    end = doc.value["end"].get_string().value.to_string();
                }
                if (trade_date >= start && trade_date <= end) {
                    domain_code_set.insert(std_code);
                    domain_map[symbol] = std_code;
                }
                his_domain_code_set.insert(std_code);
            }
        }
        SPDLOG_INFO("load domain_code size:{}", domain_code_set.size());
        EXIT_FUNCTION_INFO;
    }

private:
    std::unordered_set<string> domain_code_set;
    std::unordered_map<string,string> domain_map;
    std::unordered_set<string> his_domain_code_set;
};


#endif //SIM_TRADER_SERVER_DOMAIN_CHECK_H
