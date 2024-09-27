//
// Created by admin、 on 2024/2/28.
//

#include "factor_calc.h"
#include "volume_parser.h"
#include "spdlog/spdlog.h"
#include <string.h>
#include <memory>
void bar_contain::update(const parse_detail &detail) {
    if (cur_index >= MAX_BAR_COUNT - 1) {
        reset_contain();
    }
    cur_index++;
    open[cur_index] = detail.open;
    high[cur_index] = detail.open;
    low[cur_index] = detail.open;
    close[cur_index] = detail.open;
    volume[cur_index] = detail.open;
    hit_volume[cur_index] = detail._hit_volume;
    lift_volume[cur_index] = detail._lift_volume;
    hit_oi_volume[cur_index] = detail._hit_OI_volume;
    lift_oi_volume[cur_index] = detail._lift_OI_volume;
    lift_open_oi[cur_index] = detail._lift_open_OI;
    lift_close_oi[cur_index] = detail._lift_close_OI;
    hit_open_oi[cur_index] = detail._hit_open_OI;
    hit_close_oi[cur_index] = detail._hit_close_OI;
    dur_sec[cur_index] = detail.dur_sec;
    open_interest[cur_index] = detail.open_interest;
}

void bar_contain::reset_contain() {
    cur_index = MIN_BAR_COUNT - 1;
    /*memcpy_s(open, sizeof(open), &open[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(high, sizeof(high), &high[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(low, sizeof(low), &low[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(close, sizeof(close), &close[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(volume, sizeof(volume), &volume[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(hit_volume, sizeof(hit_volume), &hit_volume[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(lift_volume, sizeof(lift_volume), &lift_volume[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(hit_oi_volume, sizeof(hit_oi_volume), &hit_oi_volume[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(lift_oi_volume, sizeof(lift_oi_volume), &lift_oi_volume[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(lift_open_oi, sizeof(lift_open_oi), &lift_open_oi[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(lift_close_oi, sizeof(lift_close_oi), &lift_close_oi[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(hit_open_oi, sizeof(hit_open_oi), &hit_open_oi[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(hit_close_oi, sizeof(hit_close_oi), &hit_close_oi[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(dur_sec, sizeof(dur_sec), &dur_sec[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);
    memcpy_s(open_interest, sizeof(open_interest), &open_interest[MAX_BAR_COUNT - MIN_BAR_COUNT - 1],
             sizeof(double) * MIN_BAR_COUNT);*/
}

void bar_contain::calc_all_factor() {

}

void factor_calc::on_bar(const parse_detail &detail) {
    ENTER_FUNCTION;
    auto it = m_code_bar_contain.find(detail.code);
    if (it == m_code_bar_contain.end()) {
        return;
    }
    auto bar_it = it->second.find(detail.window);
    if (bar_it == it->second.end()) {
        return;
    }
    auto &contain = bar_it->second;
    contain.update(detail);
    EXIT_FUNCTION;
}

void factor_calc::init() {
    ENTER_FUNCTION;
    EXIT_FUNCTION;
}
