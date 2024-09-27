//
// Created by admin、 on 2021/11/26.
//

#include "system.h"
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string>
#include <dirent.h>
#include <pwd.h>
#include <date.h>
#include "spdlog/spdlog.h"

std::string system_func::GetProcRunPath() {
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

std::string system_func::GetExeName() {
    char strProcessPath[1024] = {0};
    if (readlink("/proc/self/exe", strProcessPath, 1024) <= 0) {
        return std::string();
    }
    std::string ProcessPath(strProcessPath);
    if (ProcessPath.find_last_of('/') != std::string::npos)
        return ProcessPath.substr(ProcessPath.find_last_of("/") + 1);
    else
        return ProcessPath;
}

bool system_func::file_exists_check(const std::string& name) {
    struct stat buffer{};
    return (stat (name.c_str(), &buffer) == 0);
}

int system_func::_sysmkdir(const std::string &dir) {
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

int system_func::_sysmkdirs(const std::string &dir) {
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


std::string system_func::getUserName() {
    uid_t userid;
    struct passwd *pwd;
    userid = getuid();
    pwd = getpwuid(userid);
    return pwd->pw_name;
}

long system_func::GetUniSeq() {
    static std::atomic<long> seq;
    time_t time = ec::Time().seconds() * 10000;
    if (time > seq) {
        seq = time;
    }
    return seq.fetch_add(1);
}