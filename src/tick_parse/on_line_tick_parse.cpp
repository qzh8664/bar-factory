//
// Created by admin、 on 2023/4/10.
//
#include <utils/system.h>
#include <tick_parse/common/global_content.h>
#include <utils/InstrumentTradeConfig.h>
#include <tick_parse/md/on_line_md.h>
#include <tick_parse/module/class_factory.h>
#include <tick_parse/md/mongo_subscriber.h>
#include <tick_parse/zmq_conn/zmq_adaptor.h>
#include <tick_parse/common/TradeDate.h>
#include "common_header.h"
#include "bsoncxx/builder/stream/document.hpp"
#include "memory_data_cache/BarTopic.h"

static bool is_effect_module(const string &module_name) {
    auto &module_set = global_content::GetInstance().get_module_list();
    auto it = module_set.find(module_name);
    return !(it == module_set.end());
}

static void TradeAheadEndModule(const string &end_minute) {
    if (TradeDate::isHolidays()) return;
    auto obj_list = ClassFactory::get_instance_list();
    for (const auto &obj: obj_list) {
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        obj->trade_ahead_end(end_minute);
    }
}

static void SessionEndModule(const string &end_minute) {
    if (TradeDate::isHolidays()) return;
    auto obj_list = ClassFactory::get_instance_list();
    for (const auto &obj: obj_list) {
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        obj->session_end(end_minute);
    }
}

static void InitModule() {
    auto obj_list = ClassFactory::get_instance_list();
    for (const auto &obj: obj_list) {
        SPDLOG_INFO("check module {}", obj->get_module_name());
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        SPDLOG_INFO("init module {}", obj->get_module_name());
        obj->Init();
    }
}

static void test(const mongocxx::pool::entry &enter, const string &trade_date) {
    ENTER_FUNCTION_INFO;
    auto cur_now = ec::Date();
    auto cur_day = cur_now.format(DEFAULT_DATE_FORMAT);
    auto nex_day = ec::Date().add(1, ec::Duration::Day).
            format(DEFAULT_DATE_FORMAT);
    auto last_day = ec::Date().add(-1, ec::Duration::Day).
            format(DEFAULT_DATE_FORMAT);
    auto collection = enter->database("share_db")
            .collection("basic_info");
    auto cond_data = bsoncxx::builder::stream::document{}
            << "table" << "future_info"
            << bsoncxx::builder::stream::finalize;
    SPDLOG_INFO("begin find_one");
    auto result = collection.find_one(cond_data.view());
    SPDLOG_INFO("init find_one success");
    if (result->view().empty()) {
        SPDLOG_ERROR("init TradeDate error ,no date in basic_info.trading_calendar");
        return;
    }
}

int main(int argc, char *argv[]) {
    global_content::GetInstance().init();
    auto common_uri = global_content::GetInstance().get_config()["mongodb"]["common_uri"].get<string>();
    InstrumentTradeConfig::Init(common_uri);
    ///TODO TEST BEGIN
/*    TradeDate::SetTradeDate("20240417");
    TradeDate::init();
    InitModule();*/
    ///END
    auto md = std::make_shared<on_line_md>(BAR::CtpConfig(
            global_content::GetInstance().get_config()));
    md->Init();
    global_content::GetInstance().AddTimer("0 50 08 * * * *",
                                           [md] { mongodb_subscriber::subscriber_init(md.get()); });
    global_content::GetInstance().AddTimer("0 50 20 * * * *",
                                           [md] { mongodb_subscriber::subscriber_init(md.get()); });
    global_content::GetInstance().AddTimer("0 25 09 * * * *",
                                           [md] { mongodb_subscriber::subscriber_init(md.get()); });
    auto all_end_time = InstrumentTradeConfig::get_all_session_end_time();
    for (const ec::Date &end_time: all_end_time) {
        auto run_time = fmt::format("10 {} {} * * * *", end_time.minute(), end_time.hour());
        SPDLOG_INFO("reg session end task time:{},crontab time:{}", end_time.format(), run_time);
        global_content::GetInstance().AddTimer(run_time,
                                               [end_time] { SessionEndModule(end_time.format("%H:%M:%S")); });
    }
/*    string home_path = getenv("HOME");
    auto pub_url = fmt::format("ipc://{}/.zmq_ipc_conn//minute_bar_pub.sock", home_path);
    string temp_conn_path = fmt::format("{}/.zmq_ipc_conn", home_path);
    if ((access(temp_conn_path.c_str(), 0)) == -1) {
        system_func::_sysmkdirs(fmt::format("{}/.zmq_ipc_conn", home_path));
    }*/
    ///初始化接受和推送端
    auto &config = global_content::GetInstance().get_config();
    string pub_url = "tcp://*:55555";
    if (config.contains("pub_url")) {
        pub_url = config["pub_url"].get<std::string>();
    }
    SPDLOG_INFO("get the pub_url:{}", pub_url);
    PublisherContain::GetInstance(pub_url);
    ///增加请求接口
    PublisherContain::GetInstance().Init();
    try {
        string server_url = "tcp://*:22222";
        if (config.contains("server_url")) {
            server_url = config["server_url"].get<std::string>();
        }
        zmq_server server(server_url);
        server.Init();
        server.Start();
        SPDLOG_INFO("server start");
        server.wait();
    } catch (zmq::error_t &er) {
        SPDLOG_ERROR("catch error_t num:{} msg{}", er.num(), er.what());
    } catch (exception &e) {
        SPDLOG_ERROR("un know {}", e.what());
    } catch (...) {
        SPDLOG_ERROR("un know");
    }
}