//
// Created by xyd on 2024/6/18.
//

#ifndef SIM_TRADER_SERVER_MIN_BAR_H
#define SIM_TRADER_SERVER_MIN_BAR_H


#include "module_common.h"
#include "common_module_detail/code_volume_threshold.h"
#include "common_module_detail/code_price_threshold.h"

class VolumeBar : public BarParserBase<NotMinBarDetail> {
public:
    void Init() override;

private:
    bool check_high_bar_window(BarParserBase::HighBarDetail& bar_detail) override;
    bool check_bar_threshold( const tick_detail_info &detail,
                             const NotMinBarDetail &bar_detail) override;
    tuple<bool,tick_detail_info> split_tick(const tick_detail_info &detail,NotMinBarDetail & bar_detail) override;
private:
    code_volume_threshold m_code_volume_threshold_map;
};

class MinuteBar : public BarParserBase<BarWithExtentDetail> {
public:
    void Init() override;
private:
    bool check_high_bar_window(BarParserBase::HighBarDetail& bar_detail) override;
    bool check_bar_threshold( const tick_detail_info &detail,
                              const BarWithExtentDetail &bar_detail) override;
};

class NewRangeBar : public BarParserBase<NotMinBarDetail> {
public:
    void Init() override;

private:
    bool check_high_bar_window(BarParserBase::HighBarDetail &bar_detail);
    bool check_bar_threshold( const tick_detail_info &detail,
                             const NotMinBarDetail &bar_detail) override;

private:
    CodePriceThreshold m_code_price_threshold_map;
};

class TimeBar : public BarParserBase<TimeBarDetail> {
public:
    void Init() override;
private:
    bool check_high_bar_window(BarParserBase::HighBarDetail& bar_detail) override;
    bool check_bar_threshold( const tick_detail_info &detail,
                              const TimeBarDetail &bar_detail) override;
};
#endif //SIM_TRADER_SERVER_MIN_BAR_H
