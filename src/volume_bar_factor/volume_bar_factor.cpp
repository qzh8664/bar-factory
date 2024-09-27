//
// Created by admin、 on 2023/4/10.
//
#include <utils/system.h>
#include <tick_parse/common/global_content.h>
#include <utils/InstrumentTradeConfig.h>
#include <volume_bar_factor/md/on_line_md.h>
#include "ta-lib/ta_func.h"
#include "NumCpp/NdArray.hpp"
#include "factor_calc/factor_calc.h"
#include "factor_calc/pandas_algo.h"
#include "NumCpp/Random/rand.hpp"
#include "NumCpp/Functions/column_stack.hpp"
#include "NumCpp/Functions.hpp"
#include "NumCpp/Random/randInt.hpp"

/*#include <volume_bar_factor/module/class_factory.h>
#include <volume_bar_factor/md/mongo_subscriber.h>
#include <volume_bar_factor/zmq_conn/zmq_adaptor.h>
#include <volume_bar_factor/common/TradeDate.h>
#include "common_header.h"

static bool is_effect_module(const string &module_name) {
    auto &module_set = global_content::GetInstance().get_module_list();
    auto it = module_set.find(module_name);
    return !(it == module_set.end());
}
static void TradeAheadEndModule(const string &end_minute) {
    if(TradeDate::isHolidays()) return;
    auto obj_list = ClassFactory::get_instance_list();
    for (const auto &obj:obj_list) {
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        obj->trade_ahead_end(end_minute);
    }
}
static void SessionEndModule(const string &end_minute) {
    if(TradeDate::isHolidays()) return;
    auto obj_list = ClassFactory::get_instance_list();
    for (const auto &obj:obj_list) {
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        obj->session_end(end_minute);
    }
}

static void InitModule() {
    auto obj_list = ClassFactory::get_instance_list();
    for (const auto &obj:obj_list) {
        if (!is_effect_module(obj->get_module_name())) {
            continue;
        }
        obj->Init();
    }
}*/
nc::NdArray<double> contruct_Phi2numcpp(const nc::NdArray<double>& x, const nc::NdArray<double>& ALD_buf) {
    double delta = 1.2;
    nc::NdArray<double> c = ALD_buf - nc::tile(x, {ALD_buf.shape().rows, 1});
    nc::NdArray<double> e = nc::exp(-nc::sum(nc::power(c, 2),
                                             nc::Axis::COL) / (2.0 * delta * delta));
    return e;
}

int main(int argc, char *argv[]) {
    /*   global_content::GetInstance().init();
       auto common_uri = global_content::GetInstance().get_config()["mongodb"]["common_uri"].get<string>();
       InstrumentTradeConfig::Init(common_uri);
   //    InitModule();
       auto md = std::make_shared<on_line_md>(BAR::CtpConfig(
               global_content::GetInstance().get_config()));
       md->Init();
       global_content::GetInstance().AddTimer("0 50 08 * * * *",
                                              [md] { mongodb_subscriber::subscriber_init(md.get()); });
       global_content::GetInstance().AddTimer("0 50 20 * * * *",
                                              [md] { mongodb_subscriber::subscriber_init(md.get()); });
       global_content::GetInstance().AddTimer("0 25 09 * * * *",
                                              [md] { mongodb_subscriber::subscriber_init(md.get()); });
       auto all_end_time = InstrumentTradeConfig::get_all_session_end_time();
       for (const ec::Date &end_time: all_end_time) {
           auto run_time = fmt::format("10 {} {} * * * *", end_time.minute(), end_time.hour());
           SPDLOG_INFO("reg session end task time:{},crontab time:{}", end_time.format(), run_time);
           global_content::GetInstance().AddTimer(run_time,
                                                  [end_time] { SessionEndModule(end_time.format("%H:%M:%S")); });
       }
   *//*    string home_path = getenv("HOME");
    auto pub_url = fmt::format("ipc://{}/.zmq_ipc_conn//minute_bar_pub.sock", home_path);
    string temp_conn_path = fmt::format("{}/.zmq_ipc_conn", home_path);
    if ((access(temp_conn_path.c_str(), 0)) == -1) {
        system_func::_sysmkdirs(fmt::format("{}/.zmq_ipc_conn", home_path));
    }*//*
    ///初始化接受和推送端
    auto &config = global_content::GetInstance().get_config();
    string pub_url = "tcp://*:55555";
    if (config.contains("pub_url")) {
        pub_url = config["pub_url"].get<std::string>();
    }
    SPDLOG_INFO("get the pub_url:{}", pub_url);
    PublisherContain::GetInstance(pub_url);
    PublisherContain::GetInstance().Init();
    md->join();*/
    double inReal[10] = {1, 2, 4, 5, 6, 7, 8, 9, 0, 6};
    double result[10] = {};
    std::cout << "begin TA_SQRT" << std::endl;
    int out_begin_index;
    int outNbIndex;
    TA_SMA(0, 9, inReal, 5, &out_begin_index, &outNbIndex, result);
    for (int i = 0; i < sizeof(result) / sizeof(double); i++) {
        double cc = result[i];
        std::cout << "i=" << i << " cc = " << cc << std::endl;
    }
    std::cout << "out_begin_index=" << out_begin_index << " outNbIndex = " << outNbIndex << std::endl;
    std::array<double, 1000> test1 = {1, 2, 4, 5, 6, 7, 8, 9, 0, 6};
//    auto ret = rolling_mean<double,1000>(test1.begin(),test1.end(),4);
//    for(auto &i :ret){
//        std::cout << i << std::endl;
//    }

    nc::NdArray<double> D_arr = nc::random::rand<double>({20, 20});
    nc::NdArray<double> x1 = nc::random::rand<double>({1, 20});

    std::cout << "test the time cost for numcpp" << std::endl;
    for (size_t i = 0; i < 10000; i++) {
        auto phi3 = contruct_Phi2numcpp(x1, D_arr);
        // std::cout<<phi3<<std::endl;
    }

    auto a = nc::random::randInt<int>({ 3, 4 }, 0, 10);
    auto b = nc::random::randInt<int>({ 3, 4 }, 0, 10);
    auto c = nc::random::randInt<int>({ 3, 4 }, 0, 10);

    auto a19 = nc::stack({ a, b, c }, nc::Axis::ROW);
    auto a20 = nc::vstack({ a, b, c });
    auto a21 = nc::hstack({ a, b, c });
    auto a22 = nc::append(a, b, nc::Axis::ROW);
    for (auto& arrayValue : a22)
    {
        std::cout << arrayValue << " ";
    }
    std::cout << a22.shape() << " ";
}