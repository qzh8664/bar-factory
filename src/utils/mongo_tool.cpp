//
// Created by PC000 on 2021/8/11.
//
#include "mongo_tool.h"

string MONGO_TOOL::getBsonStringValue(const bsoncxx::document::view &document, const string &key) {
    auto it = document.find(key);
    if (it != document.end()) {
        if (it->type() == bsoncxx::type::k_utf8)
            return it->get_string().value.to_string();
    }
    return "";
}

double MONGO_TOOL::getBsonDoubleValue(const bsoncxx::document::view &document, const string &key) {
    auto it = document.find(key);
    if (it != document.end()) {
        if (it->type() == bsoncxx::type::k_double)
            return it->get_double();
        else if (it->type() == bsoncxx::type::k_int32)
            return double(it->get_int32());
        else if (it->type() == bsoncxx::type::k_int64)
            return double(it->get_int64());
        else if (it->type() == bsoncxx::type::k_utf8)
            return std::stod(it->get_string().value.to_string());
        else
            return 0.0;
    }
    return 0.0;
}

int64_t MONGO_TOOL::getBsonInt64Value(const bsoncxx::document::view &document, const string &key) {
    auto it = document.find(key);
    if (it != document.end()) {
        if (it->type() == bsoncxx::type::k_double)
            return it->get_double();
        if (it->type() == bsoncxx::type::k_int32)
            return double(it->get_int32());
        if (it->type() == bsoncxx::type::k_int64)
            return double(it->get_int64());
        if (it->type() == bsoncxx::type::k_utf8)
            return std::stod(it->get_string().value.to_string());
        return 0;
    }
    return 0;
}

double MONGO_TOOL::getBsonDoubleValue(bsoncxx::document::element &&elem) {
    SPDLOG_INFO("get type: {}", elem.type());
    if (elem.type() == bsoncxx::type::k_double)
        return elem.get_double();
    else if (elem.type() == bsoncxx::type::k_int32)
        return double(elem.get_int32());
    else if (elem.type() == bsoncxx::type::k_int64)
        return double(elem.get_int64());
    else if (elem.type() == bsoncxx::type::k_utf8)
        ctp_app::abort("get number but get the string: {}", elem.get_string().value.to_string());
    return 0;
}

int64_t MONGO_TOOL::getBsonInt64Value(bsoncxx::document::element &&elem) {
    if (elem.type() == bsoncxx::type::k_null)
        return 0;
    else if (elem.type() == bsoncxx::type::k_double)
        return int64_t(elem.get_double());
    else if (elem.type() == bsoncxx::type::k_int32)
        return elem.get_int32();
    else if (elem.type() == bsoncxx::type::k_int64)
        return elem.get_int64();
    else if (elem.type() == bsoncxx::type::k_utf8)
        ctp_app::abort("get number but get the string: {}", elem.get_string().value.to_string());
    return 0;
}
