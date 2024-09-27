//
// Created by xyd on 2024/6/19.
//

#ifndef SIM_TRADER_SERVER_SINGLETON_H
#define SIM_TRADER_SERVER_SINGLETON_H
#include <mutex>
template<typename T>
class Singleton {
public:
    static T* get() {
        std::call_once(s_flag, &Singleton<T>::Init);
        return instance_;
    }
    static void ShutDown() {
        delete instance_;
        instance_ = NULL;
    }
private:
    static void Init() {
        instance_ = new T();
    }
    static std::once_flag s_flag;
    static T* instance_;
};

template<typename T>
std::once_flag Singleton<T>::s_flag;

template<typename T>
T* Singleton<T>::instance_ = NULL;
#endif //SIM_TRADER_SERVER_SINGLETON_H
