# coding:utf-8
import json
import struct
import time
import traceback
from redis import ConnectionPool
import redis
import pandas as pd
from .config import g_mysql_data_config
from .utils.utils import get_brief_code
from .utils.sql_client import *
from .utils.namespace import route
import datetime


class MysqlAgent:
    def __init__(self, logger):
        self.client = sql_client(**g_mysql_data_config)
        self.data_map = dict()
        self.logger = logger
        self.start = time.perf_counter()

    def dump_date_to_db(self):
        data_df = pd.DataFrame(list(self.data_map.values()))
        data_df.drop(['turnover', 'window', 'end_time', 'p_delta', 'p_range',
                      'hit_close_OI','hit_open_OI','lift_close_OI','lift_open_OI'], axis=1)
        self.client.insert_data_frame(data_df, "t_volume_bar")

    @route('on_volume_bar')
    def on_volume_bar(self, volume_bar):
        try:
            if volume_bar['window'] != 100:
                return
            code = volume_bar['code']
            begin_time = datetime.datetime.strptime(volume_bar['begin_time'],'%Y%m%d %H:%M:%S')
            volume_bar['begin_time'] = begin_time.strftime('%Y-%m-%d %H:%M:%S')
            self.data_map[code] = volume_bar.copy()
            if time.perf_counter() - self.start > 1:
                self.dump_date_to_db()
                self.start = time.perf_counter()
        except Exception as e:
            self.logger.error(traceback.format_exc())
            self.logger.error(f"on_volume_bar send err")
