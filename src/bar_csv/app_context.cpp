//
// Created by admin、 on 2023/4/4.
//

//
// Created by admin、 on 2021/12/6.
//
#include <utils/system.h>
#include <utils/date.h>
#include <mongocxx/instance.hpp>
#include "common_header.h"
#include "app_context.h"
#include "spdlog/sinks/daily_file_sink.h"
#include "mongo_subscriber.h"

std::shared_ptr<app_context> app_context::instance_ = nullptr;

void app_context::init(const std::string &config_path) {
    try {
        ///配置初始化
        InitConfig(config_path);
        ///初始化日志
        InitLog();
        ///初始化定时任务线程
        initCronTab();
        ///初始化MONGO连接池
        InitMongo();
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

void app_context::initCronTab() {
    //初始化定时器
    if (cron_timer_mgr == nullptr) {
        cron_timer_mgr = std::make_shared<CronTimer::TimerMgr>();
    }
    cron_timer_mgr->Stop();
    cron_timer_mgr->Start(true);
    cron_timer_mgr->AddTimer("0 50 08 * * * *", [] { mongodb_subscriber::subscriber_init(); });
    cron_timer_mgr->AddTimer("0 50 20 * * * *", [] { mongodb_subscriber::subscriber_init(); });
    cron_timer_mgr->AddTimer("0 25 09 * * * *", [] { mongodb_subscriber::subscriber_init(); });
}

void app_context::StopCronTab() {
    //初始化定时器
    if (cron_timer_mgr != nullptr) {
        cron_timer_mgr->Stop();
    }
}

app_context &app_context::GetInstance() {
    static std::once_flag s_flag;
    std::call_once(s_flag, [&]() {
        instance_ = std::make_shared<app_context>();
    });
    return *instance_;
}

void app_context::InitConfig(const std::string &config_path) {
    std::cout << " enter InitYamlConfig config_path:" << config_path << std::endl;
    config.clear();
    ifstream fin(config_path);
    fin >> config;
    std::cout << " end InitYamlConfig config_path:" << config_path << std::endl;
}

void app_context::AddTimer(const string &cron_tab_time, const function<void()> &func) {
    cron_timer_mgr->AddTimer(cron_tab_time, func);
}


void app_context::InitLog() {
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

mongocxx::pool::entry app_context::GetMongoCommonDbConn() {
    if (common_mongodb_pool == nullptr) {
        CTP_ABORT("MONGODB 未配置");
    }
    return common_mongodb_pool->acquire();
};

void app_context::InitMongo() {
    ENTER_FUNCTION;
    if (!config.contains("mongodb")) {
        common_mongodb_pool = nullptr;
        return;
    }
    try {
        std::string common_mongodb_url = config["mongodb"]["common_uri"].get<std::string>();
        SPDLOG_INFO("connect to common_mongodb:{} ", common_mongodb_url);
        common_mongodb_pool = std::make_shared<mongocxx::pool>(mongocxx::uri(common_mongodb_url));
    } catch (exception &e) {
        SPDLOG_ERROR("InitMongo ERROR msg:{}", e.what());
    }
    EXIT_FUNCTION;
}
