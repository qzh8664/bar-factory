//
// Created by xyd on 2024/6/24.
//

#include "spreed_tick_publish.h"
#include "common/global_content.h"
#include "zmq_conn/zmq_adaptor.h"
#include "memory_data_cache/BarTopic.h"
#include "module/module.h"
#include "module/register.h"

void spreed_tick_publish::Init() {
    nlohmann::json &config = global_content::GetInstance().get_config();
    if (config.contains("pub_interval")) {
        m_publishCheck.set_publish_interval(config["pub_interval"].get<int>());
    } else {
        m_publishCheck.set_publish_interval(0);
    }
    if (config.contains("tick_redis_interval")) {
        m_redis_tick_check.set_publish_interval(config["tick_redis_interval"].get<int>());
    }else{
        if (config.contains("redis_interval")) {
            m_redis_tick_check.set_publish_interval(config["redis_interval"].get<int>());
        }else {
            m_redis_tick_check.set_publish_interval(0);
        }
    }
    speed_code_config_map = init_speed_code_config_map();
    for (auto &[key, value]: speed_code_config_map) {
        local_string::remove_suffix(value.speed_code,".T_BAR");
        local_string::remove_suffix(value.speed_code,".VOL_BAR");
        auto first_it = code_to_speed_code_map.find(value.first_leg_code);
        if (first_it == code_to_speed_code_map.end()) {
            code_to_speed_code_map[value.first_leg_code] = unordered_set<topic::SpreedSymbol>({key});
        } else {
            first_it->second.insert(key);
        }
        auto second_it = code_to_speed_code_map.find(value.second_leg_code);
        if (second_it == code_to_speed_code_map.end()) {
            code_to_speed_code_map[value.second_leg_code] = unordered_set<topic::SpreedSymbol>({key});
        } else {
            second_it->second.insert(key);
        }
    }
    for (auto &speed_detail: speed_code_config_map) {
        spreed_tick speed_tick_info;
        speed_tick_info.code_detail = &speed_detail.second;
        speed_tick_info.first_leg_tick.code = speed_detail.second.first_leg_code;
        speed_tick_info.second_leg_tick.code = speed_detail.second.second_leg_code;
        code_to_speed_tick_map[speed_detail.first] = speed_tick_info;
    }
}

void spreed_tick_publish::on_tick(tick_detail_info &detail) {
    auto spreed_code_it = code_to_speed_code_map.find(detail.code);
    if (spreed_code_it == code_to_speed_code_map.end())
        return;
    for (auto &spreed_code: spreed_code_it->second) {
        auto tick_it = code_to_speed_tick_map.find(spreed_code);
        if (tick_it == code_to_speed_tick_map.end())
            continue;
        if (tick_it->second.first_leg_tick.code == detail.code)
            tick_it->second.first_leg_tick = detail;
        else if (tick_it->second.second_leg_tick.code == detail.code)
            tick_it->second.second_leg_tick = detail;
        if (tick_it->second.second_leg_tick.last_price == 0
            || tick_it->second.first_leg_tick.last_price == 0)
            continue;
        if (detail.code == tick_it->second.code_detail->main_code) {
            tick_it->second.calc_the_speed_tick();
            if (!m_publishCheck.check_and_update(tick_it->second.code_detail->speed_code)) return;
            if (!BarTopic::get()->is_subscribed(BarTopic::TopicType::SpreedTick, spreed_code)) return;
            PublisherContain::GetInstance().publish(topic::format_spreed_tick_topic
                                                            (tick_it->second.code_detail->speed_code),
                                                    tick_it->second.to_json());
        }
    }
    if(m_redis_tick_check.check_and_update()){
        auto redis_conn = global_content::GetInstance().getRedisClient();
        for(auto &spreed_tick: code_to_speed_tick_map){
            auto buffer =spreed_tick.second.to_json().dump();
            global_content::GetInstance().get_db_thread().commit([redis_conn, spreed_tick,buffer]() {
                redis_conn->hset("ALL_SYMBOL_DEPTH_TICK",fmt::format("XYD.{}",spreed_tick.second.code_detail->speed_code),
                                 buffer);
            });
        }
    }
}

typedef tick_module_contain<spreed_tick_publish> spreed_tick_publisher_contain;

REGISTER(spreed_tick_publisher_contain)