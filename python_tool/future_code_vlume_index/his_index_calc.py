import datetime
import importlib
import logging
import os
import sys
from concurrent.futures import Future
from queue import Empty, Queue
import argparse
import pymongo as py
from index_calc import IndexCalc
from utils.config import model_url
from utils.client import JsqClient
from utils.namespace import route
from utils.schedule import Scheduler
from utils.utils import read_strategy_info
import time

# logger
logging.basicConfig(level=logging.DEBUG
                    , filename=f'{os.path.dirname(__file__)}/log/strategy.log'
                    , filemode="a"
                    , format='[%(asctime)-15s][%(levelname)8s][%(name)s] - %(threadName)s - %(message)s'
                    , datefmt="%Y-%m-%d %H:%M:%S")
logger = logging.getLogger('cta')
# fh = logging.FileHandler(f'log/strategy.{self.strategy_id}.log',mode='a',encoding=None,delay=False)
sh = logging.StreamHandler()
fmt = logging.Formatter(
    '[%(asctime)-15s][%(levelname)8s][%(name)s]'
    ' - %(threadName)s - %(message)s')
sh.setFormatter(fmt)
logger.addHandler(sh)

sh.setLevel(logging.INFO)
logger.setLevel(logging.INFO)
# jsq client
agent = IndexCalc(logger)
begin_day_str = '20240201'
begin_day = datetime.datetime.strptime(begin_day_str, '%Y%m%d')
pros = []
cpu_count = os.cpu_count()
collection = py.MongoClient(model_url).get_database('share_db').get_collection('volume_bar')
while True:
    cur = begin_day.strftime('%Y-%m-%d')
    print(f"begin load {cur}")
    week_day = begin_day.isoweekday()
    if week_day == 6 or week_day == 7:
        begin_day = begin_day + datetime.timedelta(days=1)
        continue
    results = collection.find({'trade_date': begin_day.strftime('%Y-%m-%d'), 'window': 1})
    print(f"end load {cur}")
    for result in results:
        del result['_id']
        result['trade_date'] = datetime.datetime.strptime(result['trade_date'], '%Y-%m-%d').strftime('%Y%m%d')
        result['begin_time'] = result['begin_time'].strftime('%Y%m%d %H:%M:%S')
        result['end_time'] = result['end_time'].strftime('%Y%m%d %H:%M:%S')
        result['open_interest'] = result['openint']
        agent.on_volume_bar(result)
    print(f"end calc {cur}")
    begin_day = begin_day + datetime.timedelta(days=1)
