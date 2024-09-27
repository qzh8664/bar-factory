import datetime
import logging
import os
import time
import traceback
from logging.handlers import TimedRotatingFileHandler

import requests
import json
import pymongo
import mysql.connector
import pandas as pd
from enum import Enum
from urllib.parse import urlparse

from tqsdk import TqApi, TqAuth
from common.log_tool import LogTool

# MONGO_URL = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.26:27018'
mysql_config = {
    'host': '121.37.184.126',
    'port': 3306,
    'user': 'root',
    'password': 'broker#20231222.',
    'db': 'tac_web',
    'charset': 'utf8'
}
# MONGO_URL = 'mongodb://admin:XydMongo%40123999@1.94.16.48:27017/admin?appName=FutureMd'
MONGO_URL = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018'
FEI_SHU_URL = 'https://open.feishu.cn/open-apis/bot/v2/hook/3aa0e99a-c311-414a-b806-37f2f99c915c'
TQ_USERNAME = 'xinyundao'
TQ_PASSWORD = 'xyd123'


class NoticeTYPE(Enum):
    INFO = 0
    WARNING = 1


def fei_shu_text(title, content, notice_type=NoticeTYPE.INFO):
    """ 通过webhook给自定义机器人发送卡片消息
    """
    parsed_uri = urlparse(FEI_SHU_URL)
    headers: dict[str, str] = {
        'Content-Type': 'application/json',
        'Accept': '*/*',
        'Host': parsed_uri.hostname,
        'Connection': 'keep-alive'
    }
    body = {
        "msg_type": "post",
        "content": {
            "post": {
                "zh_cn": {
                    "title": f'CTP:{title}',
                    "content": [
                        [{
                            "tag": "text",
                            "text": content
                        }
                        ]
                    ]
                }
            }
        }
    }
    if notice_type == NoticeTYPE.WARNING:
        body["content"]["post"]["zh_cn"]["content"][0].append({
            "tag": "at",
            "user_id": "all"
        })
    try:
        rsp = requests.post(
            FEI_SHU_URL,
            headers=headers,
            json=body, timeout=5)
        if not rsp.ok:
            print(f"推送飞书文本消息失败{rsp.text}")
        return True
    except Exception as ex:
        print(f"Failed post to feishu robot_webhook[{FEI_SHU_URL}], data[{body}], ex[{ex}]")
        print(f"{parsed_uri.hostname}{parsed_uri.path}")
    return False


def update_dominate(url: str):
    r = requests.get("https://files.shinnytech.com/continuous_table.json")
    source_client = pymongo.MongoClient(url)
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
        print(result_list)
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
    # 使用天晴数据源更新主力合约列表，dominate表
    update_dominate(MONGO_URL)
    # update_dominate(MONGO_URL)
    update_spreed_symbol_config()


# 每天从生产同步数据到测试环境

def volume_bar_sync():
    def divide_list_equally(input_list, n):
        # 计算每个子列表的长度，向上取整
        k, m = divmod(len(input_list), n)
        return [input_list[i * k + min(i, m):(i + 1) * k + min(i + 1, m)] for i in range(n)]

    try:
        print('sync volume_bar')
        cur = datetime.datetime.now() + datetime.timedelta(days=-15)
        # source_url = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.44:27019'
        source_url = 'mongodb://xyd_quant:9hYiAs21@192.168.1.4:27017/admin'
        target_url_list = ['mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018']
        # target_url_list = ['mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018']
        source_client = pymongo.MongoClient(source_url)
        source_collection = source_client.get_database('share_db').get_collection('volume_bar')
        ret = source_collection.aggregate([
            {
                '$match': {'trade_date': {'$gte': cur.strftime('%Y-%m-%d')}}
            },
            {
                '$group': {'_id': "max", 'max_trade_date': {'$max': "$trade_date"}}
            }
        ])
        max_trade_date = list(ret)[0]['max_trade_date']
        bar_list = list(source_collection.find({'trade_date': max_trade_date}))
        if len(bar_list) < 40000:
            fei_shu_text('同步异常', 'volume_bar从生产取数据异常', NoticeTYPE.WARNING)
            return
        sub_bar_lists = divide_list_equally(bar_list, int(len(bar_list) / 5000))
        for target_url in target_url_list:
            target_client = pymongo.MongoClient(target_url)
            target_collection = target_client.get_database('share_db').get_collection('volume_bar')
            target_collection.delete_many({'trade_date': max_trade_date})
            for sub_bar_list in sub_bar_lists:
                target_collection.insert_many(sub_bar_list)
            target_client.close()
        print('sync fu_windows_min_bar')
        target_url_list = ['mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018']
        tbar_collection = source_client.get_database('share_db').get_collection('fu_windows_min_bar')
        bar_list = list(tbar_collection.find({'trade_date': max_trade_date}))
        if len(bar_list) < 40000:
            fei_shu_text('同步异常', 'fu_windows_min_bar从生产取数据异常', NoticeTYPE.WARNING)
            return
        sub_bar_lists = divide_list_equally(bar_list, int(len(bar_list) / 5000))
        for target_url in target_url_list:
            target_client = pymongo.MongoClient(target_url)
            target_collection = target_client.get_database('share_db').get_collection('fu_windows_min_bar')
            target_collection.delete_many({'trade_date': max_trade_date})
            for sub_bar_list in sub_bar_lists:
                target_collection.insert_many(sub_bar_list)
            target_client.close()
        print('sync volume_bar_split_tick')
        target_url_list = ['mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018']
        tbar_collection = source_client.get_database('share_db').get_collection('volume_bar_split_tick')
        bar_list = list(tbar_collection.find({'trade_date': max_trade_date}))
        if len(bar_list) < 40000:
            fei_shu_text('同步异常', 'fu_windows_min_bar从生产取数据异常', NoticeTYPE.WARNING)
            return
        sub_bar_lists = divide_list_equally(bar_list, int(len(bar_list) / 5000))
        for target_url in target_url_list:
            target_client = pymongo.MongoClient(target_url)
            target_collection = target_client.get_database('share_db').get_collection('volume_bar_split_tick')
            target_collection.delete_many({'trade_date': max_trade_date})
            for sub_bar_list in sub_bar_lists:
                target_collection.insert_many(sub_bar_list)
            target_client.close()
        fei_shu_text('同步完成', 'volume_bar,fu_windows_min_bar,volume_bar_split_tick.同步完成', NoticeTYPE.INFO)
    except:
        fei_shu_text('同步异常', 'volume_bar同步异常', NoticeTYPE.WARNING)


class Datafeed:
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

    def _query_all_future(self, is_all: bool = False):
        # 初始化API
        self.init_api()
        if is_all:
            return self.api.query_quotes(ins_class='FUTURE', exchange_id=['CFFEX', 'SHFE',
                                                                          'DCE', 'INE',
                                                                          'GFEX', 'CZCE'])
        else:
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
        collection = pymongo.MongoClient(MONGO_URL).get_database('share_db').get_collection('code_detail')
        future_list = self._query_all_future(True)
        symbol_info = self.api.query_symbol_info(future_list)
        self.logger.info(f"symbol_info sharpe{symbol_info.shape}")
        symbol_info_copy = symbol_info.copy()
        symbol_info_copy.drop(['strike_price', 'underlying_symbol', 'last_exercise_datetime',
                               'exercise_year', 'exercise_month', 'option_class'], axis=1, inplace=True)
        symbol_info_copy['code'] = symbol_info_copy['instrument_id'].apply(lambda x: x.split('.')[1])
        symbol_info_copy.drop(['instrument_id'], axis=1, inplace=True)
        if symbol_info_copy.shape[0] > 700:
            collection.delete_many({})
            collection.insert_many(symbol_info_copy.to_dict('records'))
        self.logger.info("end query_symbol_task")

    def query_day_bar(self):
        self.logger.info("begin query_day_bar")
        collection = pymongo.MongoClient(MONGO_URL).get_database('share_db').get_collection('day_bar')
        future_list = self._query_all_future()
        quote_list = self.api.get_quote_list(future_list)
        if len(quote_list) < 600:
            return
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


if __name__ == '__main__':
    trade_date = datetime.date.today().strftime('%Y%m%d')
    log_tool = LogTool(f'tq_daily_update_{trade_date}.log')
    logger = log_tool()
    now = datetime.datetime.now()
    if 14 <= now.hour <= 20:
        daily_update()
    feed = Datafeed(logger)
    try:
        if 16 <= now.hour <= 20:
            feed.query_symbol_task()
    except Exception as e:
        logger.info(f'tq_{trade_date}', f'tq_{trade_date}更新日线数据失败{repr(e)}')
    try:
        if 15 <= now.hour <= 16:
            feed.query_day_bar()
    except Exception as e:
        logger.info(f'tq_{trade_date}', f'tq_{trade_date}更新日线数据失败{repr(e)}')
    feed.close_api()
    if now.hour <= 15:
        volume_bar_sync()
