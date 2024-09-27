//
// Created by admin、 on 2021/12/6.
//
#include <utils/system.h>
#include <utils/date.h>
#include <mongocxx/instance.hpp>
#include <utils/InstrumentTradeConfig.h>
#include "common_header.h"
#include "trade_context.h"
#include "spdlog/sinks/daily_file_sink.h"
#include "subscriber.h"
#include "TradeDate.h"

std::shared_ptr<trade_context> trade_context::instance_ = nullptr;

void trade_context::init(const std::string &config_path) {
    try {
        ///配置初始化
        InitConfig(config_path);
        ///初始化日志
        InitLog();
        ///初始化定时任务线程
        initCronTab();
        ///初始化MONGO连接池
        init_mysql();
    } catch (std::exception &e) {
        auto err_msg = fmt::format("ctp_content::init error msg:{}", e.what());
        SPDLOG_ERROR(err_msg);
        std::cout << err_msg << std::endl;
        exit(-1);
    } catch (...) {
        auto err_msg = fmt::format("ctp_content::init error");
        SPDLOG_ERROR(err_msg);
        std::cout << err_msg << std::endl;
        exit(-1);
    }

}

void trade_context::init_data() {
    try {
        m_instrument_info.load_code_detail();
        m_trade.init();
        m_market_data.Init();
    } catch (std::exception &e) {
        auto err_msg = fmt::format("ctp_content::init error msg:{}", e.what());
        SPDLOG_ERROR(err_msg);
        std::cout << err_msg << std::endl;
        exit(-1);
    } catch (...) {
        auto err_msg = fmt::format("ctp_content::init error");
        SPDLOG_ERROR(err_msg);
        std::cout << err_msg << std::endl;
        exit(-1);
    }
}

void trade_context::initCronTab() {
    //初始化定时器
    if (cron_timer_mgr == nullptr) {
        cron_timer_mgr = std::make_shared<CronTimer::TimerMgr>();
    }
    cron_timer_mgr->Stop();
    cron_timer_mgr->Start(true);
/*    cron_timer_mgr->AddTimer("0/5 * * * * * *", [] {
        if (TradeDate::isHolidays()) return;
        if (!trade_context::GetInstance().IsGlobalTradeTime()) return;
        trade_context::GetInstance().get_trade().query_account_profit_task();
    });*/
    auto common_uri = trade_context::GetInstance().config["mongodb"]["common_uri"].get<string>();
    cron_timer_mgr->AddTimer("0 50 08 * * * *", [] { subscriber::subscriber_init(); });
    cron_timer_mgr->AddTimer("0 50 20 * * * *", [] { subscriber::subscriber_init(); });
    cron_timer_mgr->AddTimer("0 25 09 * * * *", [] { subscriber::subscriber_init(); });
    cron_timer_mgr->AddTimer("0 46 08 * * * *",
                             [common_uri] { InstrumentTradeConfig::Init(common_uri); });
    cron_timer_mgr->AddTimer("0 46 20 * * * *",
                             [common_uri] { InstrumentTradeConfig::Init(common_uri); });
    ///增加定时任务,每隔N秒钟,将内存数据DUMP到数据库
    auto &my_config = trade_context::GetInstance().config;
    int dump_cache_interval = 10;
    if (my_config.contains("dump_cache_interval")) {
        dump_cache_interval = my_config["dump_cache_interval"].get<int>();
    }
    auto dump_cache_time = fmt::format("0/{} * * * * * *", dump_cache_interval);
    cron_timer_mgr->AddTimer(dump_cache_time,
                             [] {
                                 if (TradeDate::isHolidays()) return;
                                 if (!trade_context::GetInstance().IsGlobalTradeTime()) return;
                                 trade_context::GetInstance().dump_user_cache();
                             });
}

void trade_context::StopCronTab() {
    //初始化定时器
    if (cron_timer_mgr != nullptr) {
        cron_timer_mgr->Stop();
    }
}

bool trade_context::IsGlobalTradeTime() {
    auto time = ec::Date().format("%H:%M:%S");
    for (auto &session:m_TradeSession) {
        if (time <= session.end_time && time >= session.start_time) {
            return true;
        }
    }
    return false;
}

void trade_context::RunLoopTask(const CronTimer::CRON_FUNC_CALLBACK &func, uint64_t second) {
    ENTER_FUNCTION;
    auto time_format = fmt::format("0/{} * * * * * *", second);
    cron_timer_mgr->AddTimer(time_format, func);
}

trade_context &trade_context::GetInstance() {
    static std::once_flag s_flag;
    std::call_once(s_flag, [&]() {
        instance_ = std::make_shared<trade_context>();
    });
    return *instance_;
}

void trade_context::InitConfig(const std::string &config_path) {
    std::cout << " enter InitYamlConfig config_path:" << config_path << std::endl;
    config.clear();
    ifstream fin(config_path);
    fin >> config;
    m_TradeSession = {{"09:00:00", "11:31:00"},
                      {"13:00:00", "15:31:00"},
                      {"21:00:00", "23:59:59"},
                      {"00:00:00", "02:31:00"}};
    std::cout << " end InitYamlConfig config_path:" << config_path << std::endl;
}

void trade_context::AddTimer(const string &cron_tab_time, const function<void()> &func) {
    cron_timer_mgr->AddTimer(cron_tab_time, func);
}


void trade_context::InitLog() {
    auto exe_name = system_func::GetExeName();
    int level = config["log_level"].get<int>();
    std::string logFile = fmt::format("../log/{}.log", exe_name);
    std::string logName = "sim_trade";

    spdlog::level::level_enum spd_level;
    switch (level) {
        case 0:
            spd_level = spdlog::level::trace;
            break;
        case 1:
            spd_level = spdlog::level::debug;
            break;
        case 2:
            spd_level = spdlog::level::info;
            break;
        case 3:
            spd_level = spdlog::level::warn;
            break;
        case 4:
            spd_level = spdlog::level::err;
            break;
        case 5:
            spd_level = spdlog::level::critical;
            break;
        case 6:
            spd_level = spdlog::level::off;
            break;
        default:
            spd_level = spdlog::level::warn;
            break;
    }
    auto daily_logger = spdlog::daily_logger_mt(logName, logFile, 3, 0);
    daily_logger->flush_on(spdlog::level::info);
    daily_logger->set_level(spd_level);
    spdlog::set_default_logger(daily_logger);
}

/*mysqlpp::Connection &trade_context::get_mysql_conn() {
    auto milli_seconds = ec::Time().getUTCFullMinutes();
    ///如果长时间不操作,做重连操作
    if (milli_seconds > last_get_conn_timestamp + 10) {
        if (!conn.ping()) {
            init_mysql();
        }
    }
    last_get_conn_timestamp = milli_seconds;
    return conn;
}*/
/*unique_ptr<mysqlpp::ScopedConnection> trade_context::get_mysql_conn() {
    return make_unique<mysqlpp::ScopedConnection>(*mysql_pool, true);
}*/

shared_ptr<MysqlConnectPool> trade_context::get_mysql_pool() {
    if (mysql_pool == nullptr) {
        CTP_ABORT("未配置mysql");
    }
    return mysql_pool;
}

void trade_context::init_mysql() {
    ENTER_FUNCTION_INFO;
    if (!config.contains("mysql")) {
        mysql_pool = nullptr;
        return;
    }
    std::string mysql_url = config["mysql"]["ip"].get<std::string>();
    std::string password = config["mysql"]["password"].get<std::string>();
    std::string user = config["mysql"]["user"].get<std::string>();
    std::string Schema = config["mysql"]["schema"].get<std::string>();
    int port = config["mysql"]["port"].get<int>();
    if (mysql_pool != nullptr) {
        mysql_pool = nullptr;
    }
    mysql_pool = make_shared<MysqlConnectPool>(mysql_url, user, password, port, Schema);
    SPDLOG_INFO("mysql_url:{}, user:{}, password:{}, port:{}, Schema:{}", mysql_url, user, password, port, Schema);
    EXIT_FUNCTION_INFO;
}


void trade_context::on_tick(CThostFtdcDepthMarketDataField *pDepthMarketData) {
    m_trade.on_tick(pDepthMarketData);
    m_market_data.on_tick(pDepthMarketData);
}

Investor_cache &trade_context::get_user_cache(const string &account_id) {
    return m_trade.get_user_cache(account_id);
}

mongocxx::pool::entry trade_context::GetMongodbConn() {
    if (mongodb_pool == nullptr) {
        CTP_ABORT("MONGODB 未配置");
    }
    return mongodb_pool->acquire();
};

mongocxx::pool::entry trade_context::GetMongoCommonDbConn() {
    if (common_mongodb_pool == nullptr) {
        CTP_ABORT("MONGODB 未配置");
    }
    return common_mongodb_pool->acquire();
};

void trade_context::InitMongo() {
    ENTER_FUNCTION;
    if (!config.contains("mongodb")) {
        mongodb_pool = nullptr;
        return;
    }
/*    std::string mongodb_url = config["mongodb"]["uri"].get<std::string>();
    SPDLOG_INFO("GET mongodb_url:{}", mongodb_url);*/
    try {
/*        SPDLOG_INFO("connect to mongodb:{}", mongodb_url);
        mongodb_pool = std::make_shared<mongocxx::pool>(mongocxx::uri(mongodb_url));*/
        //增加查询交易日公共库
        std::string common_mongodb_url = config["mongodb"]["common_uri"].get<std::string>();
        common_mongodb_url.append("/?minPoolSize=3&maxPoolSize=3");
        SPDLOG_INFO("connect to common_mongodb:{} ", common_mongodb_url);
        common_mongodb_pool = std::make_shared<mongocxx::pool>(mongocxx::uri(common_mongodb_url));
    } catch (exception &e) {
        SPDLOG_ERROR("InitMongo ERROR msg:{}", e.what());
    }
    EXIT_FUNCTION;
}

/// 增加定时任务,定时批量将内存数据写入MYSQL数据库,不再单独写入
void trade_context::dump_user_cache() {
    return m_trade.dump_user_cache();
}
