//
// Created by xyd on 2024/8/27.
//

#include "dump_to_csv.h"
#include "system.h"
#include "TradeDate.h"
#include "tick_common/global_content.h"
#include "module/register.h"

string format_tick(tick_detail_info &detail) {
    return fmt::format("{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}",
                       detail.code,
                       detail.trade_day,
                       detail.action_day,
                       detail.update_time,
                       detail.exchange,
                       detail.last_price,
                       detail.settle_price,
                       detail.ask_price,
                       detail.bid_volume,
                       detail.bid_price,
                       detail.ask_volume,
                       detail.volume,
                       detail.millisecond,
                       detail.open_interest,
                       detail.pre_open_interest,
                       detail.money);
}

void dump_to_csv::on_tick(tick_detail_info &pDepthMarketData) {
    m_ofs << format_tick(pDepthMarketData) << std::endl;
}

void dump_to_csv::Init() {
    auto trade_date = TradeDate::getTradeDate().format("%Y-%m-%d");
    auto year = trade_date.substr(0, 4);
    auto csv_file_path = global_content::GetInstance().get_config()["csv_file_path"].get<string>();
    std::string tick_path = fmt::format("{}/{}/", csv_file_path, year);
    string tick_info_file = fmt::format("{}/std_tick_{}.csv", tick_path, trade_date);
    if (m_ofs.is_open()) {
        m_ofs.flush();
        m_ofs.close();
    }
    auto file_exists_flag = system_func::file_exists_check(tick_info_file);
    m_ofs.open(tick_info_file, std::ios::app);
    SPDLOG_INFO("switch_csv_file {}", tick_info_file);
    if (!file_exists_flag) {
        m_ofs << "code,trade_day,action_day,update_time,exchange,last_price,settle_price,ask_price,"
                 "bid_volume,bid_price,ask_volume,volume,millisecond,open_interest,"
                 "pre_open_interest,money" << std::endl;
    }
    SPDLOG_INFO("switch_csv_file new");
}
typedef tick_module_contain<dump_to_csv> dump_to_csv_contain;

REGISTER(dump_to_csv_contain)