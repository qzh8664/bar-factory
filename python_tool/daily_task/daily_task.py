import datetime
import os
import requests
import json
import pymongo
import mysql.connector
import time
import traceback
from datetime import datetime, timedelta, date

import pandas as pd
import pymongo as py
from tqsdk.api import TqApi
from tqsdk.auth import TqAuth

import logging
import os
import re
from logging.handlers import TimedRotatingFileHandler

mysql_config = {
    'host': 'rm-uf6i87sm2j1iv6h33yo.mysql.rds.aliyuncs.com',
    'port': 3306,
    'user': 'sa_hw',
    'password': 'afhs#oDd*230o)6192',
    'db': 'hwqh_strategy_db',
    'charset': 'utf8'
}
TQ_USERNAME = 'xinyundao'
TQ_PASSWORD = 'xyd123'
MONGO_URL = 'mongodb://admin:XydMongo%40123999@1.94.16.48:27017/admin?appName=FutureMd'

class LogTool:
    def __init__(self, log_path, log_name):
        logging.basicConfig()
        self.logger = logging.getLogger(__name__)
        self.logger.setLevel(logging.INFO)
        logs_path = os.path.join(log_path, f'{log_name}.log')
        file_handler = TimedRotatingFileHandler(filename=logs_path,
                                                when='D',
                                                interval=1,
                                                backupCount=7)
        file_handler.setLevel(logging.INFO)
        formatter = logging.Formatter('%(asctime)s - %(name)s - %(levelname)s - %(message)s')
        file_handler.setFormatter(formatter)
        self.logger.addHandler(file_handler)

    def __call__(self, *args, **kwargs):
        return self.logger


def get_brief_code(code: str) -> str:
    model = re.compile('[0-9]+')
    pos = model.search(code).span()
    return code[0:pos[0]]


class Datafeed():
    def __init__(self, log):
        """"""
        self.username: str = TQ_USERNAME
        self.password: str = TQ_PASSWORD
        self.api: TqApi = None
        self.logger: logging = log

    def init_api(self):
        try:
            if self.api is None:
                tp1: float = time.perf_counter()
                self.api = TqApi(auth=TqAuth(self.username, self.password))
                tp2: float = time.perf_counter()
                self.logger.info(f"初始化tqsdk耗时{tp2 - tp1}秒")
        except Exception as ex:
            traceback.print_exc()
            return False

    def _re_open_api(self):
        try:
            if self.api is None:
                self.close_api()
                self.api = TqApi(auth=TqAuth(self.username, self.password))
        except Exception as ex:
            traceback.print_exc()
            return False

    def close_api(self):
        if self.api is not None:
            self.api.close()
            self.api = None

    def _query_all_future(self):
        # 初始化API
        self.init_api()
        return self.api.query_quotes(ins_class='FUTURE', exchange_id=['CFFEX', 'SHFE',
                                                                      'DCE', 'INE',
                                                                      'GFEX', 'CZCE'],
                                     expired=False)

    def _query_symbol_rank(self, symbol, ranking_type: str):
        # 初始化API
        try:
            self.init_api()
            rank_list = self.api.query_symbol_ranking(symbol, ranking_type, 1)
            self.api.wait_update()
            return rank_list
        except Exception as ex:
            traceback.print_exc()
            self.logger.error(traceback.format_exc())
            try:
                self.init_api()
                rank_list = self.api.query_symbol_ranking(symbol, ranking_type, 1)
                self.api.wait_update()
                return rank_list
            except Exception as ex:
                traceback.print_exc()
                self.logger.error(traceback.format_exc())
        return pd.DataFrame()

    def query_symbol_task(self):
        self.logger.info("begin query_symbol_task")
        collection = py.MongoClient(MONGO_URL).get_database('share_db').get_collection('code_detail')
        future_list = self._query_all_future()
        symbol_info = self.api.query_symbol_info(future_list)
        self.logger.info(f"symbol_info sharpe{symbol_info.shape}")
        symbol_info_copy = symbol_info.copy()
        symbol_info_copy.drop(['strike_price', 'underlying_symbol', 'expired', 'last_exercise_datetime',
                               'exercise_year', 'exercise_month', 'option_class'], axis=1, inplace=True)
        symbol_info_copy['code'] = symbol_info_copy['instrument_id'].apply(lambda x: x.split('.')[1])
        symbol_info_copy.drop(['instrument_id'], axis=1, inplace=True)
        if symbol_info_copy.shape[0] > 700:
            collection.delete_many({})
            collection.insert_many(symbol_info_copy.to_dict('records'))
        self.logger.info("end query_symbol_task")

    def query_day_bar(self):
        self.logger.info("begin query_day_bar")
        collection = py.MongoClient(MONGO_URL).get_database('share_db').get_collection('day_bar')
        future_list = self._query_all_future()
        quote_list = self.api.get_quote_list(future_list)
        for quote in quote_list:
            print(quote)
            if quote.highest is None:
                quote.highest = 0
                quote.lowest = 0
                quote.open = 0
                quote.close = 0
            code_info = quote.instrument_id.split('.')
            if len(code_info) != 2:
                continue
            day_bar_item = {
                "close": quote.close,
                "code": code_info[1],
                "exchange": quote.exchange_id,
                "high": quote.highest,
                "low": quote.lowest,
                "open": quote.open,
                "openint": quote.open_interest,
                "pre_settle": quote.pre_settlement,
                "settle": quote.settlement,
                "std_code": code_info[1],
                "symbol": quote.product_id.upper(),
                "trade_date": quote.datetime[0:10],
                "turnover": quote.volume * quote.settlement,
                "volume": quote.volume
            }
            day_bar_conf = {
                "trade_date": quote.datetime[0: 10],
                "code": code_info[1]
            }
            if quote.close is None or quote.settlement is None:
                continue
            collection.replace_one(day_bar_conf, day_bar_item, upsert=True)
            self.logger.info("end query_day_bar")


def update_dominate():
    r = requests.get("https://files.shinnytech.com/continuous_table.json")
    source_client = pymongo.MongoClient('mongodb://root:gpxuB5n70QH25iCP@192.168.1.26:27018')
    collection = source_client['share_db']['dominate']
    r = json.loads(r.text)
    result_list = list()
    for key, value in r.items():
        symbol = key.split('.')[1].upper()
        exchange = key.split('.')[0]
        for item in value:
            start_date = datetime.datetime.strptime(item[0], '%Y%m%d')
            str_start = start_date.strftime('%Y-%m-%d')
            last_end = (start_date + datetime.timedelta(days=-1)).strftime('%Y-%m-%d')
            code = item[1].split('.')[1]
            if len(result_list) != 0:
                result_list[-1]['end'] = last_end
            result_list.append({"std_code": code, "start": str_start, "end": None})
        collection.replace_one({'symbol': symbol}, {'symbol': symbol, 'data': result_list}, upsert=True)
        result_list.clear()


def update_spreed_symbol_config():
    db_client = mysql.connector.connect(**mysql_config)
    query_sql = ('select Code,Name,Categroy,Exchange,SymbolA,'
                 'SymbolA_Direction,SymbolA_Multi,SymbolB,SymbolB_Direction,'
                 'SymbolB_Multi,VolumeRatio,HangRatio,Multi,PTick,formula '
                 'from sp_symbol_config t')
    cursor = db_client.cursor()
    cursor.execute(query_sql)
    result = cursor.fetchall()
    ret = pd.DataFrame(list(result), columns=['Code', 'Name', 'Categroy', 'Exchange', 'SymbolA',
                                              'SymbolA_Direction', 'SymbolA_Multi', 'SymbolB', 'SymbolB_Direction',
                                              'SymbolB_Multi', 'VolumeRatio', 'HangRatio', 'Multi', 'PTick', 'formula'])
    source_client = pymongo.MongoClient(MONGO_URL)
    collection = source_client['share_db']['sp_symbol_config']
    collection.delete_many({})
    collection.insert_many(ret.to_dict('records'))


def daily_update():
    trade_date = date.today().strftime('%Y%m%d')
    log_tool = LogTool('./log',
                       f'tq_{trade_date}.log')
    logger = log_tool()
    # 使用天晴数据源更新主力合约列表，dominate表
    update_dominate()
    update_spreed_symbol_config()
    feed = Datafeed(logger)
    feed.query_symbol_task()
    feed.query_day_bar()
    feed.close_api()


if __name__ == '__main__':
    daily_update()
