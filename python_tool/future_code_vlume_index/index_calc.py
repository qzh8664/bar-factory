import json
import traceback

import numpy as np
import pymongo as py
from datetime import datetime

import redis
from utils.namespace import route
from utils.config import model_url, g_window_list
from utils.db_queue import DbQueue
from utils.effect_trade_code import EffectTradeCode
from utils.utils import get_brief_code
import pandas as pd


class VolumeBar:
    domain_code_bar = list()
    other_code_bar = list()


# 自定义序列化方式
def transform_np_value(np_dict: dict):
    for key, value in np_dict.items():
        if isinstance(value, np.integer):
            np_dict[key] = int(value)
        elif isinstance(value, np.floating):
            np_dict[key] = float(value)


class IndexCalc(object):
    def __init__(self, logger):
        self.rc = redis.StrictRedis(host='1.94.16.48', port='6379', db=3, password='Y75ATUCD12z')
        self.mongo = py.MongoClient(model_url)
        self.db_queue = DbQueue(self.mongo)
        effect_code = EffectTradeCode()
        effect_code.init(self.mongo, datetime.now().strftime('%Y%m%d'))
        self.effect_code_set = set([value for k, value in effect_code.symbol_dict.items()])
        self.index_dict = {}
        self.logger = logger

    def dump_queue(self):
        self.db_queue.dump_queue_to_db()

    def calc_index_and_publish(self, symbol_bar, volume_bar, brief_code, window):
        begin_time = symbol_bar['main_code'][0]['begin_time']
        trade_date = symbol_bar['main_code'][0]['trade_date']
        trade_date = datetime.strptime(trade_date, '%Y%m%d').strftime('%Y-%m-%d')
        end_time = symbol_bar['main_code'][-1]['end_time']
        dur_sec = 0
        for bar in symbol_bar['main_code']:
            dur_sec += bar['dur_sec']
        symbol_bar['other_code'].extend(symbol_bar['main_code'])
        df = pd.DataFrame(symbol_bar['other_code'])
        df = df.groupby(['code']).agg(
            {'high': 'max', 'low': 'min', 'open': 'first', 'close': 'last', 'volume': 'sum',
             'turnover': 'max', 'open_interest': 'sum', 'lift_volume': 'sum',
             'hit_volume': 'sum', 'lift_OI_volume': 'sum', 'hit_OI_volume': 'sum',
             'lift_open_OI': 'sum', 'hit_open_OI': 'sum', 'lift_close_OI': 'sum',
             'hit_close_OI': 'sum'})
        data = {'begin_time': begin_time,
                'end_time': end_time,
                'trade_date': trade_date,
                'window': window,
                'exchange': volume_bar['exchange'],
                'code': f'{brief_code}999',
                'high': round((df['high'] * df['volume']).sum() / df['volume'].sum(), 2),
                'low': round((df['low'] * df['volume']).sum() / df['volume'].sum(), 2),
                'open': round((df['open'] * df['volume']).sum() / df['volume'].sum(), 2),
                'close': round((df['close'] * df['volume']).sum() / df['volume'].sum(), 2),
                'volume': df['volume'].sum(),
                'turnover': df['turnover'].sum(),
                'open_interest': df['open_interest'].sum(),
                'dur_sec': dur_sec,
                'lift_volume': df['lift_volume'].sum(),
                'hit_volume': df['hit_volume'].sum(),
                'lift_OI_volume': df['lift_OI_volume'].sum(),
                'hit_OI_volume': df['hit_OI_volume'].sum(),
                'lift_open_OI': df['lift_open_OI'].sum(),
                'hit_open_OI': df['hit_open_OI'].sum(),
                'lift_close_OI': df['lift_close_OI'].sum(),
                'hit_close_OI': df['hit_close_OI'].sum()
                }
        transform_np_value(data)
        # self.db_queue.indev_volume_bar(data)
        self.db_queue.push('index_volume_bar', data)
        channel_name = f'{brief_code}999.VOL_BAR'
        pub_date = {'data': data, 'period': f'{window}m'}
        self.logger.info(f" publish channel_name:{channel_name} data:{pub_date}")
        ret = self.rc.publish(channel_name, json.dumps(pub_date))

    def calc_temp_index_push(self, symbol_bar, volume_bar, brief_code, window):
        if len(symbol_bar['main_code']) == 0:
            return
        begin_time = symbol_bar['main_code'][0]['begin_time']
        trade_date = symbol_bar['main_code'][0]['trade_date']
        trade_date = datetime.strptime(trade_date, '%Y%m%d').strftime('%Y-%m-%d')
        end_time = symbol_bar['main_code'][-1]['end_time']
        dur_sec = 0
        for bar in symbol_bar['main_code']:
            dur_sec += bar['dur_sec']
        calc_temp = symbol_bar['other_code'].copy()
        calc_temp.extend(symbol_bar['main_code'])
        df = pd.DataFrame(calc_temp)
        df = df.groupby(['code']).agg(
            {'high': 'max', 'low': 'min', 'open': 'first', 'close': 'last', 'volume': 'sum',
             'turnover': 'max', 'open_interest': 'sum', 'lift_volume': 'sum',
             'hit_volume': 'sum', 'lift_OI_volume': 'sum', 'hit_OI_volume': 'sum',
             'lift_open_OI': 'sum', 'hit_open_OI': 'sum', 'lift_close_OI': 'sum',
             'hit_close_OI': 'sum'})
        data = {'begin_time': begin_time,
                'end_time': end_time,
                'trade_date': trade_date,
                'window': window,
                'exchange': volume_bar['exchange'],
                'code': f'{brief_code}999',
                'high': round((df['high'] * df['volume']).sum() / df['volume'].sum(), 2),
                'low': round((df['low'] * df['volume']).sum() / df['volume'].sum(), 2),
                'open': round((df['open'] * df['volume']).sum() / df['volume'].sum(), 2),
                'close': round((df['close'] * df['volume']).sum() / df['volume'].sum(), 2),
                'volume': df['volume'].sum(),
                'turnover': df['turnover'].sum(),
                'open_interest': df['open_interest'].sum(),
                'dur_sec': dur_sec,
                'lift_volume': df['lift_volume'].sum(),
                'hit_volume': df['hit_volume'].sum(),
                'lift_OI_volume': df['lift_OI_volume'].sum(),
                'hit_OI_volume': df['hit_OI_volume'].sum(),
                'lift_open_OI': df['lift_open_OI'].sum(),
                'hit_open_OI': df['hit_open_OI'].sum(),
                'lift_close_OI': df['lift_close_OI'].sum(),
                'hit_close_OI': df['hit_close_OI'].sum()
                }
        transform_np_value(data)
        channel_name = f'{brief_code}999.VOL_BAR'
        pub_date = {'data': data, 'period': f'{window}m'}
        self.logger.info(f" publish channel_name:{channel_name} data:{pub_date}")
        ret = self.rc.publish(channel_name, json.dumps(pub_date))

    @route('on_volume_bar')
    def on_volume_bar(self, volume_bar):
        try:
            # self.logger.info(f'main code si window:{volume_bar}')
            if volume_bar['window'] != 1:
                return
            code = volume_bar['code']
            brief_code = get_brief_code(code)
            end_time = str()
            for window in g_window_list:
                if window not in self.index_dict:
                    self.index_dict[window] = dict()
                window_bar = self.index_dict[window]
                if brief_code not in window_bar:
                    window_bar[brief_code] = {'main_code': list(), 'other_code': list()}
                if code in self.effect_code_set:
                    window_bar[brief_code]['main_code'].append(volume_bar)
                    end_time = volume_bar['end_time'][9:]
                else:
                    window_bar[brief_code]['other_code'].append(volume_bar)
                length = len(window_bar[brief_code]['main_code'])
                if length >= window or end_time in ['23:00:00', '01:00:00', '02:30:00', '15:00:00', '15:15:00']:
                    self.calc_index_and_publish(window_bar[brief_code], volume_bar, brief_code, window)
                    window_bar[brief_code]['main_code'].clear()
                    window_bar[brief_code]['other_code'].clear()
                else:
                    self.calc_temp_index_push(window_bar[brief_code], volume_bar, brief_code, window)
        except Exception as e:
            self.logger.error(traceback.format_exc())
            self.logger.error(f"on_volume_bar  err:{e}")
