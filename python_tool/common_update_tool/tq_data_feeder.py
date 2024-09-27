import math
import os
import requests
import json
import pymongo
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

TQ_USERNAME = 'xinyundao'
TQ_PASSWORD = 'xyd123'


class TqDatafeeder:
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
                                                                      'GFEX', 'CZCE'])

    def query_symbol_detail(self):
        self.logger.info("begin query_symbol_task")
        future_list = self._query_all_future()
        symbol_info = self.api.query_symbol_info(future_list)
        self.logger.info(f"symbol_info sharpe{symbol_info.shape}")
        symbol_info_copy = symbol_info.copy()
        symbol_info_copy.drop(['strike_price', 'underlying_symbol', 'last_exercise_datetime',
                               'exercise_year', 'exercise_month', 'option_class'], axis=1, inplace=True)
        symbol_info_copy['code'] = symbol_info_copy['instrument_id'].apply(lambda x: x.split('.')[1])
        symbol_info_copy.drop(['instrument_id'], axis=1, inplace=True)
        self.logger.info("end query_symbol_task")
        return symbol_info_copy
