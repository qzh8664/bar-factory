//
// Created by xyd on 2024/4/17.
//

#ifndef SIM_TRADER_SERVER_CODEPUBLISHCHECK_H
#define SIM_TRADER_SERVER_CODEPUBLISHCHECK_H
#include "common_header.h"

class CodePublishCheck {
public:
    explicit CodePublishCheck(int interval) : publish_interval(interval) {};
    void set_publish_interval(int interval){
        publish_interval = interval;
    }
    int get_publish_interval(){
        return publish_interval;
    }
    inline bool check_and_update(const string &code) {
        if (publish_interval ==0)
            return false;
        auto it = m_last_pub_date.find(code);
        if (it == m_last_pub_date.end()) {
            m_last_pub_date.emplace(code, ec::Date());
            return false;
        }
        auto now = ec::Date();
        auto delta = now.diff(it->second);
        if (delta >= publish_interval) {
            m_last_pub_date[code] = now;
            return true;
        }
        return false;
    }

private:
    int publish_interval;
    unordered_map<string, ec::Date> m_last_pub_date;
};
class TimePublishCheck {
public:
    explicit TimePublishCheck(int interval) : publish_interval(interval) {};
    void set_publish_interval(int interval){
        publish_interval = interval;
    }
    inline bool check_and_update() {
        if(publish_interval == 0)
            return false;
        auto now = ec::Date();
        auto delta = now.diff(m_last_pub_date);
        if (delta >= publish_interval) {
            m_last_pub_date = now;
            return true;
        }
        return false;
    }
private:
    int publish_interval;
    ec::Date m_last_pub_date;
};

#endif //SIM_TRADER_SERVER_CODEPUBLISHCHECK_H
