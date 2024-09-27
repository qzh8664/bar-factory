import dataclasses
import importlib
import logging
import os
import traceback
from .client import JsqClient
from .common import *
from .signal_trade import SignalTrade
from .utils.namespace import route
from .utils.schedule import Scheduler
from .utils.signal_hub import SignalHub, MQConfig, Signal, TradeOffsetType, DirectionType, MsgStatus
from .utils.utils import read_strategy_info
import time
import datetime
import os
from .utils.account_info import *
import pymongo


class CtaApp(object):
    ORDER_TYPE_MATCH = "match"
    ORDER_TYPE_AUCTION = "auction"
    trade_session_time = [{'begin': "09:00:00", 'end': "11:30:00"},
                          {'begin': "13:00:00", 'end': "15:31:00"},
                          {'begin': "21:00:00", 'end': "23:00:00"},
                          {'begin': "23:01:00", 'end': "23:59:00"},
                          {'begin': "00:00:00", 'end': "02:30:00"}]
    account_info: AccountInfo

    def __init__(self):
        self.is_run = True
        self.scheduler = Scheduler()
        self.strategy_info = read_strategy_info()
        self.client = dict()
        self.all_code_set = set()
        self.mongo_client = pymongo.MongoClient(MONGO_URL)
        # logger
        logging.basicConfig(level=logging.DEBUG,
                            filename=f'{os.path.dirname(__file__)}/log/strategy.log',
                            filemode="a",
                            format='[%(asctime)-15s][%(levelname)8s][%(name)s] - %(threadName)s - %(message)s',
                            datefmt="%Y-%m-%d %H:%M:%S")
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
        self.signal_trade = SignalTrade(self.logger, self.mongo_client)
        self.signal_trade.init()

        # jsq client
        print('begin init JsqClient')
        for strategy_name, info in self.strategy_info.items():
            client_info = dict()
            strategy_account = info["account"]
            strategy_python = info["strategy_python"]
            client_info['client_handle'] = JsqClient(strategy_account,
                                                     strategy_name,
                                                     logger=self.logger.getChild('client'))
            strategy_path = os.path.split(os.path.dirname(__file__))[-1]
            strategy_mod = importlib.import_module(f'.{strategy_python}', package=f'{strategy_path}.strategy')
            client_info['strategy_handle'] = strategy_mod.Strategy(self.logger.getChild(strategy_name), self.client)
            client_info['param'] = info['param']
            if 'is_use_signal' in info:
                if info['is_use_signal']:
                    self.signal_trade.add_trade_handle(client_info['client_handle'])
            self.client[strategy_name] = client_info

    def is_trade_time(self):
        now_str = datetime.datetime.now().strftime('%H:%M')
        for session in self.trade_session_time:
            if session['begin'] < now_str < session['end']:
                return True
        return False

    def scheduler_task(self):
        """
        定时任务调用
        :return:
        """
        self.scheduler.run_pending()

    def init_task(self):
        self.scheduler.clear()

    def run(self):
        self.logger.info("run")
        self.init_task()
        while self.is_run:
            self.scheduler_task()
            time.sleep(1)

    @route('shutdown')
    def shutdown(self):
        for strategy_name, info in self.client.items():
            client_handle = info['client_handle']
            client_handle.stop()
        self.is_run = False

    def test(self):
        date = Signal()
        date.requestId = 'GbMEp0im-1703505986_77_19-                 183'
        date.strategyName = 'DoubleVuman#M3M15_4'
        date.exchange = 'DCE'
        date.symbolName = 'ru2405'
        date.trade = 2
        date.direction = 2
        date.handCount = 1
        date.type = 3
        date.openPrice = None
        date.stopPrice = None
        date.takeProfitPrice = None
        date.ykAmount = None
        date.ykPoints = None
        date.remarks = None
        date.closePrice = 3351.0
        date.openPositionTime = None
        date.operationTime = '2023-12-26 11:43:58'
        self.signal_trade.on_trade_signal(date)
