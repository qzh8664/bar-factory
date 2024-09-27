//
// Created by admin、 on 2023/2/13.
//

#ifndef SIM_TRADER_SERVER_T_TRADE_H
#define SIM_TRADER_SERVER_T_TRADE_H
#include "mysql++/mysql++.h"
#include "common_header.h"
#include <mysql++/ssqls.h>


sql_create_13(t_trade,
              1, 13, // The meaning of these values is covered in the user manual
              mysqlpp::sql_char, account_id,
              mysqlpp::sql_char, trade_id,
              mysqlpp::sql_char, order_id,
              mysqlpp::sql_char, code,
              mysqlpp::sql_char, trade_date,
              mysqlpp::sql_char, trade_time,
              mysqlpp::sql_char, direction,
              mysqlpp::sql_char, offset_flag,
              mysqlpp::sql_float, Price,
              mysqlpp::sql_int, volume,
              mysqlpp::sql_double, commission,
              mysqlpp::sql_double, close_profit,
              mysqlpp::sql_double, close_all_profit);
#endif //SIM_TRADER_SERVER_T_TRADE_H
