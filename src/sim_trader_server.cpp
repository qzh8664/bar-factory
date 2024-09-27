#include <iostream>
#include <common/trade_context.h>
#include <utils/system.h>
#include "dis_user/zmq_adaptor.h"
#include <iostream>
#include <cppzmq/zmq_addon.hpp>
#include <utils/InstrumentTradeConfig.h>
#include <muduo_adaptor/MudServer.h>
#include <muduo/net/EventLoop.h>
#include <trade/QueueOrderLoader.h>
#include <common/TradeDate.h>

int main() {
    string app_path = system_func::GetProcRunPath();
    auto exe_name = system_func::GetExeName();
    auto config_path = fmt::format("{}/../conf/{}.json", app_path, exe_name);
    trade_context::GetInstance().init(config_path);
    auto common_uri = trade_context::GetInstance().config["mongodb"]["common_uri"].get<string>();
    InstrumentTradeConfig::Init(common_uri);
    TradeDate::init(common_uri);
    trade_context::GetInstance().init_data();
    for (auto &end_time:InstrumentTradeConfig::get_all_end_time()) {
        auto cron_tab_time = fmt::format("0 {} {} * * * *", end_time.minute(), end_time.hour());
        trade_context::GetInstance().AddTimer(cron_tab_time, [] {
            auto &trade = trade_context::GetInstance().get_trade();
            trade.session_end_cancel_all();
        });
        SPDLOG_INFO("add timer for cancel order time :{}", cron_tab_time);
    }
    ///初始化外部连接
    auto server_config = trade_context::GetInstance().config["server"];
    int tcp_port = server_config["tcp_port"].get<int>();
    muduo::net::EventLoop mud_loop;
    MudServer::GetInstance(&mud_loop, static_cast<uint16_t>(tcp_port));
    MudServer::GetInstance().start();
    trade_context::GetInstance().md = std::make_shared<trade_md>
            (BAR::CtpConfig(trade_context::GetInstance().config));
    trade_context::GetInstance().md->Init();
    std::this_thread::sleep_for(std::chrono::seconds(1));
    QueueOrderLoader::queue_order_load();
    mud_loop.loop();
    return 0;
}
