import importlib
import logging
import os
import sys
from concurrent.futures import Future
from queue import Empty, Queue
import argparse

from .mongdb_agent import MongoAgent
from .redis_spreed_volume_agent import RedisSpreedVolumeBathAgent
from .utils.client import JsqClient
from .utils.namespace import route
from .utils.schedule import Scheduler
from .utils.utils import read_strategy_info
import time


class CtaApp(object):
    def __init__(self, args_list):
        self.is_run = True
        # logger
        logging.basicConfig(level=logging.DEBUG
                            , filename=f'{os.path.dirname(__file__)}/log/strategy.log'
                            , filemode="a"
                            , format='[%(asctime)-15s][%(levelname)8s][%(name)s] - %(threadName)s - %(message)s'
                            , datefmt="%Y-%m-%d %H:%M:%S")
        self.logger = logging.getLogger('cta')
        # fh = logging.FileHandler(f'log/strategy.{self.strategy_id}.log',mode='a',encoding=None,delay=False)
        sh = logging.StreamHandler()
        fmt = logging.Formatter(
            '[%(asctime)-15s][%(levelname)8s][%(name)s]'
            ' - %(threadName)s - %(message)s')
        sh.setFormatter(fmt)
        self.logger.addHandler(sh)

        sh.setLevel(logging.INFO)
        self.logger.setLevel(logging.INFO)
        # jsq client
        self.client = JsqClient(logger=self.logger.getChild('client'))
        self.agent = RedisSpreedVolumeBathAgent(self.logger)
        self.client.register_call_func(self.agent)
        # 注册回调函数
        self.namespace = route.namespace(self)
        self.client_namespace = route.namespace(self.client)

    def run(self):
        self.logger.info("run")
        # 等待5秒后做操作
        self.client.subscriber_topic('on_batch_spreed_volume_bar')
        self.client.subscriber_topic('on_spreed_tick')
        self.client.subscriber_topic('on_spreed_minute_bar_batch')
        self.client.subscriber_topic('on_contact_index_bar')
        while True:
            time.sleep(1)

    @route('shutdown')
    def shutdown(self):
        self.is_run = False
