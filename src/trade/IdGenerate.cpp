//
// Created by PC000 on 2021/8/11.
//

#include "IdGenerate.h"
#include "date.h"
#include "spdlog/spdlog.h"
#include <cmath>
#include <mysql++/connection.h>
#include "trade_context.h"

std::mutex IdGenerate::m_lock;
///一次步进
int32_t IdGenerate::step = 1;
///留给序号的位数
uint32_t IdGenerate::digits = 6;
///缓存的报价序号
int64_t IdGenerate::order_seq;
int64_t IdGenerate::trade_seq;


string IdGenerate::GetNextOrderSeq() {
    std::lock_guard<std::mutex> lock(m_lock);
    order_seq += step;
    return string("O") + std::to_string(order_seq);
}

string IdGenerate::GetNextTradeSeq() {
    std::lock_guard<std::mutex> lock(m_lock);
    trade_seq += step;
    return string("T") + std::to_string(trade_seq);
}


std::tuple<int64_t, int64_t> IdGenerate::getThisDayOldSeq(const string &trade_day) {
    ENTER_FUNCTION;
    int max_order_seq = 0, max_trade_seq = 0, condition_order_seq = 0;
    string trade_id, order_id, condition_order_id;
    auto &config = trade_context::GetInstance().config;
    mysqlpp::Connection conn;
    std::string mysql_url = config["mysql"]["ip"].get<std::string>();
    std::string password = config["mysql"]["password"].get<std::string>();
    std::string user = config["mysql"]["user"].get<std::string>();
    std::string Schema = config["mysql"]["schema"].get<std::string>();
    int port = config["mysql"]["port"].get<int>();
    conn.connect(Schema.c_str(), mysql_url.c_str(), user.c_str(), password.c_str(), port);
    auto query_buf = fmt::format("select max(trade_id) from t_trade where trade_date = {}", trade_day);
    auto query = conn.query(query_buf);
    mysqlpp::StoreQueryResult trade_res = query.store();
    for (const mysqlpp::Row &row : trade_res) {
        trade_id = std::string(row[0]);
    }
    if (trade_id.size() > 10) {
        string str_seq = trade_id.substr(trade_id.size() - 6, 6);
        max_trade_seq = stol(str_seq);
    }

    query_buf = fmt::format("select max(order_id) from t_order where trade_date = {}", trade_day);
    query = conn.query(query_buf);
    mysqlpp::StoreQueryResult order_res = query.store();
    for (const mysqlpp::Row &row : order_res) {
        order_id = std::string(row[0]);
    }
    query_buf = fmt::format("select max(condition_order_id) from t_condition_order where trade_date = {}", trade_day);
    query = conn.query(query_buf);
    mysqlpp::StoreQueryResult condition_order_res = query.store();
    for (const mysqlpp::Row &row : condition_order_res) {
        condition_order_id = std::string(row[0]);
    }
    conn.disconnect();
    if (order_id.size() > 10) {
        string str_seq = order_id.substr(order_id.size() - 6, 6);
        max_order_seq = stol(str_seq);
    }
    if (condition_order_id.size() > 10) {
        string str_seq = condition_order_id.substr(order_id.size() - 6, 6);
        condition_order_seq = stol(str_seq);
    }
    EXIT_FUNCTION;
    max_order_seq = condition_order_seq > max_order_seq ? condition_order_seq : max_order_seq;
    return std::make_tuple(max_trade_seq, max_order_seq);
}

void IdGenerate::init(const string &trade_day) {
    ENTER_FUNCTION_INFO;
    SPDLOG_INFO("IdGenerate::init get trade_day:{}", trade_day);
    if (trade_day.size() != 8) {
        SPDLOG_ERROR("not get the right trade_day");
        return;
    }
    auto day = trade_day.substr(3, 5);
    order_seq = std::stoul(day) * std::pow(10, digits);
    auto Seq = getThisDayOldSeq(trade_day);
    order_seq += std::get<1>(Seq);

    trade_seq = std::stoul(day) * std::pow(10, digits);
    trade_seq += std::get<0>(Seq);
    SPDLOG_INFO("get the seq order_seq:{} trade_seq:{}",
                order_seq, trade_seq);
    EXIT_FUNCTION_INFO;
}
