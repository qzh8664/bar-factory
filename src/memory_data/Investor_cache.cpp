//
// Created by admin、 on 2022/12/19.
//

#include <trade/FeeCalc.h>
#include <trade/trade.h>
#include <dis_user/zmq_adaptor.h>
#include "Investor_cache.h"
#include "serialize_ctp.h"
#include "trade_context.h"
#include "InstrumentTradeConfig.h"

nlohmann::json Investor_cache::QueryTradeInfo() {
    nlohmann::json result;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    for (auto &item:m_trade_list) {
        result.push_back(item.to_json());
    }
    return result;
}

nlohmann::json Investor_cache::QueryOrderInfo() {
    nlohmann::json result;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    for (auto &item:m_traded_order) {
        result.push_back(item.to_json());
    }
    for (auto &item:m_un_trade_order) {
        result.push_back(item.second.to_json());
    }
    return result;
}

nlohmann::json Investor_cache::QueryConditionOrderInfo() {
    nlohmann::json result;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    for (auto &item:m_complete_condition_order) {
        result.push_back(item.to_json());
    }
    for (auto &item:un_complete_condition_order) {
        result.push_back(item.second.to_json());
    }
    return result;
}

nlohmann::json Investor_cache::QueryPosition() {
    nlohmann::json result;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    for (auto &item:m_position_map) {
        if (item.second->volume != 0) {
            result.push_back(item.second->to_json());
        }
    }
    return result;
}

void Investor_cache::load_account_cache(const string &account_id) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    ///账户信息加载
    m_trade_account_info.account_id = account_id;
    m_trade_account_info.load();
    ///加载持仓
    AccountPosition::load_account_position(account_id, m_position_map);
    ///持仓加载
    TradeInfo::load_trade(account_id, m_trade_list);
    ///报价加载
    OrderInfo::load_order(account_id, m_traded_order, m_un_trade_order);
    ///加载条件单
    ConditionOrderInfo::load_order(account_id,
                                   m_complete_condition_order,
                                   un_complete_condition_order);
    EXIT_FUNCTION;
}

void Investor_cache::on_order_with_lock(OrderInfo &order_detail) {
    std::lock_guard<std::mutex> lock(*m_user_lock);
    on_order(order_detail);
}

void Investor_cache::on_condition_order_with_lock(ConditionOrderInfo &order_detail) {
    std::lock_guard<std::mutex> lock(*m_user_lock);
    on_condition_order(order_detail);
}

void Investor_cache::set_condition_order(ConditionOrderInfo &condition_order_detail) {
    std::lock_guard<std::mutex> lock(*m_user_lock);
    un_complete_condition_order[condition_order_detail.condition_order_id] = condition_order_detail;
}

ConditionOrderInfo Investor_cache::get_condition_order(const string &condition_order_id) {
    std::lock_guard<std::mutex> lock(*m_user_lock);
    auto it = un_complete_condition_order.find(condition_order_id);
    if (it == un_complete_condition_order.end()) {
        ConditionOrderInfo info;
        info.condition_order_id = "";
        return info;
    } else {
        return it->second;
    }
}

OrderInfo Investor_cache::get_order(const string &order_id) {
    std::lock_guard<std::mutex> lock(*m_user_lock);
    auto it = m_un_trade_order.find(order_id);
    if (it == m_un_trade_order.end()) {
        CTP_ABORT("未找到报价");
    }
    return it->second;
}

void Investor_cache::update_condition_order_info(ConditionOrderInfo &condition_order_detail) {
    ENTER_FUNCTION;
    auto it = un_complete_condition_order.find(condition_order_detail.condition_order_id);
    if (it != un_complete_condition_order.end()) {
        auto &user_order = it->second;
        user_order.order_status = condition_order_detail.order_status;
        user_order.last_order_status = condition_order_detail.last_order_status;
        if (!condition_order_detail.open_trade_id.empty()) {
            user_order.open_trade_id = condition_order_detail.open_trade_id;
        }
        if (!condition_order_detail.open_trade_time.empty()) {
            user_order.open_trade_time = condition_order_detail.open_trade_time;
        }
        if (condition_order_detail.open_trade_price > 1) {
            user_order.open_trade_price = condition_order_detail.open_trade_price;
        }
        SPDLOG_INFO("get open_trade_id:{} open_trade_time:{} open_trade_price:{}",
                    user_order.open_trade_id, user_order.open_trade_time, user_order.open_trade_price);
        user_order.update_dump_to_db();
    }
    EXIT_FUNCTION;
}

void Investor_cache::on_freeze_pos(ConditionOrderInfo &condition_order_detail) {
    ENTER_FUNCTION;
    ///处理止盈止损持仓冻结逻辑
    auto map_key = get_position_map_key(condition_order_detail.code.c_str(),
                                        condition_order_detail.direction.c_str());
    auto it = m_position_map.find(map_key);
    if (it == m_position_map.end()) {
        return;
    }
    it->second->freeze(condition_order_detail.volume);
    it->second->replace_dump_to_db();

    EXIT_FUNCTION;
}

void Investor_cache::on_condition_order(ConditionOrderInfo &condition_order_detail) {
    ENTER_FUNCTION;
    ///处理开仓保证金冻结逻辑
    if (condition_order_detail.last_order_status == ConditionOrderInfo::OPEN_IN_QUEEN
        && condition_order_detail.order_status == ConditionOrderInfo::OPEN_TRADE) {
        SPDLOG_INFO("call return_frozen_margin_occupancy");
        condition_order_detail.frozen_margin_occupancy =
                FeeCalc::CalcMarginOccupancy(condition_order_detail.code, condition_order_detail.volume);
        m_trade_account_info.return_frozen_margin_occupancy(condition_order_detail.frozen_margin_occupancy);
    } else if (condition_order_detail.last_order_status == ConditionOrderInfo::OPEN_IN_QUEEN
               && condition_order_detail.order_status == ConditionOrderInfo::OPEN_IN_QUEEN) {
        condition_order_detail.frozen_margin_occupancy =
                FeeCalc::CalcMarginOccupancy(condition_order_detail.code, condition_order_detail.volume);
        m_trade_account_info.add_frozen_margin_occupancy(condition_order_detail.frozen_margin_occupancy);
    }
    ///处理止盈止损持仓冻结逻辑
    if (condition_order_detail.order_status == ConditionOrderInfo::STOP_TRADE ||
        condition_order_detail.order_status == ConditionOrderInfo::TAKE_PROFIT_TRADE ||
        condition_order_detail.order_status == ConditionOrderInfo::CANCEL
        || condition_order_detail.order_status == ConditionOrderInfo::SYSTEM_CANCEL) {
        auto map_key = get_position_map_key(condition_order_detail.code.c_str(),
                                            condition_order_detail.direction.c_str());
        auto it = m_position_map.find(map_key);
        if (it == m_position_map.end()) {
            return;
        }
        it->second->unfreeze(condition_order_detail.volume);
        it->second->replace_dump_to_db();
    } else if (condition_order_detail.order_status == ConditionOrderInfo::STOP_QUEEN
               || condition_order_detail.order_status == ConditionOrderInfo::TAKE_PROFIT_QUEEN
               || condition_order_detail.order_status == ConditionOrderInfo::STOP_AND_TAKE_PROFIT_QUEEN) {
        auto map_key = get_position_map_key(condition_order_detail.code.c_str(),
                                            condition_order_detail.direction.c_str());
        auto it = m_position_map.find(map_key);
        if (it == m_position_map.end()) {
            return;
        }
        it->second->freeze(condition_order_detail.volume);
        it->second->replace_dump_to_db();
    }
    condition_order_detail.update_dump_to_db();
    ///处理订单状态更新逻辑
    if (condition_order_detail.order_status == ConditionOrderInfo::STOP_TRADE ||
        condition_order_detail.order_status == ConditionOrderInfo::TAKE_PROFIT_TRADE ||
        condition_order_detail.order_status == ConditionOrderInfo::CANCEL
        || condition_order_detail.order_status == ConditionOrderInfo::SYSTEM_CANCEL) {
        m_complete_condition_order.emplace_back(condition_order_detail);
        un_complete_condition_order.erase(condition_order_detail.condition_order_id);
    } else {
        un_complete_condition_order[condition_order_detail.condition_order_id] = condition_order_detail;
    }
    MudServer::GetInstance().publish(condition_order_detail.account_id, "condition_order_info",
                                     condition_order_detail.to_json());
    EXIT_FUNCTION;
}

void Investor_cache::return_frozen_margin_occupancy(const OrderInfo &order_info) {
    if (order_info.offset_flag != TRADE_OF_OPEN) return;
    auto frozen_margin_occupancy = FeeCalc::CalcMarginOccupancy(order_info.code, order_info.volume);
    m_trade_account_info.return_frozen_margin_occupancy(frozen_margin_occupancy);
}

void Investor_cache::return_frozen_margin_occupancy(const ConditionOrderInfo &order_info) {
    auto frozen_margin_occupancy = FeeCalc::CalcMarginOccupancy(order_info.code, order_info.volume);
    m_trade_account_info.return_frozen_margin_occupancy(frozen_margin_occupancy);
}

void Investor_cache::on_order(OrderInfo order_detail) {
    ENTER_FUNCTION;
    if (order_detail.order_status == OrderInfo::AllTraded ||
        order_detail.order_status == OrderInfo::Cancel
        || order_detail.order_status == OrderInfo::SystemCancel) {
        if (order_detail.offset_flag == TRADE_OF_CLOSE
            && order_detail.last_order_status == OrderInfo::InQueen) {
            auto map_key = get_position_map_key(order_detail.code.c_str(),
                                                order_detail.direction == TRADE_D_SELL ? TRADE_D_BUY : TRADE_D_SELL);
            auto it = m_position_map.find(map_key);
            if (it == m_position_map.end()) {
                return;
            }
            it->second->unfreeze(order_detail.volume);
            it->second->replace_dump_to_db();
        }
        if (order_detail.last_order_status == OrderInfo::InQueen && order_detail.offset_flag == TRADE_OF_OPEN) {
            auto frozen_margin_occupancy = FeeCalc::CalcMarginOccupancy(order_detail.code, order_detail.volume);
            SPDLOG_INFO("call return_frozen_margin_occupancy order_ver:{}", order_detail.order_ver);
            m_trade_account_info.return_frozen_margin_occupancy(frozen_margin_occupancy);
        }
        order_detail.frozen_margin_occupancy = 0;
        m_un_trade_order.erase(order_detail.order_id);
        m_traded_order.emplace_back(order_detail);
    } else if (order_detail.order_status == OrderInfo::InQueen) {
        ///修改的不重新扣保证金
        if (order_detail.order_ver != 0) {
//            order_detail.update_dump_to_db();
            m_temp_traded_order[order_detail.order_id] = order_detail;
            return;
        }
        if (order_detail.offset_flag == TRADE_OF_CLOSE) {
            auto map_key = get_position_map_key(order_detail.code.c_str(),
                                                order_detail.direction == TRADE_D_SELL ? TRADE_D_BUY : TRADE_D_SELL);
            auto it = m_position_map.find(map_key);
            if (it == m_position_map.end()) {
                return;
            }
            it->second->freeze(order_detail.volume);
            it->second->replace_dump_to_db();
        }
        ///加入队列中时,冻结保证金
        if (order_detail.offset_flag == TRADE_OF_OPEN) {
            order_detail.frozen_margin_occupancy =
                    FeeCalc::CalcMarginOccupancy(order_detail.code, order_detail.volume);
            m_trade_account_info.add_frozen_margin_occupancy(order_detail.frozen_margin_occupancy);
        }
        m_un_trade_order.insert(std::make_pair(order_detail.order_id, order_detail));

    } else {
        SPDLOG_ERROR("err order status");
    }
//    order_detail.update_dump_to_db();
    m_temp_traded_order[order_detail.order_id] = order_detail;
    MudServer::GetInstance().publish(order_detail.account_id, "order_info", order_detail.to_json());
    EXIT_FUNCTION;
}

void Investor_cache::on_trade_open(TradeInfo &trade_detail) {
    ENTER_FUNCTION;
    auto map_key = get_position_map_key(trade_detail.code.c_str(),
                                        trade_detail.Direction.c_str());
    auto it = m_position_map.find(map_key);
    if (it == m_position_map.end()) {
        m_position_map.insert(std::make_pair(map_key,
                                             std::make_shared<AccountPosition>(trade_detail.account_id,
                                                                               trade_detail.code,
                                                                               trade_detail.Direction)));
        it = m_position_map.find(map_key);
    }
    it->second->OpenPosition(trade_detail);
    auto calc_margin_occupancy = FeeCalc::CalcMarginOccupancy(trade_detail.code, trade_detail.Volume);
    m_trade_account_info.add_margin_occupancy(calc_margin_occupancy);
    trade_detail.close_profit = 0;
    trade_detail.close_all_profit = 0;
    m_trade_account_info.minus_commission(trade_detail.commission);
    it->second->CalcAvgPrice();
    it->second->replace_dump_to_db();
/*    MudServer::GetInstance().publish(trade_detail.account_id, "position_info",
                                     it->second->to_json());*/
    EXIT_FUNCTION;
}

void Investor_cache::on_trade_close(TradeInfo &trade_detail) {
    ENTER_FUNCTION;

    auto map_key = get_position_map_key(trade_detail.code.c_str(),
                                        trade_detail.Direction == TRADE_D_BUY ? TRADE_D_SELL : TRADE_D_BUY);
    auto it = m_position_map.find(map_key);
    if (it == m_position_map.end()) {
        CTP_ABORT("未找到平仓仓位");
    }
    ///close
    auto profit = it->second->closePosition(trade_detail.Volume, trade_detail.Price);
    trade_detail.close_profit = std::get<0>(profit);
    trade_detail.close_all_profit = std::get<1>(profit);
    SPDLOG_INFO("get close_profit:{},close_all_profit:{}",
                trade_detail.close_profit, trade_detail.close_all_profit);
    m_trade_account_info.add_close_profit(trade_detail.close_profit);
    m_trade_account_info.minus_commission(trade_detail.commission);
    auto calc_margin_occupancy = FeeCalc::CalcMarginOccupancy(trade_detail.code, trade_detail.Volume);
    m_trade_account_info.return_margin_occupancy(calc_margin_occupancy);
    it->second->CalcAvgPrice();
    it->second->replace_dump_to_db();
/*    MudServer::GetInstance().publish(trade_detail.account_id, "position_info",
                                     it->second->to_json());*/
    EXIT_FUNCTION;
}

void Investor_cache::on_trade(TradeInfo &trade_detail) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    m_trade_list.push_back(trade_detail);
    SPDLOG_INFO("on_trade begin for trade_id:{} close_profit_all:{} commission_all:{}",
                trade_detail.trade_id, m_trade_account_info.close_profit,
                m_trade_account_info.commission);
    auto offset_flag = trade_detail.offset_flag;
    if (offset_flag == TRADE_OF_OPEN) {
        on_trade_open(trade_detail);
    } else {
        on_trade_close(trade_detail);
    }
    m_trade_account_info.replace_dump_to_db();
    SPDLOG_INFO("on_trade end for trade_id:{} close_profit_all:{} commission_all:{}",
                trade_detail.trade_id, m_trade_account_info.close_profit,
                m_trade_account_info.commission);
    /*MudServer::GetInstance().publish(trade_detail.account_id, "trade_info", trade_detail.to_json());
    MudServer::GetInstance().publish(trade_detail.account_id, "account_info", m_trade_account_info.to_json());*/
    m_temp_trade_list.push_back(trade_detail);
    EXIT_FUNCTION;
}


/*void Investor_cache::on_tick(CThostFtdcDepthMarketDataField *pDepthMarketData) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    for (auto &direct:list<string>({TRADE_D_SELL, TRADE_D_BUY})) {
        auto map_key = get_position_map_key(pDepthMarketData->InstrumentID, direct.c_str());
        auto it = m_position_map.find(map_key);
        if (it == m_position_map.end()) {
            return;
        }
        try {
            auto cal_price = direct == TRADE_D_SELL ?
                             pDepthMarketData->BidPrice1 : pDepthMarketData->AskPrice1;
//            it->second->CalcFloatProfit(cal_price);
        }
        catch (ctp_app::CtpError &e) {
            SPDLOG_ERROR("catch CtpError err msg:{}", e.what());
        }
        catch (...) {
            SPDLOG_ERROR("catch UnKnow err msg");
        }
    }
    EXIT_FUNCTION;
}*/

bool Investor_cache::check_close_volume(OrderInfo &order_detail) {
    ENTER_FUNCTION;
    if (order_detail.offset_flag == TRADE_OF_OPEN)
        return true;
    auto map_key = get_position_map_key(order_detail.code.c_str(),
                                        order_detail.direction.c_str());
    auto it = m_position_map.find(map_key);
    if (it == m_position_map.end()) {
        return false;
    }
    EXIT_FUNCTION;
    return order_detail.volume < it->second->volume - it->second->freeze_volume;
}


int Investor_cache::get_effect_position(const string &code, const string &direct) const {
    auto map_key = get_position_map_key(code.c_str(), direct.c_str());
    auto it = m_position_map.find(map_key);
    if (it == m_position_map.end()) {
        return 0;
    }
    return it->second->get_effect_position();
}

void Investor_cache::cancel_all_order() {
    ENTER_FUNCTION_INFO;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    auto cur_time = ec::Date();
    ///交易时间结束撤销订单
    for (auto &order:m_un_trade_order) {
        SPDLOG_INFO("cancel order:{}", order.second.order_id);
        if (InstrumentTradeConfig::iSTradeTime(order.second.code, cur_time)) {
            continue;
        }
        order.second.last_order_status = OrderInfo::InQueen;
        order.second.order_status = OrderInfo::SystemCancel;
        on_order(order.second);
//        order.second.update_dump_to_db();
        m_temp_traded_order[order.second.order_id] = order.second;
    }
    m_un_trade_order.clear();
    ///交易时间结束撤销止盈止损单
    for (auto &order:un_complete_condition_order) {
        SPDLOG_INFO("cancel order:{}", order.second.condition_order_id);
        if (InstrumentTradeConfig::iSTradeTime(order.second.code, cur_time)) {
            continue;
        }
        order.second.last_order_status = order.second.order_status;
        order.second.order_status = ConditionOrderInfo::SYSTEM_CANCEL;
        on_condition_order(order.second);
        order.second.update_dump_to_db();
    }
    un_complete_condition_order.clear();
    m_trade_account_info.replace_dump_to_db();
    MudServer::GetInstance().publish(m_trade_account_info.account_id, "account_info",
                                     m_trade_account_info.to_json());
    EXIT_FUNCTION_INFO;
}

void Investor_cache::calc_modify_order(OrderInfo &old_order_detail, int new_volume) {
    if (old_order_detail.volume == new_volume) {
        return;
    }
    int new_add_volume = new_volume - old_order_detail.volume;
    if (old_order_detail.offset_flag == TRADE_OF_OPEN) {
        auto frozen_margin_occupancy =
                FeeCalc::CalcMarginOccupancy(old_order_detail.code, abs(new_add_volume));
        if (new_add_volume > 0) {
            old_order_detail.frozen_margin_occupancy += frozen_margin_occupancy;
            m_trade_account_info.add_frozen_margin_occupancy(frozen_margin_occupancy);
        } else {
            old_order_detail.frozen_margin_occupancy -= frozen_margin_occupancy;
            m_trade_account_info.return_frozen_margin_occupancy(frozen_margin_occupancy);
        }
    }
    if (old_order_detail.offset_flag == TRADE_OF_CLOSE) {
        auto map_key = get_position_map_key(old_order_detail.code.c_str(),
                                            old_order_detail.direction == TRADE_D_BUY ? TRADE_D_SELL : TRADE_D_BUY);
        auto pos_it = m_position_map.find(map_key);
        if (pos_it == m_position_map.end()) {
            SPDLOG_ERROR("can't get the pos for code:{} direction:{}", old_order_detail.code,
                         old_order_detail.direction == TRADE_D_BUY ? TRADE_D_SELL : TRADE_D_BUY);
            return;
        }
        if (new_add_volume > 0) {
            pos_it->second->freeze(new_add_volume);
        } else {
            pos_it->second->unfreeze(-new_add_volume);
        }
        pos_it->second->replace_dump_to_db();
    }
}

void Investor_cache::calc_modify_condition_order(ConditionOrderInfo &old_condition_order_detail, int new_volume) {
    if (old_condition_order_detail.volume == new_volume) {
        return;
    }
    int new_add_volume = new_volume - old_condition_order_detail.volume;
    auto frozen_margin_occupancy =
            FeeCalc::CalcMarginOccupancy(old_condition_order_detail.code, abs(new_add_volume));
    if (old_condition_order_detail.last_order_status == ConditionOrderInfo::OPEN_IN_QUEEN
        && old_condition_order_detail.order_status == ConditionOrderInfo::OPEN_IN_QUEEN) {
        if (new_add_volume > 0) {
            old_condition_order_detail.frozen_margin_occupancy += frozen_margin_occupancy;
            m_trade_account_info.add_frozen_margin_occupancy(frozen_margin_occupancy);
        } else {
            old_condition_order_detail.frozen_margin_occupancy -= frozen_margin_occupancy;
            m_trade_account_info.return_frozen_margin_occupancy(frozen_margin_occupancy);
        }
    }
    ///处理止盈止损持仓冻结逻辑
    if (old_condition_order_detail.order_status == ConditionOrderInfo::STOP_QUEEN
        || old_condition_order_detail.order_status == ConditionOrderInfo::TAKE_PROFIT_QUEEN
        || old_condition_order_detail.order_status == ConditionOrderInfo::STOP_AND_TAKE_PROFIT_QUEEN) {
        auto map_key = get_position_map_key(old_condition_order_detail.code.c_str(),
                                            old_condition_order_detail.direction.c_str());
        auto pos_it = m_position_map.find(map_key);
        if (pos_it == m_position_map.end()) {
            return;
        }
        if (new_add_volume > 0) {
            pos_it->second->freeze(new_add_volume);
        } else {
            pos_it->second->unfreeze(-new_add_volume);
        }
        pos_it->second->replace_dump_to_db();
    }
}

OrderInfo Investor_cache::modify_order(OrderInfo &order_detail) {
    std::lock_guard<std::mutex> lock(*m_user_lock);
    auto it = m_un_trade_order.find(order_detail.order_id);
    if (it == m_un_trade_order.end()) {
        CTP_ABORT("报单:{}已被撤销或者已成交", order_detail.order_id);
    }
    auto &user_order = it->second;
    calc_modify_order(user_order, order_detail.volume);
    user_order.order_ver += 1;
    user_order.order_price = order_detail.order_price;
    user_order.volume = order_detail.volume;
    return user_order;
}

void Investor_cache::set_condition_order_status(ConditionOrderInfo &condition_order_detail) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    auto it = un_complete_condition_order.find(condition_order_detail.condition_order_id);
    if (it != un_complete_condition_order.end()) {
        auto &user_order = it->second;
        user_order.order_status = condition_order_detail.order_status;
        user_order.last_order_status = condition_order_detail.last_order_status;
    }
    EXIT_FUNCTION;
}

ConditionOrderInfo Investor_cache::modify_condition_order(ConditionOrderInfo &condition_order_detail) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    auto it = un_complete_condition_order.find(condition_order_detail.condition_order_id);
    if (it != un_complete_condition_order.end()) {
        auto &user_order = it->second;

        if (user_order.condition_type == ConditionOrderInfo::OPEN_STOP
            || user_order.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT
            || user_order.condition_type == ConditionOrderInfo::OPEN_TAKE_PROFIT_AND_STOP) {
            if (user_order.order_status != ConditionOrderInfo::OPEN_IN_QUEEN &&
                (user_order.order_price != condition_order_detail.order_price
                 || user_order.volume != condition_order_detail.volume
                 || user_order.order_type != condition_order_detail.order_type)) {
                CTP_ABORT("条件单:{}已经开仓,不能修改基本报价信息", condition_order_detail.condition_order_id);
            }
        }
        calc_modify_condition_order(user_order, condition_order_detail.volume);
        user_order.order_ver += 1;
/*        user_order.order_type = condition_order_detail.order_type;
        user_order.direction = condition_order_detail.direction;*/
        user_order.order_price = condition_order_detail.order_price;
        user_order.stop_price = condition_order_detail.stop_price;
        user_order.take_profit_price = condition_order_detail.take_profit_price;
        user_order.volume = condition_order_detail.volume;
//        user_order.condition_type = condition_order_detail.condition_type;
        return user_order;
    } else {
        CTP_ABORT("条件单:{}已被撤销或者已成交", condition_order_detail.condition_order_id);
    }
    EXIT_FUNCTION;
    ConditionOrderInfo info;
    info.condition_order_id = "";
    return info;
}

void Investor_cache::cancel_condition_order(const string &order_id) {
    ENTER_FUNCTION;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    auto it = un_complete_condition_order.find(order_id);
    if (it != un_complete_condition_order.end()) {
        auto now_time = ec::Date();
        if (!InstrumentTradeConfig::iSTradeTime(it->second.code, now_time)) {
            CTP_ABORT("合约:{} 当前非交易时段",
                      it->second.code);
        }
        it->second.order_status = ConditionOrderInfo::CANCEL;
        on_condition_order(it->second);
        it->second.update_dump_to_db();
        m_trade_account_info.replace_dump_to_db();
        MudServer::GetInstance().publish(m_trade_account_info.account_id, "account_info",
                                         m_trade_account_info.to_json());
        return;
    } else {
        CTP_ABORT("条件单:{}已被撤销或者已成交", order_id);
    }
    EXIT_FUNCTION;
}

string Investor_cache::cancel_order(const string &order_id) {
    ENTER_FUNCTION;
    string order_ref;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    auto it = m_un_trade_order.find(order_id);
    if (it != m_un_trade_order.end()) {
        auto now_time = ec::Date();
        if (!InstrumentTradeConfig::iSTradeTime(it->second.code, now_time)) {
            CTP_ABORT("合约:{} 当前非交易时段",
                      it->second.code);
        }
        it->second.last_order_status = OrderInfo::InQueen;
        it->second.order_status = OrderInfo::Cancel;
        order_ref = it->second.order_ref;
        on_order(it->second);
        m_trade_account_info.replace_dump_to_db();
        MudServer::GetInstance().publish(m_trade_account_info.account_id, "account_info",
                                         m_trade_account_info.to_json());
        return order_ref;
    } else {
        CTP_ABORT("报价:{}已被撤销或者已成交", order_id);
    }
    EXIT_FUNCTION;
}

void Investor_cache::init_account(const string &account_id, double fund) {
    ENTER_FUNCTION;
    m_trade_account_info.account_id = account_id;
    m_trade_account_info.available_funds = fund;
    m_trade_account_info.static_fund = fund;
    m_trade_account_info.pre_balance = fund;
    m_trade_account_info.insert_dump_to_db();
    EXIT_FUNCTION;
}


void Investor_cache::calc_float_profit_and_dump() {
    ENTER_FUNCTION;
    double cur_float_profit = 0;
    double variable_profit = 0;
    for (auto &pos:m_position_map) {
        try {
            pos.second->CalcFloatProfit();
            cur_float_profit += pos.second->position_profit;
            variable_profit += pos.second->variable_profit;
            pos.second->modify_flag = true;
        }
        catch (ctp_app::CtpError &e) {
            SPDLOG_ERROR("catch CtpError err msg:{}", e.what());
            return;
        }
        catch (...) {
            SPDLOG_ERROR("catch UnKnow err msg");
            return;
        }
    }
    SPDLOG_TRACE("calc account_id:{} cur_float_profit:{} variable_profit:{}",
                 m_trade_account_info.account_id, cur_float_profit, variable_profit);
    m_trade_account_info.set_position_profit(cur_float_profit);
    m_trade_account_info.variable_profit = variable_profit;
/*    m_trade_account_info.replace_dump_to_db();
    auto &db_thread = trade_context::GetInstance().get_db_thread();
    db_thread.commit(AccountPosition::dump_float_profit_to_db, this->m_position_map);*/
    EXIT_FUNCTION;
}

double Investor_cache::get_cur_float_profit() {
    double cur_float_profit = 0;
    std::lock_guard<std::mutex> lock(*m_user_lock);
    for (auto &pos:m_position_map) {
        cur_float_profit += pos.second->position_profit;
    }
    m_trade_account_info.set_position_profit(cur_float_profit);
    return cur_float_profit;
}

void Investor_cache::get_user_modify_detail(list<AccountFundInfo> &account_info_list,
                                            unordered_map<string, OrderInfo> &order_map,
                                            list<TradeInfo> &trade_list,
                                            list<AccountPositionBase> &account_pos_list,
                                            list<AccountPositionDetail> &account_pos_detail_list) {
    std::lock_guard<std::mutex> lock(*m_user_lock);
    calc_float_profit_and_dump();
    account_info_list.push_back(m_trade_account_info);
    for(auto &order:m_temp_traded_order){
        order_map[order.first] = order.second;
    }
    m_temp_traded_order.clear();
    trade_list.splice(trade_list.begin(), m_temp_trade_list);
    get_position_modify_detail(account_pos_list, account_pos_detail_list);

}
void Investor_cache::get_position_modify_detail(list<AccountPositionBase> &account_pos_list,
                                                list<AccountPositionDetail> &account_pos_detail_list) {
    for (auto &[code, value]: m_position_map) {
        if (value->modify_flag == true) {
            account_pos_list.emplace_back(*value);
            value->modify_flag = false;
        }
        value->get_append_modify_detail_list(account_pos_detail_list);
    }
}
