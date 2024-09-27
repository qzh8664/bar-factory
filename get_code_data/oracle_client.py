import json

import oracledb

oracledb.init_oracle_client(lib_dir=r"/usr/lib/oracle/11.2/client64/lib")


class OracleClient:
    def __init__(self):
        with open('./conf/sim_trader_server.json', 'r', encoding='utf8') as fp:
            json_data = json.load(fp)
            oracle_conf = dict()
            dsn = json_data["oracle"]["server"]
            user = json_data["oracle"]["user"]
            password = json_data["oracle"]["password"]
            oracle_url = f'{user}/{password}@{dsn}'
            print(oracle_url)
            self.connection = oracledb.connect(oracle_url)

    def query(self, sql_buf, params):
        cursor = self.connection.cursor()
        cursor = cursor.execute(sql_buf, params)
        return cursor.fetchall()
