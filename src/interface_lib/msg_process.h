//
// Created by admin、 on 2023/4/24.
//

#ifndef SIM_TRADER_SERVER_MSG_PROCESS_H
#define SIM_TRADER_SERVER_MSG_PROCESS_H

#include <ThostFtdcTraderApi.h>
#include "common_header.h"
#include "socket_client.h"
#include <unordered_map>

class msg_process {
public:
    using CALL_BACK_FUNC = std::function<void(const nlohmann::json &respond,const nlohmann::json & ext_parm)>;

    void set_spi(CThostFtdcTraderSpi *p_spi) {
        m_pSpi = p_spi;
    }

    void RegisterAll();

    CALL_BACK_FUNC &get_call_func(const string &func_name);

    void process_msg(const nlohmann::json &respond);
    inline const char * get_trade_date(){
        return m_trade_date.c_str();
    }
private:
    void query_market_date(const nlohmann::json &respond, const nlohmann::json & ext_parm);
    void on_authenticate(const nlohmann::json &respond,const nlohmann::json & ext_parm);
    void on_order_insert(const nlohmann::json &respond,const nlohmann::json & ext_parm);
    void on_err_order_insert(const nlohmann::json &respond, const nlohmann::json & ext_parm);
    void on_instrument_status(const nlohmann::json &respond, const nlohmann::json & ext_parm);
    void on_settle_info_confirm(const nlohmann::json &respond, const nlohmann::json & ext_parm);
    ///报价推送
    void on_order(const nlohmann::json &respond,const nlohmann::json & ext_parm);

    void on_query_Order(const nlohmann::json &respond, const nlohmann::json &ext_parm);
    ///成交推送
    void on_trade(const nlohmann::json &respond,const nlohmann::json & ext_parm);
    void on_query_trade(const nlohmann::json &respond, const nlohmann::json &ext_parm);

    ///仓位推送
    void on_position_info(const nlohmann::json &respond,const nlohmann::json & ext_parm);
    void on_position_detail_info(const nlohmann::json &respond,const nlohmann::json & ext_parm);
    ///账户信息推送
    void on_account_info(const nlohmann::json &respond,const nlohmann::json & ext_parm);

    ///行情推送
    void on_market_info(const nlohmann::json &respond,const nlohmann::json & ext_parm);

    ///查询返回包,保证金查询
    void on_instrument_commission(const nlohmann::json &respond,const nlohmann::json & ext_parm);

    ///查询返回包,手续费查询
    void on_instrument_margin(const nlohmann::json &respond,const nlohmann::json & ext_parm);

    ///查询返回包,手续费查询
    void on_order_cancel(const nlohmann::json &respond,const nlohmann::json & ext_parm);

    void on_connect(const nlohmann::json &respond,const nlohmann::json & ext_parm);

    void on_dis_connect(const nlohmann::json &respond,const nlohmann::json & ext_parm);

    void on_logon(const nlohmann::json &respond,const nlohmann::json & ext_parm);

    void on_logout(const nlohmann::json &respond,const nlohmann::json & ext_parm);

    inline void RegisterFunc(const string &func_name, CALL_BACK_FUNC func) {
        call_back_func_map[func_name] = std::move(func);
    }
private:
    static void json_parse(CThostFtdcInputOrderField &ori, const nlohmann::json &j);
    static void json_parse(CThostFtdcOrderField &ori, const nlohmann::json &j);

    static void json_parse(CThostFtdcTradeField &ori, const nlohmann::json &j);

    static void json_parse(CThostFtdcDepthMarketDataField &ori, const nlohmann::json &j);

    static void json_parse(CThostFtdcInvestorPositionField &ori, const nlohmann::json &j);

    static void json_parse(CThostFtdcTradingAccountField &ori, const nlohmann::json &j);

    void json_parse(CThostFtdcInstrumentMarginRateField &ori, const nlohmann::json &j);

    static void json_parse(CThostFtdcInstrumentCommissionRateField &ori, const nlohmann::json &j);

    static void json_parse(CThostFtdcInstrumentField &ori, const nlohmann::json &j);
    static void json_parse(CThostFtdcInvestorPositionDetailField &ori, const nlohmann::json &j);

private:
    CThostFtdcTraderSpi *m_pSpi;
    int m_session_id, m_front_id;
    string m_trade_date;
    std::unordered_map<string, CALL_BACK_FUNC> call_back_func_map;
};


#endif //SIM_TRADER_SERVER_MSG_PROCESS_H
