//
// Created by admin、 on 2023/1/9.
//

#ifndef JSQPY_MD_BASE_H
#define JSQPY_MD_BASE_H

#include "vector"
#include "string"

class md_base {
public:
    // public api
    virtual void Init() = 0;

    virtual void connect() = 0;

    virtual void subscribe(const std::vector<std::string> &codes) = 0;

    virtual void join() = 0;

    virtual void end_time_tick_process() {

    };

    virtual void load_last_close_tick() {
        printf("load_last_close_tick\n");
    };
};

#endif //JSQPY_MD_BASE_H
