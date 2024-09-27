//
// Created by xyd on 2024/6/19.
//

#ifndef SIM_TRADER_SERVER_BAR_TOPIC_H
#define SIM_TRADER_SERVER_BAR_TOPIC_H

#include "common_header.h"
#include "nlohmann/json.hpp"
#include <unordered_set>
#include "spdlog/spdlog.h"
#include "utils/InstrumentTradeConfig.h"
#include "utils/Singleton.h"
#include "tick_common/domain_check.h"
#include "utils/local_string.h"
namespace topic {
    inline std::string format_tick_topic(const std::string &code) {
        return fmt::format("S|{}", code);
    }

    inline std::string format_spreed_tick_topic(const std::string &code) {
        return fmt::format("S|XYD.{}", code);
    }

    inline std::string format_spreed_volume_topic(const std::string &code,int window) {
        return fmt::format("XYD.{}.{}M.vbar", code,window);
    }

    inline std::string format_spreed_min_topic(const std::string &code,int window) {
        return fmt::format("XYD.{}.{}M.tbar", code,window);
    }

    inline std::string format_volume_topic(const std::string &code, const string &exchange, int window) {
        string str_window;
        if (window == 60) {
            str_window = "1H";
        } else {
            str_window = fmt::format("{}M", window);
        }
        return fmt::format("{}.{}.{}.vbar", exchange, code, str_window);
    }
    inline std::string format_volume_topic(const std::string &code, const string &exchange, const string& str_window) {
        return fmt::format("{}.{}.{}.vbar", exchange, code, str_window);
    }
    inline std::string format_min_topic(const std::string &code, const string &exchange, const string& str_window) {
        return fmt::format("{}.{}.{}.tbar", exchange, code, str_window);
    }

    inline std::string format_min_topic(const std::string &code, const string &exchange, int window) {
        string str_window;
        if (window == 60) {
            str_window = "1H";
        } else {
            str_window = fmt::format("{}M", window);
        }
        return fmt::format("{}.{}.{}.tbar", exchange, code, str_window);
    }

    inline std::string format_contact_volume_topic(const std::string &code, const std::string &exchange) {
        return fmt::format("{}.{}.VOL_BAR.batch", exchange, code);
    }

    template<class T1, class T2>
    inline void erase_from_contain(T1 &contain1, const T2 &contain2) {
        for (auto it = contain1.begin(); it != contain1.end();) {
            if (contain2.find(*it) != contain2.end()) {
                it = contain1.erase(it); // erase返回下一个元素的迭代器
            } else {
                ++it;
            }
        }
    }

    class SpreedSymbol {
    public:
        bool operator==(const SpreedSymbol &other) const {
            return first_leg_code == other.first_leg_code && second_leg_code == other.second_leg_code &&
                   first_redio == other.first_redio && second_redio == other.second_redio;
        };
        string first_leg_code;
        string second_leg_code;
        int first_redio;
        int second_redio;
    };
}
namespace std {
    template<> struct hash<topic::SpreedSymbol> {
        std::size_t operator()(const topic::SpreedSymbol &p) const noexcept {
            std::hash<std::string> string_hasher;
            std::hash<int> int_hasher;
            return string_hasher(p.first_leg_code) ^ int_hasher(p.first_redio)
                   ^ string_hasher(p.second_leg_code) ^ int_hasher(p.second_redio);
        }
    };
}
class BarTopic : public Singleton<BarTopic> {
public:
    enum class TopicType {
        SpreedTBar = 0,
        SpreedVBar,
        SpreedTick,
        Tick,
        TBar,
        VBar,
        ContactVbar,
        ContactTbar,
    };
    enum class OperatorType {
        OperatorTypeAdd = 0,
        OperatorTypeCancel
    };


    inline void init_normal_topic_set(const std::unordered_set<std::string> &code_set, int window) {
        for (const auto &code: code_set) {
            auto exchange = InstrumentTradeConfig::GetExchange(code);
            tick_topic_set.insert(topic::format_tick_topic(code));
            tbar_topic_set.insert(topic::format_min_topic(code, exchange, window));
            vbar_topic_set.insert(topic::format_volume_topic(code, exchange,window));
        }
    }

    inline void init_contact_topic_set(const std::unordered_set<std::string> &code_set) {
        for (const auto &code: code_set) {
            auto exchange = InstrumentTradeConfig::GetExchange(code);
            contact_topic_vbar_set.insert(topic::format_contact_volume_topic(code, exchange));
        }
    }

    inline void init_spreed_topic_set(const std::unordered_set<std::string> &code_set) {
        for (const auto &code: code_set) {
            spreed_tbar_topic_set.insert(topic::format_spreed_tick_topic(code));
//            spreed_vbar_topic_set.insert(topic::format_spreed_volume_topic(code));
//            spreed_tick_topic_set.insert(topic::format_spreed_min_topic(code));
        }
    }

    inline bool is_subscribed(TopicType topic_type, const std::string &code) {
        std::lock_guard lock(m_mutex);
        switch (topic_type) {
            case TopicType::Tick:
                return tick_code_set.find(code) != tick_code_set.end();
            case TopicType::TBar:
                return time_bar_code_set.find(code) != time_bar_code_set.end();
            case TopicType::VBar:
                return volume_bar_code_set.find(code) != volume_bar_code_set.end();
            case TopicType::ContactVbar:
                return contact_vbar_code_set.find(code) != contact_vbar_code_set.end();
            case TopicType::ContactTbar:
                return contact_tbar_code_set.find(code) != contact_vbar_code_set.end();
            default:
                return false;
        }
    }
    inline void
    subscriber(TopicType topic_type, OperatorType operator_type, const std::unordered_set<std::string> &code_set) {
        std::lock_guard lock(m_mutex);
        std::unordered_set<std::string> temp_code_set;
        if (topic_type == TopicType::Tick || topic_type == TopicType::TBar|| topic_type == TopicType::VBar)
        {
            for (const auto &code: code_set) {
                if(local_string::EndWith(code,"888")){
                    auto symbol = local_string::get_brief_code(code);
                    transform(symbol.begin(), symbol.end(), symbol.begin(), ::toupper);
                    DomainCheck::get()->get_domain_code(symbol);
                    temp_code_set.insert(DomainCheck::get()->get_domain_code(symbol));
                    temp_code_set.insert(code);
                }else{
                    temp_code_set.insert(code);
                }
            }
        }else if (topic_type == TopicType::ContactTbar)
        {
            for (const auto &code: code_set) {
                if(local_string::EndWith(code,"999")){
                    auto symbol = local_string::get_brief_code(code);
                    transform(symbol.begin(), symbol.end(), symbol.begin(), ::toupper);
                    temp_code_set.insert(DomainCheck::get()->get_domain_code(symbol));
                }else{
                    temp_code_set.insert(code);
                }
            }
        }
        switch (topic_type) {
            case TopicType::Tick:
                if (operator_type == OperatorType::OperatorTypeAdd) {
                    tick_code_set.insert(temp_code_set.begin(), temp_code_set.end());
                } else {
                    topic::erase_from_contain(tick_code_set, temp_code_set);
                }
                break;
            case TopicType::TBar:
                if (operator_type == OperatorType::OperatorTypeAdd) {
                    time_bar_code_set.insert(temp_code_set.begin(), temp_code_set.end());
                } else {
                    topic::erase_from_contain(time_bar_code_set, temp_code_set);
                }
                break;
            case TopicType::VBar:
                if (operator_type == OperatorType::OperatorTypeAdd) {
                    volume_bar_code_set.insert(temp_code_set.begin(), temp_code_set.end());
                } else {
                    topic::erase_from_contain(volume_bar_code_set, temp_code_set);
                }
                break;
            case TopicType::ContactVbar:
                if (operator_type == OperatorType::OperatorTypeAdd) {
                    contact_vbar_code_set.insert(code_set.begin(), code_set.end());
                } else {
                    topic::erase_from_contain(contact_vbar_code_set, code_set);
                }
                break;
            case TopicType::ContactTbar:
                if (operator_type == OperatorType::OperatorTypeAdd) {
                    contact_tbar_code_set.insert(temp_code_set.begin(), temp_code_set.end());
                } else {
                    topic::erase_from_contain(contact_tbar_code_set, temp_code_set);
                }
                break;
            default:
                break;
        }

    }

    inline void
    subscriber(TopicType topic_type, OperatorType operator_type,
               const std::unordered_set<topic::SpreedSymbol> &code_set) {
        std::lock_guard lock(m_mutex);
        switch (topic_type) {
            case TopicType::SpreedVBar:
                if (operator_type == OperatorType::OperatorTypeAdd) {
                    spreed_volume_bar_code_set.insert(code_set.begin(), code_set.end());
                } else {
                    topic::erase_from_contain(spreed_volume_bar_code_set, code_set);
                }
                break;
            case TopicType::SpreedTBar:
                if (operator_type == OperatorType::OperatorTypeAdd) {
                    spreed_time_bar_code_set.insert(code_set.begin(), code_set.end());
                } else {
                    topic::erase_from_contain(spreed_time_bar_code_set, code_set);
                }
                break;
            case TopicType::SpreedTick:
                if (operator_type == OperatorType::OperatorTypeAdd) {
                    spreed_tick_code_set.insert(code_set.begin(), code_set.end());
                } else {
                    topic::erase_from_contain(spreed_tick_code_set, code_set);
                }
                break;
            default:
                break;
        }

    }
    inline bool is_subscribed(TopicType topic_type, const topic::SpreedSymbol &spreed_code) {
        std::lock_guard lock(m_mutex);
        switch (topic_type) {
            case TopicType::SpreedTick:
                return spreed_tick_code_set.find(spreed_code) != spreed_tick_code_set.end();
            case TopicType::SpreedVBar:
                return spreed_volume_bar_code_set.find(spreed_code) != spreed_volume_bar_code_set.end();
            case TopicType::SpreedTBar:
                return spreed_time_bar_code_set.find(spreed_code) != spreed_time_bar_code_set.end();
            default:
                return false;
        }
    }
    inline nlohmann::json QueryTopic(TopicType topic_type) {
        switch (topic_type) {
            case TopicType::SpreedTBar:
                return spreed_tbar_topic_set;
            case TopicType::SpreedVBar:
                return spreed_vbar_topic_set;
            case TopicType::SpreedTick:
                return spreed_tick_topic_set;
            case TopicType::Tick:
                return tick_topic_set;
            case TopicType::TBar:
                return tbar_topic_set;
            case TopicType::VBar:
                return vbar_topic_set;
            case TopicType::ContactVbar:
                return contact_topic_vbar_set;
            default:
                return std::unordered_set<std::string>{};
        }
    }

private:
    std::mutex m_mutex;
    std::unordered_set<std::string> spreed_tbar_topic_set;
    std::unordered_set<std::string> spreed_vbar_topic_set;
    std::unordered_set<std::string> spreed_tick_topic_set;
    std::unordered_set<std::string> tick_topic_set;
    std::unordered_set<std::string> tbar_topic_set;
    std::unordered_set<std::string> vbar_topic_set;
    std::unordered_set<std::string> contact_topic_vbar_set;
    std::unordered_set<std::string> tick_code_set;
    std::unordered_set<std::string> time_bar_code_set;
    std::unordered_set<std::string> volume_bar_code_set;
    std::unordered_set<std::string> contact_vbar_code_set;
    std::unordered_set<std::string> contact_tbar_code_set;
    std::unordered_set<topic::SpreedSymbol> spreed_volume_bar_code_set;
    std::unordered_set<topic::SpreedSymbol> spreed_time_bar_code_set;
    std::unordered_set<topic::SpreedSymbol> spreed_tick_code_set;
};

#endif
