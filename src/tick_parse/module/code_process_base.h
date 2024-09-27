//
// Created by admin、 on 2022/11/30.
//

#ifndef JSQPY_CODE_PROCESS_BASE_H
#define JSQPY_CODE_PROCESS_BASE_H


#include <ThostFtdcUserApiStruct.h>
#include <memory>

class code_process_base {
public:
    virtual void Init() = 0;

    void obj_init() {
        _last_msg_no = 0;
        Init();
    };

    void process(const std::shared_ptr<CThostFtdcDepthMarketDataField> &pDepthMarketData, int msg_id);

private:
    void wait_the_last(int msg_id) const;

    virtual void on_tick(const std::shared_ptr<CThostFtdcDepthMarketDataField> &pDepthMarketData) = 0;

    void set_the_msg_no(int msg_id);

    volatile int _last_msg_no{0};
};


#endif //JSQPY_CODE_PROCESS_BASE_H
