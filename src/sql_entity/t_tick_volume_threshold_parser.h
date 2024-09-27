//
// Created by admin、 on 2023/3/21.
//
#include "mysql++/mysql++.h"
#include <mysql++/ssqls.h>

#ifndef SIM_TRADER_SERVER_T_TICK_VOLUME_THRESHOLD_PARSER_H
#define SIM_TRADER_SERVER_T_TICK_VOLUME_THRESHOLD_PARSER_H
sql_create_13(t_tick_volume_threshold_parser,
              1, 13, // The meaning of these values is covered in the user manual
              mysqlpp::sql_char, code,
              mysqlpp::sql_char, trade_day,
              mysqlpp::sql_char, begin_time,
              mysqlpp::sql_char, end_time,
              mysqlpp::sql_int, dur_sec,
              mysqlpp::sql_char, exchange,
              mysqlpp::sql_decimal, open,
              mysqlpp::sql_decimal, close,
              mysqlpp::sql_decimal, low,
              mysqlpp::sql_decimal, high,
              mysqlpp::sql_int, volume,
              mysqlpp::sql_int, open_interest,
              mysqlpp::sql_double, money);
#endif //SIM_TRADER_SERVER_T_TICK_VOLUME_THRESHOLD_PARSER_H
