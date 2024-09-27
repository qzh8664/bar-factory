//
// Created by admin、 on 2024/3/7.
//

#ifndef SIM_TRADER_SERVER_PANDAS_ALGO_H
#define SIM_TRADER_SERVER_PANDAS_ALGO_H

#include "common_header.h"


template<typename T, int size>
std::array<T, size> rolling_mean(typename std::array<T, size>::const_iterator begin,
                                 typename std::array<T, size>::const_iterator end,
                                 int window_size) {
    std::array<T, size> rolling_means;
    auto data_size = end - begin;
    T sum = 0.0;
    // 确保窗口大小不超过数据大小
    if (window_size > data_size) {
        std::cerr << "窗口大小不能超过数据大小！" << std::endl;
        return rolling_means;
    }
    std::cout << data_size << std::endl;
    for (int i = 0; i < window_size; i++) {
        sum += *(begin + i);
    }
    rolling_means.push_back(sum / window_size);
    // 遍历数据，计算滚动平均值
    for (auto it = begin + window_size; it != end; it++) {
        sum += *(it);
        sum -= *(it - window_size);
        T mean = sum / window_size;
        rolling_means.push_back(mean);
    }
    return rolling_means;
}

template<typename T>
std::vector<T> rolling_sum(typename std::vector<T>::const_iterator begin,
                           typename std::vector<T>::const_iterator end,
                           int window_size) {
    std::vector<T> rolling_sum;
    auto data_size = end - begin;
    T sum = 0.0;
    // 确保窗口大小不超过数据大小
    if (window_size > data_size) {
        std::cerr << "窗口大小不能超过数据大小！" << std::endl;
        return rolling_sum;
    }
    std::cout << data_size << std::endl;
    for (int i = 0; i < window_size; i++) {
        sum += *(begin + i);
    }
    rolling_sum.push_back(sum / window_size);
    // 遍历数据，计算滚动平均值
    for (auto it = begin + window_size; it != end; it++) {
        sum += *(it);
        sum -= *(it - window_size);
        rolling_sum.push_back(sum);
    }
    return rolling_sum;
}

#endif //SIM_TRADER_SERVER_PANDAS_ALGO_H
