//
// Created by xyd on 2024/8/16.
//

//
// Created by admin、 on 2023/3/21.
//

#include "utils/date.h"
#include "utils/InstrumentTradeConfig.h"
#include "utils/local_string.h"
#include "module/register.h"
#include "tick_common/TradeDate.h"
#include "volume_bar_split_tick.h"
#include <zmq_conn/zmq_adaptor.h>
#include "tick_common/global_content.h"
#include "mongo_header.h"
#include "tick_common/domain_check.h"
#include "tick_common/BarTopic.h"
#include "tick_common/mong_sync.h"

#define VOLUME_BAR_DB "volume_bar_split_tick"


void VolumeBarSplitTick::Init() {
    ENTER_FUNCTION_INFO;
    nlohmann::json &config = global_content::GetInstance().get_config();
    string volume_bar_hold_size;
    std::vector<int> cycle_list;
    m_bar_composite.set_db_name("volume_bar_split_tick");
    m_bar_composite.set_topic_name("on_split_tick_volume_bar");
    if (config.contains("volume_bar_hold_size")) {
        for (auto &window: config["volume_bar_hold_size"]) {
            auto cycle = window.get<int>();
            SPDLOG_INFO("get cycle :{}", cycle);
            if (cycle == 1) continue;
            cycle_list.push_back(cycle);
        }
        m_code_volume_threshold.Init(1);
        m_bar_composite.set_window_list(cycle_list);
    }
    m_batch_size = 10;
    if (config.contains("batch_size")) {
        m_batch_size = config["batch_size"].get<int>();
    }
    if (config.contains("pub_interval")) {
        m_publishCheck.set_publish_interval(config["pub_interval"].get<int>());
    } else {
        m_publishCheck.set_publish_interval(0);
    }
    EXIT_FUNCTION_INFO;
}

void VolumeBarSplitTick::dump_to_db_batch(VolumeBarDetail &detail) {
    ENTER_FUNCTION;
    auto builder = bsoncxx::builder::stream::document{};
    auto trade_date = TradeDate::getTradeDate().format(DEFAULT_DATE_FORMAT);
    auto update_data_builder = bsoncxx::builder::stream::document{};
    auto date_begin_time = ec::Date(detail.begin_time, "%Y%m%d %H:%M:%S");
    std::chrono::milliseconds begin_time_value = std::chrono::milliseconds
            (date_begin_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l + detail.begin_millisecond);
    auto date_end_time = ec::Date(detail.end_time, "%Y%m%d %H:%M:%S");
    auto str_end_time = date_end_time.format("%H:%M:%S");
    auto code_str_end_time = InstrumentTradeConfig::GetEndTime(detail.code);
    auto code_str_begin_time = InstrumentTradeConfig::GetBeginTime(detail.code);
    if (str_end_time > code_str_end_time &&
        str_end_time < code_str_begin_time) {
        detail.end_time = TradeDate::get_minute_str(code_str_end_time);
        date_end_time = ec::Date(detail.end_time, "%Y%m%d %H:%M:%S");
    }
    std::chrono::milliseconds end_time_value = std::chrono::milliseconds
            (date_end_time.stamp() * 1000l
             + 8 * 60 * 60 * 1000l + detail.end_millisecond);
    auto insert_data = builder
            << "code" << detail.code
            << "trade_date" << trade_date
            << "begin_time" << bsoncxx::types::b_date(begin_time_value)
            << "end_time" << bsoncxx::types::b_date(end_time_value)
            << "exchange" << detail.exchange
            << "open" << local_string::Round(detail.open, 3)
            << "high" << local_string::Round(detail.high, 3)
            << "low" << local_string::Round(detail.low, 3)
            << "close" << local_string::Round(detail.close, 3)
            << "volume" << detail.volume - detail.begin_volume
            << "openint" << detail.open_interest - detail.begin_open_interest
            << "turnover" << detail.money
            << "window" << detail.window
            << "symbol" << detail.symbol
            << "is_domain" << detail.is_domain
            << "dur_sec" << detail.dur_sec
            << "lift_volume" << detail._lift_volume
            << "hit_volume" << detail._hit_volume
            << "lift_OI_volume" << detail._lift_OI_volume
            << "hit_OI_volume" << detail._hit_OI_volume
            << "lift_open_OI" << detail._lift_open_OI
            << "lift_close_OI" << detail._lift_close_OI
            << "hit_open_OI" << detail._hit_open_OI
            << "hit_close_OI" << detail._hit_close_OI
            << bsoncxx::builder::stream::finalize;
    MongoSync::get()->insertOneSync(VOLUME_BAR_DB, std::move(insert_data));
    EXIT_FUNCTION;
}

void VolumeBarSplitTick::dump_to_db(VolumeBarDetail &detail) {
    ENTER_FUNCTION;
/*    detail.is_domain = DomainCheck::get()->is_domain_code(detail.code) ? 1 : 0;
    detail.symbol = local_string::get_brief_code(detail.code);
    transform(detail.symbol.begin(), detail.symbol.end(), detail.symbol.begin(), ::toupper);
    auto pub_msg = detail.to_json();
    pub_msg["tick_micro_stamp"] = m_tick_stamp_dur.count();
    PublisherContain::GetInstance().publish("on_volume_bar", pub_msg);
    SPDLOG_INFO("on_volume_bar :{}", pub_msg.dump());
    dump_to_db_batch(detail);*/
    bar_composite(detail);
    EXIT_FUNCTION;
}

void VolumeBarSplitTick::trade_ahead_end(const string &end_minute) {
    ENTER_FUNCTION;
    EXIT_FUNCTION;
}

void VolumeBarSplitTick::update_VolumeBarDetail(const tick_detail_info &detail, VolumeBarDetail &p_detail) {
    ENTER_FUNCTION;
    p_detail.low = detail.last_price > p_detail.low ? p_detail.low : detail.last_price;
    p_detail.high = detail.last_price > p_detail.high ? detail.last_price : p_detail.high;
    p_detail.close = detail.last_price;
    p_detail.volume = detail.volume;
    p_detail.money = detail.money;
    p_detail.open_interest = detail.open_interest;
    p_detail.end_millisecond = detail.millisecond;
    EXIT_FUNCTION;
}

void VolumeBarSplitTick::fill_detail(const tick_detail_info &detail, VolumeBarDetail &p_detail) {
    ENTER_FUNCTION;
    p_detail.code = detail.code;
    p_detail.trade_day = detail.trade_day;
    p_detail.begin_volume = detail.volume;
    if (detail.update_time == "20:59:00") {
        p_detail.begin_time = TradeDate::get_minute_str("21:00:00");
    } else if (detail.update_time == "08:59:00") {
        p_detail.begin_time = TradeDate::get_minute_str("09:00:00");
    } else if (detail.update_time == "09:29:00") {
        p_detail.begin_time = TradeDate::get_minute_str("09:30:00");
    } else {
        p_detail.begin_time = TradeDate::get_minute_str(detail.update_time);
    }
    p_detail.end_time = "";
    p_detail.low = detail.last_price;
    p_detail.high = detail.last_price;
    p_detail.volume = detail.volume;
    p_detail.open = detail.last_price;
    p_detail.exchange = detail.exchange;
    p_detail.begin_open_interest = detail.open_interest;
    p_detail.open_interest = detail.open_interest;
    p_detail.up_limit_price = detail.UpperLimitPrice;
    p_detail.low_limit_price = detail.LowerLimitPrice;
    p_detail.begin_millisecond = detail.millisecond;
    EXIT_FUNCTION;
}


bool VolumeBarSplitTick::check_out_time(const tick_detail_info &detail) {
    auto it = end_time_map.find(detail.code);
    if (it == end_time_map.end()) {
        auto end_time = InstrumentTradeConfig::GetEndTime(detail.code);
        end_time_map[detail.code] = end_time;
        if (detail.update_time > end_time && detail.update_time < "20:00:00") {
            return true;
        }
    } else {
        if (detail.update_time > it->second && detail.update_time < "20:00:00") {
            return true;
        }
    }
    return false;
}

bool VolumeBarSplitTick::is_auction_tick(const tick_detail_info &detail) {
    auto it = begin_time_map.find(detail.code);
    if (it == begin_time_map.end()) {
        auto begin_time = InstrumentTradeConfig::GetBeginTime(detail.code);
        begin_time_map[detail.code] = begin_time;
        if ((detail.update_time == "09:29:00" && begin_time == "09:30:00") ||
            detail.update_time == "08:59:00"
            || detail.update_time == "20:59:00") {
            return true;
        }
    } else {
        if ((detail.update_time == "09:29:00" && it->second == "09:30:00") ||
            detail.update_time == "08:59:00"
            || detail.update_time == "20:59:00") {
            return true;
        }
    }
    return false;
}

void VolumeBarSplitTick::session_end(const string &end_minute) {
    ENTER_FUNCTION_INFO;
    std::lock_guard lock(m_mutex);
    if (TradeDate::isHolidays()) {
        SPDLOG_INFO("is holiday return");
        return;
    }
    for (auto it = bar_map.begin(); it != bar_map.end();) {
        if (!InstrumentTradeConfig::IsNightOrLastEndTime(it->second.parse.code, end_minute)) {
            it++;
            continue;
        }
        auto end_time = TradeDate::get_minute_str(end_minute);
        if (it->second.parse.end_time == end_time) {
            bar_map.erase(it++);
            continue;
        }
        it->second.parse.end_time = end_time;
        calc_new_field(it->second);
        dump_to_db(it->second.parse);
        bar_map.erase(it++);
    }
    EXIT_FUNCTION_INFO;
}

void VolumeBarSplitTick::new_VolumeBarDetail(const tick_detail_info &detail) {
    CodeDetail p_detail;
    p_detail.parse.window = 1;
    fill_detail(detail, p_detail.parse);
    p_detail.parse.is_domain = DomainCheck::get()->is_domain_code(detail.code) ? 1 : 0;
    p_detail.parse.symbol = local_string::get_brief_code(detail.code);
//    transform(p_detail.parse.symbol.begin(), p_detail.parse.symbol.end(),
//              p_detail.parse.symbol.begin(), ::toupper);
    p_detail.last_pub_time = ec::Date();
    p_detail.range.reset_delta();
    volume_range_on_tick(detail, p_detail.range);
    bar_map.emplace(detail.code, p_detail);
}

void VolumeBarSplitTick::on_tick(const tick_detail_info &detail) {
    ENTER_FUNCTION;
    bool is_recall_tick = false;
    {
        std::lock_guard lock(m_mutex);
        if (check_out_time(detail)) {
            return;
        }
        auto now_date_time = ec::Date();
        ///非盘中的数据过滤
        if ((detail.update_time < "20:59:00" && detail.update_time > "16:00")
            || (detail.update_time < "08:59:00" && detail.update_time >= "03:00")) {
            return;
        }
        ///日盘过滤夜盘的TICK,防止影响夜盘数据
        if (now_date_time.hour() >= 8 && now_date_time.hour() < 20) {
            if (detail.update_time > "20:00" || detail.update_time < "08:00") {
                return;
            }
        }
        if (is_auction_tick(detail)) {
            bar_map.erase(detail.code);
        }
/*    price_range_on_tick(detail);*/
        auto now = std::chrono::system_clock::now();
        m_tick_stamp_dur = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch());
        bool is_domain = DomainCheck::get()->is_his_domain_code(detail.code);
        bool publish_flag = m_publishCheck.check_and_update(detail.code) && is_domain;
        auto threshold = m_code_volume_threshold.get_code_threshold(detail.code);
        if (threshold == 0) {
            return;
        }
        auto it = bar_map.find(detail.code);
        if (it == bar_map.end()) {
            new_VolumeBarDetail(detail);
        } else {
            if (detail.volume - it->second.parse.begin_volume >= threshold) {
                auto new_tick_detail = detail;
                if (detail.volume - it->second.parse.begin_volume > threshold) {
                    is_recall_tick = true;
                    new_tick_detail.volume = it->second.parse.begin_volume + threshold;
                    new_tick_detail.open_interest = it->second.parse.open_interest +
                                                    (detail.open_interest - it->second.parse.open_interest)
                                                    * (new_tick_detail.volume - it->second.parse.volume) /
                                                    (detail.volume - it->second.parse.volume);
                    update_VolumeBarDetail(new_tick_detail, it->second.parse);
                    volume_range_on_tick(new_tick_detail, it->second.range);
                } else {
                    update_VolumeBarDetail(detail, it->second.parse);
                    volume_range_on_tick(detail, it->second.range);
                }
                it->second.parse.end_time = TradeDate::get_minute_str(detail.update_time);
                calc_new_field(it->second);
                dump_to_db(it->second.parse);
                ///批量推送
                fill_detail(new_tick_detail, it->second.parse);
                it->second.last_pub_time = ec::Date();
            } else {
                update_VolumeBarDetail(detail, it->second.parse);
                volume_range_on_tick(detail, it->second.range);
            }
        }
    }
    if (is_recall_tick) {
        auto new_detail = detail;
        new_detail.millisecond += 100;
        on_tick(new_detail);
    }
    EXIT_FUNCTION;
}


void VolumeBarSplitTick::price_range_on_tick(const tick_detail_info &pDepthMarketData) {
    ENTER_FUNCTION;
    if (pDepthMarketData.ask_price == 0 || pDepthMarketData.bid_price == 0) {
        return;
    }
    auto it = m_price_range_map.find(pDepthMarketData.code);
    if (it == m_price_range_map.end()) {
        auto config = global_content::GetInstance().get_config();
        int price_range_threshold = 10;
        if (config.contains("price_range")) {
            price_range_threshold = config["price_range"].get<int>();
        }
        m_price_range_map.insert(std::make_pair(
                pDepthMarketData.code,
                price_range(pDepthMarketData.code, price_range_threshold)));
        it = m_price_range_map.find(pDepthMarketData.code);
    }
    it->second.fit((pDepthMarketData.ask_price + pDepthMarketData.bid_price) / 2, pDepthMarketData.update_time);
    EXIT_FUNCTION;
}

void VolumeBarSplitTick::volume_range_on_tick(const tick_detail_info &detail, range_delta &range) {
    ENTER_FUNCTION;
    range.fit(detail.code, detail.money, detail.volume, detail.open_interest, detail.ask_price,
              detail.bid_price, detail.update_time);
    EXIT_FUNCTION;
}

void VolumeBarSplitTick::calc_new_field(CodeDetail &detail) {
    auto result = detail.range.get_and_reset_delta();
    detail.parse._lift_volume = std::get<0>(result);
    detail.parse._hit_volume = std::get<1>(result);
    detail.parse._lift_OI_volume = std::get<2>(result);
    detail.parse._hit_OI_volume = std::get<3>(result);
    detail.parse._lift_open_OI = std::get<4>(result);
    detail.parse._lift_close_OI = std::get<5>(result);
    detail.parse._hit_open_OI = std::get<6>(result);
    detail.parse._hit_close_OI = std::get<7>(result);
    detail.parse.dur_sec = InstrumentTradeConfig::get_trade_time_dur_second(detail.parse.code,
                                                                            detail.parse.begin_time.substr(9),
                                                                            detail.parse.end_time.substr(9));
};

void VolumeBarSplitTick::bar_composite(VolumeBarDetail &p_detail) {
    ENTER_FUNCTION;
    OneMinuteBar bar;
    bar.code = p_detail.code;
    bar.date_time = p_detail.begin_time;
    bar.exchange = p_detail.exchange;
    bar.open = p_detail.open;
    bar.high = p_detail.high;
    bar.low = p_detail.low;
    bar.close = p_detail.close;
    bar.volume = p_detail.volume;
    bar.turnover = p_detail.money;
    bar.open_interest = p_detail.open_interest -p_detail.begin_open_interest;
    bar.up_limit_price = p_detail.up_limit_price;
    bar.low_limit_price = p_detail.low_limit_price;
    bar.symbol = p_detail.symbol;
    bar.trade_day = p_detail.trade_day;
    bar.is_domain = p_detail.is_domain;
    bar.dur_sec = p_detail.dur_sec;
    bar.begin_time = p_detail.begin_time;
    bar.end_time = p_detail.end_time;
    bar.begin_millisecond = p_detail.begin_millisecond;
    bar.end_millisecond = p_detail.end_millisecond;
    bar.volume = p_detail.volume - p_detail.begin_volume;
    bar.turnover = p_detail.money;
    bar._lift_volume = p_detail._lift_volume;
    bar._hit_volume = p_detail._hit_volume;
    bar._lift_OI_volume = p_detail._lift_OI_volume;
    bar._hit_OI_volume = p_detail._hit_OI_volume;
    bar._lift_open_OI = p_detail._lift_open_OI;
    bar._lift_close_OI = p_detail._lift_close_OI;
    bar._hit_open_OI = p_detail._hit_open_OI;
    bar._hit_close_OI = p_detail._hit_close_OI;
    m_bar_composite.on_one_minute_bar(bar);
}

typedef tick_module_contain<VolumeBarSplitTick> VolumeBarSplitTickContain;

REGISTER(VolumeBarSplitTickContain)
