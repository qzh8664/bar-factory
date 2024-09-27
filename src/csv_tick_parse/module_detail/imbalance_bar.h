//
// Created by admin、 on 2023/4/11.
//

#ifndef SIM_TRADER_SERVER_IMBALANCE_BAR_H
#define SIM_TRADER_SERVER_IMBALANCE_BAR_H

#include <utils/local_string.h>
#include "common_header.h"
#include "common/tick_struct.h"

struct imbalance_bar_setting {
    int initLen;
    double alpha;
    int bound;
};

class imbalance_bar_setting_cache {
public:
    static void Init();

    inline static const imbalance_bar_setting *get_setting(const string &code) {
        auto it = code_setting_cache.find(code);
        if (it == code_setting_cache.end()) {
            auto brief_code = local_string::get_brief_code(code);
            auto symbol_it = symbol_setting_cache.find(brief_code);
            if (symbol_it == symbol_setting_cache.end()) {
                return nullptr;
            } else {
                code_setting_cache.emplace(code, symbol_it->second);
                return &symbol_it->second;
            }
        }
        return &it->second;
    }

private:
    static unordered_map<string, imbalance_bar_setting> code_setting_cache;
    static unordered_map<string, imbalance_bar_setting> symbol_setting_cache;
};

class imbalance_bar {
public:
    virtual void on_tick( tick_detail_info &,
                         const imbalance_bar_setting *) = 0;

    inline void set_last_tick(const tick_detail_info &tick) {
        last_tick = tick;
    }

protected:
    int64 up{}, count{}, all_count{};
    double ET{}, EP{};
    int theta{};
    PRICE_DIRECT direct{P_DIRECT_NONE};
    tick_detail_info statistics_tick;
    tick_detail_info last_tick;
};

class tick_imbalance_bar : public imbalance_bar {
public:
    void on_tick( tick_detail_info &, const imbalance_bar_setting *) override;

};

class dollar_imbalance_bar : public imbalance_bar {
public:
    void on_tick( tick_detail_info &, const imbalance_bar_setting *) override;

protected:
    int64 up_vol{}, vol{};
};

class volume_imbalance_bar : public imbalance_bar {
public:
    void on_tick( tick_detail_info &, const imbalance_bar_setting *) override;

protected:
    int64 up_vol{}, vol{};
};

class tick_run_bar : public imbalance_bar {
public:
    void on_tick( tick_detail_info &, const imbalance_bar_setting *) override;
};

class dollar_run_bar : public imbalance_bar {
public:
    void on_tick( tick_detail_info &, const imbalance_bar_setting *) override;

protected:
    int64 up_vol{}, vol{};
    double EV_up{}, EV_down{};
};

class volume_run_bar : public imbalance_bar {
public:
    void on_tick( tick_detail_info &, const imbalance_bar_setting *) override;

protected:
    int64 up_vol{}, vol{};
    double EV_up{}, EV_down{};
};

class imbalance_bar_cache {
public:
    void on_tick( tick_detail_info &);

protected:
    unordered_map<string, std::shared_ptr<imbalance_bar>> imbalance_bar_map_info;
};

class imbalance_bar_tool {
public:
    void on_tick( tick_detail_info &);

    void Init();

    void session_end(const string &end_minute);

protected:
    unordered_map<string, std::shared_ptr<imbalance_bar_cache>> imbalance_bar_map_info;
    tick_detail_info m_last_tick;
};

#endif //SIM_TRADER_SERVER_IMBALANCE_BAR_H
