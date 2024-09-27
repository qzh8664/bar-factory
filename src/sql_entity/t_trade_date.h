//
// Created by admin、 on 2023/8/16.
//
#include "mysql++/mysql++.h"
#include "common_header.h"
#include <mysql++/ssqls.h>

#ifndef SIM_TRADER_SERVER_TRADE_DATE_H
#define SIM_TRADER_SERVER_TRADE_DATE_H
sql_create_2(t_trade_date,
              1, 2, // The meaning of these values is covered in the user manual
              mysqlpp::sql_char, trade_date,
             mysqlpp::sql_char, trade_date_2);
#endif //SIM_TRADER_SERVER_TRADE_DATE_H
