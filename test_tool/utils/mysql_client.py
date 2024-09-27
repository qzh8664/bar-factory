import json
import mysql.connector


class MysqlClient:
    def __init__(self):
        # with open('./sim_trade_server/conf/sim_trader_server.json', 'r', encoding='utf8') as fp:
        with open('../sim_trader_server/conf/sim_trader_server.json', 'r', encoding='utf8') as fp:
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
