//
// Created by admin、 on 2023/2/9.
//

#include <common/trade_context.h>
#include <utils/InstrumentTradeConfig.h>
#include <utils/local_string.h>
#include "InstrumentInfo.h"

void InstrumentInfo::load_code_detail() {
    ENTER_FUNCTION_INFO;
    auto now = ec::Date();
    auto sql_buf = "SELECT"
                   "  a.code,"
                   "  a.exchange_id,"
                   "  a.volume_multiple,"
                   "  a.margin_ratio_money,"
                   "  a.open_ration_by_money,"
                   "  a.open_ration_by_volume,"
                   "  a.close_ration_by_money,"
                   "  a.close_ration_by_volume,"
                   "  a.close_today_ration_by_money,"
                   "  a.close_today_ration_by_volume,"
                   "  b.settle_price,"
                   "  a.price_tick"
                   " FROM "
                   "  t_code_info a"
                   "  LEFT JOIN t_settle_price b"
                   "    ON ("
                   "      a.code = b.code"
                   "      AND (b.code,b.trade_date) IN"
                   "      (SELECT"
                   "         c.code,MAX(c.trade_date)"
                   "      FROM"
                   "        t_settle_price c GROUP BY c.code)"
                   "    )";
    SPDLOG_INFO("begin get_mysql_pool");
    auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
    if (mysql_pool == nullptr) {
        SPDLOG_ERROR("get mysql_pool is nullptr");
        return;
    }
    SPDLOG_INFO("begin ScopedConnection");
    mysqlpp::ScopedConnection cp(*mysql_pool, true);
    try {
        SPDLOG_INFO("begin query");
        mysqlpp::Query query(cp->query(sql_buf));
        mysqlpp::StoreQueryResult res = query.store();
        SPDLOG_INFO("end query");
        if (res.empty()) {
            CTP_ABORT("未能加载合约配置");
        }
        for (auto &row: res) {
            InstrumentDetail detail;
            try {
                detail.InstrumentID = std::string(row[0]);
                detail.ExchangeID = std::string(row[1]);
                detail.VolumeMultiple = int(row[2]);
                detail.MarginRatioMoney = local_string::Round(double(row[3]), 4);
                detail.OpenRatioByMoney = local_string::Round(double(row[4]), 5);
                detail.OpenRatioByVolume = local_string::Round(double(row[5]), 4);
                detail.CloseRatioByMoney = local_string::Round(double(row[6]), 5);
                detail.CloseRatioByVolume = local_string::Round(double(row[7]), 4);
                detail.CloseTodayRatioByMoney = local_string::Round(double(row[8]), 5);
                detail.CloseTodayRatioByVolume = local_string::Round(double(row[9]), 4);
                detail.LastSettlePrice = local_string::Round(double(row[10]), 4);
                detail.PriceTick = local_string::Round(double(row[11]), 4);
            } catch (const mysqlpp::BadConversion &er) {
                SPDLOG_INFO("InstrumentID:{} load error", detail.InstrumentID);
                continue;
            }
            if (InstrumentTradeConfig::iSTradeTime(detail.InstrumentID, now)) {
                detail.InstrumentTradeStatus = THOST_FTDC_IS_Continous;
            } else {
                detail.InstrumentTradeStatus = THOST_FTDC_IS_NoTrading;
            }
            m_instrument_map[detail.InstrumentID] = detail;
        }
    }
    catch (const mysqlpp::BadQuery &er) {
        CTP_ABORT("load_code_detail  error,errnum:{} msg:{}", er.errnum(), er.what());
    }
    catch (const mysqlpp::BadConversion &er) {
        CTP_ABORT("load_code_detail error,type_name:{} msg:{}", er.type_name, er.what());
    }
    catch (const mysqlpp::Exception &er) {
        CTP_ABORT("load_code_detail  error, msg:{}", er.what());
    }
    SPDLOG_INFO("load_code_detail size:{}", m_instrument_map.size());
    init_trade_status_task();
    EXIT_FUNCTION_INFO;
}

InstrumentDetail &InstrumentInfo::get_code_detail(const string &code) {
    ENTER_FUNCTION;
    auto it = m_instrument_map.find(code);
    if (it == m_instrument_map.end()) {
        auto msg = fmt::format("not found the config for code:{}", code);
        SPDLOG_ERROR(msg);
        CTP_ABORT(msg);
    }
    EXIT_FUNCTION;
    return it->second;
}

void add_to_contain(unordered_map<string, unordered_set<string>> &contain,
                    const string &key,
                    const string &value) {

    auto it = contain.find(key);
    if (it == contain.end()) {
        contain[key] = unordered_set<string>({value});
    } else {
        it->second.insert(value);
    }
}

void InstrumentInfo::add_task(const unordered_map<string, unordered_set<string> > &trade_task, char status) {
    for (auto &item: trade_task) {
        auto code_set = item.second;
        auto time = item.first;
        string code_buf;
        for (auto &code: code_set) {
            code_buf.append(code);
            code_buf.append(",");
        }
        SPDLOG_INFO("INIT TASK STATUS:{} TIME:{} FOR:{}", status, time, code_buf);
        trade_context::GetInstance().AddTimer(time, [this, code_set, status] {
            this->trade_status_task(code_set, status);
        });
    }
}

void InstrumentInfo::trade_status_task(const unordered_set<string> &code_set, char status) {
    ENTER_FUNCTION_INFO;

    std::unordered_map<string, string> symbol_map;
    for (auto &code: code_set) {
        auto exchange = InstrumentTradeConfig::GetExchange(code);
        auto symbol = common::get_brief_code(code);
        symbol_map[symbol] = exchange;
        auto it = m_instrument_map.find(code);
        if (it != m_instrument_map.end()) {
            it->second.InstrumentTradeStatus = status;
        }
    }
    nlohmann::json pub_j;
    nlohmann::json code_list;
    for (auto &[symbol, exchange]: symbol_map) {
        nlohmann::json j;
        j["code"] = symbol;
        j["exchange"] = exchange;
        code_list.push_back(j);
    }
    pub_j["status"] = string(1, status);
    pub_j["code_list"] = code_list;
    MudServer::GetInstance().publish(ALL_USER, "instrument_status", pub_j);
    SPDLOG_INFO("instrument_status  msg:{}", pub_j.dump());
    EXIT_FUNCTION_INFO;
}

void InstrumentInfo::init_trade_status_task() {
    ENTER_FUNCTION_INFO;
    ///连续交易 #define THOST_FTDC_IS_Continous '2'
    unordered_map<string, unordered_set<string>> trade_begin_task;
    ///非交易 #define THOST_FTDC_IS_NoTrading '1'
    unordered_map<string, unordered_set<string>> trade_end_task;
    ///集合竞价报单 #define THOST_FTDC_IS_AuctionOrdering '3'
    unordered_map<string, unordered_set<string>> auction_begin_task;
    ///集合竞价撮合 #define THOST_FTDC_IS_AuctionMatch '5'
    unordered_map<string, unordered_set<string>> auction_end_task;
    ///开盘前 #define THOST_FTDC_IS_BeforeTrading '0'
    unordered_map<string, unordered_set<string>> begin_open_task;
    ///收盘 #define THOST_FTDC_IS_Closed '6'
    unordered_map<string, unordered_set<string>> close_task;
    for (auto &[code, instrument_info]: m_instrument_map) {
        auto time_session_list = InstrumentTradeConfig::GetTradeTimeSession(code);
        for (auto &session: time_session_list) {
            auto begin_time_format = session.begin_time.format("%S %M %H * * * *");
            auto end_time_format = session.end_time.format("%S %M %H * * * *");
            add_to_contain(trade_begin_task, begin_time_format, code);
            add_to_contain(trade_end_task, end_time_format, code);
        }
        auto begin_time = time_session_list.begin()->begin_time;
        auto auction_begin_time = begin_time + ec::Duration(-5, ec::Duration::Minute);
        auto begin_open_time = begin_time + ec::Duration(-6, ec::Duration::Minute);
        auto auction_end_time = begin_time + ec::Duration(-1, ec::Duration::Minute);
        add_to_contain(auction_begin_task, auction_begin_time.format("%S %M %H * * * *"), code);
        add_to_contain(begin_open_task, begin_open_time.format("%S %M %H * * * *"), code);
        add_to_contain(auction_end_task, auction_end_time.format("%S %M %H * * * *"), code);
        auto end_time = time_session_list.back().end_time;
        ///所有合约增加早上集合竞价
        if (begin_time.hour() != 9) {
            add_to_contain(close_task, end_time.format("%S %M %H * * * *"), code);
            add_to_contain(auction_begin_task, auction_begin_time.format("00 55 08 * * * *"), code);
            add_to_contain(auction_end_task, auction_end_time.format("00 59 08 * * * *"), code);
        }
    }
    add_task(trade_begin_task, THOST_FTDC_IS_Continous);
    add_task(trade_end_task, THOST_FTDC_IS_NoTrading);
    add_task(auction_begin_task, THOST_FTDC_IS_AuctionOrdering);
    add_task(begin_open_task, THOST_FTDC_IS_BeforeTrading);
    add_task(auction_end_task, THOST_FTDC_IS_AuctionMatch);
    add_task(close_task, THOST_FTDC_IS_Closed);
    EXIT_FUNCTION_INFO;
}

bool InstrumentInfo::is_trade_time(const string &code) {
    auto it = m_instrument_map.find(code);
    if (it != m_instrument_map.end()) {
        return it->second.InstrumentTradeStatus == THOST_FTDC_IS_Continous;
    }
    return false;
}

char InstrumentInfo::get_trade_status(const string &code) {
    auto it = m_instrument_map.find(code);
    if (it != m_instrument_map.end()) {
        return it->second.InstrumentTradeStatus;
    }
    return THOST_FTDC_IS_NoTrading;
}

bool InstrumentInfo::is_auction_time(const string &code) {
    auto it = m_instrument_map.find(code);
    if (it != m_instrument_map.end()) {
        return it->second.InstrumentTradeStatus == THOST_FTDC_IS_AuctionOrdering;
    }
    return false;
}

