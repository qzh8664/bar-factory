//
// Created by admin、 on 2023/1/9.
//
#include "common_header.h"
#include "utils/system.h"
#include "app_context.h"
#include "utils/InstrumentTradeConfig.h"
#include "csv_md.h"
#include "mongo_subscriber.h"

int main(int argc, char *argv[]) {
    string app_path = system_func::GetProcRunPath();
    auto exe_name = system_func::GetExeName();
    auto config_path = fmt::format("{}/../conf/{}.json", app_path, exe_name);
    app_context::GetInstance().init(config_path);
    auto common_uri = app_context::GetInstance().config["mongodb"]["common_uri"].get<string>();
    InstrumentTradeConfig::Init(common_uri);
    app_context::GetInstance().md = std::make_shared<csv_md>(BAR::CtpConfig(app_context::GetInstance().config));
    app_context::GetInstance().md->Init();
    app_context::GetInstance().md->join();
    return 0;
}

