//
// Created by xyd on 2024/5/23.
//

#ifndef SIM_TRADER_SERVER_CODE_PRICE_THRESHOLD_H
#define SIM_TRADER_SERVER_CODE_PRICE_THRESHOLD_H

#include "common_header.h"
class CodePriceThreshold {
public:
    void Init(int volume_bar_hold_size);

     double get_code_threshold(const string &code);

public:
    bool load_from_config(int volume_bar_hold_size);
/*    int get_last_year_threshold(const string &code);

    void load_last_year_threshold();
    unordered_map<string,int> brief_last_year_threshold_map;*/

    unordered_map<string, std::tuple<int,double>> brief_code_threshold_map;
};


#endif //SIM_TRADER_SERVER_CODE_PRICE_THRESHOLD_H
