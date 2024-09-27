//
// Created by admin、 on 2022/12/8.
//

#ifndef CTP_TRADE_COMMON_H
#define CTP_TRADE_COMMON_H

#include <stdio.h>
#include <string.h>
#include <string>
#include <unistd.h>
#include <vector>
#include "date.h"

namespace common {
    char *strcpy_s(char *dest, int len, const char *src);

    std::string GetProcRunPath();

    int _sysmkdir(const std::string &dir);

    int _sysmkdirs(const std::string &dir);

    std::string getUserName();

    long GetUniSeq();

    bool isNumber(const std::string &s);

    bool isNumber(const char *s);

    ///获取合约简称
    std::string get_brief_code(const std::string &InstrumentID);
    std::string get_czcz_code(const std::string &InstrumentID);
    size_t getFileSize(const char *fileName);
    std::vector<std::string> split(const std::string &str, char split);

    std::string connectVector(const std::vector<std::string> &list, char sep = '|');

    bool EndWith(const std::string &s, const std::string &sub);

    double Round(double dVal, short iPlaces);

    ///GBK转utf8
    std::string GbkToUtf8(const char *srcstr);

    int64 get_trade_time_sec(const std::string &begin_time, const std::string &end_time);

    int getPrecision(double value, double &outFactor, double &outUnit, int maxPrecision = 6);
};


#endif //CTP_TRADE_COMMON_H
