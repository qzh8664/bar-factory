//
// Created by 娄生飚 on 2021/10/13.
//

#ifndef JSQPY_LOCAL_STRING_H
#define JSQPY_LOCAL_STRING_H

#include <string>
#include <vector>
#include <algorithm>

namespace local_string {
    bool isNumber(const std::string &s);

    bool isNumber(const char *s);

    ///获取合约简称
    std::string get_brief_code(const std::string &InstrumentID);
    std::string code_to_czcz_code(const std::string& InstrumentID);
/*    std::vector<std::string> split(const std::string &str,  char split);*/
    std::string connectVector(const std::vector<std::string> &list, char sep = '|');

    bool EndWith(const std::string &s, const std::string &sub);

    double Round(double dVal, short iPlaces = 2);

    ///GBK转utf8
    std::string GbkToUtf8(const char *srcstr);

    std::string &trim_blank(std::string &s);

    std::string _trimAll(std::string s, char sep);

    std::vector<std::string> string_split(const std::string &str, char split);

    std::vector<std::string> string_split(const std::string &str, const std::string &splits);

    std::string get_file_name(const std::string &path);

    void remove_suffix(std::string &str, const std::string &suffix);
/*    inline std::string removeSpaces(const std::string &str) {
        std::string result = str;
        result.erase(std::remove_if(result.begin(), result.end(), isspace), result.end());
        return result;
    }*/
/*    bool EndsWith(const std::string& source_str,const std::string& end_str);*/

    inline std::string removeChar(const std::string &str, char c) {
        std::string result = str;
        result.erase(std::remove_if(result.begin(), result.end(),
                                    [&c](int ch) { return c == ch; }),
                     result.end());
        return result;
    }

    template<typename T>
    bool is_in_vector(const T &str, std::vector<T> &vec) {
        bool exists = false;
        for (T &item: vec) {
            if (str == item) {
                exists = true;
                break;
            }
        }
        return exists;
    }
}


#endif //JSQPY_LOCAL_STRING_H
