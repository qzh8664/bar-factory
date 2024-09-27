//
// Created by admin、 on 2023/4/28.
//

#ifndef SIM_TRADER_SERVER_T_PRICE_CHG_H
#define SIM_TRADER_SERVER_T_PRICE_CHG_H

#include "mysql++/mysql++.h"
#include <mysql++/ssqls.h>

sql_create_13(t_price_chg,
              1, 13, // The meaning of these values is covered in the user manual
              mysqlpp::sql_char, trade_date,
              mysqlpp::sql_char, code,
              mysqlpp::sql_char, direct,
              mysqlpp::sql_char, up_time,
              mysqlpp::sql_int, bid_price,
              mysqlpp::sql_int, dur_sec,
              mysqlpp::sql_int, chg_times,
              mysqlpp::sql_int, max_av,
              mysqlpp::sql_int, max_bv,
              mysqlpp::sql_double, range,
              mysqlpp::sql_double, delta,
              mysqlpp::sql_int, volume,
              mysqlpp::sql_int, v_delta);
#endif //SIM_TRADER_SERVER_T_ACCOUNT_FUND_INFO_H
