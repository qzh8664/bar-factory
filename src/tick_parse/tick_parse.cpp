#include <string>
#include <fstream>
#include <spdlog/spdlog.h>
#include <utils/system.h>
#include <tick_parse/common/global_content.h>
#include <utils/InstrumentTradeConfig.h>
#include <tick_parse/common/TradeDate.h>
#include <tick_parse/module/class_factory.h>
#include <utils/run_timer.h>
#include "csv_reader.h"
#include "tick_parse/module_detail/volume_parser.h"
#include "common/tick_struct.h"

bool is_effect_module(const string &module_name) {
    auto &module_set = global_content::GetInstance().get_module_list();
    auto it = module_set.find(module_name);
    return !(it == module_set.end());
}

void InitModule() {
    auto obj_list = ClassFactory::get_instance_list();
    for (const auto &obj:obj_list) {
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        obj->Init();
    }
}

void EndModule(const string &end_time) {
    SPDLOG_INFO("EndModule  time:{}", end_time);
    auto obj_list = ClassFactory::get_instance_list();
    for (const auto &obj:obj_list) {
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        obj->session_end(end_time);
    }
}

void process(const tick_detail_info &detail) {
    auto obj_list = ClassFactory::get_instance_list();
    for (const auto &obj:obj_list) {
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        obj->on_tick(detail);
    }
}

void process_new_tick(const std::string &trade_day) {
    auto year = trade_day.substr(0, 4);
    auto csv_file_path = global_content::GetInstance().get_config()["csv_file_path"].get<string>();
    std::string tick_path = fmt::format("{}/{}/", csv_file_path, year);
    std::string tick_info_path = fmt::format("{}/tick_info_{}.csv", tick_path, trade_day);
    if (!system_func::file_exists_check(tick_info_path)) {
        SPDLOG_INFO("new csv file:{} not exist", tick_info_path);
        return;
    }
    system_func::_sysmkdir(tick_info_path);
    io::CSVReader<46> reader(tick_info_path);
    std::ifstream ifs(tick_info_path, std::ifstream::in);
    volume_parser parser;
    parser.Init();
    int count = 0;
    tick_detail_info detail;
    SPDLOG_INFO("parse begin");
    char buff[100];
    while (true) {
        try {
//            ADD_RUN_TIMER;
            if (!reader.get_next_row()) break;
            detail.trade_day = trade_day;
//            reader.parse_pos_date(0, detail.trade_day);
            reader.parse_pos_date(18, detail.update_time);
            reader.parse_pos_date(9, detail.volume);
            reader.parse_pos_date(11, detail.open_interest);
            reader.parse_pos_date(5, detail.pre_open_interest);
            reader.parse_pos_date(42, detail.code);
            reader.parse_pos_date(2, detail.last_price);
            reader.parse_pos_date(10, detail.money);
            reader.parse_pos_date(20, detail.bid_price);
            reader.parse_pos_date(21, detail.bid_volume);
            reader.parse_pos_date(22, detail.ask_price);
            reader.parse_pos_date(23, detail.ask_volume);
            reader.parse_pos_date(13, detail.settle_price);
            if (detail.volume == 0) continue;
            detail.exchange = InstrumentTradeConfig::GetExchange(detail.code);
            if (detail.update_time > "20:00") {
                detail.action_day = TradeDate::getLastTradeDate().format("%Y%m%d");
            } else if (detail.update_time < "05:00") {
                detail.action_day = TradeDate::GetMonringDay();
            } else {
                detail.action_day = TradeDate::getTradeDate().format("%Y%m%d");;
            }
            TradeDate::SetActionDay(detail.action_day);
            process(detail);
        } catch (io::error::with_column_content &err) {
            SPDLOG_ERROR("get with_column_content :{}", err.column_content);
            continue;
        } catch (io::error::with_column_name &err) {
            SPDLOG_ERROR("get column_name :{}", err.column_name);
            continue;
        } catch (::io::error::too_few_columns &err) {
            SPDLOG_ERROR("ctp_app too_few_columns err info :{}", err.what());
            continue;
        }
        catch (ctp_app::CtpError &err) {
            SPDLOG_ERROR("ctp_app err info :{}", err.what());
            continue;
        } catch (...) {
            SPDLOG_ERROR("get unknow exception continue");
            continue;
        }
//        LOG_TIMER
//        RESET_RUN_TIMER
    }
}

void process_old_tick(const std::string &trade_day) {
    auto year = trade_day.substr(0, 4);
    auto csv_file_path = global_content::GetInstance().get_config()["csv_file_path"].get<string>();
    std::string tick_path = fmt::format("{}/{}/", csv_file_path, year);
    std::string app_path = system_func::GetProcRunPath();
    std::string tick_info_path = fmt::format("{}/tick_his_info_{}.csv", tick_path, trade_day);
    if (!system_func::file_exists_check(tick_info_path)) {
        SPDLOG_INFO("old csv file:{} not exist", tick_info_path);
        return;
    }
    io::CSVReader<44> reader(tick_info_path);
    std::ifstream ifs(tick_info_path, std::ifstream::in);
    volume_parser parser;
    parser.Init();
    tick_detail_info detail;
    while (true) {
        try {
            if (!reader.get_next_row()) break;
            detail.trade_day = trade_day;
//            reader.parse_pos_date(0, detail.trade_day);
            reader.parse_pos_date(20, detail.update_time);
            reader.parse_pos_date(11, detail.volume);
            reader.parse_pos_date(13, detail.open_interest);
            reader.parse_pos_date(1, detail.code);
            reader.parse_pos_date(4, detail.last_price);
            reader.parse_pos_date(12, detail.money);
            reader.parse_pos_date(15, detail.settle_price);
            reader.parse_pos_date(7, detail.pre_open_interest);
            reader.parse_pos_date(22, detail.bid_price);
            reader.parse_pos_date(23, detail.bid_volume);
            reader.parse_pos_date(24, detail.ask_price);
            reader.parse_pos_date(25, detail.ask_volume);
            if (detail.volume == 0) continue;
            detail.exchange = InstrumentTradeConfig::GetExchange(detail.code);
            if (detail.update_time > "20:00") {
                detail.action_day = TradeDate::getLastTradeDate().format("%Y%m%d");
            } else if (detail.update_time < "05:00") {
                detail.action_day = TradeDate::GetMonringDay();
            } else {
                detail.action_day = TradeDate::getTradeDate().format("%Y%m%d");;
            }
            TradeDate::SetActionDay(detail.action_day);

            process(detail);

        } catch (io::error::with_column_content &err) {
            SPDLOG_ERROR("get with_column_content :{}", err.column_content);
            continue;
        } catch (io::error::with_column_name &err) {
            SPDLOG_ERROR("get column_name :{}", err.column_name);
            continue;
        } catch (::io::error::too_few_columns &err) {
            SPDLOG_ERROR("ctp_app too_few_columns err info :{}", err.what());
            continue;
        }
        catch (ctp_app::CtpError &err) {
            SPDLOG_ERROR("ctp_app err info :{}", err.what());
            continue;
        } catch (...) {
            SPDLOG_ERROR("get unknow exception continue");
            continue;
        }
        LOG_TIMER
        RESET_RUN_TIMER
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("please run as tick_parse {trade_day} example: 20230101\n");
        exit(-1);
    }
    std::string trade_day = argv[1];
    if (trade_day.size() != 8) {
        printf("please run as tick_parse {trade_day} example: 20230101\n");
        exit(-1);
    }

    global_content::GetInstance().init();
    InstrumentTradeConfig::Init();
//    return 0;
    TradeDate::SetTradeDate(trade_day);
    TradeDate::init();
    auto last_trade_day = TradeDate::getLastTradeDate();
    TradeDate::SetActionDay(last_trade_day.format("%Y%m%d"));
    auto moning_date = (last_trade_day +
                        ec::Duration(1, ec::Duration::Day)).format("%Y%m%d");
    TradeDate::SetMonringDay(moning_date);
//    auto list = InstrumentTradeConfig::get_dur_trade_minute_str
//            ("rb2310", "10:15", "10:31");
//    for(const auto& it :list){
//        cout << it << endl;
//    }
//    return 0;

    InitModule();
    process_new_tick(trade_day);
    process_old_tick(trade_day);
    SPDLOG_INFO("parse end");
    auto &db_thread = global_content::GetInstance().get_db_thread();
    while (db_thread.TaskCount() != 0) {
        this_thread::sleep_for(std::chrono::seconds(1));
    }
    this_thread::sleep_for(std::chrono::seconds(1));
    for (auto &end_time:InstrumentTradeConfig::get_all_end_time()) {
        EndModule(end_time.format("%H:%M:%S"));
    }
    return 0;
}