//
// Created by admin、 on 2023/2/14.
//

#include "CodeSettleInfo.h"
#include "common_header.h"
#include <cfloat>
#include <common/trade_context.h>
#include "sql_entity/t_settle_price.h"

void CodeSettleInfo::on_tick(CThostFtdcDepthMarketDataField *pDepthMarketData) {
    ENTER_FUNCTION;
    if (pDepthMarketData->SettlementPrice == DBL_MAX || pDepthMarketData->OpenPrice == DBL_MAX) return;
    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(CodeSettleInfo::replace, *pDepthMarketData);
    EXIT_FUNCTION;
}

void CodeSettleInfo::replace(const CThostFtdcDepthMarketDataField &tick_info) {
    ENTER_FUNCTION;
    try {
        t_settle_price row(tick_info.TradingDay, tick_info.InstrumentID,
                           local_string::Round(tick_info.SettlementPrice, 4),
                           local_string::Round(tick_info.HighestPrice, 4),
                           local_string::Round(tick_info.LowestPrice, 4),
                           local_string::Round(tick_info.Turnover, 4),
                           local_string::Round(tick_info.OpenPrice, 4),
                           local_string::Round(tick_info.ClosePrice, 4),
                           tick_info.OpenInterest, tick_info.Volume);
        auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
        if (mysql_pool == nullptr) {
            SPDLOG_ERROR("get mysql_pool is nullptr");
            return;
        }
        mysqlpp::ScopedConnection cp(*mysql_pool, true);

        mysqlpp::Query query(cp->query());
        query.replace(row);
        query.execute();
    }
    catch (const mysqlpp::BadQuery &er) {
        SPDLOG_ERROR("insert error: {}", er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("mysqlpp::Exception Error: {}", er.what());
    }
    catch (const std::exception &er) {
        SPDLOG_ERROR("  std::exception Error: {}", er.what());
    }
    EXIT_FUNCTION;
}
