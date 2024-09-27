//
// Created by admin、 on 2023/2/14.
//

#ifndef SIM_TRADER_SERVER_T_SETTLE_PRICE_H
#define SIM_TRADER_SERVER_T_SETTLE_PRICE_H

#include "mysql++/mysql++.h"
#include <mysql++/ssqls.h>

sql_create_10(t_settle_price,
              1, 10, // The meaning of these values is covered in the user manual
              mysqlpp::sql_char, trade_date,
              mysqlpp::sql_char, code,
              mysqlpp::sql_double, settle_price,
              mysqlpp::sql_double, highest_price,
              mysqlpp::sql_double, lowest_price,
              mysqlpp::sql_double, turnover,
              mysqlpp::sql_double, open_price,
              mysqlpp::sql_double, close_price,
              mysqlpp::sql_double, open_interest,
              mysqlpp::sql_double, volume);
#endif //SIM_TRADER_SERVER_T_SETTLE_PRICE_H
