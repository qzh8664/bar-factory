import mysql.connector
import pandas as pd


class mysql_client:
    def __init__(self, config):
        self.db_client = mysql.connector.connect(**config)

    def get_last_max_trade_day(self, final_factor_id):
        query_sql = 'SELECT MAX(trade_date) FROM factor_profit t WHERE final_factor_id = %s'
        cursor = self.db_client.cursor()
        cursor.execute(query_sql, (final_factor_id,))
        result = cursor.fetchone()
        print(result)
        if result is not None and len(result) > 0:
            print(f'get_last_max_trade_day get result:{result[0]} for:{final_factor_id}')
            return result[0]
        else:
            print(f'get_factor_time not get result')
            return ''

    def get_factor_time(self, factor_id, user):
        print(f'get_factor_time factor_id:{factor_id} user:{user}')
        query_sql = 'select time_factor  from factor_profit where factor_id = %s and user = %s'
        cursor = self.db_client.cursor()
        cursor.execute(query_sql, (factor_id, user))
        result = cursor.fetchall()
        print(result)
        if result is not None and len(result) > 0:
            print(f'get_factor_time get result:{result[0]}')
            return result[0]
        else:
            print(f'get_factor_time not get result')
            return ''

    def check_db(self):
        self.db_client.ping(reconnect=True)

    def delete_day_expired_factor(self, final_factor_id_list, user_list):
        factor_id_value_sql = ','.join(['%s'] * len(final_factor_id_list))
        user_value_sql = ','.join(['%s'] * len(user_list))
        value_list = final_factor_id_list + user_list
        self.check_db()
        query_sql = f'delete from factor_profit where final_factor_id not in({factor_id_value_sql}) ' \
                    f'and user in ({user_value_sql})'
        print(f'delete_day_expired_factor delete sql:{query_sql} value_list:{value_list}')
        cursor = self.db_client.cursor()
        cursor.execute(query_sql, tuple(value_list))
        self.db_client.commit()

    def delete_minute_expired_factor(self, final_factor_id_list, user_list):
        factor_id_value_sql = ','.join(['%s'] * len(final_factor_id_list))
        user_value_sql = ','.join(['%s'] * len(user_list))
        value_list = final_factor_id_list + user_list
        self.check_db()
        query_sql = f'delete from minute_factor_profit where final_factor_id not in({factor_id_value_sql}) ' \
                    f'and user in ({user_value_sql})'
        cursor = self.db_client.cursor()
        cursor.execute(query_sql, tuple(value_list))
        self.db_client.commit()

    def load_sum_profit(self, trade_date, final_factor_id):
        self.check_db()
        self.check_db()
        query_sql = 'select final_factor_id,sum_profit from factor_profit ' \
                    'where trade_date = %s and final_factor_id = %s'
        cursor = self.db_client.cursor()
        cursor.execute(query_sql, (trade_date, final_factor_id))
        result = cursor.fetchall()
        return pd.DataFrame(list(result), columns=['final_factor_id', 'sum_profit'])

    def clear_day_factor_profit(self, final_factor_id, user):
        self.check_db()
        print(f'clear_day_factor_profit for final_factor_id:{final_factor_id}')
        query_sql = 'delete from factor_profit where final_factor_id = %s and user = %s'
        cursor = self.db_client.cursor()
        cursor.execute(query_sql, (final_factor_id, user))
        self.db_client.commit()

    def clear_minute_factor_profit(self, final_factor_id, user):
        self.check_db()
        print(f'clear_minute_factor_profit for final_factor_id:{final_factor_id} user:{user}')
        query_sql = 'delete from minute_factor_profit where final_factor_id = %s and user = %s'
        cursor = self.db_client.cursor()
        cursor.execute(query_sql, (final_factor_id, user))
        self.db_client.commit()

    def delete_factor_id_data(self, factor_id):
        self.check_db()
        query_sql = 'delete from back_test_trade where factor_id = %s'
        cursor = self.db_client.cursor()
        cursor.execute(query_sql, (factor_id,))
        self.db_client.commit()

    def calc_factor_profit_sum(self, factor_id):
        self.check_db()
        query_sql = 'UPDATE minute_factor_profit A SET sum_profit = (SELECT SUM(b.profit_cc) * 100 ' \
                    'FROM (SELECT trade_date,final_factor_id,profit_cc FROM minute_factor_profit) b  ' \
                    'WHERE b.trade_date <= a.trade_date AND a.final_factor_id = ' \
                    'b.final_factor_id) WHERE A.factor_id = %s'
        cursor = self.db_client.cursor()
        cursor.execute(query_sql, (factor_id,))
        self.db_client.commit()

    def insert_data_frame(self, df, table_name):
        self.check_db()
        keys = df.keys()
        values = df.values.tolist()
        if len(values) == 0:
            return

        key_sql = ','.join(keys)
        value_sql = ','.join(['%s'] * df.shape[1])

        # !important构建Sql语句，若主键数据存在，则_替换_要替换的。
        # insert_sql = 'insert into %s (%s) values (%s) on duplicate key update' % (table_name, key_sql, value_sql)
        # update_str = ','.join([" {key} = values({key})".format(key=key) for key in keys])
        # insert_sql += update_str
        insert_sql = 'insert into %s (%s) values (%s)' % (table_name, key_sql, value_sql)
        # update_str = ','.join([" {key} = values({key})".format(key=key) for key in keys])
        # insert_sql += update_str
        # 提交数据库操作
        try:
            cursor = self.db_client.cursor()
            cursor.executemany(insert_sql, values)
            self.db_client.commit()
        except Exception as e:
            print(f'on_db_insert error{repr(e)}')

    def calc_day_factor_profit_sum(self):
        self.check_db()
        query_sql = 'UPDATE' \
                    '  factor_profit t ' \
                    '  LEFT JOIN ' \
                    '    (SELECT ' \
                    '      final_factor_id,' \
                    '      trade_date, ' \
                    '      sum_profit, ' \
                    '      ROUND(' \
                    '        SUM(profit_cc * 100) over ( ' \
                    '          PARTITION BY final_factor_id' \
                    '           ORDER BY trade_date' \
                    '        ),' \
                    '        4 ' \
                    '      ) AS profit_cc, ' \
                    '      ROUND(' \
                    '        SUM(profit_oo * 100) over ( ' \
                    '          PARTITION BY final_factor_id' \
                    '           ORDER BY trade_date' \
                    '        ),' \
                    '        4 ' \
                    '      ) AS profit_oo' \
                    '    FROM' \
                    '      factor_profit) AS calc_profit ' \
                    '    ON (' \
                    '      t.trade_date <= calc_profit.trade_date' \
                    '      AND t.final_factor_id = calc_profit.final_factor_id ' \
                    '    ) SET t.sum_profit = calc_profit.profit_cc ,' \
                    '    t.sum_profit_oo = calc_profit.profit_oo '
        cursor = self.db_client.cursor()
        cursor.execute(query_sql, ())
        self.db_client.commit()
