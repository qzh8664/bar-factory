import datetime

import pymongo

from batch_settle.mong_client import Mongo
from batch_settle.mysql_client import MysqlClient
import pandas as pd


class BatchSettle:
    def __init__(self, args):
        self.args = args
        self.mysql_client = MysqlClient()
        self.mongo_client = Mongo()
        self.cur_date = None
        # 可用保证金少于这个比例,则强制平仓
        self.available_funds_peer = 0.1
        self.last_trade = None
        self.copy_settle_info()
        self.get_last_and_cur_trade_day()

    def bak_account_info(self):
        sql_buf = 'INSERT INTO t_account_fund_info_his (' \
                  '  trade_date,' \
                  '  account_id,' \
                  '  available_funds, ' \
                  '  close_profit,' \
                  '  commission,' \
                  '  frozen_margin_occupancy, ' \
                  '  margin_occupancy,' \
                  '  position_profit, ' \
                  '  pre_balance, ' \
                  '  static_fund, ' \
                  '  variable_fund, ' \
                  '  variable_profit' \
                  ') ' \
                  '(SELECT' \
                  '  %s,' \
                  '  account_id,' \
                  '  t.pre_balance, ' \
                  '  0, ' \
                  '  0, ' \
                  '  0, ' \
                  '  0, ' \
                  '  0, ' \
                  '  pre_balance, ' \
                  '  pre_balance, ' \
                  '  pre_balance, ' \
                  '  0 ' \
                  'FROM ' \
                  '  t_account_fund_info t ' \
                  'WHERE NOT EXISTS ' \
                  '  (SELECT ' \
                  '    1' \
                  '  FROM ' \
                  '    t_account_fund_info_his d' \
                  '  WHERE d.account_id = t.account_id))'
        self.mysql_client.execute(sql_buf, (self.last_trade,))

        sql_buf = ' REPLACE INTO t_account_fund_info_his (' \
                  '   trade_date, ' \
                  '   account_id, ' \
                  '   available_funds, ' \
                  '   close_profit, ' \
                  '   commission, ' \
                  '   frozen_margin_occupancy, ' \
                  '   margin_occupancy, ' \
                  '   position_profit, ' \
                  '   pre_balance, ' \
                  '   static_fund, ' \
                  '   variable_fund, ' \
                  '   variable_profit ' \
                  ' ) ' \
                  ' (SELECT ' \
                  '   %s, ' \
                  '   account_id, ' \
                  '   available_funds, ' \
                  '   close_profit, ' \
                  '   commission, ' \
                  '   frozen_margin_occupancy, ' \
                  '   margin_occupancy, ' \
                  '   position_profit, ' \
                  '   pre_balance, ' \
                  '   static_fund, ' \
                  '   variable_fund, ' \
                  '   variable_profit ' \
                  ' FROM ' \
                  '   t_account_fund_info t) '
        self.mysql_client.execute(sql_buf, (self.cur_date,))

    def copy_settle_info(self):
        now_date = datetime.datetime.now().strftime("%Y-%m-%d")
        now_date_no_sep = datetime.datetime.now().strftime("%Y%m%d")
        mongo_db = self.mongo_client.get_client()
        collection = mongo_db['share_db']['day_bar']
        results = collection.find({'trade_date': now_date}, {'_id': 0})
        result_list = list(results)
        if len(result_list) == 0:
            return
        df = pd.DataFrame(result_list)
        df['trade_date'] = now_date_no_sep
        df.drop(columns=['exchange', 'std_code', 'symbol', 'pre_settle'], inplace=True)
        df.rename(columns={'close': 'close_price',
                           'high': 'highest_price',
                           'low': 'lowest_price',
                           'open': 'open_price',
                           'settle': 'settle_price',
                           'openint': 'open_interest'}, inplace=True)
        df = df[df['code'].str.len() < 7]
        df.dropna(inplace=True)
        self.mysql_client.execute('delete from t_settle_price where trade_date = %s', (now_date_no_sep,))
        self.mysql_client.insert_data_frame(df, 't_settle_price')

    def get_last_and_cur_trade_day(self):
        sql_buf = " SELECT trade_date FROM (SELECT DISTINCT trade_date " \
                  "FROM t_settle_price t ORDER BY trade_date DESC) AS trade LIMIT 2"
        result = self.mysql_client.query(sql_buf)
        self.cur_date = result[0][0]
        self.last_trade = result[1][0]

    # 保证金少于10%,则强制平仓
    def force_close_for_available_funds(self):
        sql_buf = "SELECT account_id,static_fund*0.1-available_funds " \
                  "FROM t_account_fund_info t WHERE available_funds/static_fund < %s"
        results = self.mysql_client.query(sql_buf, (self.available_funds_peer,))
        for item in results:
            account_id = item[0]
            all_close_fund = 0
            need_close_fund = item[1]
            sql_buf = f" SELECT" \
                      "   pos_d.code, " \
                      "   pos_d.direction," \
                      "   pos_d.volume - pos_d.close_volume AS volume," \
                      "   pos_d.trade_id, " \
                      "   ( " \
                      "     pos_d.volume - pos_d.close_volume " \
                      "   ) * settle.settle_price * code_i.volume_multiple * code_i.margin_ratio_money AS margin" \
                      " FROM" \
                      "   t_position_detail pos_d," \
                      "   t_settle_price settle," \
                      "   t_code_info code_i" \
                      " WHERE pos_d.status = 1" \
                      "   AND pos_d.code = settle.code" \
                      "   AND pos_d.code = code_i.code" \
                      "   AND pos_d.account_id = %s " \
                      " ORDER BY pos_d.trade_id "

            pos_results = self.mysql_client.query(sql_buf, (account_id,))
            for pos_detail in pos_results:
                code = pos_detail[0]
                direction = pos_detail[1]
                close_volume = pos_detail[2]
                trade_id = pos_detail[3]
                margin = pos_detail[4]
                all_close_fund += margin
                pos_detail_update_buf = "UPDATE t_position t SET status= 0,close_volume=volume " \
                                        "WHERE trade_id = %s"
                self.mysql_client.execute(pos_detail_update_buf, (trade_id,))
                pos_update_buf = "UPDATE t_position_detail t SET  volume=volume-%s " \
                                 "WHERE account_id = %s AND CODE = %s AND direction = %s"
                self.mysql_client.execute(pos_update_buf, (close_volume, account_id, code, direction))
                if all_close_fund > need_close_fund:
                    break

    # 过期合约,强制平仓
    def force_close(self):
        """
        过期合约需要平仓,
        由于已经根据结算价 算过当日盈亏,模拟直接以结算价强制平仓,直接删除持仓
        """
        sql_buf = "DELETE                                " \
                  "FROM                                  " \
                  "  t_position                       " \
                  "WHERE EXISTS                          " \
                  "  (SELECT                             " \
                  "    1                                 " \
                  "  FROM                                " \
                  "    t_code_info info                  " \
                  "  WHERE info.code = t_position.code   " \
                  "    AND info.`end_day` <= %s) "
        self.mysql_client.execute(sql_buf, (self.cur_date,))

        sql_buf = "UPDATE                               " \
                  "  t_position_detail pos_detail       " \
                  "SET                                  " \
                  "  pos_detail.status = 0,             " \
                  "  close_volume = volume              " \
                  "WHERE EXISTS                         " \
                  "  (SELECT                            " \
                  "    1                                " \
                  "  FROM                               " \
                  "    t_code_info info                 " \
                  "  WHERE info.code = pos_detail.code  " \
                  "    AND info.`end_day` <= %s)" \
                  "  AND pos_detail.status = 1          "
        self.mysql_client.execute(sql_buf, (self.cur_date,))

        self.force_close_for_available_funds()

    # 结算
    def settle(self):
        """
        根据当天的结算价,生成当日的结算数据
        """
        sql_buf = "REPLACE INTO t_account_settle_info (                           " \
                  "  account_id,                                                  " \
                  "  trade_date,                                                  " \
                  "  CODE,                                                        " \
                  "  trade_id,                                                    " \
                  "  settle_profit,                                                " \
                  "  settle_status                                                " \
                  ")                                                              " \
                  "  (SELECT                                                      " \
                  "    detail.account_id,                                         " \
                  "    cur_settle.trade_date,                                     " \
                  "    detail.`code`,                                             " \
                  "    detail.trade_id,                                           " \
                  "    CASE                                                       " \
                  "      WHEN detail.trade_date <> cur_settle.`trade_date`        " \
                  "      AND direction = 'SELL'                                   " \
                  "      THEN (                                                   " \
                  "        detail.volume - detail.close_volume                    " \
                  "      ) * (                                                    " \
                  "        last_settle.`settle_price` - cur_settle.`settle_price` " \
                  "      ) * code_info.volume_multiple                            " \
                  "      WHEN detail.trade_date <> cur_settle.`trade_date`        " \
                  "      AND direction = 'BUY'                                    " \
                  "      THEN (                                                   " \
                  "        detail.volume - detail.close_volume                    " \
                  "      ) * (                                                    " \
                  "        cur_settle.`settle_price` - last_settle.`settle_price` " \
                  "      ) * code_info.volume_multiple                            " \
                  "      WHEN detail.trade_date = cur_settle.`trade_date`         " \
                  "      AND direction = 'SELL'                                   " \
                  "      THEN (                                                   " \
                  "        detail.volume - detail.close_volume                    " \
                  "      ) * (                                                    " \
                  "        detail.position_price - cur_settle.`settle_price`      " \
                  "      ) * code_info.volume_multiple                            " \
                  "      WHEN detail.trade_date = cur_settle.`trade_date`         " \
                  "      AND direction = 'BUY'                                    " \
                  "      THEN (                                                   " \
                  "        detail.volume - detail.close_volume                    " \
                  "      ) * (                                                    " \
                  "        cur_settle.`settle_price` - detail.position_price      " \
                  "      ) * code_info.volume_multiple                            " \
                  "      ELSE 0                                                   " \
                  "    END AS SETTLE_PROFIT,                                      " \
                  "    1                                                          " \
                  "  FROM                                                         " \
                  "    t_position_detail detail                                   " \
                  "    LEFT JOIN t_settle_price last_settle                       " \
                  "      ON (                                                     " \
                  "        detail.code = last_settle.`code`                       " \
                  "        AND last_settle.`trade_date` =  %s                     " \
                  "      )                                                        " \
                  "    LEFT JOIN t_settle_price cur_settle                        " \
                  "      ON (                                                     " \
                  "        detail.code = cur_settle.`code`                        " \
                  "        AND cur_settle.`trade_date` =  %s                      " \
                  "      )                                                        " \
                  "    LEFT JOIN t_code_info code_info                            " \
                  "      ON code_info.code = detail.code                          " \
                  "  WHERE STATUS = 1                                             " \
                  "  and (last_settle_day <> %s or last_settle_day is null)) "
        self.mysql_client.execute(sql_buf, (self.last_trade, self.cur_date, self.cur_date))

        # 防止重复结算
        sql_buf = " UPDATE t_position_detail SET last_settle_day = %s" \
                  " WHERE (last_settle_day != %s or last_settle_day is null) and STATUS = 1 "
        self.mysql_client.execute(sql_buf, (self.cur_date, self.cur_date))

        sql_buf = "UPDATE                                                               " \
                  "  t_account_fund_info fund                                           " \
                  "  INNER JOIN                                                         " \
                  "    (SELECT                                                          " \
                  "      account_id,                                                    " \
                  "      SUM(settle_profit) AS settle_profit                            " \
                  "    FROM                                                             " \
                  "      t_account_settle_info                                          " \
                  "    WHERE trade_date = %s                                      " \
                  "      AND settle_status = 1                                          " \
                  "    GROUP BY account_id) AS profit                                   " \
                  "    ON (                                                             " \
                  "      fund.ACCOUNT_ID = profit.account_id                            " \
                  "    ) SET fund.static_fund = fund.static_fund + profit.settle_profit," \
                  "  fund.AVAILABLE_FUNDS = fund.AVAILABLE_FUNDS + profit.settle_profit "
        self.mysql_client.execute(sql_buf, (self.cur_date,))

        sql_buf = " UPDATE t_account_settle_info set settle_status = 0 " \
                  "where settle_status = 1 and trade_date = %s"
        self.mysql_client.execute(sql_buf, (self.cur_date,))

    def calc_margin_rate(self):
        sql_buf = " UPDATE" \
                  "   t_position pos" \
                  "   LEFT JOIN t_code_info info" \
                  "     ON (info.`code` = pos.`code`) " \
                  "   LEFT JOIN t_settle_price settle " \
                  "     ON (" \
                  "       pos.`code` = settle.`code`" \
                  "       AND settle.`trade_date` = %s" \
                  "     ) SET pos.`margin_occupancy` = info.`margin_ratio_money` * pos.`volume` * info.`volume_multiple` * settle.`settle_price`" \
                  " WHERE pos.`volume` <> 0 "
        self.mysql_client.execute(sql_buf, (self.cur_date,))

        sql_buf = " UPDATE " \
                  "   t_account_fund_info t" \
                  "   INNER JOIN" \
                  "     (SELECT" \
                  "       account_id," \
                  "       SUM(margin_occupancy) AS margin_occupancy" \
                  "     FROM " \
                  "       t_position " \
                  "     GROUP BY account_id) AS pos" \
                  "     ON (pos.`account_id` = t.account_id) " \
                  "SET t.`margin_occupancy` = pos.margin_occupancy, " \
                  "t.available_funds = t.static_fund - pos.margin_occupancy," \
                  "t.variable_fund = t.static_fund," \
                  "t.variable_profit = 0," \
                  "t.position_profit = 0"
        self.mysql_client.execute(sql_buf)

    def calc_the_profit(self):
        sql_buf = " UPDATE  " \
                  "  t_position final_pos , " \
                  "  (SELECT " \
                  "    pos.account_id, " \
                  "    pos.code,  " \
                  "    pos.direction," \
                  "    ROUND( " \
                  "      CASE " \
                  "        WHEN pos.direction = 'BUY' " \
                  "        THEN SUM(" \
                  "          (pos.volume - pos.close_volume) * (  " \
                  "            price.`close_price` - price.settle_price " \
                  "          ) * info.volume_multiple " \
                  "        )  " \
                  "        ELSE SUM(" \
                  "          - 1 * (pos.volume - pos.close_volume) * (  " \
                  "            price.`close_price` - price.settle_price " \
                  "          ) * info.volume_multiple " \
                  "        )  " \
                  "      END, " \
                  "      0 " \
                  "    ) AS FLOAT_PROFIT, " \
                  "    ROUND( " \
                  "      CASE " \
                  "        WHEN pos.direction = 'BUY' " \
                  "        THEN SUM(" \
                  "          (pos.volume - pos.close_volume) * (  " \
                  "            price.`close_price` - pos.position_price " \
                  "          ) * info.volume_multiple " \
                  "        )  " \
                  "        ELSE SUM(" \
                  "          - 1 * (pos.volume - pos.close_volume) * (  " \
                  "            price.`close_price` - pos.position_price " \
                  "          ) * info.volume_multiple " \
                  "        )  " \
                  "      END, " \
                  "      0 " \
                  "    ) AS VAR_PRIFIT " \
                  "  FROM  " \
                  "    t_position_detail pos," \
                  "    t_settle_price price, " \
                  "    t_code_info info" \
                  "  WHERE pos.code = price.code" \
                  "    AND info.code = pos.code " \
                  "    AND pos.status = 1 " \
                  "    AND price.`trade_date` = %s  " \
                  "  GROUP BY pos.account_id," \
                  "    pos.code, " \
                  "    pos.direction) AS calc " \
                  "SET  " \
                  "  final_pos.`position_profit` = calc.FLOAT_PROFIT," \
                  "  final_pos.`variable_profit` = calc.VAR_PRIFIT " \
                  "WHERE final_pos.code = calc.code " \
                  "  AND final_pos.account_id = calc.account_id " \
                  "  AND final_pos.direction = calc.direction"
        self.mysql_client.execute(sql_buf, (self.cur_date,))

        sql_buf = " UPDATE                                            " \
                  "   t_account_fund_info fund,                       " \
                  "   (SELECT                                         " \
                  "     account_id,                                   " \
                  "     SUM(`position_profit`) AS position_profit,    " \
                  "     SUM(`variable_profit`) AS variable_profit     " \
                  "   FROM                                            " \
                  "     t_position GROUP BY account_id) AS pos        " \
                  " SET                                               " \
                  "   fund.`position_profit` = pos.`position_profit`, " \
                  "   fund.`variable_fund` = pos.`variable_profit`,    " \
                  "   fund.variable_fund = fund.static_fund + pos.position_profit " \
                  " WHERE fund.`account_id` = pos.`account_id`        "
        self.mysql_client.execute(sql_buf)

    def copy_account_info(self):
        mongo_db = pymongo.MongoClient("mongodb://xyd_quant:9hYiAs21@101.132.26.122:27017")
        collection = mongo_db['share_db']['sim_account_info']
        sql_buf = "select account_id,static_fund from t_account_fund_info"
        results = self.mysql_client.query(sql_buf)
        for result in results:
            collection.replace_one({'account_id': result[0]},
                                   {'account_id': result[0], 'static_fund': result[1]}, upsert=True)
        mongo_db.close()

    def run(self):
        self.copy_account_info()
        return
        cur_time = datetime.datetime.now()
        if self.cur_date != cur_time.strftime("%Y%m%d"):
            print("节假日,退出")
            return
        if cur_time.hour < 16 or cur_time.hour > 20:
            print("不是正确的运行时间")
            return
        """
        1.清除冻结数据,包括冻结持仓,和冻结保证金
        """
        sql_buf = "UPDATE t_position SET freeze_volume = 0"
        self.mysql_client.execute(sql_buf)

        sql_buf = "UPDATE t_account_fund_info SET frozen_margin_occupancy = 0"
        self.mysql_client.execute(sql_buf)
        """
        2.清除手续费数据,平仓盈亏数据,更新上一余额
        """
        sql_buf = "UPDATE t_account_fund_info SET commission = 0,close_profit = 0,pre_balance=static_fund"
        self.mysql_client.execute(sql_buf)

        """
        2.根据当天的结算价,生成当日的结算数据
        """
        self.settle()
        """
        3.过期合约需要平仓 保证金没了,平仓吗
        """
        self.force_close()
        """
        4.重新计算保证金
        """
        self.calc_margin_rate()
        """
        5.根据收盘价和结算价重新计算浮动盈亏
        """
        self.calc_the_profit()
        """
        6.备份账户信息
        """
        self.bak_account_info()

        """
        7.拷贝数据到mongodb
        """
        self.copy_account_info()
