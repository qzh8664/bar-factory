//
// Created by xyd on 2024/6/21.
//
#include <cfloat>
#include "utils/local_string.h"
#include "tick_publish.h"
#include "tick_common/global_content.h"
#include "zmq_conn/zmq_adaptor.h"
#include "tick_common/BarTopic.h"
#include "module/module.h"
#include "module/register.h"
#include "Singleton.h"
#include "tick_common/mong_sync.h"
#include "run_timer.h"

static double format_price(const string &code, const double price) {
    auto tick_size = InstrumentTradeConfig::GetTickSize(code);
    return local_string::Round(std::floor(price / tick_size) * tick_size, 3);
}

tick_detail_info tick_publisher::calc_main_code_bar(const unordered_map<string, tick_detail_info> &detail_map,
                                                    const string &symbol) {
    ENTER_FUNCTION;
    tick_detail_info result_detail;
    result_detail.code = fmt::format("{}999", symbol);
    result_detail.volume = 0;
    result_detail.open_interest = 0;
    for (auto &[code, code_detail]: detail_map) {
        result_detail.trade_day = code_detail.trade_day;
        result_detail.exchange = code_detail.exchange;
        result_detail.volume += code_detail.volume;
        result_detail.open_interest += code_detail.open_interest;
        result_detail.money += code_detail.money;
        result_detail.open += code_detail.open * code_detail.open_interest;
        result_detail.last_price += code_detail.last_price * code_detail.open_interest;
        result_detail.high += code_detail.high * code_detail.open_interest;
        result_detail.low += code_detail.low * code_detail.open_interest;
    }
    result_detail.open = format_price(result_detail.code, result_detail.open / result_detail.open_interest);
    result_detail.last_price = format_price(result_detail.code, result_detail.last_price / result_detail.open_interest);
    result_detail.high = format_price(result_detail.code, result_detail.high / result_detail.open_interest);
    result_detail.low = format_price(result_detail.code, result_detail.low / result_detail.open_interest);
    EXIT_FUNCTION;
    return result_detail;
}

void tick_publisher::Init() {
    nlohmann::json &config = global_content::GetInstance().get_config();
    if (config.contains("tick_redis_interval")) {
        m_redis_tick_check.set_publish_interval(config["tick_redis_interval"].get<int>());
    }else{
        if (config.contains("redis_interval")) {
            m_redis_tick_check.set_publish_interval(config["redis_interval"].get<int>());
        }else {
            m_redis_tick_check.set_publish_interval(0);
        }
    }
    if (config.contains("pub_interval")) {
        m_publishCheck.set_publish_interval(config["pub_interval"].get<int>());
        m_day_main_code_publishCheck.set_publish_interval(config["pub_interval"].get<int>());

    } else {
        m_publishCheck.set_publish_interval(0);
        m_day_main_code_publishCheck.set_publish_interval(0);
    }
    if (config.contains("redis_interval")) {
        m_redis_publish_check.set_publish_interval(config["redis_interval"].get<int>());
    } else {
        m_redis_publish_check.set_publish_interval(0);
    }
    ///日终把数据入库
    global_content::GetInstance().AddTimer("3 20 15 * * * *",
                                           [this] { this->dump_day_main_code(); });
}

void tick_publisher::dump_day_main_code() {
    mongocxx::options::replace replace_opt;
    replace_opt.upsert(true);
    std::chrono::milliseconds now = std::chrono::milliseconds
            (ec::Date().stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    for (auto &[brief_code, detail_map]: m_main_code_publish_map) {
        auto result = calc_main_code_bar(detail_map, brief_code);
        std::chrono::milliseconds time_value = std::chrono::milliseconds
                (day_bar_timestamp * 1000l
                 + 8 * 60 * 60 * 1000l);
        auto
                insert_data = bsoncxx::builder::stream::document{}
                << "windows" << 24 * 60
                << "trade_date" << TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT)
                << "code" << fmt::format("{}999", brief_code)
                << "is_domain" << 1
                << "open" << local_string::Round(result.open, 2)
                << "high" << local_string::Round(result.high, 2)
                << "low" << local_string::Round(result.low, 2)
                << "close" << local_string::Round(result.last_price, 2)
                << "volume" << result.volume
                << "open_interest" << result.open_interest
                << "money" << result.money
                << "datetime" << bsoncxx::types::b_date(time_value)
                << "insert_time" << bsoncxx::types::b_date(now)
                << bsoncxx::builder::stream::finalize;
        auto conf = bsoncxx::builder::stream::document{} << "windows" << 24 * 60
                                                         << "trade_date"
                                                         << TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT)
                                                         << "code" << fmt::format("{}999", brief_code)
                                                         << "datetime" << bsoncxx::types::b_date(time_value)
                                                         << bsoncxx::builder::stream::finalize;
        MongoSync::get()->replaceOneSync("fu_windows_min_bar", conf, insert_data, replace_opt);
    }

    for (auto &[brief_code, detail_map]: m_main_code_publish_map) {
        for (auto &[code, result]: detail_map) {
            std::chrono::milliseconds time_value = std::chrono::milliseconds
                    (day_bar_timestamp * 1000l
                     + 8 * 60 * 60 * 1000l);
            auto
                    insert_data = bsoncxx::builder::stream::document{}
                    << "windows" << 24 * 60
                    << "trade_date" << TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT)
                    << "code" << code
                    << "is_domain" << 1
                    << "open" << local_string::Round(result.open, 2)
                    << "high" << local_string::Round(result.high, 2)
                    << "low" << local_string::Round(result.low, 2)
                    << "close" << local_string::Round(result.last_price, 2)
                    << "volume" << result.volume
                    << "open_interest" << result.open_interest
                    << "money" << result.money
                    << "datetime" << bsoncxx::types::b_date(time_value)
                    << "insert_time" << bsoncxx::types::b_date(now)
                    << bsoncxx::builder::stream::finalize;
            auto conf = bsoncxx::builder::stream::document{} << "windows" << 24 * 60
                                                             << "trade_date"
                                                             << TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT)
                                                             << "code" << code
                                                             << "datetime" << bsoncxx::types::b_date(time_value)
                                                             << bsoncxx::builder::stream::finalize;
            MongoSync::get()->replaceOneSync("fu_windows_min_bar", conf, insert_data, replace_opt);
        }
    }

    for (auto &[code, detail]: m_publish_map) {
        auto brief_code = local_string::get_brief_code(detail.code);
        std::chrono::milliseconds time_value = std::chrono::milliseconds
                (day_bar_timestamp * 1000l
                 + 8 * 60 * 60 * 1000l);
        auto close = detail.close;
        if (close == DBL_MAX || close == 0) {
            close = detail.last_price;
        }
        auto
                insert_data = bsoncxx::builder::stream::document{}
                << "windows" << 24 * 60
                << "trade_date" << TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT)
                << "code" << fmt::format("{}888", brief_code)
                << "is_domain" << 1
                << "open" << local_string::Round(detail.open, 2)
                << "high" << local_string::Round(detail.high, 2)
                << "low" << local_string::Round(detail.low, 2)
                << "close" << local_string::Round(close, 2)
                << "volume" << detail.volume
                << "open_interest" << detail.open_interest
                << "money" << detail.money
                << "datetime" << bsoncxx::types::b_date(time_value)
                << "insert_time" << bsoncxx::types::b_date(now)
                << bsoncxx::builder::stream::finalize;
        auto conf = bsoncxx::builder::stream::document{} << "windows" << 24 * 60
                                                         << "trade_date"
                                                         << TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT)
                                                         << "code" << fmt::format("{}888", brief_code)
                                                         << "datetime" << bsoncxx::types::b_date(time_value)
                                                         << bsoncxx::builder::stream::finalize;
        MongoSync::get()->replaceOneSync("fu_windows_min_bar", conf, insert_data, replace_opt);
    }
}

void tick_publisher::day_main_code_process(tick_detail_info &tick_detail, bool is_domain) {
    auto brief_code = local_string::get_brief_code(tick_detail.code);
    auto it = m_main_code_publish_map.find(brief_code);
    if (it == m_main_code_publish_map.end()) {
        m_main_code_publish_map[brief_code] = unordered_map<string, tick_detail_info>();
        m_main_code_publish_map[brief_code][tick_detail.code] = tick_detail;
        return;
    } else {
        it->second[tick_detail.code] = tick_detail;
    }
    if (!is_domain) return;
    if (!m_day_main_code_publishCheck.check_and_update(brief_code)) return;
    if (BarTopic::get()->is_subscribed(BarTopic::TopicType::ContactTbar, tick_detail.code)) {
        auto result = calc_main_code_bar(it->second, brief_code);
        PublisherContain::GetInstance().publish(
                topic::format_min_topic(result.code, result.exchange, "1D"),
                result.to_day_bar_json(result.code, day_bar_timestamp, m_trade_date));
    }

}

void tick_publisher::on_tick(tick_detail_info &pDepthMarketData) {
    if (day_bar_timestamp == 0) {
        auto trade_date = TradeDate::getTradeDate();
        trade_date.setHour(8);
        day_bar_timestamp = trade_date.stamp();
        m_trade_date = trade_date.format("%Y%m%d");
    }
    auto is_domain = DomainCheck::get()->is_domain_code(pDepthMarketData.code);
    if (is_domain) {
        m_publish_map[fmt::format("{}.{}", pDepthMarketData.exchange, pDepthMarketData.code)]
                = pDepthMarketData;
    }
    ///主连推送
    day_main_code_process(pDepthMarketData, is_domain);
    ///热力图推送
    if (m_redis_publish_check.check_and_update()) {
        auto redis_conn = global_content::GetInstance().getRedisClient();
        if (redis_conn != nullptr) {
            SPDLOG_INFO("publish redis tick m_publish_map begin size:{}", m_publish_map.size());
            unordered_map<string, string> pub_map;
            for (auto &tick: m_publish_map) {
                auto buffer =tick.second.to_redis_json().dump();
                global_content::GetInstance().get_db_thread().commit([redis_conn, tick,buffer]() {
                    redis_conn->hset("ALL_SYMBOL_QUOT_TICK",tick.first, buffer);
                });
            }
        }
    }
    if (m_redis_tick_check.check_and_update()) {
        auto redis_conn = global_content::GetInstance().getRedisClient();
        if (redis_conn != nullptr) {
            for (auto &[key, symbol_tick]: m_main_code_publish_map) {
                for (auto &tick: symbol_tick) {
                    auto buffer =tick.second.to_tac_json().dump();
                    global_content::GetInstance().get_db_thread().commit([redis_conn, tick,buffer]() {
                        redis_conn->hset("ALL_SYMBOL_DEPTH_TICK",fmt::format("{}.{}", tick.second.exchange,tick.first),buffer);
                    });
                }
            }
        }
    }
    if (m_db_dump_check.check_and_update()) {
        dump_day_main_code();
    }
    if (!m_publishCheck.check_and_update(pDepthMarketData.code)) return;
    if (BarTopic::get()->is_subscribed(BarTopic::TopicType::Tick, pDepthMarketData.code)) {
        auto sub_code = pDepthMarketData.code;
        if (is_domain) {
            sub_code = fmt::format("{}888", local_string::get_brief_code(pDepthMarketData.code));
            PublisherContain::GetInstance().publish(topic::format_tick_topic(sub_code),
                                                    pDepthMarketData.to_tac_json(sub_code));
        }
        PublisherContain::GetInstance().publish(topic::format_tick_topic(pDepthMarketData.code),
                                                pDepthMarketData.to_tac_json(pDepthMarketData.code));
    }
    if (BarTopic::get()->is_subscribed(BarTopic::TopicType::TBar, pDepthMarketData.code)) {
        auto sub_code = pDepthMarketData.code;
        if (day_bar_timestamp == 0) {
            auto trade_date = TradeDate::getTradeDate();
            trade_date.setHour(8);
            day_bar_timestamp = trade_date.stamp();
            m_trade_date = trade_date.format("%Y%m%d");
        }
        if (is_domain) {
            sub_code = fmt::format("{}888", local_string::get_brief_code(pDepthMarketData.code));
            PublisherContain::GetInstance().publish(
                    topic::format_min_topic(sub_code, pDepthMarketData.exchange, "1D"),
                    pDepthMarketData.to_day_bar_json(sub_code, day_bar_timestamp, m_trade_date));
        }
        PublisherContain::GetInstance().publish(
                topic::format_min_topic(pDepthMarketData.code, pDepthMarketData.exchange, "1D"),
                pDepthMarketData.to_day_bar_json(pDepthMarketData.code, day_bar_timestamp, m_trade_date));
    }
}

typedef tick_module_contain<tick_publisher> tick_publisher_contain;

REGISTER(tick_publisher_contain)
