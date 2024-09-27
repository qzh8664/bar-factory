//
// Created by admin、 on 2023/2/13.
//

#ifndef SIM_TRADER_SERVER_T_POSITION_DETAIL_H
#define SIM_TRADER_SERVER_T_POSITION_DETAIL_H

#include "mysql++/mysql++.h"
#include <mysql++/ssqls.h>

sql_create_11(t_position_detail,
              1, 11, // The meaning of these values is covered in the user manual
              mysqlpp::sql_char, account_id,
              mysqlpp::sql_char, trade_id,
              mysqlpp::sql_char, trade_date,
              mysqlpp::sql_char, time,
              mysqlpp::sql_char, code,
              mysqlpp::sql_char, direction,
              mysqlpp::sql_int, volume,
              mysqlpp::sql_float, position_price,
              mysqlpp::sql_int, close_volume,
              mysqlpp::sql_double, close_profit,
              mysqlpp::sql_int, status);

#endif //SIM_TRADER_SERVER_T_POSITION_DETAIL_H
