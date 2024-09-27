//
// Created by xyd on 2024/6/18.
//

#ifndef SIM_TRADER_SERVER_MIN_BAR_H
#define SIM_TRADER_SERVER_MIN_BAR_H


#include "module_common.h"
#include "module_detail/code_volume_threshold.h"
#include "module_detail/code_price_threshold.h"
class NewMinBar : public MultiCycleBarParser<MinBarDetail> {
public:
    enum CalcType{
        CalcTypeUp,
        CalcTypeDown,
        CalcTypeNone
    };
    void Init() override;
    void session_end(const string &end_minute) override{};
private:
    bool check_bar_threshold(int window, const tick_detail_info &detail, const MinBarDetail &bar_detail) override;

    void multi_cycle_bar_handle(MinBarDetail &detail_list) override;
    //加载上一个bar
    void load_the_last_minute_bar();
    void struct_minute_kline();
    void fit_one_min_bar(MinBarDetail &detail);
    void calc_max_sub_bar_list(const string &code,const std::vector<MinBarDetail> &detail,CalcType type,size_t max_length = 0);
private:
    void minute_end();
    unordered_map<int,unordered_map<string,MinBarDetail>> min_bar_window_cache;
    std::unordered_map<std::string, MinBarDetail> last_bar_map;
    std::unordered_map<string, std::unordered_set<string>> minute_time_set;
    std::unordered_map<string, std::vector<MinBarDetail>> minute_bar_list_map;
};

class VolumeBar : public BarParserBase<NotMinBarDetail> {
public:
    void Init() override;

private:
    bool check_bar_threshold(int window, const tick_detail_info &detail, const NotMinBarDetail &bar_detail) override;

    void final_bar_handle(NotMinBarDetail &detail_list) override;
private:
    unordered_map<int,code_volume_threshold> m_code_volume_threshold_map;
};

class RangeBar : public BarParserBase<NotMinBarDetail> {
public:
    void Init() override;

private:
    bool check_bar_threshold(int window, const tick_detail_info &detail, const NotMinBarDetail &bar_detail) override;

    void final_bar_handle(NotMinBarDetail &detail_list) override;
private:
    unordered_map<int,CodePriceThreshold> m_code_price_threshold_map;
};
#endif //SIM_TRADER_SERVER_MIN_BAR_H
