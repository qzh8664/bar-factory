//
// Created by PC000 on 2021/8/11.
//

#ifndef JSQPY_ORDERIDGENERATE_H
#define JSQPY_ORDERIDGENERATE_H

#include <cctype>
#include <stdint.h>
#include <common_header.h>
#include <mutex>

class IdGenerate {
public:
    static string GetNextOrderSeq();
    static string GetNextTradeSeq();
    static std::tuple<int64_t,int64_t> getThisDayOldSeq(const string & trade_day);
    ///日始初始化序号
    static void init(const string &trade_day);
    static int64_t GetCurOrderSeq()  { return order_seq; };
private:
    static std::mutex m_lock;
    ///一次步进
    static int32_t step;
    ///留给序号的位数
    static uint32_t digits;
    ///缓存的报价序号
    static int64_t order_seq;
    ///留给策略报价序号
    static int64_t trade_seq;
};


#endif //JSQPY_ORDERIDGENERATE_H
