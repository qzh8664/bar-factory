//
// Created by admin、 on 2023/2/13.
//

#ifndef SIM_TRADER_SERVER_T_ORDER_H
#define SIM_TRADER_SERVER_T_ORDER_H

#include "mysql++/mysql++.h"
#include <mysql++/ssqls.h>

sql_create_12(t_order,
              1, 12, // The meaning of these values is covered in the user manual
              mysqlpp::sql_char, order_id,
              mysqlpp::sql_char, account_id,
              mysqlpp::sql_char, code,
              mysqlpp::sql_char, trade_date,
              mysqlpp::sql_float, order_price,
              mysqlpp::sql_float, trade_price,
              mysqlpp::sql_int, order_status,
              mysqlpp::sql_char, offset_flag,
              mysqlpp::sql_char, direction,
              mysqlpp::sql_int, volume,
              mysqlpp::sql_char, order_time,
              mysqlpp::sql_char, trade_time);
#endif //SIM_TRADER_SERVER_T_ORDER_H
