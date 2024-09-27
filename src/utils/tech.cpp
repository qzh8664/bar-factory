//
// Created by admin、 on 2023/11/6.
//

#include <common/common_header.h>
#include "tech.h"
#include "InstrumentTradeConfig.h"

float tech::get_ema(float var, float last_ema, float window_size) {
    float k = 2.0 / (window_size + 1);
    return var * k + last_ema * (1 - k);
}

price_range::price_range(const string &code, int threshold) {
    m_threshold_value = InstrumentTradeConfig::GetTickSize(code) * threshold;
}

void price_range::fit(double price, const string &update_time) {
    _this_price = price;
    if (_low > price) {
        _low = price;
        low_time = update_time;
    }
    if (_high < price) {
        _high = price;
        high_time = update_time;
    }
    switch (direct) {
        case PRICE_DIRECT::P_DIRECT_NONE:
            if (_high - _low >= m_threshold_value) {
                direct = low_time > high_time ? PRICE_DIRECT::P_DIRECT_DOWN : PRICE_DIRECT::P_DIRECT_RAISE;
            }
            break;
        case PRICE_DIRECT::P_DIRECT_RAISE:
            if (_high - price >= m_threshold_value) {
                direct = PRICE_DIRECT::P_DIRECT_DOWN;
                _low = price;
                low_time = update_time;
            }
            break;
        case PRICE_DIRECT::P_DIRECT_DOWN:
            if (price - _low >= m_threshold_value) {
                direct = PRICE_DIRECT::P_DIRECT_RAISE;
                _high = price;
                high_time = update_time;
            }
            break;
    }
}

double price_range::get_max_range() const {
    if (direct != PRICE_DIRECT::P_DIRECT_DOWN)
        return direct == PRICE_DIRECT::P_DIRECT_RAISE ? _high - _low : _low - _high;
    else
        return low_time > high_time ? _low - _high : _high - _low;
}

PRICE_DIRECT price_range::get_direct() {
    return direct;
}

double price_range::get_this_delta() {
    if (direct == PRICE_DIRECT::P_DIRECT_DOWN)
        return low_time > high_time ? _this_price - _low : _high - _this_price;
    return direct == PRICE_DIRECT::P_DIRECT_RAISE ? _high - _this_price : _this_price - _low;
};
