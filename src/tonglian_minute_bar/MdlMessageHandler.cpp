//
// Created by admin、 on 2023/6/9.
//

#include "MdlMessageHandler.h"
#include "mdl_bar_msg.h"
#include "common/tonglian_content.h"
#include <common/mongo_tool.h>
#include "mongo_header.h"
#include <utils/local_string.h>

#define TICK_SCHEME "share_db"
#define TICK_COLLECTION "tonglian_minbar"
#define DAY_BAR_COLLECTION "day_bar"

void MdlMessageHandler::ProcessMinuteFutureMessage(const FutureMinuteBar msgBody) {
    ENTER_FUNCTION;
//    PublisherContain::GetInstance().publish("on_minute_bar", detail.to_json());
    auto conn = tonglian_content::GetInstance().GetMongodbConn();
    auto collection = conn->database(TICK_SCHEME)
            .collection(TICK_COLLECTION);
    auto builder = bsoncxx::builder::stream::document{};
    std::list<bsoncxx::document::value> detail_array;
    try {
        char str_date_time[64];
        char str_action_day[64];
        char str_trade_date[64];
        snprintf(str_trade_date, sizeof(str_date_time), "%d-%02d-%02d",
                 msgBody.TradDay.GetYear(), msgBody.TradDay.GetMonth(), msgBody.TradDay.GetDay());
        snprintf(str_action_day, sizeof(str_date_time), "%d%02d%02d",
                 msgBody.ActionDay.GetYear(), msgBody.ActionDay.GetMonth(), msgBody.ActionDay.GetDay());
        auto bar_time = msgBody.BarTime.GetHour() * 10000 + msgBody.BarTime.GetMinute() * 100
                        + msgBody.BarTime.GetSecond();
        if (bar_time == 85900)
            return;
        snprintf(str_date_time, sizeof(str_date_time), "%s %2d:%02d:%02d",
                 str_action_day, msgBody.BarTime.GetHour(), msgBody.BarTime.GetMinute(), msgBody.BarTime.GetSecond());
        auto date_time = ec::Date(str_date_time, "%Y%m%d %H:%M:%S");
        std::chrono::milliseconds time_value = std::chrono::milliseconds
                (date_time.stamp() * 1000l
                 + 8 * 60 * 60 * 1000l);
        std::chrono::milliseconds time_now = std::chrono::milliseconds
                (ec::Time().milliStamp()
                 + 8 * 60 * 60 * 1000l);
        auto update_data_builder = bsoncxx::builder::stream::document{};
        auto insert_data = builder
                << "trade_date" << str_trade_date
                << "time" << bar_time
                << "date" << stoi(str_action_day)
                << "code" << msgBody.SecurityID
                << "jq_code" << msgBody.SecurityID
                << "open" << msgBody.OpenPrice.GetDouble()
                << "high" << msgBody.HighPrice.GetDouble()
                << "low" << msgBody.LowPrice.GetDouble()
                << "close" << msgBody.ClosePrice.GetDouble()
                << "volume" << msgBody.TotalVolume
                << "open_interest" << msgBody.OpenInterest
                << "money" << msgBody.OpenInterest
                << "datetime" << bsoncxx::types::b_date(time_value)
                << "update_time" << bsoncxx::types::b_date(time_now)
                << bsoncxx::builder::stream::finalize;
        collection.insert_one(insert_data.view());
    } catch (exception &e) {
        SPDLOG_ERROR("dump_to_db_batch error errmsg:{}", e.what());
    } catch (...) {
        SPDLOG_ERROR("dump_to_db_batch error");
    }
    EXIT_FUNCTION;
}

void MdlMessageHandler::OnMDLBARMessage(const MDLMessage *msg) {
    MDLMessageHead *head = msg->GetHead();
    auto &db_thread = tonglian_content::GetInstance().get_db_thread();

    if (head->MessageID == mdl_bar_msg::DCEFutureMinuteBar::MessageID) {
        auto *body = (mdl_bar_msg::DCEFutureMinuteBar *) msg->GetBody();
        FutureMinuteBar minute_bar;
        FillTheMinuteFuture(minute_bar, body);
        db_thread.commit(MdlMessageHandler::ProcessMinuteFutureMessage, minute_bar);
    } else if (head->MessageID == mdl_bar_msg::SHFEFutureMinuteBar::MessageID) {
        auto *body = (mdl_bar_msg::SHFEFutureMinuteBar *) msg->GetBody();
        FutureMinuteBar minute_bar;
        FillTheMinuteFuture(minute_bar, body);
        db_thread.commit(MdlMessageHandler::ProcessMinuteFutureMessage, minute_bar);
    } else if (head->MessageID == mdl_bar_msg::CZCEFutureMinuteBar::MessageID) {
        auto *body = (mdl_bar_msg::CZCEFutureMinuteBar *) msg->GetBody();
        FutureMinuteBar minute_bar;
        FillTheMinuteFuture(minute_bar, body);
        db_thread.commit(MdlMessageHandler::ProcessMinuteFutureMessage, minute_bar);
    } else if (head->MessageID == mdl_bar_msg::CFFEXFutureMinuteBar::MessageID) {
        auto *body = (mdl_bar_msg::CFFEXFutureMinuteBar *) msg->GetBody();
        FutureMinuteBar minute_bar;
        FillTheMinuteFuture(minute_bar, body);
        db_thread.commit(MdlMessageHandler::ProcessMinuteFutureMessage, minute_bar);
    } else if (head->MessageID == mdl_bar_msg::CrudeFutureMinuteBar::MessageID) {
        auto *body = (mdl_bar_msg::CrudeFutureMinuteBar *) msg->GetBody();
        auto unit = GetMsgUnit(body);
        if (unit != 1) return;
        FutureMinuteBar minute_bar;
        FillTheMinuteFuture(minute_bar, body);
        db_thread.commit(MdlMessageHandler::ProcessMinuteFutureMessage, minute_bar);
    } else if (head->MessageID == mdl_bar_msg::GFEXFutureMinuteBar::MessageID) {
        auto *body = (mdl_bar_msg::GFEXFutureMinuteBar *) msg->GetBody();
        auto unit = GetMsgUnit(body);
        if (unit != 1) return;
        FutureMinuteBar minute_bar;
        FillTheMinuteFuture(minute_bar, body);
        db_thread.commit(MdlMessageHandler::ProcessMinuteFutureMessage, minute_bar);
    }
}

void MdlMessageHandler::OnMDLSysMessage(const MDLMessage *msg) {
    MDLMessageHead *head = msg->GetHead();
    if (head->MessageID == mdl_sys_msg::LogonResponse::MessageID) {
        auto *resp = (mdl_sys_msg::LogonResponse *) msg->GetBody();
        SPDLOG_INFO("LogonResponse: ReturnCode:{}", resp->ReturnCode);
        for (uint32_t i = 0; i < resp->Services.Length; ++i) {
            for (uint32_t j = 0; j < resp->Services[i]->Messages.Length; ++j) {
                SPDLOG_INFO(" {}.{}.{}subscribe {})",
                            resp->Services[i]->ServiceID, resp->Services[i]->ServiceVersion,
                            resp->Services[i]->Messages[j]->MessageID,
                            resp->Services[i]->Messages[j]->MessageStatus == MDLEC_OK ? "ok" : "fail");
            }
        }
        printf("\n");
    } else if (head->MessageID == mdl_sys_msg::ServiceStatus::MessageID) {
        auto *resp = (mdl_sys_msg::ServiceStatus *) msg->GetBody();
        SPDLOG_INFO("status: version[{}]client[{}]\n"
                    "    start time[{}-{}]send[{}kb/s]\n"
                    "    memory rss[{}mb]peak[{}mb]delay[{}kb]\n",
                    resp->Version,
                    resp->ClientCount, resp->StartDate.m_Value, resp->StartTime.m_Value,
                    (double) resp->SendRate / (double) 1024,
                    (double) resp->MemoryRSS / (double) (1024 * 1024),
                    (double) resp->MemoryPeak / (double) (1024 * 1024),
                    (double) resp->BytesDelayed / (double) (1024));
        for (uint32_t i = 0; i < resp->Services.Length; ++i) {
            SPDLOG_INFO("    service[{}]recv[{}kb/s]idle[{}]\n",
                        resp->Services[i]->ServiceID,
                        (double) resp->Services[i]->ReceiveRate / (double) 1024,
                        resp->Services[i]->IdleTime);
        }
    } else if (head->MessageID == mdl_sys_msg::SessionStatus::MessageID) {
        auto *resp = (mdl_sys_msg::SessionStatus *) msg->GetBody();
        SPDLOG_INFO("SessionStatus: client[{}]\n", resp->Clients.Length);
        for (uint32_t i = 0; i < resp->Clients.Length; ++i) {
            SPDLOG_INFO("    [{}]ver[{}]codec[{},{}]sub[{}]delay[{}kb]\n",
                        resp->Clients[i]->Address.c_str(),
                        resp->Clients[i]->Version,
                        resp->Clients[i]->EncodeType,
                        resp->Clients[i]->DecodeType,
                        resp->Clients[i]->SubscriptionList.c_str(),
                        (double) resp->Clients[i]->BytesDelayed / (double) (1024));
        }
    } else if (head->MessageID == mdl_sys_msg::FeederStatus::MessageID) {
        auto *resp = (mdl_sys_msg::FeederStatus *) msg->GetBody();
        SPDLOG_INFO("[{}]{}-{}-{}, fc {}, fs {}, df {}, ec {}, wc {}, us {}, mc {}[{}]\n",
                    resp->ServiceNum,
                    resp->StartDate.GetYear(), resp->StartDate.GetMonth(), resp->StartDate.GetDay(),
                    resp->FileCount, resp->FileSize, resp->DiskFree, resp->ErrorCount, resp->WarnCount,
                    resp->UpStreamStatus,
                    resp->Messages.Length,
                    resp->Notes.c_str());
        size_t sum = 0;
        for (size_t i = 0; i < resp->Messages.Length; ++i) {
            SPDLOG_INFO("\tmsg {}, c {}, {}:{}:{}\n",
                        resp->Messages[i]->MessageID,
                        resp->Messages[i]->MessageCount,
                        resp->Messages[i]->LastTime.GetHour(),
                        resp->Messages[i]->LastTime.GetMinute(),
                        resp->Messages[i]->LastTime.GetSecond());
        }
    } else if (head->MessageID == mdl_sys_msg::SubscribeResponse::MessageID) {
        auto *reply = (const mdl_sys_msg::SubscribeResponse *) msg->GetBody();
        SPDLOG_INFO("SubscribeResponse: ");
        for (uint32_t i = 0; i < reply->Services.Length; ++i) {
            for (uint32_t j = 0; j < reply->Services[i]->Messages.Length; ++j) {
                SPDLOG_INFO(" {}.{}.{}(subscribe {})",
                            reply->Services[i]->ServiceID, reply->Services[i]->ServiceVersion,
                            reply->Services[i]->Messages[j]->MessageID,
                            reply->Services[i]->Messages[j]->MessageStatus == MDLEC_OK ? "ok" : "fail");
            }
        }
    }
}
