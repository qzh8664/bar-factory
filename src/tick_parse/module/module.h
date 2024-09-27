//
// Created by admin、 on 2022/11/29.
//

#ifndef JSQPY_MODULE_H
#define JSQPY_MODULE_H

#include <ThostFtdcUserApiStruct.h>
#include <utils/thread_pool.h>
#include "readerwriterqueue/readerwriterqueue.h"
#include "simplethread.h"
#include "common_header.h"
#include "common/tick_struct.h"

class module {
public:
    virtual void Init() = 0;
    virtual void session_end(const string &end_minute) = 0;
    virtual void on_tick(tick_detail_info &pDepthMarketData) = 0;
    virtual void trade_ahead_end(const string &end_minute) = 0;
    virtual string &get_module_name() = 0;
};

/*template<class T>
class tick_module_contain : public module {
public:
    tick_module_contain(const string module_name) : m_module_name(module_name) {};

    void Init() override {
        std::lock_guard<std::mutex> lock(queue_mutex);
        module_obj.Init();
    }

    void on_tick(tick_detail_info &pDepthMarketData) override {
        module_obj.on_tick(pDepthMarketData);
    };

    string &get_module_name() override {
        return m_module_name;
    }
    void session_end(const string &end_minute) override {
        std::lock_guard<std::mutex> lock(queue_mutex);
        module_obj.session_end(end_minute);
    }
    void trade_ahead_end(const string &end_minute) override {
        std::lock_guard<std::mutex> lock(queue_mutex);
        module_obj.trade_ahead_end(end_minute);
    }
private:
    T module_obj;
    std::mutex queue_mutex;
    string m_module_name;
};*/
template<class T>
class tick_module_contain : public module {
public:
    explicit tick_module_contain(string  module_name) : m_module_name(std::move(module_name)) {};

    void Init() override {
/*        std::lock_guard<std::mutex> lock(queue_mutex);
        module_obj.Init();*/
//        db_thread.commit(T::Init, module_obj);
        worker_thread.commit([this](){
            module_obj.Init();
        });
    }

    void on_tick(tick_detail_info &pDepthMarketData) override {
//        module_obj.on_tick(pDepthMarketData);
        worker_thread.commit([this](tick_detail_info &pDepthMarketData){
            module_obj.on_tick(pDepthMarketData);
        },pDepthMarketData);
    };

    string &get_module_name() override {
        return m_module_name;
    }

    void session_end(const string &end_minute) override {
/*        std::lock_guard<std::mutex> lock(queue_mutex);
        module_obj.session_end(end_minute);*/
        worker_thread.commit([this](string end_minute){
            module_obj.session_end(end_minute);
        },end_minute);
    }

    void trade_ahead_end(const string &end_minute) override {
/*        std::lock_guard<std::mutex> lock(queue_mutex);
        module_obj.trade_ahead_end(end_minute);*/
//        db_thread.commit(T::trade_ahead_end, module_obj,end_minute);
        worker_thread.commit([this](string end_minute){
            module_obj.trade_ahead_end(end_minute);
        },end_minute);
    }

private:
    T module_obj;
    ThreadPool worker_thread{1};
//    std::mutex queue_mutex;
    string m_module_name;
};
#endif //JSQPY_MODULE_H
