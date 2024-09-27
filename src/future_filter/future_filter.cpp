//
// Created by admin、 on 2023/3/20.
//
#include <utils/system.h>
#include <spdlog/spdlog.h>
#include <fstream>
#include <cstring>

#define BASE_PATH "/data1/"

bool check_if_future(char *line) {
    auto length = strlen(line);
    auto this_pos = length - 1;
    auto split_count = 0, start_pos = 0, end_pos = 0;
    while (this_pos > 0) {
        if (line[this_pos] == ',') {
            split_count++;
        } else {
            this_pos--;
            continue;
        }
        if (split_count == 3) {
            end_pos = this_pos - 1;
        } else if (split_count == 4) {
            start_pos = this_pos + 1;
            break;
        }
        this_pos--;
    }
    auto future_length = end_pos - start_pos + 1;
    return future_length == 5 || future_length == 6;
}

bool check_old_if_future(char *line) {
    auto length = strlen(line);
    auto this_pos = 0;
    auto split_count = 0, start_pos = 0, end_pos = 0;
    while (this_pos < length - 1) {
        if (line[this_pos] == ',') {
            split_count++;
        } else {
            this_pos++;
            continue;
        }
        if (split_count == 2) {
            end_pos = this_pos - 1;
            break;
        } else if (split_count == 1) {
            start_pos = this_pos + 1;
        }
        this_pos++;
    }
    auto future_length = end_pos - start_pos + 1;
    return future_length == 5 || future_length == 6;
}

void process_old_future(std::string &trade_day, const std::string &tick_info_path, std::ofstream &ofs) {
    if (!system_func::file_exists_check(tick_info_path)) {
        return;
    }
    std::ifstream ifs(tick_info_path, std::ifstream::in);
    char line[1024];
    do {
        memset(line, 0, 1024);
        ifs.getline(line, 1024);
        if (ifs.eof())
            break;

        if (check_old_if_future(line)) {
            ofs << line << std::endl;
        }
    } while (true);
}

void process_new_future(std::string &trade_day) {
    printf("process_new_future trade_day:%s\n", trade_day.c_str());
    std::string app_path = system_func::GetProcRunPath();
    std::string tick_info_path = fmt::format("{}/tick_info_{}.csv", BASE_PATH, trade_day);
    if (!system_func::file_exists_check(tick_info_path)) {
        printf("tick_info_path:%s not exists\n", tick_info_path.c_str());
        return;
    }
    std::ifstream ifs(tick_info_path, std::ifstream::in);
    std::ofstream m_ofs;
    auto year = trade_day.substr(0, 4);
    std::string csv_path = fmt::format("{}/tick_csv/{}/", BASE_PATH, year);
    std::string tick_out_file = fmt::format("{}/tick_info_{}.csv", csv_path, trade_day);
    printf("tick_out_file:%s\n", tick_out_file.c_str());
    m_ofs.open(tick_out_file, std::ios::out | std::ios::trunc);
    m_ofs.close();
    m_ofs.open(tick_out_file, std::ios::app);
    char line[1024];
    do {
        memset(line, 0, 1024);
        ifs.getline(line, 1024);
        if (ifs.eof())
            break;
        if (check_if_future(line)) {
            m_ofs << line << std::endl;
        }
    } while (true);
    m_ofs.close();
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("please run as future_filter {trade_day} example: 20230101\n");
        exit(-1);
    }
    std::string trade_day = argv[1];
    if (trade_day.size() != 8) {
        printf("please run as future_filter {trade_day} example: 20230101\n");
        exit(-1);
    }
    printf("process_new_future begin\n");
    process_new_future(trade_day);
    printf("process_new_future end\n");
    auto year = trade_day.substr(0, 4);
    std::string csv_path = fmt::format("{}/tick_csv/{}/", BASE_PATH, year);
    system_func::_sysmkdir(csv_path);
    std::string tick_out_file = fmt::format("{}/tick_his_info_{}.csv", csv_path, trade_day);
    std::ofstream ofs;
    ofs.open(tick_out_file, std::ios::out | std::ios::trunc);
    ofs.close();
    ofs.open(tick_out_file, std::ios::app);
    std::vector<std::string> file_list = {"shfe", "cffex", "czce", "ine", "dce", "gfex"};
    std::string app_path = system_func::GetProcRunPath();
    for (auto &file: file_list) {
        std::string tick_info_path = fmt::format("{}/{}_{}.csv",
                                                 app_path, file, trade_day);
        process_old_future(trade_day, tick_info_path, ofs);
    }
    ofs.close();
    return 0;
}