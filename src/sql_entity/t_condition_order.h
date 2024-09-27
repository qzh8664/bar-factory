//
// Created by admin、 on 2023/3/23.
//

#ifndef SIM_TRADER_SERVER_T_CONDITION_ORDER_H
#define SIM_TRADER_SERVER_T_CONDITION_ORDER_H

#include "mysql++/mysql++.h"
#include <mysql++/ssqls.h>

sql_create_19(t_condition_order,
              1, 19, // The meaning of these values is covered in the user manual
              mysqlpp::sql_char, condition_order_id,
              mysqlpp::sql_char, account_id,
              mysqlpp::sql_char, code,
              mysqlpp::sql_char, trade_date,
              mysqlpp::sql_int, condition_type,
              mysqlpp::sql_float, order_price,
              mysqlpp::sql_char, order_type,
              mysqlpp::sql_float, stop_price,
              mysqlpp::sql_float, open_trade_price,
              mysqlpp::sql_float, close_trade_price,
              mysqlpp::sql_float, take_profit_price,
              mysqlpp::sql_int, order_status,
              mysqlpp::sql_char, direction,
              mysqlpp::sql_int, volume,
              mysqlpp::sql_char, order_time,
              mysqlpp::sql_char, open_trade_id,
              mysqlpp::sql_char, close_trade_id,
              mysqlpp::sql_char, open_trade_time,
              mysqlpp::sql_char, close_trade_time);
#endif //SIM_TRADER_SERVER_T_CONDITION_ORDER_H
