//
// Created by PC000 on 2021/8/11.
//

#ifndef JSQPY_MONGO_TOOL_H
#define JSQPY_MONGO_TOOL_H

#include <bsoncxx/document/element.hpp>
#include <bsoncxx/document/value.hpp>
#include "common_header.h"
#include "bsoncxx/stdx/optional.hpp"
#include "bsoncxx/types.hpp"

namespace MONGO_TOOL {
    double getBsonDoubleValue(bsoncxx::document::element &&elem);

    int64_t getBsonInt64Value(bsoncxx::document::element &&elem);

    double getBsonDoubleValue(const bsoncxx::document::view &elem, const string &key);

    int64_t getBsonInt64Value(const bsoncxx::document::view &elem, const string &key);

    string getBsonStringValue(const bsoncxx::document::view &elem, const string &key);
}
#endif //JSQPY_MONGO_TOOL_H
