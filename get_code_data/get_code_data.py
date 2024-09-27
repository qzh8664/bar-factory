from get_code_data.mysql_client import MysqlClient
from get_code_data.oracle_client import OracleClient
import pandas as pd

"""
从ORACLE影子数据库取期货合约配置数据,更新MYSQL本地表t_code_info
注意:由于是影子库,取上一个结算日的数据,后期可能需要改为取最大结算日的数据
从影子库加载数据
select trim(t.instrumentid) as code,
       trim(t.EXCHANGEID) as exchange_id,
       t.volumemultiple as volume_multiple,
       t.pricetick as price_tick,
       t.opendate as begin_day,
       t.expiredate as end_day,
       t.longmarginratio as margin_ratio_money,
       nvl(rate1.openratiobymoney, rate2.openratiobymoney) as open_ration_by_money,
       nvl(rate1.openratiobyvolume, rate2.openratiobyvolume) as open_ration_by_volume,
       nvl(rate1.closeratiobymoney, rate2.closeratiobymoney) as close_ration_by_money,
       nvl(rate1.closeratiobyvolume, rate2.closeratiobyvolume) as close_ration_by_volume,
       nvl(rate1.closetodayratiobymoney, rate2.closetodayratiobymoney) as close_today_ration_by_money,
       nvl(rate1.closetodayratiobyvolume, rate2.closetodayratiobyvolume) as close_today_ration_by_volume
  from SETTLEADMIN.v_Asp_Instrument t
  left join settleadmin.t_s_exchfutcommrate rate1
    on (rate1.tradingday = '20231023' and
       rate1.instrumentid = t.instrumentid and rate1.hedgeFLAG = 1)
  left join settleadmin.t_s_exchfutcommrate rate2
    on (rate2.tradingday = '20231023' and rate2.instrumentid = t.productid and
       rate2.hedgeFLAG = 1)
 where PRODUCTCLASS = 1
   and t.INSTLIFEPHASE = 1
"""


class GetCodeData:
    def __init__(self, param):
        self.oracle_client = OracleClient()
        self.mysql_client = MysqlClient()
        self.cur_date = None
        self.last_trade = None
        self.get_last_and_cur_trade_day()

    def get_last_and_cur_trade_day(self):
        sql_buf = " SELECT trade_date FROM (SELECT DISTINCT trade_date " \
                  "FROM t_settle_price t ORDER BY trade_date DESC) AS trade LIMIT 2"
        result = self.mysql_client.query(sql_buf)
        self.cur_date = result[0][0]
        self.last_trade = result[1][0]

    def run(self):
        sql_buf = "select t.instrumentid," \
                  "       t.EXCHANGEID," \
                  "       t.volumemultiple," \
                  "       t.pricetick," \
                  "       t.opendate," \
                  "       t.expiredate," \
                  "       t.longmarginratio," \
                  "       nvl(rate1.openratiobymoney, rate2.openratiobymoney) as openratiobymoney," \
                  "       nvl(rate1.openratiobyvolume, rate2.openratiobyvolume) as openratiobyvolume," \
                  "       nvl(rate1.closeratiobymoney, rate2.closeratiobymoney) as closeratiobymoney," \
                  "       nvl(rate1.closeratiobyvolume, rate2.closeratiobyvolume) as closeratiobyvolume," \
                  "       nvl(rate1.closetodayratiobymoney, rate2.closetodayratiobymoney) as closetodayratiobymoney," \
                  "       nvl(rate1.closetodayratiobyvolume, rate2.closetodayratiobyvolume) as closetodayratiobyvolume" \
                  "  from SETTLEADMIN.v_Asp_Instrument t" \
                  "  left join settleadmin.t_s_exchfutcommrate rate1" \
                  "    on (rate1.tradingday = :trade_day and" \
                  "       rate1.instrumentid = t.instrumentid and rate1.hedgeFLAG = 1)" \
                  "  left join settleadmin.t_s_exchfutcommrate rate2" \
                  "    on (rate2.tradingday = :trade_day and rate2.instrumentid = t.productid and" \
                  "       rate2.hedgeFLAG = 1)" \
                  " where PRODUCTCLASS = 1" \
                  "   and t.INSTLIFEPHASE = 1"
        result = self.oracle_client.query(sql_buf, {"trade_day": self.last_trade})
        df = pd.DataFrame(list(result), columns=['code', 'exchange_id', 'volume_multiple',
                                                 'price_tick', 'begin_day', 'end_day', 'margin_ratio_money',
                                                 'open_ration_by_money', 'open_ration_by_volume',
                                                 'close_ration_by_money', 'close_ration_by_volume',
                                                 'close_today_ration_by_money', 'close_today_ration_by_volume'])
        self.mysql_client.insert_data_frame(df, 't_code_info')

        # 除去CODE空格
        sql_buf = "UPDATE t_code_info SET CODE = REPLACE(CODE,' ','')"
        self.mysql_client.execute(sql_buf)
