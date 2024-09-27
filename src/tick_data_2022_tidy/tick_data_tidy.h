//
// Created by admin、 on 2023/5/5.
//

#ifndef SIM_TRADER_SERVER_TICK_DATA_TIDY_H
#define SIM_TRADER_SERVER_TICK_DATA_TIDY_H

#include <memory>
#include <utility>
#include "common_header.h"


class tick_data_tidy {
public:
    tick_data_tidy(string ExchangeId,string Code)
    :exchange_id(std::move(ExchangeId)),code(std::move(Code)){};
    void on_line(const string &line);

private:
    string serialization_long(const string &line);

    string serialization_short(const string &line);

    void put_to_file(const string &line);

private:
    const string base_dir = "/data1/tick_csv_test/";
    string exchange_id;
    string code;
    string trade_date;
    unordered_map<string, string> next_day_map;
    unordered_map<string, std::ofstream> fd_map;
};


#endif //SIM_TRADER_SERVER_TICK_DATA_TIDY_H
