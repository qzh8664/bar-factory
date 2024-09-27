import pymongo
import datetime
import json
import struct
import time
import traceback
from redis import ConnectionPool
import redis
import pandas as pd
from .config import g_mysql_data_config
import threading
from .utils.namespace import route
import datetime

MONGODB_URL = 'mongodb://xyd_quant:9hYiAs21@101.132.26.122:27017/?authMechanism=DEFAULT'
MONGODB = 'vbar_factordb'
COLLECTION = 'volume_bar'


class MongoAgent:
    def __init__(self, logger):
        self.client = pymongo.MongoClient(MONGODB_URL)
        self.data_list = list()
        self.logger = logger
        self.lock = threading.Lock()

    def dump_date_to_db(self, volume_bar_data):
        collection = self.client.get_database(MONGODB).get_collection(COLLECTION)
        collection.insert(volume_bar_data)

    def get_and_clear(self):
        self.lock.acquire()
        self.lock.release()

    def push_data(self, volume_bar_data):
        self.lock.acquire()
        self.data_list.append(volume_bar_data)
        self.lock.release()

    @route('on_volume_bar')
    def on_volume_bar(self, volume_bar):
        try:
            start = time.perf_counter()
            begin_time = datetime.datetime.strptime(volume_bar['begin_time'], '%Y%m%d %H:%M:%S')
            end_time = datetime.datetime.strptime(volume_bar['end_time'], '%Y%m%d %H:%M:%S')
            volume_bar['begin_time'] = begin_time
            volume_bar['end_time'] = end_time
            self.dump_date_to_db(volume_bar)
            self.logger.info(f'{time.perf_counter() - start}')
        except Exception as e:
            self.logger.error(traceback.format_exc())
            self.logger.error(f"on_volume_bar send err")
