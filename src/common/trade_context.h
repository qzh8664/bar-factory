//
// Created by admin、 on 2021/12/6.
//

#ifndef JSQPY_MINUTE_APP_CONTEXT_H
#define JSQPY_MINUTE_APP_CONTEXT_H


#include <cron_timer.h>
#include "mysql++/mysql++.h"
#include <md/trade_md.h>
#include <utils/thread_pool.h>
#include <entity/InstrumentInfo.h>
#include <memory_data/MarketData.h>
#include <muduo_adaptor/MudServer.h>

#include <utility>
#include "MysqlConnectPool.h"
#include "trade/trade.h"
#include "mongocxx/pool.hpp"
#include <mongocxx/instance.hpp>
class Investor_cache;

class TradeSession {
public:
    TradeSession(string start, string end) : start_time(std::move(start)), end_time(std::move(end)) {};
    string start_time;
    string end_time;
};

class trade_context {
public:
    void InitConfig(const std::string &config_path);

    static trade_context &GetInstance();

    void AddTimer(const string &cron_tab_time, const function<void()> &func);

    void InitLog();

    void init(const std::string &config_path);

    void init_data();

    ///MYSQL相关
    void init_mysql();

//    unique_ptr<mysqlpp::ScopedConnection> get_mysql_conn();

    shared_ptr<MysqlConnectPool> get_mysql_pool();

    void initCronTab();

    void StopCronTab();

    bool IsGlobalTradeTime();

    void RunLoopTask(const CronTimer::CRON_FUNC_CALLBACK &func, uint64_t second = 2);


    nlohmann::json config;
    std::shared_ptr<md_base> md;

    inline ThreadPool &get_db_thread() {
        return db_thread;
    }

    inline InstrumentDetail &get_code_detail(const string &code) {
        return m_instrument_info.get_code_detail(code);
    }

    inline unordered_map<string, InstrumentDetail> &get_all_code_detail() {
        return m_instrument_info.get_all_info();
    }

    inline vector<string> get_code_list() {
        return m_instrument_info.get_code_list();
    }

    inline void set_trade_day(const string &cur_day) {
        trade_day = cur_day;
    }

    inline string &get_trade_day() {
        return trade_day;
    }

    inline bool is_trade_day(const string &check_day) {
        return check_day == trade_day;
    }

    inline double get_tick_price(const string &code, const string &direct) {
        return m_market_data.get_tick_price(code, direct);
    };

    inline CThostFtdcDepthMarketDataField get_tick_detail(const string &code) {
        return m_market_data.get_tick_detail(code);
    };

    inline MarketData &get_marke_data() {
        return m_market_data;
    };

    void on_tick(CThostFtdcDepthMarketDataField *pDepthMarketData);

    trade &get_trade() {
        return m_trade;
    }

    Investor_cache &get_user_cache(const string &account_id);

    inline bool is_code_exist(const string &code) {
        return m_instrument_info.is_code_exist(code);
    }

    inline char get_trade_status(const string &code) {
        return m_instrument_info.get_trade_status(code);
    }

    inline bool is_trade_time(const string &code) {
        return m_instrument_info.is_trade_time(code);
    }

    void InitMongo();
    void dump_user_cache();
    mongocxx::pool::entry GetMongodbConn();

    mongocxx::pool::entry GetMongoCommonDbConn();

private:
    ///mongo连接池
    mongocxx::instance instance{};
    std::shared_ptr<mongocxx::pool> mongodb_pool;
    ///公共mongodb连接池
    std::shared_ptr<mongocxx::pool> common_mongodb_pool;

    std::shared_ptr<CronTimer::TimerMgr> cron_timer_mgr;
    ///mongo连接池
    static std::shared_ptr<trade_context> instance_;
    ///mysql连接池
    std::shared_ptr<MysqlConnectPool> mysql_pool{nullptr};

    int64_t last_get_conn_timestamp;
    ///数据库入库线程
    ThreadPool db_thread{1};
    ///合约配置
    InstrumentInfo m_instrument_info;
    string trade_day;
    ///行情数据
    MarketData m_market_data;
    vector<TradeSession> m_TradeSession;
    trade m_trade;
};


#endif //JSQPY_MINUTE_APP_CONTEXT_H
