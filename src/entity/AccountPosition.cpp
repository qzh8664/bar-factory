//
// Created by admin、 on 2023/2/9.
//

#include <common/trade_context.h>
#include <trade/FeeCalc.h>
#include <memory_data/Investor_cache.h>
#include <utils/InstrumentTradeConfig.h>
#include "local_string.h"
#include "sql_entity/t_position.h"

AccountPosition::AccountPosition(t_position &info) {
    account_id = info.account_id;
    code = info.code;
    direction = info.direction;
    volume = info.volume;
    position_profit = info.position_profit;
    variable_profit = info.variable_profit;
    freeze_volume = info.freeze_volume;
    margin_occupancy = info.margin_occupancy;
    avg_price = info.avg_price;
}

void AccountPosition::dump_float_profit_to_db(unordered_map<string, std::shared_ptr<AccountPosition>> position_map) {
    list<t_position> position_list;
    {
        for (auto &[key, pos]:position_map) {
            if (pos->volume == 0) continue;
            position_list.emplace_back(pos->account_id,
                                       pos->code,
                                       pos->direction,
                                       pos->volume,
                                       pos->freeze_volume,
                                       pos->margin_occupancy,
                                       pos->position_profit,
                                       pos->variable_profit,
                                       pos->avg_price);
        }
    }
    try {
        auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
        if (mysql_pool == nullptr) {
            SPDLOG_ERROR("get mysql_pool is nullptr");
            return;
        }
        mysqlpp::ScopedConnection cp(*mysql_pool, true);

        mysqlpp::Query query(cp->query());
        query.replace(position_list.begin(), position_list.end());
        query.execute();
    }
    catch (const mysqlpp::BadQuery &er) {
        SPDLOG_ERROR("insert error: {}", er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("mysqlpp::Exception Error: {}", er.what());
    }
    catch (const std::exception &er) {
        SPDLOG_ERROR("  std::exception Error: {}", er.what());
    }
    EXIT_FUNCTION_INFO;
}

void AccountPosition::replace_dump_to_db() {
    ENTER_FUNCTION_INFO;
    modify_flag = true;
/*    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(AccountPosition::replace, *this);*/
    EXIT_FUNCTION_INFO;
}

void AccountPosition::get_append_modify_detail_list(list<AccountPositionDetail> &detail_list) {
    auto pos = m_position_detail_list.begin();
    while (pos != m_position_detail_list.end()) {
        if (pos->modify_flag == true) {
            detail_list.push_back(*pos);
            pos->modify_flag = false;
        }
        if (pos->status == AccountPositionDetail::CLOSE) {
            m_position_detail_list.erase(pos++);
        }
        pos++;
    }
}

void AccountPosition::replace(const AccountPosition &info) {
    ENTER_FUNCTION_INFO;
    try {
        t_position row(info.account_id,
                       info.code,
                       info.direction,
                       info.volume,
                       info.freeze_volume,
                       info.margin_occupancy,
                       info.position_profit,
                       info.variable_profit,
                       info.avg_price);
        auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
        if (mysql_pool == nullptr) {
            SPDLOG_ERROR("get mysql_pool is nullptr");
            return;
        }
        mysqlpp::ScopedConnection cp(*mysql_pool, true);

        mysqlpp::Query query(cp->query());
        query.replace(row);
        query.execute();
    }
    catch (const mysqlpp::BadQuery &er) {
        SPDLOG_ERROR("insert error: {}", er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("mysqlpp::Exception Error: {}", er.what());
    }
    catch (const std::exception &er) {
        SPDLOG_ERROR("  std::exception Error: {}", er.what());
    }
    EXIT_FUNCTION_INFO;
}

std::tuple<double, double> AccountPosition::closePosition(int close_volume, float price) {
    ENTER_FUNCTION;
    auto cur_trade_date = trade_context::GetInstance().get_trade_day();
    ///逐比平仓盈亏
    double close_profit = 0;
    ///平仓盈亏
    double cur_close_profit = 0;
    float PositionDirect = direction == TRADE_D_SELL ? -1 : 1;
    volume -= close_volume;
    margin_occupancy = FeeCalc::CalcMarginOccupancy(code, volume);
    ///根据详情平仓,计算平仓盈亏(逐比)
    auto code_detail = trade_context::GetInstance().get_code_detail(code);
    auto pos = m_position_detail_list.begin();
    while (pos != m_position_detail_list.end() && close_volume > 0) {
        if(pos->status == AccountPositionDetail::CLOSE){
            pos++;
            continue;
        }
        auto detail_close_profit = 0;
        auto per_close_volume = close_volume > (pos->volume - pos->close_volume)
                                ? (pos->volume - pos->close_volume) : close_volume;
        detail_close_profit += (price - pos->position_price) * per_close_volume *
                               code_detail.VolumeMultiple * PositionDirect;
        if (cur_trade_date == pos->trade_date) {
            cur_close_profit += (price - pos->position_price) * per_close_volume *
                                code_detail.VolumeMultiple * PositionDirect;
        } else {
            cur_close_profit += (price - code_detail.LastSettlePrice) * per_close_volume *
                                code_detail.VolumeMultiple * PositionDirect;
        }
        close_profit += detail_close_profit;
        pos->close_volume += per_close_volume;
        close_volume -= per_close_volume;
        if (pos->close_volume >= pos->volume) {
            pos->status = AccountPositionDetail::CLOSE;
            pos->close_profit += detail_close_profit;
            pos->replace_dump_to_db();
//            m_position_detail_list.erase(pos++);
            pos++;
            continue;
        } else {
            pos->close_profit += detail_close_profit;
            pos->replace_dump_to_db();
            pos++;
        }
    }
    EXIT_FUNCTION;
    return std::make_tuple(cur_close_profit, close_profit);
}

double AccountPosition::CalcAvgPrice() {
    double all_price = 0;
    int all_volume = 0;
    for (auto &detail:m_position_detail_list) {
        all_price += (detail.volume - detail.close_volume) * detail.position_price;
        all_volume += detail.volume - detail.close_volume;
    }
    if (all_volume == 0) {
        avg_price = 0;
    } else {
        avg_price = local_string::Round((all_price / all_volume), 1);
    }
    return avg_price;
}

void AccountPosition::OpenPosition(const TradeInfo &trade_detail) {
    ENTER_FUNCTION;
    AccountPositionDetail position_detail;
    position_detail.account_id = trade_detail.account_id;
    position_detail.trade_id = trade_detail.trade_id;
    position_detail.position_price = trade_detail.Price;
    position_detail.trade_date = trade_detail.trade_date;
    position_detail.time = trade_detail.trade_time;
    position_detail.code = trade_detail.code;
    position_detail.direction = trade_detail.Direction;
    position_detail.volume = trade_detail.Volume;
    position_detail.close_volume = 0;
    position_detail.close_profit = 0;
    position_detail.status = AccountPositionDetail::ACTIVE;
    position_detail.insert_dump_to_db();
    volume += trade_detail.Volume;
    margin_occupancy = FeeCalc::CalcMarginOccupancy(code, volume);
    m_position_detail_list.emplace_back(position_detail);
    EXIT_FUNCTION;
}

int AccountPosition::get_effect_position() const {
    return volume - freeze_volume;
}

bool AccountPosition::CalcFloatProfit() {
    ENTER_FUNCTION;
    double position_calc_price = 0;
    if (!trade_context::GetInstance().is_trade_time(code)) {
        SPDLOG_INFO("code:{} is not trade_time", code);
        return false;
    }
    auto tick_price = trade_context::GetInstance().get_tick_price(code, direction);
    if (tick_price == 0.0) {
        SPDLOG_INFO("get tick_price is zero for code:{} direction:{}", code, direction);
        return false;
    }
    position_profit = 0;
    variable_profit = 0;
    auto VolumeMultiple = trade_context::GetInstance().get_code_detail(code).VolumeMultiple;
    int PositionDirect = direction == TRADE_D_SELL ? -1 : 1;
    for (auto &position_detail : m_position_detail_list) {
        if (position_detail.status == AccountPositionDetail::CLOSE)
            continue;
        if (!trade_context::GetInstance().is_trade_day(position_detail.trade_date)) {
            position_calc_price = trade_context::GetInstance().get_code_detail(code).LastSettlePrice;
        } else {
            position_calc_price = position_detail.position_price;
        }
        position_profit += local_string::Round((tick_price - position_calc_price) *
                                               (position_detail.volume - position_detail.close_volume)
                                               * VolumeMultiple *
                                               PositionDirect, 0);
        variable_profit += local_string::Round((tick_price - position_detail.position_price) *
                                               (position_detail.volume - position_detail.close_volume)
                                               * VolumeMultiple *
                                               PositionDirect, 0);
    }
    SPDLOG_TRACE("calc account_id:{} code:{} position_profit:{} variable_profit:{}",account_id, code, position_profit, variable_profit);
    EXIT_FUNCTION;
    return true;
}

nlohmann::json AccountPosition::to_json() {
    nlohmann::json j;
    j["account_id"] = account_id;
    j["code"] = code;
    j["direction"] = direction;
    j["volume"] = volume;
    j["freeze_volume"] = freeze_volume;
    j["margin_occupancy"] = margin_occupancy;
    j["position_profit"] = position_profit;
    j["variable_profit"] = variable_profit;
    j["avg_price"] = avg_price * InstrumentTradeConfig::GetMultiplier(code) * volume;
    nlohmann::json j_detail;
    for (auto &detail:m_position_detail_list) {
        if (detail.status != AccountPositionDetail::CLOSE) {
            j_detail.emplace_back(detail.to_json());
        }
    }
    j["detail"] = j_detail;
    return j;
}

AccountPosition::AccountPosition(const string &id, const string &instrument, const string &dir) {
    account_id = id;
    code = instrument;
    direction = dir;
    volume = 0;
    freeze_volume = 0;
    margin_occupancy = 0;
    avg_price = 0;
    position_profit = 0;
    variable_profit = 0;
}

void AccountPosition::load_detail() {
    ENTER_FUNCTION;
    AccountPositionDetail::load_detail(*this, m_position_detail_list);
    EXIT_FUNCTION;
}

void AccountPosition::load_account_position(const string &AccountID,
                                            unordered_map<string, std::shared_ptr<AccountPosition>> &position_map) {
    ENTER_FUNCTION;
    auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
    if (mysql_pool == nullptr) {
        SPDLOG_ERROR("get mysql_pool is nullptr");
        return;
    }
    mysqlpp::ScopedConnection cp(*mysql_pool, true);
    try {
        auto sql_buf = fmt::format("SELECT \n"
                                   "  account_id,\n"
                                   "  CODE,\n"
                                   "  direction,\n"
                                   "  volume, \n"
                                   "  freeze_volume, \n"
                                   "   margin_occupancy, \n"
                                   "  position_profit, \n"
                                   "  variable_profit, \n"
                                   "  avg_price \n"
                                   "FROM\n"
                                   "  t_position \n"
                                   "WHERE account_id = '{}' and volume != 0", AccountID);
        mysqlpp::Query query(cp->query(sql_buf));
        mysqlpp::StoreQueryResult res = query.store();
        for (size_t i = 0; i < res.num_rows(); ++i) {
            t_position row = res[i];
            auto map_key = Investor_cache::get_position_map_key(row.code.c_str(), row.direction.c_str());
            position_map.insert(std::make_pair(map_key, std::make_shared<AccountPosition>(row)));
            auto it = position_map.find(map_key);
            it->second->load_detail();
        }
    }
    catch (const mysqlpp::BadQuery &er) {
        CTP_ABORT("load account:{} error,errnum:{} msg:{}", AccountID, er.errnum(), er.what());
    }
    catch (const mysqlpp::BadConversion &er) {
        CTP_ABORT("load account:{} error,type_name:{} msg:{}", AccountID, er.type_name, er.what());
    }
    catch (const mysqlpp::Exception &er) {
        CTP_ABORT("load account:{} error, msg:{}", AccountID, er.what());
    }
    EXIT_FUNCTION;
}

void AccountPositionBase::replace_dump_list_to_db(list<AccountPositionBase> &pos_list) {
    ENTER_FUNCTION;
    SPDLOG_INFO("get replace_dump_list_to_db size:{}",pos_list.size());
    if(pos_list.empty())
        return;
    list<t_position> position_list;
    {
        for (auto &pos:pos_list) {
            position_list.emplace_back(pos.account_id,
                                       pos.code,
                                       pos.direction,
                                       pos.volume,
                                       pos.freeze_volume,
                                       pos.margin_occupancy,
                                       pos.position_profit,
                                       pos.variable_profit,
                                       pos.avg_price);
        }
    }
    try {
        auto mysql_pool = trade_context::GetInstance().get_mysql_pool();
        if (mysql_pool == nullptr) {
            SPDLOG_ERROR("get mysql_pool is nullptr");
            return;
        }
        mysqlpp::ScopedConnection cp(*mysql_pool, true);

        mysqlpp::Query query(cp->query());
        query.replace(position_list.begin(), position_list.end());
        query.execute();
    }
    catch (const mysqlpp::BadQuery &er) {
        SPDLOG_ERROR("insert error: {}", er.what());
    }
    catch (const mysqlpp::Exception &er) {
        SPDLOG_ERROR("mysqlpp::Exception Error: {}", er.what());
    }
    catch (const std::exception &er) {
        SPDLOG_ERROR("  std::exception Error: {}", er.what());
    }
    EXIT_FUNCTION_INFO;
}


