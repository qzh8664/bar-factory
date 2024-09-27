import mysql.connector
import pandas as pd
from sqlalchemy import create_engine


# from minute_factor.global_content import GlobalContent


class sql_client:
    def __init__(self, config):
        self.db_client = mysql.connector.connect(**config)

    def close(self):
        self.db_client.close()

    def check_db(self):
        self.db_client.ping(reconnect=True)

    def insert_data_frame(self, df, table_name):
        self.check_db()
        keys = df.keys()
        values = df.values.tolist()
        if len(values) == 0:
            return

        key_sql = ','.join(keys)
        value_sql = ','.join(['%s'] * df.shape[1])

        # !important构建Sql语句，若主键数据存在，则_替换_要替换的。
        insert_sql = 'insert into %s (%s) values (%s) on duplicate key update' % (table_name, key_sql, value_sql)
        update_str = ','.join([" {key} = values({key})".format(key=key) for key in keys])
        insert_sql += update_str

        # 提交数据库操作
        try:
            cursor = self.db_client.cursor()
            cursor.executemany(insert_sql, values)
            self.db_client.commit()
        except Exception as e:
            print(f'on_db_insert error{repr(e)}')

    def insert_dict(self, insert_list: list, table_name):
        print(f'insert_dict table_name:{table_name} data:{insert_list}')
        self.check_db()
        if len(insert_list) == 0:
            return
        keys = insert_list[0].keys()
        key_sql = ','.join(keys)
        value_sql = ','.join(['%s'] * len(keys))
        values = [list(item.values()) for item in insert_list]
        insert_sql = 'insert into %s (%s) values (%s) on duplicate key update' % (table_name, key_sql, value_sql)
        update_str = ','.join([" {key} = values({key})".format(key=key) for key in keys])
        insert_sql += update_str
        # 提交数据库操作
        try:
            cursor = self.db_client.cursor()
            cursor.executemany(insert_sql, values)
            self.db_client.commit()
        except Exception as e:
            print(f'on_db_insert error{repr(e)}')
