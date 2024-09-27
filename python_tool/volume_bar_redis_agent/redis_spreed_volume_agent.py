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


class RedisSpreedVolumeBathAgent:
    REMOVE_KEY_LIST = ['begin_time', 'end_time']

    def __init__(self, logger):
        self.rc = redis.StrictRedis(host='1.94.16.48', port='6379', db=3, password='Y75ATUCD12z')
        self.logger = logger
        self.vbar_channel_set = set()
        self.tbar_channel_set = set()
        self.index_vbar_channel_set = set()

    def on_update_vbar_channel_set(self, channel_name):
        if channel_name not in self.vbar_channel_set:
            self.vbar_channel_set.add(channel_name)
            self.rc.set('spreed.VBar.batch.channels', ','.join(self.vbar_channel_set))
            self.logger.info(f'set VBar.batch.channels :{self.vbar_channel_set}')

    def on_update_tbar_channel_set(self, channel_name):
        if channel_name not in self.tbar_channel_set:
            self.tbar_channel_set.add(channel_name)
            self.rc.set('spreed.TBar.batch.channels', ','.join(self.tbar_channel_set))
            self.logger.info(f'set VBar.batch.channels :{self.tbar_channel_set}')

    def on_update_index_vbar_channel_set(self, channel_name):
        if channel_name not in self.index_vbar_channel_set:
            self.index_vbar_channel_set.add(channel_name)
            self.rc.set('VBar.Index.batch.channels', ','.join(self.index_vbar_channel_set))
            self.logger.info(f'set VBar.Index.batch.channels :{self.index_vbar_channel_set}')

    @route('on_batch_spreed_volume_bar_batch')
    def on_batch_volume_bar(self, volume_bar_list):
        start = time.perf_counter()
        try:
            if len(volume_bar_list) == 0:
                return
            symbol = volume_bar_list[0]['data']['symbolName']
            channel_name = f'XYD.{symbol}.batch'
            self.on_update_vbar_channel_set(channel_name)
            for detail in volume_bar_list:
                data_detail = detail['data']
                begin_time_str = data_detail['begin_time']
                data_detail['time'] = datetime.datetime.strptime(begin_time_str, '%Y%m%d %H:%M:%S').timestamp()
                [data_detail.pop(i) for i in self.REMOVE_KEY_LIST]
            pub_start = time.perf_counter()
            ret = self.rc.publish(channel_name, json.dumps(volume_bar_list))
            self.logger.info(f'publish time :{time.perf_counter() - pub_start}')
            self.logger.info(f" publish channel_name:{channel_name} data:{volume_bar_list} ret:{ret}")
        except Exception as e:
            self.logger.error(traceback.format_exc())
            self.logger.error(f"on_volume_bar send err")
        self.logger.info(f'on_volume_bar time :{time.perf_counter() - start}')

    @route('on_spreed_tick')
    def on_spreed_tick(self, spreed_tick):
        start = time.perf_counter()
        try:
            code = spreed_tick['InstId']
            channel_name = f'S|XYD.{code}'
            # self.on_update_channel_set(channel_name)
            pub_start = time.perf_counter()
            self.rc.publish(channel_name, json.dumps(spreed_tick))
            self.logger.info(f'publish time :{time.perf_counter() - pub_start}')
        except Exception as e:
            self.logger.error(traceback.format_exc())
            self.logger.error(f"on_volume_bar send err")
        # self.logger.info(f'on_volume_bar time :{time.perf_counter() - start}')

    @route('on_spreed_minute_bar_batch')
    def on_time_bar(self, time_bar_list):
        start = time.perf_counter()
        try:
            if len(time_bar_list) == 0:
                return
            symbol = time_bar_list[0]['data']['symbolName']
            channel_name = f'XYD.{symbol}.batch'
            self.on_update_tbar_channel_set(channel_name)
            for detail in time_bar_list:
                data_detail = detail['data']
                begin_time_str = data_detail['datetime']
                data_detail['time'] = datetime.datetime.strptime(begin_time_str, '%Y%m%d %H:%M:%S').timestamp()
                # [data_detail.pop(i) for i in self.REMOVE_KEY_LIST]
            pub_start = time.perf_counter()
            ret = self.rc.publish(channel_name, json.dumps(time_bar_list))
            self.logger.info(f'publish time :{time.perf_counter() - pub_start}')
            self.logger.info(f" publish channel_name:{channel_name} data:{time_bar_list} ret:{ret}")
        except Exception as e:
            self.logger.error(traceback.format_exc())
            self.logger.error(f"on_time_bar send err")
        self.logger.info(f'on_time_bar time :{time.perf_counter() - start}')

    @route('on_contact_index_bar')
    def on_contact_index_bar(self, volume_bar):
        start = time.perf_counter()
        try:
            self.logger.info(volume_bar)
            symbol = volume_bar['data']['code']
            exchange = volume_bar['data']['exchange']
            channel_name = f'{exchange}.{symbol}.VOL_BAR'
            self.on_update_index_vbar_channel_set(channel_name)
            ret = self.rc.publish(channel_name, json.dumps(volume_bar))
            self.logger.info(f" publish channel_name:{channel_name} data:{volume_bar} ret:{ret}")
        except Exception as e:
            self.logger.error(traceback.format_exc())
            self.logger.error(f"on_time_bar send err")
        self.logger.info(f'on_time_bar time :{time.perf_counter() - start}')

    @route('on_contact_index_bar_batch')
    def on_contact_index_bar_batch(self, volume_bar_list):
        start = time.perf_counter()
        try:
            if len(volume_bar_list) == 0:
                return
            symbol = volume_bar_list[0]['data']['code']
            exchange = volume_bar_list[0]['data']['exchange']
            channel_name = f'{exchange}.{symbol}.VOL_BAR.batch'
            for detail in volume_bar_list:
                data_detail = detail['data']
                begin_time_str = data_detail['begin_time']
                data_detail['time'] = datetime.datetime.strptime(begin_time_str, '%Y%m%d %H:%M:%S').timestamp()
                [data_detail.pop(i) for i in self.REMOVE_KEY_LIST]
            self.on_update_index_vbar_channel_set(channel_name)
            ret = self.rc.publish(channel_name, json.dumps(volume_bar_list))
            self.logger.info(f" publish channel_name:{channel_name} data:{volume_bar_list} ret:{ret}")
        except Exception as e:
            self.logger.error(traceback.format_exc())
            self.logger.error(f"on_time_bar send err")
        self.logger.info(f'on_time_bar time :{time.perf_counter() - start}')

