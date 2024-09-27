//
// Created by admin、 on 2023/2/10.
//

#include <utils/local_string.h>
#include "FeeCalc.h"
#include "entity/TradeInfo.h"
#include "entity/AccountPosition.h"
#include "trade_context.h"

double FeeCalc::CalcCommissionRate(const TradeInfo &trade_info) {
    double commission_rate = 0;
    if (trade_info.offset_flag.empty())
        return 0;
    auto code_detail = trade_context::GetInstance().get_code_detail(trade_info.code);
    auto offset_flag = trade_info.offset_flag;
    if (offset_flag == TRADE_OF_OPEN) {
        commission_rate = code_detail.OpenRatioByVolume * trade_info.Volume +
                          code_detail.OpenRatioByMoney * code_detail.VolumeMultiple *
                          trade_info.Volume *
                          trade_info.Price;
    } else if (offset_flag == TRADE_OF_CLOSE_YESTERDAY
               || offset_flag == TRADE_OF_CLOSE) {
        commission_rate = code_detail.CloseRatioByVolume * trade_info.Volume +
                          code_detail.CloseRatioByMoney * code_detail.VolumeMultiple *
                          trade_info.Volume *
                          trade_info.Price;
    } else if (trade_info.offset_flag == TRADE_OF_CLOSE_TODAY) {
        commission_rate = code_detail.CloseTodayRatioByVolume * trade_info.Volume +
                          code_detail.CloseTodayRatioByMoney * code_detail.VolumeMultiple *
                          trade_info.Volume *
                          trade_info.Price;
    } else
        commission_rate = 0;
    SPDLOG_INFO("trade get commission rate = {}", commission_rate);
    return local_string::Round(commission_rate, 2);
}

double FeeCalc::CalcMarginOccupancy(const std::string &code, int volume) {
    auto code_detail = trade_context::GetInstance().get_code_detail(code);
    double margin_occupancy = volume *
                              code_detail.LastSettlePrice *
                              code_detail.MarginRatioMoney *
                              code_detail.VolumeMultiple;
    SPDLOG_INFO("get margin_occupancy for Instrument :{} margin_occupancy = {} ",
                 code, margin_occupancy);
    return local_string::Round(margin_occupancy, 2);
}