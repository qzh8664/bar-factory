//
// Created by admin、 on 2023/5/5.
//

#include <utils/local_string.h>
#include <common/TradeDate.h>
#include <fstream>
#include <utils/system.h>
#include "tick_data_tidy.h"
#include "common/global_content.h"

#define CHECK_AND_SET_NAN(X) if(X=="nan"){X="0";}

string tick_data_tidy::serialization_short(const string &line) {

    auto column_array = local_string::string_split(line, ',');
    string action_day;
    string update_time;
    string &datetime = column_array[0];
    action_day = datetime.substr(0, 10);
    action_day = local_string::_trimAll(action_day, '-');
    update_time = datetime.substr(11, 8);
    auto update_millisec = datetime.substr(20, 3);
    trade_date = action_day;
    if (update_time > "20:00:00" || update_time < "03:00:00") {
        auto it = next_day_map.find(action_day);
        if (it == next_day_map.end()) {
            ec::Date action_date = ec::Date(action_day, "%Y%m%d");
            trade_date = TradeDate::getNextTradeDate(action_date).format("%Y%m%d");
            next_day_map[action_day] = trade_date;
        } else {
            trade_date = it->second;
        }
    }
    string &last_price = column_array[2];
    CHECK_AND_SET_NAN(last_price);
    string highest = column_array[3];
    CHECK_AND_SET_NAN(highest);
    string &lowest = column_array[4];
    CHECK_AND_SET_NAN(lowest);
    string &average = column_array[5];
    CHECK_AND_SET_NAN(average);
    string &volume = column_array[6];
    string &amount = column_array[7];
    string &open_interest = column_array[8];
    string &bid_price1 = column_array[9];
    CHECK_AND_SET_NAN(bid_price1);
    string &bid_volume1 = column_array[10];
    string &ask_price1 = column_array[11];
    CHECK_AND_SET_NAN(ask_price1);
    string &ask_volume1 = column_array[12];
    ask_volume1.pop_back();
/*    SPDLOG_INFO(
            "get trade_date:{} code:{} exchange_id:{} last_price:{} highest:{} lowest:{}update_time:{} update_millisec:{}",
            trade_date, code, exchange_id, last_price, highest, lowest, update_time, update_millisec);*/
    return fmt::format(
            "{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}",
            trade_date,
            code,
            exchange_id,
            exchange_id,
            last_price,
            0,
            0,
            0,
            0,
            highest,
            lowest,
            volume,
            amount,
            open_interest,
            0, 0, 0, 0, 0, 0, update_time, update_millisec, bid_price1, bid_volume1, ask_price1, ask_volume1,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, average, action_day);
}

string tick_data_tidy::serialization_long(const string &line) {
    auto column_array = local_string::string_split(line, ',');
    string action_day;
    string update_time;
    string &datetime = column_array[0];
    action_day = datetime.substr(0, 10);
    action_day = local_string::_trimAll(action_day, '-');
    update_time = datetime.substr(11, 8);
    auto update_millisec = datetime.substr(20, 3);
    trade_date = action_day;
    if (update_time > "20:00:00" || update_time < "03:00:00") {
        ec::Date action_date = ec::Date(action_day, "%Y%m%d");
        trade_date = TradeDate::getNextTradeDate(action_date).format("%Y%m%d");
    }
    string &last_price = column_array[2];
    CHECK_AND_SET_NAN(last_price);
    string highest = column_array[3];
    CHECK_AND_SET_NAN(highest);
    string &lowest = column_array[4];
    CHECK_AND_SET_NAN(lowest);
    string &average = column_array[5];
    CHECK_AND_SET_NAN(average);
    string &volume = column_array[6];
    string &amount = column_array[7];
    string &open_interest = column_array[8];
    string &bid_price1 = column_array[9];
    CHECK_AND_SET_NAN(bid_price1);
    string &bid_volume1 = column_array[10];
    string &ask_price1 = column_array[11];
    CHECK_AND_SET_NAN(ask_price1);
    string &ask_volume1 = column_array[12];

    string &bid_price2 = column_array[13];
    CHECK_AND_SET_NAN(bid_price1);
    string &bid_volume2 = column_array[14];
    string &ask_price2 = column_array[15];
    CHECK_AND_SET_NAN(ask_price1);
    string &ask_volume2 = column_array[16];

    string &bid_price3 = column_array[17];
    CHECK_AND_SET_NAN(bid_price1);
    string &bid_volume3 = column_array[18];
    string &ask_price3 = column_array[19];
    CHECK_AND_SET_NAN(ask_price1);
    string &ask_volume3 = column_array[20];

    string &bid_price4 = column_array[21];
    CHECK_AND_SET_NAN(bid_price1);
    string &bid_volume4 = column_array[22];
    string &ask_price4 = column_array[23];
    CHECK_AND_SET_NAN(ask_price1);
    string &ask_volume4 = column_array[24];

    string &bid_price5 = column_array[25];
    CHECK_AND_SET_NAN(bid_price1);
    string &bid_volume5 = column_array[26];
    string &ask_price5 = column_array[27];
    CHECK_AND_SET_NAN(ask_price1);
    string &ask_volume5 = column_array[28];
    ask_volume5.pop_back();
    return fmt::format(
            "{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}",
            trade_date,
            code,
            exchange_id,
            exchange_id,
            last_price,
            0,
            0,
            0,
            0,
            highest,
            lowest,
            volume,
            amount,
            open_interest,
            0, 0, 0, 0, 0, 0, update_time, update_millisec,
            bid_price1, bid_volume1, ask_price1, ask_volume1,
            bid_price2, bid_volume2, ask_price2, ask_volume2,
            bid_price3, bid_volume3, ask_price3, ask_volume3,
            bid_price4, bid_volume4, ask_price4, ask_volume4,
            bid_price5, bid_volume5, ask_price5, ask_volume5,
            average, action_day);
}

void tick_data_tidy::put_to_file(const string &line) {
    auto fd_it = fd_map.find(trade_date);
    if (fd_it == fd_map.end()) {
        auto file_path = fmt::format("{}/{}/tick_his_info_{}.csv",
                                     base_dir,
                                     trade_date.substr(0, 4),
                                     trade_date);
        fd_map[trade_date] = std::ofstream();
        fd_it = fd_map.find(trade_date);
        fd_it->second.open(file_path, ios::app);
        SPDLOG_INFO("open file:{}", file_path);
    }
    fd_it->second << line << std::endl;
}

void tick_data_tidy::on_line(const string &line) {
    string result;
    if (exchange_id == "INE" || exchange_id == "SHFE") {
        result = serialization_long(line);
    } else {
        result = serialization_short(line);
    }
    put_to_file(result);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("please run as ./tick_data_tidy exchange_id file_path\n");
        exit(-1);
    }
    std::string exchange_id = argv[1];
    std::string file_path = argv[2];
    global_content::GetInstance().init();
    TradeDate::init();
    if (!system_func::file_exists_check(file_path)) {
        std::cout << "file not exists:" << file_path << std::endl;
        return 0;
    }
    auto code = local_string::get_file_name(file_path);
    std::ifstream ifs(file_path, std::ifstream::in);
    tick_data_tidy data_tidy(exchange_id, code);
    char line[1024];
    ifs.getline(line, 1024);
    do {
        memset(line, 0, 1024);
        ifs.getline(line, 1024);
        if (ifs.eof())
            break;
        data_tidy.on_line(line);
    } while (true);
    return 0;
}