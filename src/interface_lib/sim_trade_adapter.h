//
// Created by admin、 on 2023/4/21.
//

#ifndef SIM_TRADER_SERVER_SIM_TRADE_ADAPTER_H
#define SIM_TRADER_SERVER_SIM_TRADE_ADAPTER_H


#include <ThostFtdcTraderApi.h>
#include <utils/thread_pool.h>
#include "common_header.h"
#include "socket_client.h"
#include "msg_process.h"

#if defined(ISLIB) && defined(WIN32)
#ifdef LIB_TRADER_API_EXPORT
#define TRADER_API_EXPORT __declspec(dllexport)
#else
#define TRADER_API_EXPORT __declspec(dllimport)
#endif
#else
#define TRADER_API_EXPORT
#endif

class td_interface : public CThostFtdcTraderApi {
public:
    void Release() override;

    ///初始化
    ///@remark 初始化运行环境,只有调用后,接口才开始工作
    void Init() override;

    ///等待接口线程结束运行
    ///@return 线程退出代码
    int Join() override;

    ///获取当前交易日
    ///@retrun 获取到的交易日
    ///@remark 只有登录成功后,才能得到正确的交易日
    const char *GetTradingDay() override;

    ///注册前置机网络地址
    ///@param pszFrontAddress：前置机网络地址。
    ///@remark 网络地址的格式为：“protocol://ipaddress:port”，如：”tcp://127.0.0.1:17001”。
    ///@remark “tcp”代表传输协议，“127.0.0.1”代表服务器地址。”17001”代表服务器端口号。
    void RegisterFront(char *pszFrontAddress) override;

    ///注册名字服务器网络地址
    ///@param pszNsAddress：名字服务器网络地址。
    ///@remark 网络地址的格式为：“protocol://ipaddress:port”，如：”tcp://127.0.0.1:12001”。
    ///@remark “tcp”代表传输协议，“127.0.0.1”代表服务器地址。”12001”代表服务器端口号。
    ///@remark RegisterNameServer优先于RegisterFront
    void RegisterNameServer(char *pszNsAddress) override;

    ///注册名字服务器用户信息
    ///@param pFensUserInfo：用户信息。
    void RegisterFensUserInfo(CThostFtdcFensUserInfoField *pFensUserInfo) override;

    ///注册回调接口
    ///@param pSpi 派生自回调接口类的实例
    void RegisterSpi(CThostFtdcTraderSpi *pSpi) override;

    ///订阅私有流。
    ///@param nResumeType 私有流重传方式
    ///        THOST_TERT_RESTART:从本交易日开始重传
    ///        THOST_TERT_RESUME:从上次收到的续传
    ///        THOST_TERT_QUICK:只传送登录后私有流的内容
    ///@remark 该方法要在Init方法前调用。若不调用则不会收到私有流的数据。
    void SubscribePrivateTopic(THOST_TE_RESUME_TYPE nResumeType) override;

    ///订阅公共流。
    ///@param nResumeType 公共流重传方式
    ///        THOST_TERT_RESTART:从本交易日开始重传
    ///        THOST_TERT_RESUME:从上次收到的续传
    ///        THOST_TERT_QUICK:只传送登录后公共流的内容
    ///        THOST_TERT_NONE:取消订阅公共流
    ///@remark 该方法要在Init方法前调用。若不调用则不会收到公共流的数据。
    void SubscribePublicTopic(THOST_TE_RESUME_TYPE nResumeType) override;

    ///客户端认证请求
    int ReqAuthenticate(CThostFtdcReqAuthenticateField *pReqAuthenticateField, int nRequestID) override;

    ///注册用户终端信息，用于中继服务器多连接模式
    ///需要在终端认证成功后，用户登录前调用该接口
    int RegisterUserSystemInfo(CThostFtdcUserSystemInfoField *pUserSystemInfo) override;

    ///上报用户终端信息，用于中继服务器操作员登录模式
    ///操作员登录后，可以多次调用该接口上报客户信息
    int SubmitUserSystemInfo(CThostFtdcUserSystemInfoField *pUserSystemInfo) override;

    ///用户登录请求
    int ReqUserLogin(CThostFtdcReqUserLoginField *pReqUserLoginField, int nRequestID) override;

    ///登出请求
    int ReqUserLogout(CThostFtdcUserLogoutField *pUserLogout, int nRequestID) override;

    ///用户口令更新请求
    int ReqUserPasswordUpdate(CThostFtdcUserPasswordUpdateField *pUserPasswordUpdate, int nRequestID) override;

    ///资金账户口令更新请求
    int ReqTradingAccountPasswordUpdate(CThostFtdcTradingAccountPasswordUpdateField *pTradingAccountPasswordUpdate,
                                        int nRequestID) override;

    ///查询用户当前支持的认证模式
    int ReqUserAuthMethod(CThostFtdcReqUserAuthMethodField *pReqUserAuthMethod, int nRequestID) override;

    ///用户发出获取图形验证码请求
    int ReqGenUserCaptcha(CThostFtdcReqGenUserCaptchaField *pReqGenUserCaptcha, int nRequestID) override;

    ///用户发出获取短信验证码请求
    int ReqGenUserText(CThostFtdcReqGenUserTextField *pReqGenUserText, int nRequestID) override;

    ///用户发出带有图片验证码的登陆请求
    int
    ReqUserLoginWithCaptcha(CThostFtdcReqUserLoginWithCaptchaField *pReqUserLoginWithCaptcha, int nRequestID) override;

    ///用户发出带有短信验证码的登陆请求
    int ReqUserLoginWithText(CThostFtdcReqUserLoginWithTextField *pReqUserLoginWithText, int nRequestID) override;

    ///用户发出带有动态口令的登陆请求
    int ReqUserLoginWithOTP(CThostFtdcReqUserLoginWithOTPField *pReqUserLoginWithOTP, int nRequestID) override;

    ///报单录入请求
    int ReqOrderInsert(CThostFtdcInputOrderField *pInputOrder, int nRequestID) override;

    ///预埋单录入请求
    int ReqParkedOrderInsert(CThostFtdcParkedOrderField *pParkedOrder, int nRequestID) override;

    ///预埋撤单录入请求
    int ReqParkedOrderAction(CThostFtdcParkedOrderActionField *pParkedOrderAction, int nRequestID) override;

    ///报单操作请求
    int ReqOrderAction(CThostFtdcInputOrderActionField *pInputOrderAction, int nRequestID) override;

    ///查询最大报单数量请求
    int ReqQryMaxOrderVolume(CThostFtdcQryMaxOrderVolumeField *pQryMaxOrderVolume, int nRequestID) override;

    ///投资者结算结果确认
    int ReqSettlementInfoConfirm(CThostFtdcSettlementInfoConfirmField *pSettlementInfoConfirm, int nRequestID) override;

    ///请求删除预埋单
    int ReqRemoveParkedOrder(CThostFtdcRemoveParkedOrderField *pRemoveParkedOrder, int nRequestID) override;

    ///请求删除预埋撤单
    int ReqRemoveParkedOrderAction(CThostFtdcRemoveParkedOrderActionField *pRemoveParkedOrderAction,
                                   int nRequestID) override;

    ///执行宣告录入请求
    int ReqExecOrderInsert(CThostFtdcInputExecOrderField *pInputExecOrder, int nRequestID) override;

    ///执行宣告操作请求
    int ReqExecOrderAction(CThostFtdcInputExecOrderActionField *pInputExecOrderAction, int nRequestID) override;

    ///询价录入请求
    int ReqForQuoteInsert(CThostFtdcInputForQuoteField *pInputForQuote, int nRequestID) override;

    ///报价录入请求
    int ReqQuoteInsert(CThostFtdcInputQuoteField *pInputQuote, int nRequestID) override;

    ///报价操作请求
    int ReqQuoteAction(CThostFtdcInputQuoteActionField *pInputQuoteAction, int nRequestID) override;

    ///批量报单操作请求
    int ReqBatchOrderAction(CThostFtdcInputBatchOrderActionField *pInputBatchOrderAction, int nRequestID) override;

    ///期权自对冲录入请求
    int ReqOptionSelfCloseInsert(CThostFtdcInputOptionSelfCloseField *pInputOptionSelfClose, int nRequestID) override;

    ///期权自对冲操作请求
    int ReqOptionSelfCloseAction(CThostFtdcInputOptionSelfCloseActionField *pInputOptionSelfCloseAction,
                                 int nRequestID) override;

    ///申请组合录入请求
    int ReqCombActionInsert(CThostFtdcInputCombActionField *pInputCombAction, int nRequestID) override;

    ///请求查询报单
    int ReqQryOrder(CThostFtdcQryOrderField *pQryOrder, int nRequestID) override;

    ///请求查询成交
    int ReqQryTrade(CThostFtdcQryTradeField *pQryTrade, int nRequestID) override;

    ///请求查询投资者持仓
    int ReqQryInvestorPosition(CThostFtdcQryInvestorPositionField *pQryInvestorPosition, int nRequestID) override;

    ///请求查询资金账户
    int ReqQryTradingAccount(CThostFtdcQryTradingAccountField *pQryTradingAccount, int nRequestID) override;

    ///请求查询投资者
    int ReqQryInvestor(CThostFtdcQryInvestorField *pQryInvestor, int nRequestID) override;

    ///请求查询交易编码
    int ReqQryTradingCode(CThostFtdcQryTradingCodeField *pQryTradingCode, int nRequestID) override;

    ///请求查询合约保证金率
    int ReqQryInstrumentMarginRate(CThostFtdcQryInstrumentMarginRateField *pQryInstrumentMarginRate,
                                   int nRequestID) override;

    ///请求查询合约手续费率
    int ReqQryInstrumentCommissionRate(CThostFtdcQryInstrumentCommissionRateField *pQryInstrumentCommissionRate,
                                       int nRequestID) override;

    ///请求查询交易所
    int ReqQryExchange(CThostFtdcQryExchangeField *pQryExchange, int nRequestID) override;

    ///请求查询产品
    int ReqQryProduct(CThostFtdcQryProductField *pQryProduct, int nRequestID) override;

    ///请求查询合约
    int ReqQryInstrument(CThostFtdcQryInstrumentField *pQryInstrument, int nRequestID) override;

    ///请求查询行情
    int ReqQryDepthMarketData(CThostFtdcQryDepthMarketDataField *pQryDepthMarketData, int nRequestID) override;

    ///请求查询投资者结算结果
    int ReqQrySettlementInfo(CThostFtdcQrySettlementInfoField *pQrySettlementInfo, int nRequestID) override;

    ///请求查询转帐银行
    int ReqQryTransferBank(CThostFtdcQryTransferBankField *pQryTransferBank, int nRequestID) override;

    ///请求查询投资者持仓明细
    int ReqQryInvestorPositionDetail(CThostFtdcQryInvestorPositionDetailField *pQryInvestorPositionDetail,
                                     int nRequestID) override;

    ///请求查询客户通知
    int ReqQryNotice(CThostFtdcQryNoticeField *pQryNotice, int nRequestID) override;

    ///请求查询结算信息确认
    int ReqQrySettlementInfoConfirm(CThostFtdcQrySettlementInfoConfirmField *pQrySettlementInfoConfirm,
                                    int nRequestID) override;

    ///请求查询投资者持仓明细
    int ReqQryInvestorPositionCombineDetail(
            CThostFtdcQryInvestorPositionCombineDetailField *pQryInvestorPositionCombineDetail,
            int nRequestID) override;

    ///请求查询保证金监管系统经纪公司资金账户密钥
    int ReqQryCFMMCTradingAccountKey(CThostFtdcQryCFMMCTradingAccountKeyField *pQryCFMMCTradingAccountKey,
                                     int nRequestID) override;

    ///请求查询仓单折抵信息
    int ReqQryEWarrantOffset(CThostFtdcQryEWarrantOffsetField *pQryEWarrantOffset, int nRequestID) override;

    ///请求查询投资者品种/跨品种保证金
    int ReqQryInvestorProductGroupMargin(CThostFtdcQryInvestorProductGroupMarginField *pQryInvestorProductGroupMargin,
                                         int nRequestID) override;

    ///请求查询交易所保证金率
    int ReqQryExchangeMarginRate(CThostFtdcQryExchangeMarginRateField *pQryExchangeMarginRate, int nRequestID) override;

    ///请求查询交易所调整保证金率
    int ReqQryExchangeMarginRateAdjust(CThostFtdcQryExchangeMarginRateAdjustField *pQryExchangeMarginRateAdjust,
                                       int nRequestID) override;

    ///请求查询汇率
    int ReqQryExchangeRate(CThostFtdcQryExchangeRateField *pQryExchangeRate, int nRequestID) override;

    ///请求查询二级代理操作员银期权限
    int ReqQrySecAgentACIDMap(CThostFtdcQrySecAgentACIDMapField *pQrySecAgentACIDMap, int nRequestID) override;

    ///请求查询产品报价汇率
    int ReqQryProductExchRate(CThostFtdcQryProductExchRateField *pQryProductExchRate, int nRequestID) override;

    ///请求查询产品组
    int ReqQryProductGroup(CThostFtdcQryProductGroupField *pQryProductGroup, int nRequestID) override;

    ///请求查询做市商合约手续费率
    int ReqQryMMInstrumentCommissionRate(CThostFtdcQryMMInstrumentCommissionRateField *pQryMMInstrumentCommissionRate,
                                         int nRequestID) override;

    ///请求查询做市商期权合约手续费
    int ReqQryMMOptionInstrCommRate(CThostFtdcQryMMOptionInstrCommRateField *pQryMMOptionInstrCommRate,
                                    int nRequestID) override;

    ///请求查询报单手续费
    int ReqQryInstrumentOrderCommRate(CThostFtdcQryInstrumentOrderCommRateField *pQryInstrumentOrderCommRate,
                                      int nRequestID) override;

    ///请求查询资金账户
    int ReqQrySecAgentTradingAccount(CThostFtdcQryTradingAccountField *pQryTradingAccount, int nRequestID) override;

    ///请求查询二级代理商资金校验模式
    int ReqQrySecAgentCheckMode(CThostFtdcQrySecAgentCheckModeField *pQrySecAgentCheckMode, int nRequestID) override;

    ///请求查询二级代理商信息
    int ReqQrySecAgentTradeInfo(CThostFtdcQrySecAgentTradeInfoField *pQrySecAgentTradeInfo, int nRequestID) override;

    ///请求查询期权交易成本
    int ReqQryOptionInstrTradeCost(CThostFtdcQryOptionInstrTradeCostField *pQryOptionInstrTradeCost,
                                   int nRequestID) override;

    ///请求查询期权合约手续费
    int
    ReqQryOptionInstrCommRate(CThostFtdcQryOptionInstrCommRateField *pQryOptionInstrCommRate, int nRequestID) override;

    ///请求查询执行宣告
    int ReqQryExecOrder(CThostFtdcQryExecOrderField *pQryExecOrder, int nRequestID) override;

    ///请求查询询价
    int ReqQryForQuote(CThostFtdcQryForQuoteField *pQryForQuote, int nRequestID) override;

    ///请求查询报价
    int ReqQryQuote(CThostFtdcQryQuoteField *pQryQuote, int nRequestID) override;

    ///请求查询期权自对冲
    int ReqQryOptionSelfClose(CThostFtdcQryOptionSelfCloseField *pQryOptionSelfClose, int nRequestID) override;

    ///请求查询投资单元
    int ReqQryInvestUnit(CThostFtdcQryInvestUnitField *pQryInvestUnit, int nRequestID) override;

    ///请求查询组合合约安全系数
    int
    ReqQryCombInstrumentGuard(CThostFtdcQryCombInstrumentGuardField *pQryCombInstrumentGuard, int nRequestID) override;

    ///请求查询申请组合
    int ReqQryCombAction(CThostFtdcQryCombActionField *pQryCombAction, int nRequestID) override;

    ///请求查询转帐流水
    int ReqQryTransferSerial(CThostFtdcQryTransferSerialField *pQryTransferSerial, int nRequestID) override;

    ///请求查询银期签约关系
    int ReqQryAccountregister(CThostFtdcQryAccountregisterField *pQryAccountregister, int nRequestID) override;

    ///请求查询签约银行
    int ReqQryContractBank(CThostFtdcQryContractBankField *pQryContractBank, int nRequestID) override;

    ///请求查询预埋单
    int ReqQryParkedOrder(CThostFtdcQryParkedOrderField *pQryParkedOrder, int nRequestID) override;

    ///请求查询预埋撤单
    int ReqQryParkedOrderAction(CThostFtdcQryParkedOrderActionField *pQryParkedOrderAction, int nRequestID) override;

    ///请求查询交易通知
    int ReqQryTradingNotice(CThostFtdcQryTradingNoticeField *pQryTradingNotice, int nRequestID) override;

    ///请求查询经纪公司交易参数
    int
    ReqQryBrokerTradingParams(CThostFtdcQryBrokerTradingParamsField *pQryBrokerTradingParams, int nRequestID) override;

    ///请求查询经纪公司交易算法
    int ReqQryBrokerTradingAlgos(CThostFtdcQryBrokerTradingAlgosField *pQryBrokerTradingAlgos, int nRequestID) override;

    ///请求查询监控中心用户令牌
    int ReqQueryCFMMCTradingAccountToken(CThostFtdcQueryCFMMCTradingAccountTokenField *pQueryCFMMCTradingAccountToken,
                                         int nRequestID) override;

    ///期货发起银行资金转期货请求
    int ReqFromBankToFutureByFuture(CThostFtdcReqTransferField *pReqTransfer, int nRequestID) override;

    ///期货发起期货资金转银行请求
    int ReqFromFutureToBankByFuture(CThostFtdcReqTransferField *pReqTransfer, int nRequestID) override;

    ///期货发起查询银行余额请求
    int ReqQueryBankAccountMoneyByFuture(CThostFtdcReqQueryAccountField *pReqQueryAccount, int nRequestID) override;

    ///请求查询分类合约
    int ReqQryClassifiedInstrument(CThostFtdcQryClassifiedInstrumentField *pQryClassifiedInstrument,
                                   int nRequestID) override;

    ///请求组合优惠比例
    int ReqQryCombPromotionParam(CThostFtdcQryCombPromotionParamField *pQryCombPromotionParam, int nRequestID) override;

    ///投资者风险结算持仓查询
    int ReqQryRiskSettleInvstPosition(CThostFtdcQryRiskSettleInvstPositionField *pQryRiskSettleInvstPosition,
                                      int nRequestID) override;

    ///风险结算产品查询
    int ReqQryRiskSettleProductStatus(CThostFtdcQryRiskSettleProductStatusField *pQryRiskSettleProductStatus,
                                      int nRequestID) override;

    void onStringMessage(const muduo::string &message);

protected:
    ~td_interface() = default;

private:
    string m_uri;
    string m_name_server_uri;
    string account_id;
    string trade_date;
    CThostFtdcTraderSpi *m_pSpi;
    msg_process m_process;
    std::shared_ptr<socket_client> m_client;
    std::shared_ptr<muduo::net::EventLoopThread> m_loop;
};


#endif //SIM_TRADER_SERVER_SIM_TRADE_ADAPTER_H
