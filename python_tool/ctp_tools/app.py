import importlib
import logging
import os
import sys
from concurrent.futures import Future
from queue import Empty, Queue
import argparse
from .rpc import RpcServer
from .client import JsqClient
from .utils.namespace import route
from .utils.schedule import Scheduler
from .utils.utils import read_strategy_info
import time


class CtaApp(object):
    def __init__(self, args_list):
        type_list = ['close_all', 'order', 'auction']
        self.is_run = True
        self.strategy_id = args_list.strategy
        self.op_type = args_list.type
        if self.op_type not in type_list:
            msg = f'please set the type in {type_list}'
            print(msg)
            raise ValueError(msg)
        if self.op_type != 'close_all' and \
                (args_list.volume is None or args_list.code is None):
            print(f'please set the -c code and -v volume for open or close')
            raise ValueError()
        self.code = ""
        self.volume = 0
        if self.op_type != 'close_all':
            self.code = args_list.code
            self.volume = args_list.volume
        self.strategy_info = read_strategy_info(self.strategy_id)
        if self.strategy_info is None:
            print(f'can\'t get strategy_info for strategy:{self.strategy_id}')
            raise ValueError()
        self.debug = self.strategy_info['debug']
        self.source_name = self.strategy_info['source_name']
        self.strategy_account = self.strategy_info['account']
        self.strategy_python = self.strategy_info['strategy_python']
        self.rpc_port = self.strategy_info['rpc_port']
        if "type" in self.strategy_info:
            self.type = self.strategy_info["type"]
        else:
            self.type = ""
        # logger
        logging.basicConfig(level=logging.DEBUG
                            , filename=f'{os.path.dirname(__file__)}/log/strategy.{self.strategy_id}.log'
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

        if self.debug:
            sh.setLevel(logging.DEBUG)
            self.logger.setLevel(logging.DEBUG)
        else:
            sh.setLevel(logging.INFO)
            self.logger.setLevel(logging.INFO)
        # jsq client
        print('begin init JsqClient')
        self.client = JsqClient(self.source_name,
                                self.strategy_account,
                                self.strategy_id,
                                logger=self.logger.getChild('client'))
        # strategy_path = os.path.split(os.path.dirname(__file__))[-1]
        # strategy_mod = importlib.import_module(f'.{self.strategy_python}', package=f'{strategy_path}.strategy')
        # self.strategy = strategy_mod.Strategy(self.logger.getChild(self.strategy_id), self.client)
        # self.client.register_call_func(self.strategy)
        # 注册回调函数
        self.namespace = route.namespace(self)
        self.client_namespace = route.namespace(self.client)

    def run(self):
        self.logger.info("run")
        # 等待5秒后做操作
        time.sleep(3)
        # self.client.req_on_open()
        # time.sleep(5)
        # sys.exit(0)
        if self.op_type == 'close_all':
            strategy_pos = self.client.get_all_strategy_position_value()
            for key, value in strategy_pos.items():
                if abs(value) > 0:
                    self.client.insert_match_smart_order(key, -value)
                else:
                    self.logger.info(f"code:{key} volume:{value} no need to close")
        elif self.op_type == 'order':
            self.client.subscribe(self.code)
            time.sleep(1)
            self.client.insert_match_smart_order(self.code, self.volume)
        elif self.op_type == 'auction':
            time.sleep(1)
            self.client.auction_target_pos(self.code, self.volume)
        self.shutdown()
        time.sleep(2)
        sys.exit(0)

    @route('shutdown')
    def shutdown(self):
        self.client.stop()
        self.is_run = False

    def handle_rpc_request(self, cmd, kwargs):
        try:
            f = self.namespace.get(cmd)
            if f is None:
                f = self.client_namespace.get(cmd)
                if f is None:
                    return f"{cmd} doesn't exist"
                else:
                    return f(**kwargs)
            else:
                return f(**kwargs)
        except Exception as exc:
            return exc
