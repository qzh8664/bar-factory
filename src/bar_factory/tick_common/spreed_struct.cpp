//
// Created by xyd on 2024/4/19.
//
#include "tick_common/spreed_struct.h"
#include "tick_common/global_content.h"
#include "mongo_header.h"
#include "BarTopic.h"

void ButterflyPriceCalculator::setLeg1Multiple(int multiple) {
    m_leg1Multiple = multiple;
}

void ButterflyPriceCalculator::setLeg2Multiple(int multiple) {
    m_leg2Multiple = multiple;
}

/// @brief 计算Butterfly价差
/// @param leg1Price
/// @param leg1Ratio
/// @param leg2Price
/// @param leg2Ratio
/// @return
double ButterflyPriceCalculator::calcButterflyPrice(double leg1Price, int leg1Ratio, double leg2Price, int leg2Ratio) {
/*    // 按计价单位换算各条腿的价格
    int firstPrice = leg1Price * m_leg1Multiple;
    int secondPrice = leg2Price * m_leg2Multiple;*/

    // 统一计价单位后计算Butterfly价差
    switch (calc_type) {
        case calc_type_a_mul_b:
            return leg1Price * leg1Ratio - leg2Price * leg2Ratio;
        case calc_type_b_mul_a:
            return leg2Price * leg2Ratio - leg1Price * leg1Ratio;
        case calc_type_a_div_b:
            return (leg1Price * leg1Ratio) / (leg2Price * leg2Ratio);
        case calc_type_b_div_a:
            return (leg2Price * leg2Ratio) / (leg1Price * leg1Ratio);
        default:
            return 0;
    }
}

void speed_code_config::get_main_code() {
    main_code = InstrumentTradeConfig::GetFirstEndCode(first_leg_code, second_leg_code);
}

void speed_code_config::updatePriceFactor() {
    get_main_code();
    auto first_leg_tick_size = InstrumentTradeConfig::GetTickSize(first_leg_code);
    auto second_leg_tick_size = InstrumentTradeConfig::GetTickSize(second_leg_code);
    double first_leg_factor, second_leg_factor, temp1, temp2;
    int first_leg_Step, second_leg_Step;
    auto first_precision = common::getPrecision(first_leg_tick_size, first_leg_factor, temp1, 2);
    auto second_precision = common::getPrecision(second_leg_tick_size, second_leg_factor, temp2, 2);
    // 将因子往小的方向调整，将对应的步长扩大
    auto factor = std::max(std::pow(10, first_precision), std::pow(10, second_precision));
    m_incrementUnit = std::gcd(static_cast<int>(std::ceil(first_leg_tick_size * factor)),
                               static_cast<int>(std::ceil(second_leg_tick_size * factor)));
    m_incrementUnit = common::Round(m_incrementUnit / factor, 2);
    SPDLOG_INFO("get end m_incrementUnit:{} for code:{} factor:{}", m_incrementUnit, speed_code, factor);
/*    SPDLOG_INFO("get begin m_incrementUnit:{} for code:{} factor:{}", m_incrementUnit, speed_code, factor);
    m_incrementUnit = static_cast<float >(m_incrementUnit * 1.0) / static_cast<float >(factor);*/
    SPDLOG_INFO("get end m_incrementUnit:{} for code:{} factor:{}", m_incrementUnit, speed_code, m_priceFactor);
}
unordered_map<string, speed_code_config> init_history_speed_code_config_map(const string &trade_date) {
    ///初始化差价计算器
    ENTER_FUNCTION_INFO;
    unordered_map<string, speed_code_config> speed_code_config_map;
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database("share_db")
            .collection("spreed_code");
    auto cond_data = bsoncxx::builder::stream::document{}
            << "trade_date" << trade_date
            << bsoncxx::builder::stream::finalize;
    auto query_results = collection.find(cond_data.view());
    for (auto &column: query_results) {
        speed_code_config config;
        config.cn_name = column["spreed_symbol"].get_string().value.to_string();
        config.speed_code = column["spreed_code"].get_string().value.to_string();
        if (config.speed_code != "rb2410--rb2501") {
            continue;
        }
        config.m_priceCalculator.set_calc_type(calc_type_a_mul_b);
        config.exchange = "XYD";
        config.first_leg_code = column["first_leg"].get_string().value.to_string();
        config.first_redio = 1;
        config.second_leg_code = column["second_leg"].get_string().value.to_string();
        config.second_redio = 1;
        config.VolumeMultiple = 1;
        config.PriceTick = 1;
        config.VolumeRatio = 1;
        config.HangRatio = 1;
        auto first_minute_set =
                InstrumentTradeConfig::get_dur_trade_minute_str(config.first_leg_code);
        auto second_minute_set =
                InstrumentTradeConfig::get_dur_trade_minute_str(config.second_leg_code);
        for (auto &element: first_minute_set) {
            if (second_minute_set.find(element) != second_minute_set.end()) {
                config.trade_minute_set.insert(element);
            }
        }
        speed_code_config_map[config.speed_code] = config;

    }
    for (auto &speed_detail: speed_code_config_map) {
        speed_detail.second.updatePriceFactor();
        SPDLOG_INFO("get first first_leg_code is:{}", speed_detail.second.first_leg_code);
        SPDLOG_INFO("get first speed_code is:{}", speed_detail.second.second_leg_code);
        SPDLOG_INFO("get main_code code is:{}", speed_detail.second.main_code);
    }
    EXIT_FUNCTION_INFO;
    return speed_code_config_map;
}

unordered_map<topic::SpreedSymbol, speed_code_config> init_speed_code_config_map(const string &type) {
    ///初始化差价计算器
    ENTER_FUNCTION_INFO;
    unordered_map<topic::SpreedSymbol, speed_code_config> speed_code_config_map;
    auto conn = global_content::GetInstance().GetMongodbConn();
    auto collection = conn->database("share_db")
            .collection("sp_symbol_config");
    std::chrono::milliseconds cur_time_value = std::chrono::milliseconds
            (ec::Date().stamp() * 1000l
             + 8 * 60 * 60 * 1000l);
    auto cond_data = bsoncxx::builder::stream::document{}
            << bsoncxx::builder::stream::finalize;
    if (!type.empty()) {
        cond_data = bsoncxx::builder::stream::document{}
                << "Categroy" << type
                << bsoncxx::builder::stream::finalize;
    }
    auto query_results = collection.find(cond_data.view());
    for (auto &column: query_results) {
        speed_code_config config;
        topic::SpreedSymbol spreed_symbol;
/*        if (column["EndDate"].get_date().value < cur_time_value) continue;*/
        config.speed_code = column["Code"].get_string().value.to_string();
        config.cn_name = column["Name"].get_string().value.to_string();
        auto formula = column["formula"].get_string().value.to_string();
        if (formula == "SymbolA-SymbolB") {
            config.m_priceCalculator.set_calc_type(calc_type_a_mul_b);
        } else if (formula == "SymbolA/SymbolB") {
            config.m_priceCalculator.set_calc_type(calc_type_a_div_b);
        } else if (formula == "SymbolB-SymbolA") {
            config.m_priceCalculator.set_calc_type(calc_type_b_mul_a);
        } else if (formula == "SymbolB/SymbolA") {
            config.m_priceCalculator.set_calc_type(calc_type_b_div_a);
        } else {
            continue;
        }
        config.exchange = column["Exchange"].get_string().value.to_string();
        config.first_leg_code = column["SymbolA"].get_string().value.to_string();
        config.first_redio = MONGO_TOOL::getBsonDoubleValue(column["SymbolA_Multi"]);
        config.second_leg_code = column["SymbolB"].get_string().value.to_string();
        config.second_redio = MONGO_TOOL::getBsonDoubleValue(column["SymbolB_Multi"]);
        config.VolumeMultiple = MONGO_TOOL::getBsonDoubleValue(column["Multi"]);
        config.PriceTick = MONGO_TOOL::getBsonDoubleValue(column["PTick"]);
        config.VolumeRatio = MONGO_TOOL::getBsonDoubleValue(column["VolumeRatio"]);
        config.HangRatio = MONGO_TOOL::getBsonDoubleValue(column["HangRatio"]);
        spreed_symbol.first_leg_code = config.first_leg_code;
        spreed_symbol.second_leg_code = config.second_leg_code;
        spreed_symbol.first_redio = config.first_redio;
        spreed_symbol.second_redio = config.second_redio;
        speed_code_config_map[spreed_symbol] = config;
    }
    for (auto &speed_detail: speed_code_config_map) {
        speed_detail.second.updatePriceFactor();
        SPDLOG_INFO("get first first_leg_code is:{}", speed_detail.second.first_leg_code);
        SPDLOG_INFO("get first speed_code is:{}", speed_detail.second.second_leg_code);
        SPDLOG_INFO("get main_code code is:{}", speed_detail.second.main_code);
    }
    EXIT_FUNCTION_INFO;
    return speed_code_config_map;
}

static unordered_set<string> get_spread_activated_code_set(const string &trade_date) {
    unordered_set<string> speed_code_config_map;
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto life_cycle_collection = conn->database("share_db")
            .collection("spreader_contract_lifecycle");
    auto date_time = ec::Date(trade_date, "%Y-%m-%d");
    date_time.setSecond(0);
    date_time.setHour(0);
    date_time.setMinute(0);
    std::chrono::milliseconds time_value = std::chrono::milliseconds
            (date_time.stamp() * 1000l);
    auto cond_data = bsoncxx::builder::stream::document{}
            << "end" <<
            bsoncxx::builder::stream::open_document
            << "$gt" << bsoncxx::types::b_date(time_value)
            << bsoncxx::builder::stream::close_document
            << "active_time" <<
            bsoncxx::builder::stream::open_document
            << "$lte" << bsoncxx::types::b_date(time_value)
            << bsoncxx::builder::stream::close_document
            << bsoncxx::builder::stream::finalize;
    auto query_results = life_cycle_collection.find(cond_data.view());
    for (auto &column: query_results) {
        speed_code_config_map.insert(column["code"].get_string().value.to_string());
    }
    return speed_code_config_map;
}
unordered_map<string, speed_code_config> init_spead_code_config_map(const string &trade_date) {
    ///初始化差价计算器
    ENTER_FUNCTION_INFO;
    auto spread_activated_code_set = get_spread_activated_code_set(trade_date);
    unordered_map<string, speed_code_config> speed_code_config_map;
    auto conn = global_content::GetInstance().GetMongoCommonDbConn();
    auto collection = conn->database("share_db")
            .collection("spreader_contract_info");
    auto life_cycle_collection = conn->database("share_db")
            .collection("spreader_contract_lifecycle");
    auto date_time = ec::Date(trade_date, "%Y-%m-%d");
    date_time.setSecond(0);
    date_time.setHour(0);
    date_time.setMinute(0);
    std::chrono::milliseconds time_value = std::chrono::milliseconds
            (date_time.stamp() * 1000l);
    auto cond_data = bsoncxx::builder::stream::document{}
            << "expire_date" <<
            bsoncxx::builder::stream::open_document
            << "$gte" << bsoncxx::types::b_date(time_value)
            << bsoncxx::builder::stream::close_document
            << "open_date" <<
            bsoncxx::builder::stream::open_document
            << "$lte" << bsoncxx::types::b_date(time_value)
            << bsoncxx::builder::stream::close_document
            << bsoncxx::builder::stream::finalize;
    auto query_results = collection.find(cond_data.view());
    for (auto &column: query_results) {
        speed_code_config config;
        config.cn_name = column["name"].get_string().value.to_string();
        config.symbol = column["symbol"].get_string().value.to_string();
        if(config.symbol != "spd_rb" && config.symbol != "spd_m"
        && config.symbol != "spd_IF" && config.symbol != "spd_RM")
            continue;
        config.speed_code = column["code"].get_string().value.to_string();
        if(spread_activated_code_set.count(config.speed_code) == 0) continue;
        config.m_priceCalculator.set_calc_type(calc_type_a_mul_b);
        config.exchange = column["exchange_id"].get_string().value.to_string();
        auto day_trading_time = column["day_trading_time"];
        if (day_trading_time.type() != bsoncxx::type::k_array) {
            SPDLOG_ERROR("init day_trading_time error ,get data type error :{} ,not k_array", day_trading_time.type());
            continue;
        }
        auto day_trading_time_array = day_trading_time.get_array();
        for(auto &trading_session: day_trading_time_array.value){
            if (trading_session.type() != bsoncxx::type::k_array) {
                SPDLOG_ERROR("init trading_session error ,get data type error :{} ,not k_array",
                             trading_session.type());
                continue;
            }
           auto  start = trading_session.get_array().value[0];
           auto end = trading_session.get_array().value[1];
            config.m_trade_time.set_time_range(start.get_string().value.to_string(),
                                               end.get_string().value.to_string());
        }
        auto night_trading_time = column["night_trading_time"];
        if (night_trading_time.type() != bsoncxx::type::k_array) {
            SPDLOG_ERROR("init night_trading_time error ,get data type error :{} ,not k_array",
                         night_trading_time.type());
            continue;
        }
        auto night_trading_time_array = night_trading_time.get_array().value;
        if(!night_trading_time_array.empty()) {
            if (night_trading_time_array[0].type() != bsoncxx::type::k_array) {
                SPDLOG_ERROR("init night_trading_time_array error ,get data type error :{} ,not k_array",
                             night_trading_time_array[0].type());
                continue;
            }
            auto start = night_trading_time_array[0].get_array().value[0];
            auto end = night_trading_time_array[0].get_array().value[1];
            config.m_trade_time.set_time_range(start.get_string().value.to_string(),
                                               end.get_string().value.to_string());
        }
        auto leg_list = column["leg_list"];
        if (leg_list.type() != bsoncxx::type::k_array) {
            SPDLOG_ERROR("init leg_list error ,get data type error :{} ,not k_array", leg_list.type());
            continue;
        }
        auto ratio_list = column["ratio_list"];
        if (ratio_list.type() != bsoncxx::type::k_array) {
            SPDLOG_ERROR("init ratio_list error ,get data type error :{} ,not k_array", ratio_list.type());
            continue;
        }
        auto leg_list_array = leg_list.get_array().value;
        auto ratio_list_array = ratio_list.get_array().value;
        config.first_leg_code = leg_list_array[0].get_string().value.to_string();
        config.first_redio = ratio_list_array[0].get_int32();
        config.second_leg_code = leg_list_array[1].get_string().value.to_string();
        config.second_redio =  ratio_list_array[1].get_int32();
        config.VolumeMultiple = static_cast<int>(column["volume_multiple"].get_double());
        config.PriceTick =  local_string::Round(column["price_tick"].get_double(),3);
        config.VolumeRatio = 1;
        config.HangRatio = 1;
        auto first_minute_set =
                InstrumentTradeConfig::get_dur_trade_minute_str(config.first_leg_code);
        auto second_minute_set =
                InstrumentTradeConfig::get_dur_trade_minute_str(config.second_leg_code);
        for (auto &element: first_minute_set) {
            if (second_minute_set.find(element) != second_minute_set.end()) {
                config.trade_minute_set.insert(element);
            }
        }
        speed_code_config_map[config.speed_code] = config;

    }
    for (auto &speed_detail: speed_code_config_map) {
        speed_detail.second.updatePriceFactor();
        SPDLOG_INFO("get first first_leg_code is:{}", speed_detail.second.first_leg_code);
        SPDLOG_INFO("get first speed_code is:{}", speed_detail.second.second_leg_code);
        SPDLOG_INFO("get main_code code is:{}", speed_detail.second.main_code);
        SPDLOG_INFO("get first_redio code is:{}", speed_detail.second.first_redio);
        SPDLOG_INFO("get second_redio code is:{}", speed_detail.second.second_redio);
        SPDLOG_INFO("get VolumeMultiple code is:{}", speed_detail.second.VolumeMultiple);
    }
    EXIT_FUNCTION_INFO;
    return speed_code_config_map;
}