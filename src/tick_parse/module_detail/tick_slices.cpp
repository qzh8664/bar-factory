//
// Created by admin、 on 2023/9/14.
//

#include <tick_parse/common/global_content.h>
#include <tick_parse/zmq_conn/zmq_adaptor.h>
#include "tick_slices.h"
#include <module/register.h>

nlohmann::json MarketDataInfo::to_simple_json() {
    nlohmann::json j;
    j["code"] = InstrumentID;
    j["price"] = LastPrice;
    return j;
}
void tick_slices::StartThread() {
    SPDLOG_INFO("StartThread SplitOrderThread");
    thread_run_flag = true;
    thread_future = std::async(std::launch::async,
                               [this] { tick_slices::Thread(this); });
}

void tick_slices::StopThread() {
    SPDLOG_INFO("StopThread SplitOrderThread");
    thread_run_flag = false;
}
void tick_slices::Init() {
    StartThread();
}

void tick_slices::on_tick(tick_detail_info &pDepthMarketData) {
    std::lock_guard<std::mutex> lock(m_lock);
    auto it = MarketDataMap.find(pDepthMarketData.code);
    if (it == MarketDataMap.end()) {
        auto &MarketData = MarketDataMap[pDepthMarketData.code];
        MarketData.InstrumentID = pDepthMarketData.code;
        MarketData.BidPrice1 = pDepthMarketData.bid_price;
        MarketData.AskPrice1 = pDepthMarketData.ask_price;
        MarketData.LastPrice = pDepthMarketData.last_price;
        MarketData.Volume = pDepthMarketData.volume;
    } else {
        it->second.BidPrice1 = pDepthMarketData.bid_price;
        it->second.AskPrice1 = pDepthMarketData.ask_price;
        it->second.LastPrice = pDepthMarketData.last_price;
        it->second.Volume = pDepthMarketData.volume;
    }
}

void tick_slices::Thread(tick_slices* self) {
    SPDLOG_INFO("ENTER MarketData::Thread");
    int duration_time = 1000;
    try {
        auto &config = global_content::GetInstance().get_config();
        if (config.contains("tick_slices")) {
            duration_time = config["tick_slices"].get<int>();
        }
    } catch (exception &e) {
        SPDLOG_WARN("ENTER MarketData::Thread exception, msg:{}", e.what());
    }
    catch (...) {
        SPDLOG_WARN("ENTER MarketData::Thread exception");
    }
    self->GenerateTickSlices(duration_time);
}

void tick_slices::GenerateTickSlices(const int fixed_time_config) {
    SPDLOG_INFO("GenerateTickSlices run");
    while (thread_run_flag) {
        ///固定时间休眠
        fixed_time timer1(fixed_time_config);
        if (!global_content::GetInstance().IsTradeTime()) {
            continue;
        }

        nlohmann::json j;
        try {
            std::lock_guard<std::mutex> lock(m_lock);
            for (auto &market_data:MarketDataMap) {
                j.push_back(market_data.second.to_simple_json());
            }
            MarketDataMap.clear();
        }
        catch (exception &e) {
            SPDLOG_ERROR("exception order task error ,msg:{}", e.what());
        }
        if (!j.empty()) {
            PublisherContain::GetInstance().publish("tick_slices", j);
        }
    }
}
typedef tick_module_contain<tick_slices> tick_slices_contain;

REGISTER(tick_slices_contain)

