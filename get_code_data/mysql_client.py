import json
import mysql.connector


class MysqlClient:
    def __init__(self):
        with open('./conf/sim_trader_server.json', 'r', encoding='utf8') as fp:
            json_data = json.load(fp)
            mysql_conf = dict()
            mysql_conf["host"] = json_data["mysql"]["ip"]
            mysql_conf["user"] = json_data["mysql"]["user"]
            mysql_conf["password"] = json_data["mysql"]["password"]
            mysql_conf["database"] = json_data["mysql"]["schema"]
            mysql_conf["port"] = json_data["mysql"]["port"]
            self.db_client = mysql.connector.connect(**mysql_conf)
            fp.close()

    def query(self, sql_buf, params=()):
        cursor = self.db_client.cursor()
        cursor.execute(sql_buf, params)
        return cursor.fetchall()

    def execute(self, sql_buf, params=()):
        cursor = self.db_client.cursor()
        cursor.execute(sql_buf, params)
        self.db_client.commit()

    def insert_data_frame(self, df, table_name):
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
