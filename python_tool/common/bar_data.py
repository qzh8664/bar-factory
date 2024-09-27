import re

import numpy as np
import pandas as pd
import os
import time
import datetime
import importlib
from dateutil.relativedelta import relativedelta
from utils.common import *

from .common import get_top_dir


class bar_data:
    def __init__(self, mongo_client):
        self.store_path = os.path.join(os.path.abspath(get_top_dir(__file__, 2)),
                                       'h5_data', 'day_bar_factor.h5')
        self.store_path_parse = os.path.join(os.path.abspath(get_top_dir(__file__, 2)),
                                             'h5_data', 'day_bar_parse.h5')
        print(self.store_path)
        self.store = pd.HDFStore(self.store_path)
        self.key = 'latest_date'
        self.store_key = 'day_bar_data'
        self.default_begin_date = '2012-01-01'
        self.effect_code_set = set()
        self.day_effect_code_list = dict()
        self.mongo_client = mongo_client
        self.minus_bar_date = pd.DataFrame()

    def get_brief_code(code):
        model = re.compile('[0-9]+')
        pos = model.search(code).span()
        return code[0:pos[0]]

    def load_day_bar(self, begin_date):
        print(f'load_day_bar begin {begin_date}')
        day_bar_info = self.mongo_client['share_db']['day_bar'] \
            .find({'trade_date': {'$gt': begin_date}}, {'_id': 0})
        day_bar_list = list(day_bar_info)
        if len(day_bar_list) > 0:
            day_bar_date = pd.DataFrame(day_bar_list)
            day_bar_date = day_bar_date.copy().sort_values(by=['code', 'trade_date'], ascending=[True, True])
            day_bar_date = day_bar_date.loc[day_bar_date['trade_date'] > begin_date].copy()
            latest_date = day_bar_date['trade_date'].max()
            self.store.append(self.store_key, day_bar_date)
            df_new_date = pd.DataFrame([[latest_date]], columns=['date'])
            self.store.append(self.key, df_new_date, data_columns=['date'], append=False)
            day_bar_info = self.get_day_bar()
            day_bar_info = day_bar_info.sort_values(by=['code', 'trade_date'])
            day_bar_info = day_bar_info.reset_index(drop=True)
            self.store.append(self.store_key, day_bar_info, append=False)
        print('load_day_bar end')

    def get_day_effect_code_list(self, trade_date):
        if trade_date in self.day_effect_code_list:
            return self.day_effect_code_list[trade_date]
        else:
            return None

    def load_all_day_bar(self):
        # 增量的更新数据
        temp = self.store.keys()
        key = '/' + self.key
        if key in temp:
            df_new_date = self.store.get(self.key)
            latest_date = df_new_date.iloc[0]['date']
        else:
            latest_date = self.default_begin_date
        self.load_day_bar(latest_date)
        # self.load_day_bar(self.default_begin_date)

    def get_day_bar(self):
        key = '/' + self.store_key
        return self.store.get(key)

    def set_parse_day_bar(self, df):
        key = '/' + self.store_key
        day_bar_info = df.reset_index(drop=True)
        store_parse = pd.HDFStore(self.store_path_parse)
        store_parse.append(key, day_bar_info, append=False)

    def get_parse_day_bar(self):
        key = '/' + self.store_key
        store_parse = pd.HDFStore(self.store_path_parse)
        return store_parse.get(key)
