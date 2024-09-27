//
// Created by admin、 on 2023/4/17.
//

#ifndef SIM_TRADER_SERVER_STR_TO_STAMP_H
#define SIM_TRADER_SERVER_STR_TO_STAMP_H

#include <stdio.h>
#include <time.h>

/*字符串时间（YYYYMMDD-HH:MM:mm）转换为struct tm结构*/
inline void str_to_tm(char *p_time, struct tm *m_tm) {
    if (p_time) {
        sscanf(p_time, "%4d%2d%2d-%d:%d:%d", &m_tm->tm_year, &m_tm->tm_mon, &m_tm->tm_mday, &m_tm->tm_hour,
               &m_tm->tm_min, &m_tm->tm_sec);
        m_tm->tm_mon -= 1;
        m_tm->tm_year -= 1900;
        printf("%4d%2d%2d-%d:%d:%d\n", m_tm->tm_year, m_tm->tm_mon, m_tm->tm_mday, m_tm->tm_hour, m_tm->tm_min,
               m_tm->tm_sec);
    } else {
        printf("input time is null\n");
        return;
    }
}

/*时间结构转换为时间戳*/
inline time_t time_to_stamp(const struct tm *ltm, int utc_diff = 8) {
    const int mon_days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    long tyears, tdays, leap_years, utc_hrs;
    int is_leap;
    int i, ryear;

    //判断闰年
    ryear = ltm->tm_year + 1900;
    is_leap = ((ryear % 100 != 0 && ryear % 4 == 0) || (ryear % 400 == 0)) ? 1 : 0;

    tyears = ltm->tm_year - 70;  //时间戳从1970年开始算起
    if (ltm->tm_mon <= 1 && is_leap == 1) {
        leap_years = (tyears + 2) / 4 - 1;  //1970年不是闰年，从1972年开始闰年
        //闰年的月份小于1，需要减去一天
    } else {
        leap_years = (tyears + 2) / 4;
    }

    tdays = 0;
    for (i = 0; i < ltm->tm_mon; ++i) {
        tdays += mon_days[i];
    }
    tdays += ltm->tm_mday - 1;  //减去今天
    tdays += tyears * 365 + leap_years;
    utc_hrs = ltm->tm_hour - utc_diff;   //如上面解释所说，时间戳转换北京时间需要+8，那么这里反转需要-8

    return (tdays * 86400) + (utc_hrs * 3600) + (ltm->tm_min * 60) + ltm->tm_sec;
}

#endif //SIM_TRADER_SERVER_STR_TO_STAMP_H
