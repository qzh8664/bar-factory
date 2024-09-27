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


class RedisAgent:
    def __init__(self, logger):
        # self.pool = ConnectionPool(host='1.94.16.48', port=6379, max_connections=10,
        #                            decode_responses=True, password='Y75ATUCD12z')
        # self.rc = redis.StrictRedis(connection_pool=self.pool)
        self.rc = redis.StrictRedis(host='1.94.16.48', port='6379', db=3, password='Y75ATUCD12z')
        self.logger = logger

    @route('on_volume_bar')
    def on_volume_bar(self, volume_bar):
        start = time.perf_counter()
        try:
            if volume_bar['window'] != 100:
                return
            code = volume_bar['code']
            is_domain = volume_bar['is_domain']
            if is_domain != 1:
                return
            volume = volume_bar['volume']
            open_price = volume_bar['open']
            close = volume_bar['close']
            low = volume_bar['low']
            high = volume_bar['high']
            end_time_str = volume_bar['begin_time']
            end_time = datetime.datetime.strptime(end_time_str, '%Y%m%d %H:%M:%S').timestamp()
            buffer = {'time': end_time,
                      'open': open_price,
                      'high': high,
                      'low': low,
                      'close': close,
                      'volume': volume,
                      'hit_OI_volume': volume_bar['hit_OI_volume'],
                      'hit_volume': volume_bar['hit_volume'],
                      'lift_OI_volume': volume_bar['lift_OI_volume'],
                      'lift_volume': volume_bar['lift_volume']}
            exchange = volume_bar['exchange']
            channel_name = f'{exchange}.{code}.VOL_BAR'
            data = {'msgType': 2, 'symbolName': channel_name, 'data': buffer}
            pub_start = time.perf_counter()
            ret = self.rc.publish(channel_name, json.dumps(data))
            self.logger.info(f'publish time :{time.perf_counter() - pub_start}')
            self.logger.info(f" publish channel_name:{channel_name} data:{buffer} ret:{ret}")
            # if is_domain == 1:
            #     symbol = get_brief_code(code)
            #     channel_name = f'{exchange}.{symbol}888.VOL_BAR'
            #     data['symbolName'] = channel_name
            #     self.rc.publish(channel_name, json.dumps(data))
        except Exception as e:
            self.logger.error(traceback.format_exc())
            self.logger.error(f"on_volume_bar send err")
        self.logger.info(f'on_volume_bar time :{time.perf_counter() - start}')
