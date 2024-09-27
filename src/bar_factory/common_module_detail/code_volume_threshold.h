//
// Created by admin、 on 2023/3/21.
//

#ifndef SIM_TRADER_SERVER_CODE_VOLUME_THRESHOLD_H
#define SIM_TRADER_SERVER_CODE_VOLUME_THRESHOLD_H

#include "common_header.h"

class code_volume_threshold {
public:
    void Init(int volume_bar_hold_size = 100);

    int get_code_threshold(const string &code);
public:
    unordered_map<string, int> brief_code_threshold_map;
};


#endif //SIM_TRADER_SERVER_CODE_VOLUME_THRESHOLD_H
