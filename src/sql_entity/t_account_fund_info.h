//
// Created by admin、 on 2023/2/13.
//

#ifndef SIM_TRADER_SERVER_T_ACCOUNT_FUND_INFO_H
#define SIM_TRADER_SERVER_T_ACCOUNT_FUND_INFO_H

#include "mysql++/mysql++.h"
#include <mysql++/ssqls.h>

sql_create_11(t_account_fund_info,
              1, 11, // The meaning of these values is covered in the user manual
              mysqlpp::sql_char, account_id,
              mysqlpp::sql_double, static_fund,
              mysqlpp::sql_double, pre_balance,
              mysqlpp::sql_double, variable_fund,
              mysqlpp::sql_double, available_funds,
              mysqlpp::sql_double, margin_occupancy,
              mysqlpp::sql_double, frozen_margin_occupancy,
              mysqlpp::sql_double, position_profit,
              mysqlpp::sql_double, variable_profit,
              mysqlpp::sql_double, close_profit,
              mysqlpp::sql_double, commission);
#endif //SIM_TRADER_SERVER_T_ACCOUNT_FUND_INFO_H
