//
// Created by admin、 on 2023/4/11.
//

#include <module/register.h>
#include "imbalance_bar.h"

unordered_map<string, imbalance_bar_setting>
        imbalance_bar_setting_cache::symbol_setting_cache;
unordered_map<string, imbalance_bar_setting>
        imbalance_bar_setting_cache::code_setting_cache;

void imbalance_bar_setting_cache::Init() {
    imbalance_bar_setting setting{};
    setting.initLen = 500;
    setting.alpha = 0.3;
    setting.bound = 500;
    symbol_setting_cache.emplace("rb", setting);
}

void tick_imbalance_bar::on_tick( tick_detail_info &detail,
                                 const imbalance_bar_setting *setting) {
    count += 1;
    all_count += 1;
    auto delta = detail.last_price - last_tick.last_price;
    if (delta > 0.0) {
        up += 1;
        direct = P_DIRECT_RAISE;
    } else if (delta < 0.0)
        direct = P_DIRECT_DOWN;
    else {
        if (direct == P_DIRECT_RAISE) {
            up += 1;
        }
    }
    if (all_count == setting->initLen) {
        ET = count;
        EP = 2.0 * up / count - 1.0;
        up = 0;
        count = 0;
    } else if (all_count >= setting->initLen) {
        theta += direct == P_DIRECT_RAISE ? 1 : -1;
        if (abs(theta) >= ET * abs(EP) or count >= setting->bound) {
            if (detail.code == "rb2310") {
                cout << detail.code << " " << "theta:" << theta << " "
                     << "ET:" << ET << " "
                     << "EP:" << EP << " "
                     << "count:" << count << " "
                     << "update_time:" << detail.update_time << endl;
            }
            ET = ET * (1.0 - setting->alpha) + count * setting->alpha;
            EP = EP * (1.0 - setting->alpha) + (2.0 * up / count - 1.0) * setting->alpha;
            up = 0;
            count = 0;
            theta = 0;
        }
    }
}

void dollar_imbalance_bar::on_tick( tick_detail_info &detail,
                                   const imbalance_bar_setting *setting) {
    auto money_delta = detail.money - last_tick.money;
    count += 1;
    vol += money_delta;
    auto delta = detail.last_price - last_tick.last_price;
    if (delta > 0) {
        up += 1;
        up_vol += money_delta;
        direct = P_DIRECT_RAISE;
    } else if (delta < 0)
        direct = P_DIRECT_DOWN;
    else {
        if (direct == P_DIRECT_RAISE) {
            up += 1;
            up_vol += money_delta;
        }
    }
    if (count == setting->initLen) {
        ET = count;
        EP = 2 * up_vol / count - vol / count;
        up_vol = 0;
        vol = 0;
        up = 0;
        count = 0;
    } else if (count >= setting->initLen) {
        theta += direct == P_DIRECT_RAISE ? 1 : -1;
        if (abs(theta) >= ET * abs(EP) or count >= setting->bound) {
            ET = ET * (1 - setting->alpha) + count * setting->alpha;
            EP = EP * (1 - setting->alpha) + (2 * up_vol / count - vol / count) * setting->alpha;
            up = 0;
            count = 0;
            theta = 0;
            up_vol = 0;
            vol = 0;
        }
    }
}

void volume_imbalance_bar::on_tick( tick_detail_info &detail,
                                   const imbalance_bar_setting *setting) {
    auto volume_delta = detail.volume - last_tick.volume;
    count += 1;
    vol += volume_delta;
    auto delta = detail.last_price - last_tick.last_price;
    if (delta > 0) {
        up += 1;
        up_vol += volume_delta;
        direct = P_DIRECT_RAISE;
    } else if (delta < 0)
        direct = P_DIRECT_DOWN;
    else {
        if (direct == P_DIRECT_RAISE) {
            up += 1;
            up_vol += volume_delta;
        }
    }
    if (count == setting->initLen) {
        ET = count;
        EP = 2 * up_vol / count - vol / count;
        up_vol = 0;
        vol = 0;
        up = 0;
        count = 0;
    } else if (count >= setting->initLen) {
        theta += (direct == P_DIRECT_RAISE ? 1 : -1) * volume_delta;
        if (abs(theta) >= ET * abs(EP) or count >= setting->bound) {
            ET = ET * (1 - setting->alpha) + count * setting->alpha;
            EP = EP * (1 - setting->alpha) + (2 * up_vol / count - vol / count) * setting->alpha;
            up = 0;
            count = 0;
            theta = 0;
            up_vol = 0;
            vol = 0;
        }
    }
}

void tick_run_bar::on_tick( tick_detail_info &detail,
                           const imbalance_bar_setting *setting) {
    count += 1;
    auto delta = detail.last_price - last_tick.last_price;
    if (delta > 0) {
        up += 1;
        direct = P_DIRECT_RAISE;
    } else if (delta < 0)
        direct = P_DIRECT_DOWN;
    else {
        if (direct == P_DIRECT_RAISE) {
            up += 1;
        }
    }
    if (count == setting->initLen) {
        ET = count;
        EP = 2 * up / count - 1;
        up = 0;
        count = 0;
    } else if (count >= setting->initLen) {
        theta = max(up, count - up);
        if (abs(theta) >= ET * max(EP, 1 - EP) or count >= setting->bound) {
            ET = ET * (1 - setting->alpha) + count * setting->alpha;
            EP = EP * (1 - setting->alpha) + (2 * up / count - 1) * setting->alpha;
            up = 0;
            count = 0;
            theta = 0;
        }
    }
}

void dollar_run_bar::on_tick( tick_detail_info &detail,
                             const imbalance_bar_setting *setting) {
    auto money_delta = detail.money - last_tick.money;
    count += 1;
    vol += money_delta;
    auto delta = detail.last_price - last_tick.last_price;
    if (delta > 0) {
        up += 1;
        up_vol += money_delta;
        direct = P_DIRECT_RAISE;
    } else if (delta < 0)
        direct = P_DIRECT_DOWN;
    else {
        if (direct == P_DIRECT_RAISE) {
            up += 1;
            up_vol += money_delta;
        }
    }
    if (count == setting->initLen) {
        ET = count;
        EP = up / count;
        EV_up = up == 0 ? 0 : up_vol / up;
        EV_down = count == up ? 0 : (vol - up_vol) / (count - up);
        up_vol = 0;
        vol = 0;
        up = 0;
        count = 0;
    } else if (count >= setting->initLen) {
        theta += max(up_vol, vol - up_vol);
        if (abs(theta) >= ET * max(EP * EV_up, (1 - EP) * EV_down) or count >= setting->bound) {
            ET = ET * (1 - setting->alpha) + count * setting->alpha;
            EP = EP * (1 - setting->alpha) + (2 * up_vol / count - vol / count) * setting->alpha;
            auto EV_up_New = up == 0 ? 0 : up_vol / up;
            EV_up = EV_up * (1 - setting->alpha) + EV_up_New * setting->alpha;
            auto EV_down_New = count = up ? 0 : (vol - up_vol) / (count - up);
            EV_down = EV_down * (1 - setting->alpha) + EV_down_New * setting->alpha;
            up = 0;
            count = 0;
            theta = 0;
            up_vol = 0;
            vol = 0;
        }
    }
}

void volume_run_bar::on_tick( tick_detail_info &detail,
                             const imbalance_bar_setting *setting) {
    if (nullptr == setting) return;
    auto volume_delta = detail.volume - last_tick.volume;
    count += 1;
    vol += volume_delta;
    auto delta = detail.last_price - last_tick.last_price;
    if (delta > 0) {
        up += 1;
        up_vol += volume_delta;
        direct = P_DIRECT_RAISE;
    } else if (delta < 0)
        direct = P_DIRECT_DOWN;
    else {
        if (direct == P_DIRECT_RAISE) {
            up += 1;
            up_vol += volume_delta;
        }
    }
    if (count == setting->initLen) {
        ET = count;
        EP = up / count;
        EV_up = up == 0 ? 0 : up_vol / up;
        EV_down = count == up ? 0 : (vol - up_vol) / (count - up);
        up_vol = 0;
        vol = 0;
        up = 0;
        count = 0;
    } else if (count >= setting->initLen) {
        theta += max(up_vol, vol - up_vol);
        if (abs(theta) >= ET * max(EP * EV_up, (1 - EP) * EV_down) or count >= setting->bound) {
            ET = ET * (1 - setting->alpha) + count * setting->alpha;
            EP = EP * (1 - setting->alpha) + (2 * up_vol / count - vol / count) * setting->alpha;
            auto EV_up_New = up == 0 ? 0 : up_vol / up;
            EV_up = EV_up * (1 - setting->alpha) + EV_up_New * setting->alpha;
            auto EV_down_New = count = up ? 0 : (vol - up_vol) / (count - up);
            EV_down = EV_down * (1 - setting->alpha) + EV_down_New * setting->alpha;
            up = 0;
            count = 0;
            theta = 0;
            up_vol = 0;
            vol = 0;
        }
    }
}

void imbalance_bar_cache::on_tick( tick_detail_info &detail) {
    auto setting = imbalance_bar_setting_cache::get_setting(detail.code);
    if (nullptr == setting) return;
    auto it = imbalance_bar_map_info.find(detail.code);
    if (it == imbalance_bar_map_info.end()) {
//        imbalance_bar_map_info.emplace(detail.code, make_shared<tick_imbalance_bar>());
        it = imbalance_bar_map_info.find(detail.code);
    }
    it->second->on_tick(detail, setting);
    it->second->set_last_tick(detail);
}

void imbalance_bar_tool::on_tick( tick_detail_info &detail) {
    for (auto &item :imbalance_bar_map_info) {
        item.second->on_tick(detail);
    }
}

void imbalance_bar_tool::Init() {
    imbalance_bar_setting_cache::Init();
    imbalance_bar_map_info.insert(
            std::make_pair("imbalance_bar_map_info", std::make_shared<imbalance_bar_cache>()));
}

void imbalance_bar_tool::session_end(const string &end_minute) {

}

/*typedef tick_module_contain<imbalance_bar_tool> imbalance_bar_contain;

REGISTER(imbalance_bar_contain)*/
