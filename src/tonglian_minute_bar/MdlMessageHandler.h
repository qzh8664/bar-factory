//
// Created by admin、 on 2023/6/9.
//

#ifndef SIM_TRADER_SERVER_MDLMESSAGEHANDLER_H
#define SIM_TRADER_SERVER_MDLMESSAGEHANDLER_H

#include "common_header.h"
#include <cstdio>
#include "mdl_api.h"
#include "mdl_bar_msg.h"

using namespace datayes::mdl;
struct FutureMinuteBar {
    string SecurityID;
    MDLTime BarTime;
    MDLDoubleT<3> OpenPrice;
    MDLDoubleT<3> ClosePrice;
    MDLDoubleT<3> HighPrice;
    MDLDoubleT<3> LowPrice;
    int64_t TotalVolume;
    MDLDoubleT<3> TotalValue;
    int64_t OpenInterest;
    MDLDate TradDay;
    MDLDate ActionDay;
};
struct MultiFutureMinuteBar {
    MDLAnsiString SecurityID;
    MDLTime BarTime;
    MDLDoubleT<3> OpenPrice;
    MDLDoubleT<3> ClosePrice;
    MDLDoubleT<3> HighPrice;
    MDLDoubleT<3> LowPrice;
    int64_t TotalVolume;
    MDLDoubleT<3> TotalValue;
    int64_t OpenInterest;
    int32_t Unit;
    MDLDate TradDay;
    MDLDate ActionDay;
};

class MdlMessageHandler : public MessageHandler {
public:
    void OnMDLSysMessage(const MDLMessage *msg) override;

    // print shenzhen level1 message
    void OnMDLBARMessage(const MDLMessage *msg) override;

private:
private:
    template<class T>
    void FillTheMinuteFuture(FutureMinuteBar &minute_bar, const T msgBody) {
        minute_bar.SecurityID = msgBody->SecurityID.std_str();
        minute_bar.BarTime = msgBody->BarTime;
        minute_bar.OpenPrice = msgBody->OpenPrice;
        minute_bar.ClosePrice = msgBody->ClosePrice;
        minute_bar.HighPrice = msgBody->HighPrice;
        minute_bar.LowPrice = msgBody->LowPrice;
        minute_bar.TotalVolume = msgBody->TotalVolume;
        minute_bar.TotalValue = msgBody->TotalValue;
        minute_bar.OpenInterest = msgBody->OpenInterest;
        minute_bar.TradDay = msgBody->TradDay;
        minute_bar.ActionDay = msgBody->ActionDay;
    }
    static void ProcessMinuteFutureMessage(const FutureMinuteBar msgBody);
    template<class T>
    static int32_t GetMsgUnit(const T *msgBody) {
        return msgBody->Unit;
    }
};


#endif //SIM_TRADER_SERVER_MDLMESSAGEHANDLER_H
