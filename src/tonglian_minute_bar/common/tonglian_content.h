//
// Created by admin、 on 2023/3/21.
//

#ifndef SIM_TRADER_SERVER_TONGLIAN_CONTENT_H
#define SIM_TRADER_SERVER_TONGLIAN_CONTENT_H

#include <utils/thread_pool.h>
#include <nlohmann/json.hpp>
#include "mysql++/mysql++.h"
#include "MysqlConnectPool.h"
#include "common_header.h"
#include "mongocxx/pool.hpp"
#include <unordered_set>
#include <utils/cron_timer.h>

class tonglian_content {
public:
    std::shared_ptr<MysqlConnectPool> get_mysql_pool();

    std::shared_ptr<mysqlpp::ScopedConnection> get_mysql_conn();

    void init();

    static tonglian_content &GetInstance();

    inline ThreadPool &get_db_thread() {
        return db_thread;
    }

    mongocxx::pool::entry GetMongodbConn();

    mongocxx::pool::entry GetMongoCommonDbConn();

    inline nlohmann::json & get_config(){
        return config;
    }
    void AddTimer(const string &cron_tab_time, const function<void()> &func);

    void initCronTab();

    void StopCronTab();

    void RunLoopTask(const CronTimer::CRON_FUNC_CALLBACK &func, uint64_t second = 2);
private:
    void InitMongo();

    void InitLog();

    void InitConfig(const std::string &config_path);

private:
    ///mongo连接池
    std::shared_ptr<mongocxx::pool> mongodb_pool;
    ///公共mongodb连接池
    std::shared_ptr<mongocxx::pool> common_mongodb_pool;
    std::shared_ptr<CronTimer::TimerMgr> cron_timer_mgr;
    nlohmann::json config;
    ///数据库入库线程
    ThreadPool db_thread{1};
    static std::shared_ptr<tonglian_content> instance_;
};


#endif //SIM_TRADER_SERVER_TONGLIAN_CONTENT_H
