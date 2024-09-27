//
// Created by admin、 on 2023/3/21.
//

#ifndef SIM_TRADER_SERVER_T_CODE_VOLUME_THRESHOLD_H
#define SIM_TRADER_SERVER_T_CODE_VOLUME_THRESHOLD_H

#include "mysql++/mysql++.h"
#include <mysql++/ssqls.h>

sql_create_2(t_code_volume_threshold,
             1, 2, // The meaning of these values is covered in the user manual
             mysqlpp::sql_char, code,
             mysqlpp::sql_int, threshold);
#endif //SIM_TRADER_SERVER_T_CODE_VOLUME_THRESHOLD_H
