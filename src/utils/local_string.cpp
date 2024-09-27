//
// Created by 娄生飚 on 2021/10/13.
//
#include <cstdlib>
#include <string>
#include <cstring>
#include "local_string.h"
#include <iostream>
#include <algorithm>
#include <cstring>
#include <sstream>
#include "istream"
#include <cmath>
#include "common_header.h"
#include "spdlog/spdlog.h"
#include "nlohmann/json.hpp"

namespace local_string {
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
        return InstrumentID;
    }
    string code_to_czcz_code(const string& InstrumentID){
        string brief_code;
        string number_code;
        for (auto &it:InstrumentID) {
            if (isdigit(it)) {
                number_code.push_back(it);
            } else {
                brief_code.push_back(it);
            }
        }
        if(number_code.size()<=3){
           return fmt::format("{}2{}",brief_code,number_code);
        }else{
            return InstrumentID;
        }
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

    void remove_suffix(std::string &str, const std::string &suffix) {
        if (str.size() >= suffix.size() && str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0) {
            str.erase(str.size() - suffix.size());
        }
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
    std::string get_file_name(const string &path){

        string::size_type iPos = path.find_last_of('/') + 1;
        string filename = path.substr(iPos, path.length() - iPos);
        //2.获取不带后缀的文件名
        return filename.substr(0, filename.rfind('.'));
        //3.获取后缀名
//        return filename.substr(filename.find_last_of('.') + 1);
    }
    std::string &trim_blank(std::string &s) {
        if (s.empty()) {
            return s;
        }
        s.erase(0, s.find_first_not_of(' '));
        s.erase(s.find_last_not_of(' ') + 1);
        return s;
    }

    string _trimAll(string str, char sep) {
        auto it = remove_if(str.begin(), str.end(), [sep](char c) { return c == sep; });
        str.erase(it, str.end());
        return str;
    }

/*    string GbkToUtf8(const char *src_str) {
        uint32_t gbk_len = strlen(src_str);
        char *utf8buffer = nullptr;
        gbk2utf8(&utf8buffer, (void *) src_str, gbk_len);
        string result = utf8buffer;
        free(utf8buffer);
        return string(result);
    }*/
    vector<string> string_split(const string &str, const char split) {
        vector<string> res;
        if (str.empty()) return res;
        //在字符串末尾也加入分隔符，方便截取最后一段
        string strs = str + split;
        size_t pos = strs.find(split);

        // 若找不到内容则字符串搜索函数返回 npos
        while (pos != std::string::npos) {
            string temp = strs.substr(0, pos);
            res.push_back(temp);
            //去掉已分割的字符串,在剩下的字符串中进行分割
            strs = strs.substr(pos + 1, strs.size());
            pos = strs.find(split);
        }
        return res;
    }

// 使用字符串分割
    vector<string> string_split(const string &str, const string &splits) {
        vector<string> res;
        if (str.empty()) return res;
        //在字符串末尾也加入分隔符，方便截取最后一段
        string strs = str + splits;
        size_t pos = strs.find(splits);
        int step = splits.size();

        // 若找不到内容则字符串搜索函数返回 npos
        while (pos != std::string::npos) {
            string temp = strs.substr(0, pos);
            res.push_back(temp);
            //去掉已分割的字符串,在剩下的字符串中进行分割
            strs = strs.substr(pos + step, strs.size());
            pos = strs.find(splits);
        }
        return res;
    }
/*    bool EndsWith(const std::string& source_str,const std::string& end_str) {
        // 检查字符串长度是否至少为3，因为"888"有三个字符
        if (source_str.size() < end_str.size()) {
            return false;
        }
        // 比较字符串的最后三个字符是否为"888"
        return source_str.substr(source_str.size() - end_str.size()) == end_str;
    }*/
}