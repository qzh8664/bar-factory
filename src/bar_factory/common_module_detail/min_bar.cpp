//
// Created by xyd on 2024/6/18.
//

#include "min_bar.h"
#include "module/register.h"
#include "tick_common/mong_sync.h"


void VolumeBar::Init() {
    m_container_name = "volume_bar";
    m_topic_name = "on_volume_bar";
    m_tac_bar_topic = "VBAR";
    m_collection_name = "volume_bar";
    is_batch_mode = true;
//    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    m_code_volume_threshold_map.Init(1);
    BarParserBase::Init();
}

bool VolumeBar::check_high_bar_window(BarParserBase::HighBarDetail &bar_detail) {
    auto window = bar_detail.bar._window;
    if (bar_detail.bar_list.size() % window == 0) {
        return true;
    }
    return false;
}
tuple<bool,tick_detail_info> VolumeBar::split_tick(const tick_detail_info &detail,NotMinBarDetail & bar_detail){
    auto threshold = m_code_volume_threshold_map.get_code_threshold(detail.code);
    if (threshold == 0) {
        return make_tuple(false,detail);
    }
    if (detail.volume - bar_detail.volume > threshold) {
        tick_detail_info new_tick_detail = detail;
        new_tick_detail.volume = bar_detail.volume + threshold;
        return make_tuple(true,new_tick_detail);
    }
    return make_tuple(false,detail);
};
bool VolumeBar::check_bar_threshold(const tick_detail_info &detail, const NotMinBarDetail &bar_detail) {
    auto threshold = m_code_volume_threshold_map.get_code_threshold(bar_detail.code);
    if (threshold == 0) {
        return false;
    }
    if (detail.volume - bar_detail.volume >= threshold) {
        return true;
    }
    return false;
}

void NewRangeBar::Init() {
    m_container_name = "range_bar";
    m_topic_name = "on_range_bar";
    m_tac_bar_topic = "RANGE_BAR";
    m_collection_name = "range_bar";
//    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    m_code_price_threshold_map.Init(1);
    BarParserBase::Init();
}

bool NewRangeBar::check_bar_threshold(const tick_detail_info &detail,
                                   const NotMinBarDetail &bar_detail) {
    auto threshold = m_code_price_threshold_map.get_code_threshold(bar_detail.code);
    if (threshold == 0) {
        return false;
    }
    if (detail.last_price - detail.open >= threshold) {
        return true;
    }
    return false;
}
bool NewRangeBar::check_high_bar_window(BarParserBase::HighBarDetail &bar_detail) {
    auto window = bar_detail.bar._window;
    if (bar_detail.bar_list.size() % window == 0) {
        return true;
    }
    return false;
}

void MinuteBar::Init() {
    m_container_name = "minute_bar";
    m_topic_name = "on_time_bar";
    m_tac_bar_topic = "T_BAR";
    m_collection_name = "minute_bar";
    string volume_bar_hold_size;
    BarParserBase::Init();
}

bool MinuteBar::check_high_bar_window(BarParserBase::HighBarDetail &bar_detail) {
    if(bar_detail.bar.m_code_config == nullptr) return false;
    auto end_time = bar_detail.bar.m_code_config->m_trade_session.get_day_end_time();
    auto night_end_time = bar_detail.bar.m_code_config->m_trade_session.m_night_time_range.end;
    auto exchange = bar_detail.bar.exchange;
    auto bar_end_time = ec::Date(bar_detail.bar_list.rbegin()->date_time, "%Y%m%d %H:%M:%S").
            add(1, ec::Duration::Minute);
    auto window = bar_detail.bar._window;
    auto bar_end_time_str = bar_end_time.format("%H:%M:%S");
        if (bar_end_time.minute() % window == 0
            || bar_end_time_str == end_time || bar_end_time_str == night_end_time
            || (window == 30 && bar_end_time_str == "10:15:00" && exchange != "CFFEX")
            || (window == 60 && (bar_end_time.minute() == 0 || bar_end_time_str == "11:30:00"))) {
            return true;
        }
        return false;
    }
bool MinuteBar::check_bar_threshold(const tick_detail_info &detail, const BarWithExtentDetail &bar_detail) {
    if (detail.update_time.substr(0,5) != bar_detail.date_time.substr(9, 5)){
        return true;
    }
    return false;
}

void TimeBar::Init() {
    m_container_name = "fu_windows_min_bar";
    m_topic_name = "on_fu_windows_min_bar";
    m_tac_bar_topic = "T_BAR";
    m_collection_name = "fu_windows_min_bar";
    string volume_bar_hold_size;
    BarParserBase::Init();
}

bool TimeBar::check_high_bar_window(BarParserBase::HighBarDetail &bar_detail) {
    if(bar_detail.bar.m_code_config == nullptr) return false;
    auto end_time = bar_detail.bar.m_code_config->m_trade_session.get_day_end_time();
    auto night_end_time = bar_detail.bar.m_code_config->m_trade_session.m_night_time_range.end;
    auto exchange = bar_detail.bar.exchange;
    auto bar_end_time = ec::Date(bar_detail.bar_list.rbegin()->date_time, "%Y%m%d %H:%M:%S").
            add(1, ec::Duration::Minute);
    auto window = bar_detail.bar._window;
    auto bar_end_time_str = bar_end_time.format("%H:%M:%S");
    if (bar_end_time.minute() % window == 0
        || bar_end_time_str == end_time || bar_end_time_str == night_end_time
        || (window == 30 && bar_end_time_str == "10:15:00" && exchange != "CFFEX")
        || (window == 60 && (bar_end_time.minute() == 0 || bar_end_time_str == "11:30:00"))) {
        return true;
    }
    return false;
}
bool TimeBar::check_bar_threshold(const tick_detail_info &detail, const TimeBarDetail &bar_detail) {
    if (detail.update_time.substr(0,5) != bar_detail.date_time.substr(9, 5)){
        return true;
    }
    return false;
}

typedef tick_module_contain<VolumeBar> VolumeBarContain;

REGISTER(VolumeBarContain)

typedef tick_module_contain<MinuteBar> MinuteBarContain;

REGISTER(MinuteBarContain)

typedef tick_module_contain<TimeBar> TimeBarContain;

REGISTER(TimeBarContain)
/*
typedef tick_module_contain<VolumeBar> volume_bar_contain;
REGISTER(volume_bar_contain)
typedef tick_module_contain<NewRangeBar> range_bar_contain;
REGISTER(range_bar_contain)*/
