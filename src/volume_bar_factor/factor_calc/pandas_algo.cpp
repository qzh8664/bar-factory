//
// Created by admin、 on 2024/3/7.
//

#include "pandas_algo.h"
#include <iostream>
#include <vector>
#include <numeric>
#include <queue>




std::vector<double> rolling_mean_2(const std::vector<double>::iterator &begin,
                                   const std::vector<double>::iterator &end,
                                   int window_size) {
    std::vector<double> rolling_means;
    auto data_size = end - begin;
    double sum = 0.0;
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
        double mean = sum / window_size;
        rolling_means.push_back(mean);
    }
    return rolling_means;
}