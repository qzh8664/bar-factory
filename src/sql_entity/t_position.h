//
// Created by admin、 on 2023/2/13.
//

#ifndef SIM_TRADER_SERVER_T_POSITION_H
#define SIM_TRADER_SERVER_T_POSITION_H

#include "mysql++/mysql++.h"
#include <mysql++/ssqls.h>

sql_create_9(t_position,
             1, 9, // The meaning of these values is covered in the user manual
             mysqlpp::sql_char, account_id,
             mysqlpp::sql_char, code,
             mysqlpp::sql_char, direction,
             mysqlpp::sql_int, volume,
             mysqlpp::sql_int, freeze_volume,
             mysqlpp::sql_double, margin_occupancy,
             mysqlpp::sql_double, position_profit,
             mysqlpp::sql_double, variable_profit,
             mysqlpp::sql_float, avg_price);
#endif //SIM_TRADER_SERVER_T_POSITION_H
