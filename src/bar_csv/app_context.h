//
// Created by admin、 on 2023/4/4.
//

#ifndef SIM_TRADER_SERVER_APP_CONTEXT_H
#define SIM_TRADER_SERVER_APP_CONTEXT_H


#include <cron_timer.h>
#include "mysql++/mysql++.h"
#include <md/trade_md.h>
#include <utils/thread_pool.h>
#include <entity/InstrumentInfo.h>
#include <memory_data/MarketData.h>
#include <muduo_adaptor/MudServer.h>
#include "MysqlConnectPool.h"
#include "trade/trade.h"
#include "mongocxx/pool.hpp"
#include "csv_md.h"
#include <mongocxx/instance.hpp>
class app_context {
public:
    void InitConfig(const std::string &config_path);

    static app_context &GetInstance();

    void AddTimer(const string &cron_tab_time, const function<void()> &func);

    void InitLog();

    void init(const std::string &config_path);

    void initCronTab();

    void StopCronTab();

    nlohmann::json config;
    std::shared_ptr<csv_md> md;


    inline void set_trade_day(const string &cur_day) {
        trade_day = cur_day;
    }

    inline string &get_trade_day() {
        return trade_day;
    }

    inline bool is_trade_day(const string &check_day) {
        return check_day == trade_day;
    }


    void InitMongo();

    mongocxx::pool::entry GetMongoCommonDbConn();

private:
    ///公共mongodb连接池
    mongocxx::instance instance{};
    std::shared_ptr<mongocxx::pool> common_mongodb_pool;
    std::shared_ptr<CronTimer::TimerMgr> cron_timer_mgr;
    ///mongo连接池
    static std::shared_ptr<app_context> instance_;
    ///合约配置
    string trade_day;
};


#endif //SIM_TRADER_SERVER_APP_CONTEXT_H
