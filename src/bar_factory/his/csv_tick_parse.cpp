#include <string>
#include <fstream>
#include <spdlog/spdlog.h>
#include <utils/system.h>
#include <tick_common/global_content.h>
#include <utils/InstrumentTradeConfig.h>
#include <tick_common/TradeDate.h>
#include <module/class_factory.h>
#include <utils/run_timer.h>
#include <utils/local_string.h>
#include <common/trade_context.h>
#include <utils/process_lock.h>
#include "csv_reader.h"
#include "tick_common/tick_struct.h"
//#include "csv_tick_parse/module_detail/csv_volume_parser.h"
//#include "common/tick_struct.h"
#include "float.h"

bool check_out_of_time(tick_detail_info &detail){
    if(detail.update_time >"02:40:00" && detail.update_time < "08:59:00"){
        return true;
    }
    if(detail.update_time > "15:15:00" && detail.update_time < "20:59:00"){
        return true;
    }
    if(detail.update_time > "15:00:00" && detail.exchange != "CFFEX" && detail.update_time < "20:59:00"){
        return true;
    }
    return false;
}
std::unordered_map<string,std::tuple<string,int>> code_tick_update_time_times;
void set_code_update_time_times_t(tick_detail_info &detail) {
    if (detail.exchange != "CZCE") return;
    if (code_tick_update_time_times.find(detail.code) == code_tick_update_time_times.end()) {
        code_tick_update_time_times[detail.code] = std::make_tuple(detail.update_time, 0);
        detail.millisecond = 0;
    }else{
        if (std::get<0>(code_tick_update_time_times[detail.code]) == detail.update_time) {
            if(std::get<1>(code_tick_update_time_times[detail.code])<500){
                std::get<1>(code_tick_update_time_times[detail.code]) += 500;
            }else {
                std::get<1>(code_tick_update_time_times[detail.code]) += 100;
            }
            detail.millisecond = std::get<1>(code_tick_update_time_times[detail.code]) ;
        } else {
            code_tick_update_time_times[detail.code] = std::make_tuple(detail.update_time, 0);
            detail.millisecond = 0;
        }
    }
}
bool IsTradeTime(const string &this_time_str) {
    vector<TradeSession> TradeSession_date = {{"08:59:00", "11:30:00"},
                                              {"13:00:00", "15:00:00"},
                                              {"20:29:00", "23:00:00"},
                                              {"23:01:00", "23:59:00"},
                                              {"00:00:00", "02:30:00"}};
    for (auto &session:TradeSession_date) {
        if (this_time_str <= session.end_time && this_time_str >= session.start_time) {
            return true;
        }
    }
    return false;
}

bool is_effect_module(const string &module_name) {
    auto &module_set = global_content::GetInstance().get_module_list();
    auto it = module_set.find(module_name);
    return !(it == module_set.end());
}

void InitModule() {
    SPDLOG_INFO("InitModule begin");
    auto obj_list = ClassFactory::get_instance_list();
    SPDLOG_INFO("get_instance_list end,size:{}",obj_list.size());
    for (const auto &obj:obj_list) {
        SPDLOG_INFO("in loop");
        SPDLOG_INFO("check module_name :{}",obj->get_module_name());
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        SPDLOG_INFO("module_name :{} init",obj->get_module_name());
        obj->Init();
    }
    SPDLOG_INFO("InitModule end");
}

void EndModule() {
    auto obj_list = ClassFactory::get_instance_list();
    for (const auto &obj:obj_list) {
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        obj->session_end("");
    }
}

void process(tick_detail_info &detail) {
    auto obj_list = ClassFactory::get_instance_list();
    for (const auto &obj:obj_list) {
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        obj->on_tick(detail);
    }
}

void wait_process_finish() {
    auto obj_list = ClassFactory::get_instance_list();
    for (const auto &obj:obj_list) {
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        obj->wait_task_finish();
    }
}
bool process_tq_tick(const std::string &trade_day) {
    ENTER_FUNCTION_INFO;
    auto year = trade_day.substr(0, 4);
    auto csv_file_path = global_content::GetInstance().get_config()["csv_file_path"].get<string>();
    std::string tick_path = fmt::format("{}/{}/", csv_file_path, year);
    std::string tick_info_path = fmt::format("{}/tq_tick_info_{}.csv", tick_path, trade_day);
    if (!system_func::file_exists_check(tick_info_path)) {
        SPDLOG_INFO("new csv file:{} not exist", tick_info_path);
        EXIT_FUNCTION_INFO;
        return false;
    }
    auto file_size = common::getFileSize(tick_info_path.c_str());
    if(file_size <100){
        SPDLOG_INFO("new csv file:{} is too small", tick_info_path);
        return false;
    }
    system_func::_sysmkdir(tick_info_path);
    io::CSVReader<11> reader(tick_info_path);
    std::ifstream ifs(tick_info_path, std::ifstream::in);

    tick_detail_info detail;
    SPDLOG_INFO("parse begin");
    while (true) {
        try {
//            ADD_RUN_TIMER;
            if (!reader.get_next_row()) break;
            detail.trade_day = trade_day;
            string trade_time;
            reader.parse_pos_date(0, trade_time);
            detail.update_time = trade_time.substr(11,8);
            auto act_day = trade_time.substr(0,10);
            detail.action_day = local_string::removeChar(act_day,'-');
            auto update_millisec  = trade_time.substr(20,3);
            detail.millisecond = std::stoi(update_millisec);
            reader.parse_pos_date(2, detail.volume);
            reader.parse_pos_date(4, detail.open_interest);
            detail.pre_open_interest = detail.open_interest;
            string tq_symbol;
            reader.parse_pos_date(9, tq_symbol);
            auto split_code = local_string::string_split(tq_symbol,".");
            if(split_code.size() !=2) continue;
            detail.code = split_code[1];
            detail.exchange = split_code[0];
            if(check_out_of_time(detail)) continue;
            reader.parse_pos_date(1, detail.last_price);
            reader.parse_pos_date(3, detail.money);
            reader.parse_pos_date(5, detail.bid_price);
            reader.parse_pos_date(6, detail.bid_volume);
            reader.parse_pos_date(7, detail.ask_price);
            reader.parse_pos_date(8, detail.ask_volume);
            detail.settle_price = 0;
            if(detail.last_price == 0 ||detail.volume == 0) continue;
            TradeDate::SetActionDay(detail.action_day);
            set_code_update_time_times_t(detail);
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
    EXIT_FUNCTION_INFO;
    return true;
}

void process_new_tick(const std::string &trade_day) {
    ENTER_FUNCTION_INFO;
    auto year = trade_day.substr(0, 4);
    auto csv_file_path = global_content::GetInstance().get_config()["csv_file_path"].get<string>();
    std::string tick_path = fmt::format("{}/{}/", csv_file_path, year);
    std::string tick_info_path = fmt::format("{}/tick_info_{}.csv", tick_path, trade_day);
    if (!system_func::file_exists_check(tick_info_path)) {
        SPDLOG_INFO("new csv file:{} not exist", tick_info_path);
        EXIT_FUNCTION_INFO;
        return;
    }
    auto file_size = common::getFileSize(tick_info_path.c_str());
    if(file_size <100){
        SPDLOG_INFO("new csv file:{} is too small", tick_info_path);
        return;
    }
    system_func::_sysmkdir(tick_info_path);
    io::CSVReader<46> reader(tick_info_path);
    std::ifstream ifs(tick_info_path, std::ifstream::in);

    tick_detail_info detail;
    SPDLOG_INFO("parse begin");
    while (true) {
        try {
//            ADD_RUN_TIMER;
            if (!reader.get_next_row()) break;
            detail.trade_day = trade_day;
//            reader.parse_pos_date(0, detail.trade_day);
            reader.parse_pos_date(18, detail.update_time);
            reader.parse_pos_date(19, detail.millisecond);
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
            if (detail.volume == 0 || detail.volume == DBL_MAX) continue;
            detail.exchange = InstrumentTradeConfig::GetExchange(detail.code);
            if (detail.update_time > "20:00") {
                detail.action_day = TradeDate::getLastTradeDate().format("%Y%m%d");
            } else if (detail.update_time < "05:00") {
                detail.action_day = TradeDate::GetMonringDay();
            } else {
                detail.action_day = TradeDate::getTradeDate().format("%Y%m%d");;
            }
            if(check_out_of_time(detail)) continue;
            TradeDate::SetActionDay(detail.action_day);
            set_code_update_time_times_t(detail);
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
    EXIT_FUNCTION_INFO;
}

bool process_old_tick(const std::string &trade_day) {
    ENTER_FUNCTION_INFO;
    auto year = trade_day.substr(0, 4);
    auto csv_file_path = global_content::GetInstance().get_config()["csv_file_path"].get<string>();
    std::string tick_path = fmt::format("{}/{}/", csv_file_path, year);
    std::string app_path = system_func::GetProcRunPath();
    std::string tick_info_path = fmt::format("{}/tick_his_info_{}.csv", tick_path, trade_day);
    if (!system_func::file_exists_check(tick_info_path)) {
        SPDLOG_INFO("old csv file:{} not exist", tick_info_path);
        return false;
    }else{
        SPDLOG_INFO("old csv file:{}  exist", tick_info_path);
    }
    auto file_size = common::getFileSize(tick_info_path.c_str());
    if(file_size <100){
        SPDLOG_INFO("old csv file:{} is too small", tick_info_path);
        return false;
    }
    io::CSVReader<44> reader(tick_info_path);
    std::ifstream ifs(tick_info_path, std::ifstream::in);
//    volume_parser parser;
//    parser.Init();
    tick_detail_info detail;
    while (true) {
        try {
            if (!reader.get_next_row()) break;
            detail.trade_day = trade_day;
//            reader.parse_pos_date(0, detail.trade_day);
            reader.parse_pos_date(20, detail.update_time);
            reader.parse_pos_date(21, detail.millisecond);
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
            if(check_out_of_time(detail)) continue;
            TradeDate::SetActionDay(detail.action_day);
            set_code_update_time_times_t(detail);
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
    EXIT_FUNCTION_INFO;
    return true;
}

void translator_code(string &code) {
    if(!InstrumentTradeConfig::is_config_code(code)){
        transform(code.begin(),code.end(),code.begin(),::tolower);
    }
}

bool process_feather_tick(const std::string &trade_day) {
    auto year = trade_day.substr(0, 4);
    auto csv_file_path = global_content::GetInstance().get_config()["csv_file_path"].get<string>();
    std::string tick_path = fmt::format("{}/{}/", csv_file_path, year);
    std::string app_path = system_func::GetProcRunPath();
    std::string tick_info_path = fmt::format("{}/tick_feather_{}.csv", tick_path, trade_day);
    if (!system_func::file_exists_check(tick_info_path)) {
        SPDLOG_INFO("feather csv file:{} not exist", tick_info_path);
        return false;
    }
    auto file_size = common::getFileSize(tick_info_path.c_str());
    if(file_size <1000){
        SPDLOG_INFO("feather csv file:{} is too small", tick_info_path);
        return false;
    }
    io::CSVReader<11> reader(tick_info_path);
    std::ifstream ifs(tick_info_path, std::ifstream::in);
//    volume_parser parser;
//    parser.Init();
    string update_time;
    tick_detail_info detail;
    while (true) {
        try {
            double temp;
            if (!reader.get_next_row()) break;
            detail.trade_day = trade_day;
//            reader.parse_pos_date(0, detail.trade_day);
            reader.parse_pos_date(1, update_time);
            detail.update_time = update_time.substr(11, 8);
            string update_millisec = "0";
            if (update_time.size() == 23) {
                update_millisec = update_time.substr(20, 3);
            }
            detail.millisecond = std::stoi(update_millisec);
            reader.parse_pos_date(4, temp);
            detail.volume = static_cast<int>(temp);
            reader.parse_pos_date(5, temp);
            detail.open_interest = static_cast<int64_t>(temp);
            reader.parse_pos_date(0, detail.code);
            translator_code(detail.code);
            reader.parse_pos_date(2, detail.last_price);
            reader.parse_pos_date(6, detail.money);
            detail.settle_price = 0;
            detail.pre_open_interest = detail.open_interest;
            reader.parse_pos_date(8, detail.bid_price);
            reader.parse_pos_date(10, temp);
            detail.bid_volume = static_cast<int>(temp);
            reader.parse_pos_date(7, detail.ask_price);
            reader.parse_pos_date(9, temp);
            detail.ask_volume = static_cast<int>(temp);
            if (!IsTradeTime(detail.update_time)) continue;
            if (detail.volume == 0) continue;
            detail.exchange = InstrumentTradeConfig::GetExchange(detail.code);
            if(detail.exchange == "CZCE"){
                detail.code = common::get_czcz_code(detail.code);
            }
            if (detail.update_time > "20:00") {
                detail.action_day = TradeDate::getLastTradeDate().format("%Y%m%d");
            } else if (detail.update_time < "05:00") {
                detail.action_day = TradeDate::GetMonringDay();
            } else {
                detail.action_day = TradeDate::getTradeDate().format("%Y%m%d");;
            }
            TradeDate::SetActionDay(detail.action_day);
            if(check_out_of_time(detail)) continue;
            set_code_update_time_times_t(detail);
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
            SPDLOG_ERROR("{} {} {} {} {} {} {} {} {} {}",detail.code,detail.update_time,update_time,detail.money,
                         detail.settle_price,detail.volume,detail.last_price,
                         detail.ask_price,detail.bid_price,detail.exchange);
            continue;
        }
        LOG_TIMER
        RESET_RUN_TIMER
    }
    return true;
}

int main(int argc, char *argv[]) {
    std::string trade_day;
    if (argc != 2) {
        trade_day = ec::Date().format("%Y%m%d");
    } else {
        trade_day = argv[1];
        if (trade_day.size() != 8) {
            printf("please run as tick_parse {trade_day} example: 20230101\n");
            exit(-1);
        }
    }
    global_content::GetInstance().init();
    SPDLOG_INFO("contains :{}",global_content::GetInstance().get_config().contains("mongodb"));
    auto common_uri = global_content::GetInstance().get_config()["mongodb"]["common_uri"].get<string>();
    SPDLOG_INFO("{}",common_uri);
    TradeDate::SetTradeDate(trade_day);
    TradeDate::init();
    if(TradeDate::isHolidays(trade_day)) {
        return 0;
    }
    SPDLOG_INFO("1");
    InstrumentTradeConfig::Init(common_uri,TradeDate::getTradeDate().format("%Y-%m-%d"));
//    return 0;
    auto last_trade_day = TradeDate::getLastTradeDate();
    TradeDate::SetActionDay(last_trade_day.format("%Y%m%d"));
    auto moning_date = (last_trade_day +
                        ec::Duration(1, ec::Duration::Day)).format("%Y%m%d");
    TradeDate::SetMonringDay(moning_date);
    SPDLOG_INFO("1");
/*    auto list = InstrumentTradeConfig::get_trade_time_dur_second
            ("ss2403", "00:59:55", "09:02:00");
    auto list2 = InstrumentTradeConfig::get_trade_time_dur_second
            ("ss2403", "10:14:05", "10:30:20");
    cout <<"list1:" << list << "list2:" << list2 <<endl;
    return 0;*/
    InitModule();
    SPDLOG_INFO("1");
    if(!process_tq_tick(trade_day)) {
        if (!process_feather_tick(trade_day)) {
            if (!process_old_tick(trade_day)) {
                process_new_tick(trade_day);
            }
        }
    }
    SPDLOG_INFO("parse end");
/*    auto &db_thread = global_content::GetInstance().get_db_thread();
    while (db_thread.TaskCount() != 0) {
        this_thread::sleep_for(std::chrono::seconds(3));
    }
    this_thread::sleep_for(std::chrono::seconds(3));*/
    EndModule();
    wait_process_finish();
    this_thread::sleep_for(std::chrono::seconds(3));
    return 0;
}