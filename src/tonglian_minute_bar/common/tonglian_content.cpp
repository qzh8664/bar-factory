//
// Created by admin、 on 2023/3/21.
//

#include <utils/system.h>
#include <fstream>
#include <mongocxx/instance.hpp>
#include "tonglian_content.h"
#include "spdlog/sinks/daily_file_sink.h"
#include "common_header.h"

std::shared_ptr<tonglian_content> tonglian_content::instance_ = nullptr;

tonglian_content &tonglian_content::GetInstance() {
    static std::once_flag s_flag;
    std::call_once(s_flag, [&]() {
        instance_ = std::make_shared<tonglian_content>();
    });
    return *instance_;
}

void tonglian_content::init() {
    try {
        ///配置初始化
        string app_path = system_func::GetProcRunPath();
        auto exe_name = system_func::GetExeName();
        auto config_path = fmt::format("{}/../conf/{}.json", app_path, exe_name);
        InitConfig(config_path);
        ///初始化日志
        InitLog();
        InitMongo();
        ///初始化定时任务线程
        initCronTab();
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
void tonglian_content::initCronTab() {
    //初始化定时器
    if (cron_timer_mgr == nullptr) {
        cron_timer_mgr = std::make_shared<CronTimer::TimerMgr>();
    }
    cron_timer_mgr->Stop();
    cron_timer_mgr->Start(true);
}

void tonglian_content::StopCronTab() {
    //初始化定时器
    if (cron_timer_mgr != nullptr) {
        cron_timer_mgr->Stop();
    }
}

void tonglian_content::RunLoopTask(const CronTimer::CRON_FUNC_CALLBACK &func, uint64_t second) {
    ENTER_FUNCTION;
    auto time_format = fmt::format("0/{} * * * * * *", second);
    cron_timer_mgr->AddTimer(time_format, func);
}

void tonglian_content::AddTimer(const string &cron_tab_time, const function<void()> &func) {
    cron_timer_mgr->AddTimer(cron_tab_time, func);
}
void tonglian_content::InitConfig(const std::string &config_path) {
    std::cout << " enter InitYamlConfig config_path:" << config_path << std::endl;
    config.clear();
    ifstream fin(config_path);
    fin >> config;
    std::cout << " end InitYamlConfig config_path:" << config_path << std::endl;
}

void tonglian_content::InitLog() {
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


mongocxx::pool::entry tonglian_content::GetMongodbConn() {
    if (mongodb_pool == nullptr) {
        CTP_ABORT("MONGODB 未配置")
    }
    return mongodb_pool->acquire();
}

mongocxx::pool::entry tonglian_content::GetMongoCommonDbConn() {
    if (common_mongodb_pool == nullptr) {
        CTP_ABORT("MONGODB 未配置")
    }
    return common_mongodb_pool->acquire();
}

void tonglian_content::InitMongo() {
    ENTER_FUNCTION;
    if (!config.contains("mongodb")) {
        mongodb_pool = nullptr;
        return;
    }
    std::string mongodb_url = config["mongodb"]["uri"].get<std::string>();
    SPDLOG_INFO("GET mongodb_url:{}", mongodb_url);
    try {
        mongocxx::instance instance{};
        SPDLOG_INFO("connect to mongodb:{}", mongodb_url);
        mongodb_pool = std::make_shared<mongocxx::pool>(mongocxx::uri(mongodb_url));
        //增加查询交易日公共库
        std::string common_mongodb_url = config["mongodb"]["common_uri"].get<std::string>();
        SPDLOG_INFO("connect to common_mongodb:{} ", common_mongodb_url);
        common_mongodb_pool = std::make_shared<mongocxx::pool>(mongocxx::uri(common_mongodb_url));
    } catch (exception &e) {
        SPDLOG_ERROR("InitMongo ERROR msg:{}", e.what());
    }
    EXIT_FUNCTION;
}
