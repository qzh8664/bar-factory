//
// Created by admin、 on 2023/3/21.
//

#ifndef SIM_TRADER_SERVER_GLOBAL_CONTENT_H
#define SIM_TRADER_SERVER_GLOBAL_CONTENT_H

#include <utils/thread_pool.h>
#include <nlohmann/json.hpp>
#include "common_header.h"
#include "mongocxx/pool.hpp"
#include <unordered_set>
#include <utility>
#include <utils/cron_timer.h>
#include <common/trade_context.h>
#include <mongocxx/instance.hpp>
#include "redis_client.h"
//class GTradeSession {
//public:
//    GTradeSession(string start, string end) : start_time(std::move(start)), end_time(std::move(end)) {};
//    string start_time;
//    string end_time;
//};

class fixed_time {
public:
    explicit fixed_time(uint64_t duration_time) : milliseconds(duration_time){
        begin_timePoint = std::chrono::system_clock::now();
    };

    ~fixed_time() {
        auto cost = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::system_clock::now() - begin_timePoint);
        if (cost < milliseconds) {
            std::this_thread::sleep_for(milliseconds - cost);
        }
    };

private:
    std::chrono::duration<long long, std::milli> milliseconds{};
    std::chrono::system_clock::time_point begin_timePoint;
};

class global_content {
public:
/*    std::shared_ptr<MysqlConnectPool> get_mysql_pool();

    std::shared_ptr<mysqlpp::ScopedConnection> get_mysql_conn();*/

    void init();
    bool IsTradeTime();
    static global_content &GetInstance();

    inline ThreadPool &get_db_thread() {
        return db_thread;
    }

    mongocxx::pool::entry GetMongodbConn();

    mongocxx::pool::entry GetMongoCommonDbConn();

    inline std::unordered_set<string> &get_module_list() {
        return m_module_list;
    }

    inline nlohmann::json &get_config() {
        return config;
    }

    void AddTimer(const string &cron_tab_time, const function<void()> &func);

    void initCronTab();

    void StopCronTab();

    void RunLoopTask(const CronTimer::CRON_FUNC_CALLBACK &func, uint64_t second = 2);
    inline string &get_data_database(){ return m_db_data_database;};
    inline shared_ptr<RedisClient> getRedisClient() {
        return redis_client;
    }
private:
    void InitMongo();

    void init_mysql();

    void InitLog();

    void InitConfig(const std::string &config_path);
    void InitRedis();
    inline void init_module_list() {
        auto module_list_config = config["module_list"];
        for (auto &module :module_list_config) {
            m_module_list.insert(module.get<std::string>());
            SPDLOG_INFO("get module :{}", module.get<std::string>());
        }
    }

private:
    std::shared_ptr<RedisClient> redis_client;
    ///mongo连接池
    std::shared_ptr<mongocxx::pool> mongodb_pool;
    string m_db_data_database;
    ///公共mongodb连接池
    mongocxx::instance  instance{};
    std::shared_ptr<mongocxx::pool> common_mongodb_pool;
    std::shared_ptr<CronTimer::TimerMgr> cron_timer_mgr;
    nlohmann::json config;
    ///数据库入库线程
    ThreadPool db_thread{1};
    static std::shared_ptr<global_content> instance_;
    std::unordered_set<string> m_module_list;
    const vector<TradeSession> m_TradeSession = {{"09:00:00", "11:30:00"},
                                                 {"13:00:00", "15:31:00"},
                                                 {"21:00:00", "23:00:00"},
                                                 {"23:01:00", "23:59:00"},
                                                 {"00:00:00", "02:30:00"}};
};


#endif //SIM_TRADER_SERVER_TONGLIAN_CONTENT_H
