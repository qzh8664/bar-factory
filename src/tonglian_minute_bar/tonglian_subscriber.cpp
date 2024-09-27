//
// Created by admin、 on 2023/6/8.
//

#include "tonglian_subscriber.h"
#include <stdio.h>
#include "mdl_api.h"
#include "mdl_shl1_msg.h"
#include "mdl_bar_msg.h"
#include "common/tonglian_content.h"

using namespace datayes::mdl;

void tonglian_subscriber::subscriber() {
    m_IOManager = CreateIOManager(1);
    if (m_IOManager.IsNull()) {
        printf("Incompatible API lib version.\n");
        return;
    }
    auto &config = tonglian_content::GetInstance().get_config();
    string tonglian_url;
    if (config.contains("tonglian_url"))
        tonglian_url = config["tonglian_url"].get<std::string>();
    else {
        ctp_app::abort("config dont't set the tonglian_url parm");
    }
    string tonglian_token;
    if (config.contains("tonglian_token"))
        tonglian_token = config["tonglian_token"].get<std::string>();
    else {
        ctp_app::abort("config dont't set the tonglian_token parm");
    }

    m_sub = m_IOManager->CreateSubscriber(&m_handler);
    m_sub->SubcribeMessage<mdl_bar_msg::DCEFutureMinuteBar>();
    m_sub->SubcribeMessage<mdl_bar_msg::SHFEFutureMinuteBar>();
    m_sub->SubcribeMessage<mdl_bar_msg::CZCEFutureMinuteBar>();
    m_sub->SubcribeMessage<mdl_bar_msg::CFFEXFutureMinuteBar>();
    m_sub->SubcribeMessage<mdl_bar_msg::CrudeFutureMinuteBar>();
    m_sub->SubcribeMessage<mdl_bar_msg::GFEXFutureMinuteBar>();

    m_sub->SetServerAddress(tonglian_url.c_str());
    m_sub->SetMessageEncoding(MDLEID_MKTPRO);
    m_sub->SetUserName(tonglian_token.c_str());
    std::string err = m_sub->Connect();
    if (!err.empty()) {
        m_IOManager->Shutdown();
        m_IOManager.Reset();
        ctp_app::abort("Connect to server failed errmsg:{}", err.c_str());
        return;
    }
}

