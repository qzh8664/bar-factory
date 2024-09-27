//
// Created by admin、 on 2023/4/21.
//

#include "sim_trade_adapter.h"

CThostFtdcTraderApi *CThostFtdcTraderApi::CreateFtdcTraderApi(const char *pszFlowPath) {
    return new td_interface();
}

const char *CThostFtdcTraderApi::GetApiVersion() {
    return "6.3.19";
}

void td_interface::Release() {
    ENTER_FUNCTION_INFO;
    ///断开和模拟服务器的连接
    m_client->disconnect();
    EXIT_FUNCTION_INFO;
}

void td_interface::Init() {
    ENTER_FUNCTION_INFO;
    ///根据URL连接模拟服务器
    m_process.RegisterAll();
    auto begin_pos = m_uri.find("//") + strlen("//");
    auto end_pos = m_uri.rfind(':');
    auto str_port = m_uri.substr(end_pos + 1, -1);
    auto ip = m_uri.substr(begin_pos, end_pos - begin_pos - 1);
    uint16_t port = std::stoi(str_port);
    muduo::net::InetAddress serverAddr(ip, port);
    m_loop = std::make_shared<muduo::net::EventLoopThread>();
    m_client = std::make_shared<socket_client>(
            std::bind(&td_interface::onStringMessage, this, muduo::_1),
            m_loop->startLoop(),
            serverAddr);
    m_client->connect();
    EXIT_FUNCTION_INFO;
}

int td_interface::Join() {
    return 0;
}

const char *td_interface::GetTradingDay() {
    ENTER_FUNCTION_INFO;
    return m_process.get_trade_date();
    EXIT_FUNCTION_INFO;
}

void td_interface::RegisterFront(char *pszFrontAddress) {
    ENTER_FUNCTION_INFO;
    m_uri = pszFrontAddress;
    EXIT_FUNCTION_INFO;
}

void td_interface::RegisterNameServer(char *pszNsAddress) {
    ENTER_FUNCTION_INFO;
    m_name_server_uri = pszNsAddress;
    EXIT_FUNCTION_INFO;
}

void td_interface::RegisterFensUserInfo(CThostFtdcFensUserInfoField *pFensUserInfo) {

}

void td_interface::RegisterSpi(CThostFtdcTraderSpi *pSpi) {
    ENTER_FUNCTION_INFO;
    m_pSpi = pSpi;
    m_process.set_spi(pSpi);
    EXIT_FUNCTION_INFO;
}

void td_interface::SubscribePrivateTopic(THOST_TE_RESUME_TYPE nResumeType) {
    ///不做
}

void td_interface::SubscribePublicTopic(THOST_TE_RESUME_TYPE nResumeType) {
    ///不做
}

int td_interface::ReqAuthenticate(CThostFtdcReqAuthenticateField *pReqAuthenticateField, int nRequestID) {
    ENTER_FUNCTION_INFO;
    ///客户端认证请求
    nlohmann::json j, data;
    j["msg_type"] = "authenticate";
    j["data"] = data;
    j["account_id"] = pReqAuthenticateField->UserID;
    j["data"]["account_id"] = pReqAuthenticateField->UserID;
    auto msg = j.dump();
    SPDLOG_INFO("begin to send the msg for ReqAuthenticate");
    m_client->write(muduo::StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
    EXIT_FUNCTION_INFO;
    return 0;
}

int td_interface::RegisterUserSystemInfo(CThostFtdcUserSystemInfoField *pUserSystemInfo) {
    return 0;
}

int td_interface::SubmitUserSystemInfo(CThostFtdcUserSystemInfoField *pUserSystemInfo) {
    return 0;
}

int td_interface::ReqUserLogin(CThostFtdcReqUserLoginField *pReqUserLoginField, int nRequestID) {
    ENTER_FUNCTION_INFO;
    ///调登录接口
    nlohmann::json j, data;
    j["msg_type"] = "logon";
    j["data"] = data;
    j["account_id"] = pReqUserLoginField->UserID;
    j["data"]["account_id"] = pReqUserLoginField->UserID;
    account_id = pReqUserLoginField->UserID;
    auto msg = j.dump();
    m_client->write(muduo::StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
    EXIT_FUNCTION_INFO;
    return 0;
}

int td_interface::ReqUserLogout(CThostFtdcUserLogoutField *pUserLogout, int nRequestID) {
    ///不做
    return 0;
}

int td_interface::ReqUserPasswordUpdate(CThostFtdcUserPasswordUpdateField *pUserPasswordUpdate, int nRequestID) {
    return 0;
}

int td_interface::ReqTradingAccountPasswordUpdate(
        CThostFtdcTradingAccountPasswordUpdateField *pTradingAccountPasswordUpdate, int nRequestID) {
    return 0;
}

int td_interface::ReqUserAuthMethod(CThostFtdcReqUserAuthMethodField *pReqUserAuthMethod, int nRequestID) {
    return 0;
}

int td_interface::ReqGenUserCaptcha(CThostFtdcReqGenUserCaptchaField *pReqGenUserCaptcha, int nRequestID) {
    return 0;
}

int td_interface::ReqGenUserText(CThostFtdcReqGenUserTextField *pReqGenUserText, int nRequestID) {
    return 0;
}

int td_interface::ReqUserLoginWithCaptcha(CThostFtdcReqUserLoginWithCaptchaField *pReqUserLoginWithCaptcha,
                                          int nRequestID) {
    return 0;
}

int td_interface::ReqUserLoginWithText(CThostFtdcReqUserLoginWithTextField *pReqUserLoginWithText, int nRequestID) {
    return 0;
}

int td_interface::ReqUserLoginWithOTP(CThostFtdcReqUserLoginWithOTPField *pReqUserLoginWithOTP, int nRequestID) {
    return 0;
}

int td_interface::ReqOrderInsert(CThostFtdcInputOrderField *pInputOrder, int nRequestID) {
    ENTER_FUNCTION_INFO;
    ///发送报价
    nlohmann::json order_msg, send_j;
    order_msg["price_type"] = "limit_price";
    order_msg["offSet"] = pInputOrder->CombOffsetFlag[0] == THOST_FTDC_OF_Open ? TRADE_OF_OPEN : TRADE_OF_CLOSE;
    order_msg["volume"] = pInputOrder->VolumeTotalOriginal;
    order_msg["order_ref"] = pInputOrder->OrderRef;
    order_msg["account_id"] = pInputOrder->UserID;
    order_msg["code"] = pInputOrder->InstrumentID;
    order_msg["direct"] = pInputOrder->Direction == THOST_FTDC_D_Buy ? TRADE_D_BUY : TRADE_D_SELL;
    order_msg["price"] = pInputOrder->LimitPrice;
    send_j["msg_type"] = "insert_order";
    send_j["account_id"] = pInputOrder->UserID;
    send_j["data"] = order_msg;
//    auto msg = nlohmann::json::to_msgpack(send_j);
    auto msg = send_j.dump();
    auto string_msg = muduo::StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size());
    m_client->write(string_msg);
    EXIT_FUNCTION_INFO;
    return 0;
}

int td_interface::ReqParkedOrderInsert(CThostFtdcParkedOrderField *pParkedOrder, int nRequestID) {
    return 0;
}

int td_interface::ReqParkedOrderAction(CThostFtdcParkedOrderActionField *pParkedOrderAction, int nRequestID) {
    return 0;
}

int td_interface::ReqOrderAction(CThostFtdcInputOrderActionField *pInputOrderAction, int nRequestID) {
    ENTER_FUNCTION_INFO;
    ///报价撤销
    nlohmann::json j, data;
    j["msg_type"] = "cancel_order";
    j["account_id"] = pInputOrderAction->UserID;
    data["account_id"] = pInputOrderAction->UserID;
    data["order_id"] = pInputOrderAction->OrderSysID;
    j["data"] = data;
    auto msg = j.dump();
    m_client->write(muduo::StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
    EXIT_FUNCTION_INFO;
    return 0;
}

int td_interface::ReqQryMaxOrderVolume(CThostFtdcQryMaxOrderVolumeField *pQryMaxOrderVolume, int nRequestID) {
    return 0;
}

int
td_interface::ReqSettlementInfoConfirm(CThostFtdcSettlementInfoConfirmField *pSettlementInfoConfirm, int nRequestID) {
    ENTER_FUNCTION_INFO;
    nlohmann::json j, data;
    j["msg_type"] = "settle_info_confirm";
    j["account_id"] = pSettlementInfoConfirm->AccountID;
    data["confirm_time"] = pSettlementInfoConfirm->ConfirmTime;
    data["confirm_date"] = pSettlementInfoConfirm->ConfirmDate;
    data["broker_id"] = pSettlementInfoConfirm->BrokerID;
    data["account_id"] = pSettlementInfoConfirm->AccountID;
    j["data"] = data;
    auto msg = j.dump();
    m_client->write(muduo::StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
    EXIT_FUNCTION_INFO;
    return 0;
}

int td_interface::ReqRemoveParkedOrder(CThostFtdcRemoveParkedOrderField *pRemoveParkedOrder, int nRequestID) {
    return 0;
}

int td_interface::ReqRemoveParkedOrderAction(CThostFtdcRemoveParkedOrderActionField *pRemoveParkedOrderAction,
                                             int nRequestID) {
    return 0;
}

int td_interface::ReqExecOrderInsert(CThostFtdcInputExecOrderField *pInputExecOrder, int nRequestID) {
    return 0;
}

int td_interface::ReqExecOrderAction(CThostFtdcInputExecOrderActionField *pInputExecOrderAction, int nRequestID) {
    return 0;
}

int td_interface::ReqForQuoteInsert(CThostFtdcInputForQuoteField *pInputForQuote, int nRequestID) {
    return 0;
}

int td_interface::ReqQuoteInsert(CThostFtdcInputQuoteField *pInputQuote, int nRequestID) {
    return 0;
}

int td_interface::ReqQuoteAction(CThostFtdcInputQuoteActionField *pInputQuoteAction, int nRequestID) {
    return 0;
}

int td_interface::ReqBatchOrderAction(CThostFtdcInputBatchOrderActionField *pInputBatchOrderAction, int nRequestID) {
    return 0;
}

int td_interface::ReqOptionSelfCloseInsert(CThostFtdcInputOptionSelfCloseField *pInputOptionSelfClose, int nRequestID) {
    return 0;
}

int td_interface::ReqOptionSelfCloseAction(CThostFtdcInputOptionSelfCloseActionField *pInputOptionSelfCloseAction,
                                           int nRequestID) {
    return 0;
}

int td_interface::ReqCombActionInsert(CThostFtdcInputCombActionField *pInputCombAction, int nRequestID) {
    return 0;
}

int td_interface::ReqQryOrder(CThostFtdcQryOrderField *pQryOrder, int nRequestID) {
    return 0;
}

int td_interface::ReqQryTrade(CThostFtdcQryTradeField *pQryTrade, int nRequestID) {
    return 0;
}

int td_interface::ReqQryInvestorPosition(CThostFtdcQryInvestorPositionField *pQryInvestorPosition, int nRequestID) {
    ENTER_FUNCTION_INFO;
    ///查询当前客户持仓
    nlohmann::json j, data;
    j["msg_type"] = "query_position";
    j["account_id"] = pQryInvestorPosition->InvestorID;
    data["account_id"] = pQryInvestorPosition->InvestorID;
    j["data"] = data;
    auto msg = j.dump();
    m_client->write(muduo::StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
    EXIT_FUNCTION_INFO;
    return 0;
}

int td_interface::ReqQryTradingAccount(CThostFtdcQryTradingAccountField *pQryTradingAccount, int nRequestID) {
    ENTER_FUNCTION_INFO;
    ///查询当前账户详情
    nlohmann::json j, data;
    j["msg_type"] = "query_account";
    j["account_id"] = pQryTradingAccount->InvestorID;
    data["account_id"] = pQryTradingAccount->InvestorID;
    j["data"] = data;
    auto msg = j.dump();
    m_client->write(muduo::StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
    EXIT_FUNCTION_INFO;
    return 0;
}

int td_interface::ReqQryInvestor(CThostFtdcQryInvestorField *pQryInvestor, int nRequestID) {
    return 0;
}

int td_interface::ReqQryTradingCode(CThostFtdcQryTradingCodeField *pQryTradingCode, int nRequestID) {
    return 0;
}

int td_interface::ReqQryInstrumentMarginRate(CThostFtdcQryInstrumentMarginRateField *pQryInstrumentMarginRate,
                                             int nRequestID) {
    ///查询合约信息接口,保证金费率等等
    ///TODO
    return 0;
}

int
td_interface::ReqQryInstrumentCommissionRate(CThostFtdcQryInstrumentCommissionRateField *pQryInstrumentCommissionRate,
                                             int nRequestID) {
    ///查询合约手续费详情
    ///查询当前客户持仓
    nlohmann::json j, data;
    j["msg_type"] = "query_margin_commission";
    j["account_id"] = account_id;
    data["code"] = pQryInstrumentCommissionRate->InstrumentID;
    j["data"] = data;
    auto msg = j.dump();
    m_client->write(muduo::StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
    EXIT_FUNCTION_INFO;
    return 0;
}

int td_interface::ReqQryExchange(CThostFtdcQryExchangeField *pQryExchange, int nRequestID) {
    return 0;
}

int td_interface::ReqQryProduct(CThostFtdcQryProductField *pQryProduct, int nRequestID) {
    return 0;
}

int td_interface::ReqQryInstrument(CThostFtdcQryInstrumentField *pQryInstrument, int nRequestID) {
    ///查询当前客户持仓
    nlohmann::json j, data;
    j["msg_type"] = "query_instrument_margin";
    j["account_id"] = account_id;
    data["code"] = pQryInstrument->InstrumentID;
    j["data"] = data;
    auto msg = j.dump();
    m_client->write(muduo::StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
    EXIT_FUNCTION_INFO;
    return 0;
}

int td_interface::ReqQryDepthMarketData(CThostFtdcQryDepthMarketDataField *pQryDepthMarketData, int nRequestID) {
    ///查询当前行情快照
    ///查询当前客户持仓
    nlohmann::json j, data;
    j["msg_type"] = "query_market_date";
    j["account_id"] = account_id;
    data["code"] = pQryDepthMarketData->InstrumentID;
    j["data"] = data;
    auto msg = j.dump();
    m_client->write(muduo::StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
    EXIT_FUNCTION_INFO;
    return 0;
}

int td_interface::ReqQrySettlementInfo(CThostFtdcQrySettlementInfoField *pQrySettlementInfo, int nRequestID) {
    return 0;
}

int td_interface::ReqQryTransferBank(CThostFtdcQryTransferBankField *pQryTransferBank, int nRequestID) {
    return 0;
}

int td_interface::ReqQryInvestorPositionDetail(CThostFtdcQryInvestorPositionDetailField *pQryInvestorPositionDetail,
                                               int nRequestID) {
    ENTER_FUNCTION_INFO;
    ///查询当前客户持仓
    nlohmann::json j, data;
    j["msg_type"] = "query_position_detail";
    j["account_id"] = account_id;
    data["account_id"] = account_id;
    j["data"] = data;
    auto msg = j.dump();
    m_client->write(muduo::StringPiece(reinterpret_cast<const char *>(&msg.front()), msg.size()));
    EXIT_FUNCTION_INFO;
    return 0;
}

int td_interface::ReqQryNotice(CThostFtdcQryNoticeField *pQryNotice, int nRequestID) {
    return 0;
}

int td_interface::ReqQrySettlementInfoConfirm(CThostFtdcQrySettlementInfoConfirmField *pQrySettlementInfoConfirm,
                                              int nRequestID) {
    return 0;
}

int td_interface::ReqQryInvestorPositionCombineDetail(
        CThostFtdcQryInvestorPositionCombineDetailField *pQryInvestorPositionCombineDetail, int nRequestID) {
    return 0;
}

int td_interface::ReqQryCFMMCTradingAccountKey(CThostFtdcQryCFMMCTradingAccountKeyField *pQryCFMMCTradingAccountKey,
                                               int nRequestID) {
    return 0;
}

int td_interface::ReqQryEWarrantOffset(CThostFtdcQryEWarrantOffsetField *pQryEWarrantOffset, int nRequestID) {
    return 0;
}

int td_interface::ReqQryInvestorProductGroupMargin(
        CThostFtdcQryInvestorProductGroupMarginField *pQryInvestorProductGroupMargin, int nRequestID) {
    return 0;
}

int
td_interface::ReqQryExchangeMarginRate(CThostFtdcQryExchangeMarginRateField *pQryExchangeMarginRate, int nRequestID) {
    return 0;
}

int
td_interface::ReqQryExchangeMarginRateAdjust(CThostFtdcQryExchangeMarginRateAdjustField *pQryExchangeMarginRateAdjust,
                                             int nRequestID) {
    return 0;
}

int td_interface::ReqQryExchangeRate(CThostFtdcQryExchangeRateField *pQryExchangeRate, int nRequestID) {
    return 0;
}

int td_interface::ReqQrySecAgentACIDMap(CThostFtdcQrySecAgentACIDMapField *pQrySecAgentACIDMap, int nRequestID) {
    return 0;
}

int td_interface::ReqQryProductExchRate(CThostFtdcQryProductExchRateField *pQryProductExchRate, int nRequestID) {
    return 0;
}

int td_interface::ReqQryProductGroup(CThostFtdcQryProductGroupField *pQryProductGroup, int nRequestID) {
    return 0;
}

int td_interface::ReqQryMMInstrumentCommissionRate(
        CThostFtdcQryMMInstrumentCommissionRateField *pQryMMInstrumentCommissionRate, int nRequestID) {
    return 0;
}

int td_interface::ReqQryMMOptionInstrCommRate(CThostFtdcQryMMOptionInstrCommRateField *pQryMMOptionInstrCommRate,
                                              int nRequestID) {
    return 0;
}

int td_interface::ReqQryInstrumentOrderCommRate(CThostFtdcQryInstrumentOrderCommRateField *pQryInstrumentOrderCommRate,
                                                int nRequestID) {
    ///查询报单手续费
    ///TODO
    return 0;
}

int td_interface::ReqQrySecAgentTradingAccount(CThostFtdcQryTradingAccountField *pQryTradingAccount, int nRequestID) {
    return 0;
}

int td_interface::ReqQrySecAgentCheckMode(CThostFtdcQrySecAgentCheckModeField *pQrySecAgentCheckMode, int nRequestID) {
    return 0;
}

int td_interface::ReqQrySecAgentTradeInfo(CThostFtdcQrySecAgentTradeInfoField *pQrySecAgentTradeInfo, int nRequestID) {
    return 0;
}

int td_interface::ReqQryOptionInstrTradeCost(CThostFtdcQryOptionInstrTradeCostField *pQryOptionInstrTradeCost,
                                             int nRequestID) {
    return 0;
}

int td_interface::ReqQryOptionInstrCommRate(CThostFtdcQryOptionInstrCommRateField *pQryOptionInstrCommRate,
                                            int nRequestID) {
    return 0;
}

int td_interface::ReqQryExecOrder(CThostFtdcQryExecOrderField *pQryExecOrder, int nRequestID) {
    return 0;
}

int td_interface::ReqQryForQuote(CThostFtdcQryForQuoteField *pQryForQuote, int nRequestID) {
    return 0;
}

int td_interface::ReqQryQuote(CThostFtdcQryQuoteField *pQryQuote, int nRequestID) {
    return 0;
}

int td_interface::ReqQryOptionSelfClose(CThostFtdcQryOptionSelfCloseField *pQryOptionSelfClose, int nRequestID) {
    return 0;
}

int td_interface::ReqQryInvestUnit(CThostFtdcQryInvestUnitField *pQryInvestUnit, int nRequestID) {
    return 0;
}

int td_interface::ReqQryCombInstrumentGuard(CThostFtdcQryCombInstrumentGuardField *pQryCombInstrumentGuard,
                                            int nRequestID) {
    return 0;
}

int td_interface::ReqQryCombAction(CThostFtdcQryCombActionField *pQryCombAction, int nRequestID) {
    return 0;
}

int td_interface::ReqQryTransferSerial(CThostFtdcQryTransferSerialField *pQryTransferSerial, int nRequestID) {
    return 0;
}

int td_interface::ReqQryAccountregister(CThostFtdcQryAccountregisterField *pQryAccountregister, int nRequestID) {
    return 0;
}

int td_interface::ReqQryContractBank(CThostFtdcQryContractBankField *pQryContractBank, int nRequestID) {
    return 0;
}

int td_interface::ReqQryParkedOrder(CThostFtdcQryParkedOrderField *pQryParkedOrder, int nRequestID) {
    return 0;
}

int td_interface::ReqQryParkedOrderAction(CThostFtdcQryParkedOrderActionField *pQryParkedOrderAction, int nRequestID) {
    return 0;
}

int td_interface::ReqQryTradingNotice(CThostFtdcQryTradingNoticeField *pQryTradingNotice, int nRequestID) {
    return 0;
}

int td_interface::ReqQryBrokerTradingParams(CThostFtdcQryBrokerTradingParamsField *pQryBrokerTradingParams,
                                            int nRequestID) {
    return 0;
}

int
td_interface::ReqQryBrokerTradingAlgos(CThostFtdcQryBrokerTradingAlgosField *pQryBrokerTradingAlgos, int nRequestID) {
    return 0;
}

int td_interface::ReqQueryCFMMCTradingAccountToken(
        CThostFtdcQueryCFMMCTradingAccountTokenField *pQueryCFMMCTradingAccountToken, int nRequestID) {
    return 0;
}

int td_interface::ReqFromBankToFutureByFuture(CThostFtdcReqTransferField *pReqTransfer, int nRequestID) {
    return 0;
}

int td_interface::ReqFromFutureToBankByFuture(CThostFtdcReqTransferField *pReqTransfer, int nRequestID) {
    return 0;
}

int td_interface::ReqQueryBankAccountMoneyByFuture(CThostFtdcReqQueryAccountField *pReqQueryAccount, int nRequestID) {
    return 0;
}

int td_interface::ReqQryClassifiedInstrument(CThostFtdcQryClassifiedInstrumentField *pQryClassifiedInstrument,
                                             int nRequestID) {
    return 0;
}

int
td_interface::ReqQryCombPromotionParam(CThostFtdcQryCombPromotionParamField *pQryCombPromotionParam, int nRequestID) {
    return 0;
}

int td_interface::ReqQryRiskSettleInvstPosition(CThostFtdcQryRiskSettleInvstPositionField *pQryRiskSettleInvstPosition,
                                                int nRequestID) {
    return 0;
}

int td_interface::ReqQryRiskSettleProductStatus(CThostFtdcQryRiskSettleProductStatusField *pQryRiskSettleProductStatus,
                                                int nRequestID) {
    return 0;
}

void td_interface::onStringMessage(const string &message) {
    ///主要是回调函数处理
/*    auto in_put = nlohmann::json::from_msgpack(message);*/
//    SPDLOG_INFO("get string msg:{}",message);
    try {
        auto in_put = nlohmann::json::parse(message);
        if (in_put.empty()) {
            SPDLOG_ERROR("包解析错误:{}", message);
        }
        m_process.process_msg(in_put);
    } catch (nlohmann::detail::parse_error &e) {
        SPDLOG_ERROR("parse for message:{} err_msg:{}", message, e.what());
    } catch (exception &e) {
        SPDLOG_ERROR("process_msg catch  err msg:{} ", e.what());
    } catch (...) {
        SPDLOG_ERROR("process_msg catch unknow err msg from ");
    }
}
