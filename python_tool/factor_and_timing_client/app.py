import dataclasses
import importlib
import logging
import os
import traceback
from concurrent.futures import Future
from queue import Empty, Queue
import argparse
import json
from .day_bar_copy import copy_day_bar
from .muti_trade_api import MultiTradeApi
from .rpc import RpcServer
from .client import JsqClient
from .common import *
from .signal_trade import SignalTrade
from .utils.AccountConfig import AccountConfig
from .utils.log_tool import LogTool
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

    def __init__(self):
        self.is_run = True
        self.scheduler = Scheduler()
        self.strategy_info = read_strategy_info()
        self.client = dict()
        self.mongo_client = pymongo.MongoClient(MONGO_URL)
        # logger
        self.log_tool = LogTool(f'{os.path.dirname(__file__)}/log', "main",
                                f"main_log_{datetime.datetime.now().strftime('%Y-%m-%d')}")
        self.logger = self.log_tool()
        self.signal_trade = SignalTrade(self.logger, self.mongo_client)
        self.signal_trade.init()
        self.init_account()
        time.sleep(1)
        # jsq client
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
            client_info['param'] = {}
            client_info['is_use_signal'] = info.get('is_use_signal', False)
            try:
                self.logger.info('info param: {}'.format(info['param']))
                client_info['param'] = json.loads(info['param'])
                self.logger.info('client_info param: {}'.format(client_info['param']))
            except Exception as ex:
                err_info = traceback.format_exc()
                self.logger.error(err_info)
                self.logger.error(ex)
            if client_info['is_use_signal']:
                self.signal_trade.add_trade_handle(strategy_name, client_info)
            self.client[strategy_name] = client_info

    def init_account(self):
        account_config = AccountConfig()
        account_config.init_account(['signal_day_mul_1'])
        api = MultiTradeApi(self.logger)
        for _, account_info in account_config.account_map.items():
            api.init_account(account_info)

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

    def get_day_pos(self, info) -> dict:
        client_handle = info['client_handle']
        strategy_handle = info['strategy_handle']
        param = info['param']
        account_info = client_handle.get_account()
        self.logger.info(f"get account_info:{account_info}")
        balance = account_info['pre_balance']
        if balance < 100:
            balance = account_info['balance']
        self.logger.info(f"get param:{param}")
        target_pos = strategy_handle.calc_target_pos(balance, param)
        return target_pos

    def get_signal_pos(self, info) -> dict:
        multi = 1
        if 'multi' in info.get('param'):
            multi = info.get('param').get('multi', 1)
        signal_pos = self.signal_trade.account_info.get_all_pos()
        self.logger.info(f"get signal_pos:{signal_pos}")
        for code, pos in signal_pos.items():
            signal_pos[code] = pos * multi
        return signal_pos

    def get_all_target_pos(self, info):
        target_pos = self.get_day_pos(info)
        self.logger.info(f"get target_pos:{target_pos}")
        if info['is_use_signal']:
            target_pos = sum_dict(target_pos, self.get_signal_pos(info))
            self.logger.info(f"final target_pos:{target_pos}")
        return target_pos

    def auction_order(self):
        for strategy_name, info in self.client.items():
            self.signal_trade.set_extra_pos(strategy_name, self.get_day_pos(info))
            client_handle = info['client_handle']
            target_pos = self.get_all_target_pos(info)
            client_handle.cancel_expire_code_pos(list(target_pos.keys()), self.ORDER_TYPE_AUCTION)
            for code, pos in target_pos.items():
                client_handle.auction_target_pos(code, pos)

    def open_order(self):
        for strategy_name, info in self.client.items():
            if info['is_use_signal']:
                self.signal_trade.set_extra_pos(strategy_name, self.get_day_pos(info))
            client_handle = info['client_handle']
            target_pos = self.get_all_target_pos(info)
            client_handle.cancel_expire_code_pos(list(target_pos.keys()), self.ORDER_TYPE_AUCTION)
            for code, pos in target_pos.items():
                client_handle.order_target_pos(code, pos)

    def init_task(self):
        self.scheduler.clear()
        self.scheduler.every('20:55:10').do(self.auction_order)
        self.scheduler.every('08:55:10').do(self.auction_order)
        # self.scheduler.every('21:00:15').do(self.open_order)
        # self.scheduler.every('09:00:15').do(self.open_order)
        self.scheduler.every('21:00:10').do(self.cancel_auction_order)
        self.scheduler.every('09:00:10').do(self.cancel_auction_order)

    def cancel_auction_order(self):
        for strategy_name, info in self.client.items():
            client_handle = info['client_handle']
            client_handle.cancel_strategy_auction_order()

    def run(self):
        self.logger.info("run")
        self.init_task()
        try:
            self.open_order()
            for strategy_name, info in self.client.items():
                if info['is_use_signal']:
                    self.signal_trade.set_extra_pos(strategy_name, self.get_day_pos(info))
                target_pos = self.get_all_target_pos(info)
                self.logger.info(target_pos)
        except Exception as ex:
            info = traceback.format_exc()
            self.logger.error(info)
            self.logger.error(ex)
        while self.is_run:
            self.scheduler_task()
            time.sleep(1)

    def clear_pos(self):
        for strategy_name, info in self.client.items():
            client_handle = info['client_handle']
            client_handle.cancel_expire_code_pos([], self.ORDER_TYPE_MATCH)
            # client_handle.cancel_expire_code_pos(code_list, self.ORDER_TYPE_AUCTION)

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
