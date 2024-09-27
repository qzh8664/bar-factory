import math
import os
import requests
import json
import pymongo
import time
import traceback
from datetime import datetime, timedelta, date
from common.feishu import FeiShuService, NoticeTYPE
import pandas as pd
import pymongo as py
from tqsdk.api import TqApi
from tqsdk.auth import TqAuth

import logging
import os
import re
from logging.handlers import TimedRotatingFileHandler
from common.schedule import *
from common_update_tool.make_spreed_contract import MakeSpreedContract
from common_update_tool.data_sync import volume_bar_sync

TQ_USERNAME = 'xinyundao'
TQ_PASSWORD = 'xyd123'
# MONGO_URL = 'mongodb://admin:BYpg7fEBXXv6V3e8@127.0.0.1:27019'
MONGO_URL = 'mongodb://xyd_quant:9hYiAs21@101.132.26.122:27017/?authMechanism=DEFAULT'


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
        future_list = self._query_all_future()
        quote_list = self.api.get_quote_list(future_list)
        if len(quote_list) < 600:
            return
        url_list = [MONGO_URL,
                    'mongodb://admin:XydMongo%40123999@1.94.16.48:27017/admin?appName=FutureMd',
                    'mongodb://admin:BYpg7fEBXXv6V3e8@1.94.67.26:27019',
                    'mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27019']
        for url in url_list:
            client = py.MongoClient(url)
            collection = client.get_database('share_db').get_collection('day_bar')
            for quote in quote_list:
                if quote.highest is None:
                    quote.highest = 0
                    quote.lowest = 0
                    quote.open = 0
                    quote.close = 0
                code_info = quote.instrument_id.split('.')
                if len(code_info) != 2:
                    continue
                if (math.isnan(quote.highest) or math.isnan(quote.lowest) or math.isnan(quote.open)
                        or math.isnan(quote.open) or math.isnan(quote.close)):
                    continue
                if quote.datetime[11:13] != '14' and quote.datetime[11:13] != '15':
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
            client.close()
        self.logger.info("end query_day_bar")


def update_dominate():
    r = requests.get("https://files.shinnytech.com/continuous_table.json")
    url_list = [MONGO_URL,
                'mongodb://admin:zkagGYrmY7DL@113.44.68.125:9090',
                'mongodb://admin:XydMongo%40123999@1.94.16.48:27017/admin?appName=FutureMd',
                'mongodb://admin:BYpg7fEBXXv6V3e8@1.94.67.26:27019',
                'mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27019']
    for url in url_list:
        source_client = pymongo.MongoClient(url)
        collection = source_client['share_db']['dominate']
        r = json.loads(r.text)
        result_list = list()
        for key, value in r.items():
            symbol = key.split('.')[1].upper()
            exchange = key.split('.')[0]
            for item in value:
                start_date = datetime.strptime(item[0], '%Y%m%d')
                str_start = start_date.strftime('%Y-%m-%d')
                last_end = (start_date + timedelta(days=-1)).strftime('%Y-%m-%d')
                code = item[1].split('.')[1]
                if len(result_list) != 0:
                    result_list[-1]['end'] = last_end
                result_list.append({"std_code": code, "start": str_start, "end": None})
            collection.replace_one({'symbol': symbol}, {'symbol': symbol, 'data': result_list}, upsert=True)
            result_list.clear()
        source_client.close()


def get_brief_code(code):
    model = re.compile('[0-9]+')
    pos = model.search(code).span()
    return code[0:pos[0]], int(code[pos[0]:])


def get_nex_code(code: str, cc: int):
    brief_code, num = get_brief_code(code)
    if cc < 0:
        cc += 12
    num += cc
    if num % 100 > 12:
        num -= 12
        num += 100
    return f'{brief_code}{num:03d}'


def spreed_domain_update():
    spreed_code_list = list()
    client = py.MongoClient(MONGO_URL)
    rets = client.get_database('share_db').get_collection("dominate").find({'symbol': {'$nin': ['LR', 'JR']}})
    for detail in list(rets):
        last_code = None
        datas = detail["data"]
        symbol = detail['symbol']
        if symbol in ['TC', 'WT']:
            continue
        last_loop_map = dict()
        for data in datas:
            code = data['std_code']
            if last_code is None:
                last_code = code
                continue
            last_loop_map[int(last_code[-2:])] = int(code[-2:])
            spreed_code_list.append(
                {'spreed_symbol': f'spd_{symbol}', 'spreed_code': f'{last_code}--{code}', 'first_leg': last_code,
                 'second_leg': code})
            last_code = code
        if int(datas[-1]['std_code'][-2:]) in last_loop_map.keys():
            cc = last_loop_map[int(datas[-1]['std_code'][-2:])] - int(datas[-1]['std_code'][-2:])
        else:
            cc = int(datas[-1]['std_code'][-2:]) - int(datas[-2]['std_code'][-2:])
        next_code = get_nex_code(datas[-1]['std_code'], cc)
        spreed_code_list.append(
            {'spreed_symbol': f'spd_{symbol}', 'spreed_code': f'{last_code}--{next_code}', 'first_leg': last_code,
             'second_leg': next_code})
    spreed_detail_df = pd.DataFrame(spreed_code_list)
    day_bar_df = pd.DataFrame(
        list(client.get_database('share_db').get_collection("day_bar").find({'trade_date': {'$gt': '2023-01-01'}})))
    day_bar_df.rename(columns={'code': 'first_leg'}, inplace=True)
    spreed_detail_df = spreed_detail_df.merge(day_bar_df, on='first_leg', how='inner')
    spreed_detail_df = spreed_detail_df[
        ['spreed_symbol', 'spreed_code', 'first_leg', 'second_leg', 'openint', 'trade_date']]
    spreed_detail_df.rename(columns={'openint': 'first_openint'}, inplace=True)
    day_bar_df.rename(columns={'first_leg': 'second_leg'}, inplace=True)
    spreed_detail_df = spreed_detail_df.merge(day_bar_df, on=['second_leg', 'trade_date'], how='inner')
    spreed_detail_df.rename(columns={'openint': 'second_openint'}, inplace=True)
    spreed_detail_df['openint'] = spreed_detail_df.loc[:, ['first_openint', 'second_openint']].min(axis=1)
    spreed_detail_df = spreed_detail_df[
        ['spreed_symbol', 'spreed_code', 'first_leg', 'second_leg', 'openint', 'trade_date']]
    spreed_detail_df.sort_values(by=['spreed_symbol', 'trade_date', 'openint'], inplace=True)
    spreed_detail_df['rank'] = spreed_detail_df.groupby(['spreed_symbol', 'trade_date'])['openint'].rank(method='first',
                                                                                                         ascending=False)
    spreed_detail_df['is_domain'] = spreed_detail_df['rank'] == 1
    spreed_detail_df.drop(['rank'], axis=1, inplace=True)
    # spreed_detail_df = spreed_detail_df[spreed_detail_df.volume > 10]
    target_client = py.MongoClient(MONGO_URL)
    target_client.get_database('share_db').get_collection("spreed_code").delete_many({})
    target_client.get_database('share_db').get_collection("spreed_code").insert_many(
        spreed_detail_df.to_dict(orient='records'))
    client.close()


def update_spreed_config():
    client = py.MongoClient(MONGO_URL)
    config_collection = client.get_database('share_db').get_collection('sp_symbol_config')
    collection = client.get_database('share_db').get_collection('spreed_code')
    results = collection.aggregate([
        {'$group': {"_id": '', 'trade_date': {"$max": '$trade_date'}}}])
    max_trade_date = '2023-07-20'
    for result in results:
        max_trade_date = result['trade_date']
    results = collection.find({'trade_date': max_trade_date}, {'_id': 0})
    insert_date_list = list()
    for result in results:
        insert_date_list.append({
            "Categroy": "TBar",
            "Code": result['spreed_code'],
            "Exchange": "XYD",
            "HangRatio": 0.1,
            "Multi": 10,
            "Name": result['spreed_symbol'],
            "PTick": 1,
            "SymbolA": result['first_leg'],
            "SymbolA_Direction": 1,
            "SymbolA_Multi": 1,
            "SymbolB": result['second_leg'],
            "SymbolB_Direction": 2,
            "SymbolB_Multi": 1,
            "VolumeRatio": 0.3,
            "formula": "SymbolA-SymbolB"
        })
    if len(insert_date_list) > 80:
        config_collection.delete_many({})
        config_collection.insert_many(insert_date_list)
    config_collection.close()


def update_spreed():
    spreed_domain_update()
    update_spreed_config()


def query_symbol_task(log):
    feed = Datafeed(log)
    feed.query_symbol_task()
    feed.close_api()


def query_day_bar(log):
    feed = Datafeed(log)
    feed.query_day_bar()
    feed.close_api()


def update_spreed_config(log):
    mongo_client = py.MongoClient(MONGO_URL)
    make = MakeSpreedContract(log, mongo_client, MONGO_URL)
    make.make_contract_info()
    make.make_spread_contract_lifecycle()
    mongo_client.close()


if __name__ == '__main__':
    sched = Scheduler()
    log_tool = LogTool('./log',
                       f'common_update.log')
    logger = log_tool()
    sched.every('19:50').do(update_dominate)
    sched.every('19:55').do(query_symbol_task, logger)
    sched.every('16:00').do(query_day_bar, logger)
    sched.every('16:05').do(update_spreed)
    sched.every('20:00').do(update_spreed_config, logger)
    sched.every('02:31').do(volume_bar_sync, logger)
    sched.every('11:31').do(volume_bar_sync, logger)
    sched.every('15:20').do(volume_bar_sync, logger)
    while True:
        try:
            week_day = datetime.now().isoweekday()
            if week_day != 6 and week_day != 7:
                sched.run_pending()
        except Exception as e:
            info = traceback.format_exc()
            logger.info(info)
            logger.info(repr(e))
        time.sleep(1)
