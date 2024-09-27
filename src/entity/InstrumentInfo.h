//
// Created by admin、 on 2023/2/9.
//

#ifndef SIM_TRADER_SERVER_INSTRUMENT_INFO_H
#define SIM_TRADER_SERVER_INSTRUMENT_INFO_H

#include <utility>

#include "common_header.h"

///合约配置,从影子数据库捞取

class InstrumentDetail {
public:
    inline InstrumentDetail(string code, string exchange_id, double margin_ratio_money,
                            int volume_mutiple, double price_tick, double fee1, double fee2,
                            double fee3, double fee4, double fee5, double fee6, double price) :
            InstrumentID(std::move(code)), ExchangeID(std::move(exchange_id)), MarginRatioMoney(margin_ratio_money),
            VolumeMultiple(volume_mutiple), PriceTick(price_tick), OpenRatioByMoney(fee1),
            OpenRatioByVolume(fee2), CloseRatioByMoney(fee3), CloseRatioByVolume(fee4),
            CloseTodayRatioByMoney(fee5), CloseTodayRatioByVolume(fee6), LastSettlePrice(price) {}

    InstrumentDetail() = default;

    string InstrumentID;
    ///交易所
    string ExchangeID;
    ///保证金率
    double MarginRatioMoney;
    ///合约数量乘数
    int VolumeMultiple;
    ///最小变动单位
    double PriceTick;
    ///手续费
    double OpenRatioByMoney;
    double OpenRatioByVolume;
    double CloseRatioByMoney;
    double CloseRatioByVolume;
    double CloseTodayRatioByMoney;
    double CloseTodayRatioByVolume;
    double LastSettlePrice;
    char InstrumentTradeStatus;
};

class InstrumentInfo {
public:
    void load_code_detail();

    inline bool is_code_exist(const string &code) {
        return m_instrument_map.find(code) != m_instrument_map.end();
    }

    void add_task(const unordered_map<string, unordered_set<string> > &, char status);

    void trade_status_task(const unordered_set<string> &code_set, char status);

    void init_trade_status_task();
    bool is_trade_time(const string &code);
    bool is_auction_time(const string &code);
    char get_trade_status(const string &code);
    InstrumentDetail &get_code_detail(const string &);

    inline vector<string> get_code_list() {
        vector<string> code_array;
        for (auto &detail :m_instrument_map) {
            code_array.push_back(detail.first);
        }
        return code_array;
    }

    inline unordered_map<string, InstrumentDetail> &get_all_info() {
        return m_instrument_map;
    }

private:
    unordered_map<string, InstrumentDetail> m_instrument_map;
};


#endif //SIM_TRADER_SERVER_INSTRUMENTINFO_H
