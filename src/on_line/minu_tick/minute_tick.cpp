//
// Created by admin、 on 2022/12/21.
//

#include <utils/InstrumentTradeConfig.h>
#include <utils/minute_app_context.h>
#include "minute_tick.h"
#include "spdlog/spdlog.h"
#include "date_time/date.h"
#include "mysql++/mysql++.h"
#include "sql_struct.h"
#include <cmath>
#include <utils/subscriber.h>
#include "sql_struct.h"

static double Round(double dVal, short iPlaces) {
    double dRetval;
    double dMod = 0.0000001;
    if (dVal < 0.0) dMod = -0.0000001;
    dRetval = dVal;
    dRetval += (5.0 / pow(10.0, iPlaces + 1.0));
    dRetval *= pow(10.0, iPlaces);
    dRetval = floor(dRetval + dMod);
    dRetval /= pow(10.0, iPlaces);
    return (dRetval);
}

void MinuteTick::Init() {
    if (minute_app_context::GetInstance().IsBack()) {
        t_k_min::table("t_k_min_bak");
        clear_bak_date();
    }
    last_tick_fill_date = ec::Date().zeroSet(ec::Duration::Minute);
}

void MinuteTick::fill_db_data(tick_detail &detail, shared_ptr<list<t_k_min>> &db_date_list) {
/*    auto cur_tick_minute = ec::Date(detail.date_time, "%Y-%m-%d %H:%M:%S");
    if (!InstrumentTradeConfig::iSTradeTime(detail.code, cur_tick_minute)) {
        return;
    }*/
    db_date_list->emplace_back(detail.day,
                               detail.code,
                               detail.exchange,
                               detail.date_time,
                               Round(detail.open, 2),
                               Round(detail.close, 2),
                               Round(detail.high, 2),
                               Round(detail.low, 2),
                               detail.volume,
                               detail.money,
                               detail.open_interest);
}


void
MinuteTick::fillTick(tick_detail &detail, const ec::Date &tick_date, CThostFtdcDepthMarketDataField *pDepthMarketData) {
    ENTER_FUNCTION;
    auto cur_minute_time = string(pDepthMarketData->UpdateTime).substr(0, 5);
    detail.code = pDepthMarketData->InstrumentID;
    detail.day = pDepthMarketData->TradingDay;
    detail.exchange = InstrumentTradeConfig::GetExchange(pDepthMarketData->InstrumentID);
/*    if (detail.close != 0) {
        detail.open = detail.close;
    } else {*/
    detail.open = pDepthMarketData->LastPrice;
/*    }*/
    detail.close = pDepthMarketData->LastPrice;
    detail.high = pDepthMarketData->LastPrice;
    detail.low = pDepthMarketData->LastPrice;
    detail.volume = pDepthMarketData->Volume;
    detail.open_interest = pDepthMarketData->OpenInterest;
    detail.money = pDepthMarketData->Turnover;
    detail.cur_minute = cur_minute_time;
    detail.db_date = tick_date;
    detail.db_date.zeroSet(ec::Duration::Minute);
    auto cur_tick_date = detail.db_date;
    detail.date_time = (cur_tick_date + ec::Duration(1, ec::Duration::Minute)).format();
    EXIT_FUNCTION;
}


void MinuteTick::process_last_tick(const ec::Date &tick_date, const string &cur_tick_time) {
    if (last_minute_time.size() != 5) {
        last_minute_time = cur_tick_time;
        return;
    }
    if (last_minute_time == cur_tick_time) {
        return;
    }
    if (last_minute_time > cur_tick_time &&
        !(cur_tick_time == "00:00" && last_minute_time == "23:59")) {
        SPDLOG_DEBUG(" break last_process_last_tick 1 last_minute_time:{} cur_tick_time:{}", last_minute_time,
                     cur_tick_time);
        return;
    }
    if (cur_tick_time != "00:00"
        && cur_tick_time != "08:59"
        && cur_tick_time != "09:00"
        && cur_tick_time != "09:01"
        && cur_tick_time != "09:02"
        && cur_tick_time != "10:30"
        && cur_tick_time != "13:00"
        && cur_tick_time != "13:30"
        && cur_tick_time != "21:00") {
        auto cur_date = ec::Date();
        auto last_tick_date_str = fmt::format("{} {}:00", cur_date.format("%Y-%m-%d"), last_minute_time);
        auto cur_tick_date_str = fmt::format("{} {}:00", cur_date.format("%Y-%m-%d"), cur_tick_time);
        if (ec::Date(cur_tick_date_str).diff(ec::Date(last_tick_date_str)) != 60) {
            SPDLOG_DEBUG("break last_process_last_tick 2 minute_time:{} cur_tick_time:{}", last_minute_time,
                         cur_tick_time);
            return;
        }
    }
    if ((last_minute_time == "02:30" and cur_tick_time != "08:59" and cur_tick_time != "02:31")
        or (last_minute_time == "02:31" and cur_tick_time != "08:59")) {
        return;
    }
    SPDLOG_INFO("run process_last_tick last_minute_time:{} cur_tick_time:{}", last_minute_time, cur_tick_time);
    ENTER_FUNCTION_INFO;
    auto temp_tick_date_2 = tick_date;
    auto temp_tick_date_3 = tick_date;
    temp_tick_date_2.zeroSet(ec::Duration::Minute);
    temp_tick_date_3.zeroSet(ec::Duration::Minute);
    auto temp_tick_date = tick_date;
    temp_tick_date.zeroSet(ec::Duration::Minute);
    auto fill_tick_date_time = temp_tick_date + ec::Duration(-1, ec::Duration::Minute);
    auto fill_tick_date_time_str = fill_tick_date_time.format();
    auto cur_minute = (temp_tick_date + ec::Duration(-1, ec::Duration::Minute)).format("%H:%M");
    auto file_next_date_time_str = temp_tick_date_2.format();
    SPDLOG_INFO("fill cur_minute:{} file_next_date_time_str:{} fill_tick_date_time_str:{}", cur_minute,
                file_next_date_time_str, fill_tick_date_time_str);
    shared_ptr<list<t_k_min>> db_date_list = std::make_shared<list<t_k_min>>();
    for (auto &tick:tick_map) {
        if (!InstrumentTradeConfig::iSTradeTime(tick.second.code, fill_tick_date_time)) {
            continue;
        }
        bool fill_flag = false;
        if (tick.second.db_date.diff(temp_tick_date_2) <= -120) {
            fill_flag = true;
        }
        if (fill_flag) {
            tick.second.date_time = fill_tick_date_time_str;
            fill_db_data(tick.second, db_date_list);
            tick.second.open = tick.second.close;
            tick.second.high = tick.second.close;
            tick.second.low = tick.second.close;
            tick.second.cur_minute = cur_minute;
            tick.second.date_time = file_next_date_time_str;
            tick.second.db_date = fill_tick_date_time;
        }
    }
    if (!db_date_list->empty()) {
        SPDLOG_INFO("commit task last_tick_map size:{} db_date_list size:{}", tick_map.size(),
                    db_date_list->size());
        auto &db_thread = minute_app_context::GetInstance().get_db_thread();
        db_thread.commit(MinuteTick::dump_to_db_batch, db_date_list);
    }
    last_minute_time = cur_tick_time;
    last_tick_fill_date.zeroSet(ec::Duration::Minute);
    EXIT_FUNCTION;
}

void MinuteTick::load_last_close_tick(const string &trade_date, const string &last_trade_date) {
    ENTER_FUNCTION_INFO;
    try {
        tick_map.clear();
        tick_detail detail;
        detail.volume = 0;
        detail.money = 0;
        detail.cur_minute = ec::Date().zeroSet(ec::Duration::Minute).format("%H:%M:%S");
        detail.date_time = ec::Date().zeroSet(ec::Duration::Minute).format();
        detail.db_date = ec::Date().zeroSet(ec::Duration::Minute)
                         + ec::Duration(-2, ec::Duration::Minute);
        auto &conn = minute_app_context::GetInstance().get_mysql_conn();
/*        mysqlpp::Query query = conn.query(
                " select max(trade_date) from t_k_min ");
        mysqlpp::StoreQueryResult res = query.store();
        for (auto &row : res) {
            last_trade_date = std::string(row[0]);
        }*/
        detail.day = trade_date;
        SPDLOG_INFO("get last trade_date:{}", detail.day);
        unordered_set<string> code_map;
        auto code_list = subscriber::get_code_list();
        for (auto &code :code_list) {
            code_map.insert(code);
        }
        auto sql_buf = fmt::format("select  ts_code,OPEN,CLOSE,high,low,oi,market_code,vol,amount,trade_date FROM\n"
                                   "  t_k_min \n"
                                   "WHERE `trade_date` in('{}','{}') \n"
                                   "  AND (ts_code, trade_time) IN \n"
                                   "  (SELECT \n"
                                   "    ts_code,\n"
                                   "    MAX(trade_time) \n"
                                   "  FROM\n"
                                   "    t_k_min t \n"
                                   "  WHERE t.`trade_date` in ('{}','{}') \n"
                                   "    AND length(ts_code) < 8\n"
                                   "  GROUP BY ts_code)",
                                   trade_date, last_trade_date, trade_date, last_trade_date);
        mysqlpp::Query query = conn.query(sql_buf);
        mysqlpp::StoreQueryResult tick_res = query.store();
        SPDLOG_INFO("tick_res size:{}", tick_res.size());
        for (const mysqlpp::Row &row : tick_res) {
            detail.code = std::string(row[0]);
            if (code_map.find(detail.code) == code_map.end()) {
                SPDLOG_INFO("load_last_close_tick code:{} not in the subscriber list", detail.code);
                continue;
            };
            detail.open = row[1];
            detail.close = row[2];
            detail.high = row[3];
            detail.low = row[4];
            detail.exchange = std::string(row[6]);
            auto load_trade_date = std::string(row[9]);
            if (load_trade_date == trade_date) {
                detail.open_interest = row[5];
                detail.volume = row[7];
                detail.money = row[8];
            } else {
                detail.open_interest = 0;
                detail.volume = 0;
                detail.money = 0;
            }
            SPDLOG_INFO("load_last_close_tick code:{} open:{} close:{} high:{} low:{} open_interest:{} exchange:{}",
                        detail.code, detail.open, detail.close, detail.high, detail.low,
                        detail.open_interest, detail.exchange);
            tick_map[detail.code] = detail;
        }
    }
    catch (const mysqlpp::BadQuery &er) {
        SPDLOG_ERROR("insert error: {}", er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("mysqlpp::Exception Error: {}", er.what());
    }
    catch (const std::exception &er) {
        SPDLOG_ERROR("  std::exception Error: {}", er.what());
    }
    SPDLOG_INFO("load tick_map size:{}", tick_map.size());
    EXIT_FUNCTION_INFO;
}

void MinuteTick::on_tick(CThostFtdcDepthMarketDataField *pDepthMarketData) {
    ENTER_FUNCTION;
    if (pDepthMarketData == nullptr) return;
    auto cur_minute_time = string(pDepthMarketData->UpdateTime).substr(0, 5);

    auto time_str = fmt::format("{} {}", pDepthMarketData->ActionDay, pDepthMarketData->UpdateTime);
    auto tick_date = ec::Date(time_str, "%Y%m%d %H:%M:%S");
    if (abs(ec::Date().diff(tick_date)) > 180)
        return;
    process_last_tick(tick_date, cur_minute_time);
    auto it = tick_map.find(pDepthMarketData->InstrumentID);
    if (it == tick_map.end()) {
        std::lock_guard<std::mutex> lock(m_lock);
        tick_detail detail;
        fillTick(detail, tick_date, pDepthMarketData);
        tick_map[pDepthMarketData->InstrumentID] = detail;
        return;
    } else {
        auto &detail = it->second;
/*        if (detail.cur_minute != cur_minute_time) {
            auto &db_thread = minute_app_context::GetInstance().get_db_thread();
            db_thread.commit(MinuteTick::dump_to_db, detail);
            fillTick(detail, tick_date, pDepthMarketData);
        } else */{
            auto last_price = pDepthMarketData->LastPrice;
            it->second.low = last_price > it->second.low ? it->second.low : last_price;
            it->second.high = last_price > it->second.high ? last_price : it->second.high;
            it->second.open_interest = pDepthMarketData->OpenInterest;
            it->second.volume = pDepthMarketData->Volume;
            it->second.close = last_price;
            it->second.money = pDepthMarketData->Turnover;
        }
        if (detail.cur_minute != cur_minute_time) {
            auto &db_thread = minute_app_context::GetInstance().get_db_thread();
            db_thread.commit(MinuteTick::dump_to_db, detail);
            fillTick(detail, tick_date, pDepthMarketData);
        }
    }
    EXIT_FUNCTION;
}

void MinuteTick::dump_to_db_batch(shared_ptr<list<t_k_min>> &db_date_list) {
    ENTER_FUNCTION;
    SPDLOG_INFO("dump_to_db_batch db_date_list size:{}", db_date_list->size());
    try {
        auto &conn = minute_app_context::GetInstance().get_mysql_conn();

        mysqlpp::Query query = conn.query();
        query.insert(db_date_list->begin(), db_date_list->end());
        query.execute();
    }
    catch (const mysqlpp::BadQuery &er) {
        SPDLOG_ERROR("insert error: {}", er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("mysqlpp::Exception Error: {}", er.what());
    }
    catch (const std::exception &er) {
        SPDLOG_ERROR("  std::exception Error: {}", er.what());
    }
}

void MinuteTick::dump_to_db(tick_detail &detail) {
    ENTER_FUNCTION;
    try {
        auto tick_date_time = ec::Date(detail.date_time);
        if (!InstrumentTradeConfig::iSTradeTime(detail.code, tick_date_time)) {
            return;
        }
        if (tick_date_time.format("%Y%m%d") == detail.day &&
            tick_date_time.format("%H%M") > "2100") {
            return;
        }
        auto &conn = minute_app_context::GetInstance().get_mysql_conn();

        mysqlpp::Query query = conn.query();
        /*      mysqlpp::Transaction trans(conn,
                                         mysqlpp::Transaction::serializable,
                                         mysqlpp::Transaction::session);*/
        t_k_min row(detail.day,
                    detail.code,
                    detail.exchange,
                    detail.date_time,
                    Round(detail.open, 2),
                    Round(detail.close, 2),
                    Round(detail.high, 2),
                    Round(detail.low, 2),
                    detail.volume,
                    detail.money,
                    detail.open_interest);
        query.insert(row);
        query.execute();
/*        trans.commit();*/
    }
    catch (const mysqlpp::BadQuery &er) {
        SPDLOG_ERROR("insert error: {}", er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("mysqlpp::Exception Error: {}", er.what());
    }
    catch (const std::exception &er) {
        SPDLOG_ERROR("  std::exception Error: {}", er.what());
    }
    EXIT_FUNCTION;
}

void MinuteTick::clear_bak_date() {
    try {
        mysqlpp::Connection conn;
        auto &config = minute_app_context::GetInstance().config;
        std::string mysql_url = config["mysql"]["ip"].as<std::string>();
        std::string password = config["mysql"]["password"].as<std::string>();
        std::string user = config["mysql"]["user"].as<std::string>();
        std::string Schema = config["mysql"]["schema"].as<std::string>();
        int port = config["mysql"]["port"].as<int>();
        conn.connect(Schema.c_str(), mysql_url.c_str(), user.c_str(), password.c_str(), port);
        mysqlpp::Query query = conn.query(
                "DELETE FROM t_k_min_bak T WHERE trade_date < DATE_FORMAT(DATE_SUB(CURDATE(), INTERVAL 1 MONTH),'%Y%m%d') ");
        query.parse();
        query.execute();
        conn.disconnect();
    }
    catch (const mysqlpp::BadQuery &er) {
        SPDLOG_ERROR("uery error: {}", er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("Error: {}", er.what());
    }
    catch (const std::exception &er) {
        SPDLOG_ERROR("Error: {}", er.what());
    }
}
