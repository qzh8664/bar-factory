//
// Created by admin、 on 2022/12/8.
//

#include "common.h"
#include "common.h"
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string>
#include <dirent.h>
#include <pwd.h>
#include <date.h>
#include "spdlog/spdlog.h"
#include "gbk2utf8.h"

using namespace std;

namespace common {
    char *strcpy_s(char *dest, int len, const char *src) {
        return strncpy(dest, src, len);
    }

    std::string GetProcRunPath() {
        char strProcessPath[1024] = {0};
        if (readlink("/proc/self/exe", strProcessPath, 1024) <= 0) {
            return std::string();
        }
        std::string ProcessPath(strProcessPath);
        if (ProcessPath.find_last_of('/') != std::string::npos)
            return ProcessPath.substr(0, ProcessPath.find_last_of("/") + 1);
        else
            return ProcessPath;
    }


    int _sysmkdir(const std::string &dir) {
        DIR *mydir = NULL;
        if ((mydir = opendir(dir.c_str())) == NULL)//判断目录
        {
            int ret = mkdir(dir.c_str(), S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);//创建目录
            if (ret != 0) {
                return -1;
            }
        } else {
            closedir(mydir);
        }
        return 0;
    }

    std::string __getParentDir(const std::string &dir) {
        std::string pdir = dir;
        if (pdir.length() < 1 || (pdir[0] != '/')) {
            return "";
        }
        while (pdir.length() > 1 && (pdir[pdir.length() - 1] == '/')) pdir = pdir.substr(0, pdir.length() - 1);

        pdir = pdir.substr(0, pdir.find_last_of('/'));
        return pdir;
    }

    int _sysmkdirs(const std::string &dir) {
        int ret = 0;
        if (dir.empty())
            return -1;
        std::string pdir;
        if ((ret = _sysmkdir(dir)) == -1) {
            pdir = __getParentDir(dir);
            if ((ret = _sysmkdirs(pdir)) == 0) {
                ret = _sysmkdirs(dir);
            }
        }
        return ret;
    }


    std::string getUserName() {
        uid_t userid;
        struct passwd *pwd;
        userid = getuid();
        pwd = getpwuid(userid);
        return pwd->pw_name;
    }

    long GetUniSeq() {
        static std::atomic<long> seq;
        time_t time = ec::Time().seconds() * 10000;
        if (time > seq) {
            seq = time;
        }
        return seq.fetch_add(1);
    }

/*    vector<string> split(const string &str, char split) {
        vector<string> vec;
        istringstream iss(str);
        string token;
        while (getline(iss, token, split)) {
            vec.push_back(token);
        }
        return vec;
    }*/

    bool isNumber(const string &s) {
        return isNumber(s.c_str());
    }

    bool isNumber(const char *s) {

        if (s == nullptr) return false;
        int length = strlen(s);
        if (length == 0) return false;

        for (int i = 0; i < length; i++) {
            if (isdigit(s[i]) == 0) return false;
        }
        return true;
    }

///获取合约代码简写，为了取手续费
    string get_brief_code(const string &InstrumentID) {
        string brief_code;
        for (auto &it:InstrumentID) {
            if (isdigit(it)) {
                return brief_code;
            } else {
                brief_code.push_back(it);
            }
        }
        return brief_code;
    }

    string get_czcz_code(const string &InstrumentID) {
        string brief_code;
        string code_number;
        for (auto &it:InstrumentID) {
            if (isdigit(it)) {
                code_number.push_back(it);
            } else {
                brief_code.push_back(it);
            }
        }
        if (code_number.size() == 4) {
            code_number = code_number.substr(1, 3);
        }
        brief_code.append(code_number);
        return brief_code;
    }

    string connectVector(const vector<string> &list, char sep) {
        string StrategyListBuf;
        for (auto &it:list) {
            StrategyListBuf.append(it);
            StrategyListBuf.push_back(sep);
        }
        StrategyListBuf.pop_back();
        return StrategyListBuf;
    }

    bool EndWith(const string &s, const string &sub) {
        return s.rfind(sub) == (s.length() - sub.length());
    }

    double Round(double dVal, short iPlaces) {
        double dRetval;
        double dMod = 0.0000001;
        if (dVal < 0.0) dMod = -0.0000001;
        dRetval = dVal;
        dRetval += (5.0 / pow(10.0, iPlaces + 1.0));
        dRetval *= pow(10.0, iPlaces);
        dRetval = floor(dRetval + dMod);
        dRetval /= pow(10.0, iPlaces);
        return (dRetval);
    }

    string GbkToUtf8(const char *src_str) {
        uint32_t gbk_len = strlen(src_str);
        char *utf8buffer = nullptr;
        gbk2utf8(&utf8buffer, (void *) src_str, gbk_len);
        string result = utf8buffer;
        free(utf8buffer);
        return string(result);
    }
    // 通过stat结构体 获得文件大小，单位字节
    size_t getFileSize(const char *fileName) {

        if (fileName == NULL) {
            return 0;
        }

        // 这是一个存储文件(夹)信息的结构体，其中有文件大小和创建时间、访问时间、修改时间等
        struct stat statbuf;

        // 提供文件名字符串，获得文件属性结构体
        stat(fileName, &statbuf);

        // 获取文件大小
        size_t filesize = statbuf.st_size;

        return filesize;
    }

    int64 get_trade_time_sec(const string &begin_time, const string &end_time) {
        if (begin_time.size() != 8 || end_time.size() != 8)
            return 0;
        auto begin = ec::Date(fmt::format("20220101 {}", begin_time),
                              "%Y%m%d %H:%M:%S");
        auto end = ec::Date(fmt::format("20220101 {}", end_time),
                            "%Y%m%d %H:%M:%S");
        auto dur = end - begin;
        auto sec_dur = dur.valueAs(ec::Duration::Second);
        if (abs(sec_dur) < 800)
            return sec_dur;
        int64 begin_sec, end_sec;
        auto cur_minute_time = begin_time.substr(3, 2);
        auto cur_hour_time = begin_time.substr(0, 2);

        if (cur_minute_time > "30") {
            if (cur_hour_time == "23") {
                auto cal_end_time = ec::Date("20220102 00:00:00",
                                             "%Y%m%d %H:%M:%S");
                dur = cal_end_time - begin;
                begin_sec = dur.valueAs(ec::Duration::Second) + 1;
            } else {
                auto cal_end_time = ec::Date(fmt::format("20220101 {}:00:00", std::atoi(cur_hour_time.c_str()) + 1),
                                             "%Y%m%d %H:%M:%S");
                dur = cal_end_time - begin;
                begin_sec = dur.valueAs(ec::Duration::Second) + 1;
            }
        } else {
            if (cur_hour_time == "10") {
                auto cal_end_time = ec::Date(fmt::format("20220101 {}:15:00", cur_hour_time),
                                             "%Y%m%d %H:%M:%S");
                dur = cal_end_time - begin;
                begin_sec = dur.valueAs(ec::Duration::Second) + 1;
            } else {
                auto cal_end_time = ec::Date(fmt::format("20220101 {}:30:00", cur_hour_time),
                                             "%Y%m%d %H:%M:%S");
                dur = cal_end_time - begin;
                begin_sec = dur.valueAs(ec::Duration::Second) + 1;
            }
        }
        auto end_minute_time = end_time.substr(3, 2);
        auto end_hour_time = end_time.substr(0, 2);
        if (end_minute_time >= "30") {
            auto cal_begin_time = ec::Date(fmt::format("20220101 {}:30:00", end_hour_time),
                                           "%Y%m%d %H:%M:%S");
            dur = end - cal_begin_time;
            end_sec = dur.valueAs(ec::Duration::Second) + 1;
        } else {
            auto cal_begin_time = ec::Date(fmt::format("20220101 {}:00:00", end_hour_time),
                                           "%Y%m%d %H:%M:%S");
            dur = end - cal_begin_time;
            end_sec = dur.valueAs(ec::Duration::Second) + 1;
        }
        return begin_sec + end_sec;
    }
    /// @brief 计算给定浮点数的精度
    /// @param value 给定浮点数
    /// @param outFactor 因子
    /// @param outUnit 因子的整数倍数
    /// @param maxPrecision 最高精度限制，避免因为浮点数精度问题导致严重误差
    /// @return
    int getPrecision(double value, double &outFactor, double &outUnit,  int maxPrecision)
    {
        double tmp = value - (int) value;
        int precision = 0;
        outFactor = 1.0;
        const double epsilon
                = std::max(std::numeric_limits<double>::epsilon(), std::pow(10, -maxPrecision));
        while (std::abs(tmp) > epsilon && precision < maxPrecision) {
            double tmp10 = tmp * 10;
            tmp = tmp10 - (int) tmp10;
            ++precision;
            outFactor *= 0.1;
        }
        outUnit = value / outFactor;
        return precision;
    }
}
