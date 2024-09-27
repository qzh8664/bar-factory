# coding:utf-8
import json
import struct
import time
import traceback
from redis import ConnectionPool
import redis
from .utils.utils import get_brief_code

from .utils.namespace import route
import datetime


class RedisBathAgent:
    REMOVE_KEY_LIST = ['trade_date', 'code', 'begin_time',
                       'end_time', 'exchange', 'open_interest',
                       'turnover', 'symbol', 'is_domain', 'window']

    def __init__(self, logger):
        self.rc = redis.StrictRedis(host='1.94.16.48', port='6379', db=3, password='Y75ATUCD12z')
        self.logger = logger
        self.channel_set = set()

    def on_update_channel_set(self, channel_name):
        if channel_name not in self.channel_set:
            self.channel_set.add(channel_name)
            if len(self.channel_set) > 50:
                self.rc.set('VBar.batch.channels', ','.join(self.channel_set))
                self.logger.info(f'set VBar.batch.channels :{self.channel_set}')

    @route('on_batch_volume_bar')
    def on_batch_volume_bar(self, volume_bar):
        start = time.perf_counter()
        try:
            code = volume_bar['code']
            exchange = volume_bar['exchange']
            detail_list = volume_bar['detail']
            channel_name = f'{exchange}.{code}.VOL_BAR.batch'
            self.on_update_channel_set(channel_name)
            for detail in detail_list:
                data_detail = detail['data']
                begin_time_str = data_detail['begin_time']
                data_detail['time'] = datetime.datetime.strptime(begin_time_str, '%Y%m%d %H:%M:%S').timestamp()
                [data_detail.pop(i) for i in self.REMOVE_KEY_LIST]
            pub_start = time.perf_counter()
            ret = self.rc.publish(channel_name, json.dumps(detail_list))
            self.logger.info(f'publish time :{time.perf_counter() - pub_start}')
            self.logger.info(f" publish channel_name:{channel_name} data:{detail_list} ret:{ret}")
        except Exception as e:
            self.logger.error(traceback.format_exc())
            self.logger.error(f"on_volume_bar send err")
        self.logger.info(f'on_volume_bar time :{time.perf_counter() - start}')
