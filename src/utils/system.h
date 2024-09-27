//
// Created by admin、 on 2021/11/26.
//

#ifndef JSQPY_SYSTEM_H
#define JSQPY_SYSTEM_H

#include <stdio.h>
#include <string.h>
#include <string>
#include <unistd.h>

namespace system_func {
    std::string GetExeName();
    std::string GetProcRunPath();
    int _sysmkdir(const std::string& dir);
    int _sysmkdirs(const std::string& dir);
    std::string getUserName();
    long GetUniSeq();
    bool file_exists_check (const std::string& name);
};


#endif //JSQPY_SYSTEM_H
