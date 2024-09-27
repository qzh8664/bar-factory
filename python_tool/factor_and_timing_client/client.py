import time
import logging
from os import environ
from os.path import abspath, expanduser
from functools import partial
from threading import RLock, Thread, Event
from datetime import datetime

import zmq
import msgpack

from .common import TRADE_SERVER_URL, TRADE_PUB_URL
from .utils.namespace import route
from .utils.schedule import Scheduler
from .bar_maker import BarMaker

HOME = abspath(expanduser(environ.get('JSQPY_HOME') or '~/.jsqpy'))


class ClientError(Exception):

    def __init__(self, reason):
        super().__init__(reason)
        self.reason = reason


BUY = '0'
SELL = '1'


# 请求者
class Requestor(object):
    socket = None

    def __init__(self, uri, timeout, logger):
        self.logger = logger
        self.uri = uri
        self.timeout = timeout
        self.lock = RLock()
        self.reset()

    def reset(self):
        self.close()
        print(f'connect to:{self.uri}')
        ctx = zmq.Context()
        self.socket = ctx.socket(zmq.REQ)
        self.socket.setsockopt(zmq.LINGER, 500)
        self.socket.setsockopt(zmq.SNDTIMEO, 500)
        self.socket.connect(self.uri)

    def close(self):
        if self.socket is not None:
            self.socket.close()
            self.socket = None

    def call(self, cmd, *args, **kwargs):
        data = {"args": args, "kwargs": kwargs}
        request = [cmd.encode(), msgpack.packb(data)]
        with self.lock:
            self.socket.send_multipart(request)
            if self.socket.poll(timeout=self.timeout):
                raw_data = self.socket.recv()
                data = msgpack.unpackb(raw_data, raw=False)
                self.logger.info(f'call [{cmd}] return data: {data}')
                if data['status'] == 'ok':
                    return data['data']
                else:
                    raise ClientError(data['reason'])
            else:
                self.reset()
                raise ClientError('无法连接到柜台，请确认柜台是否正常启动')


# 订阅者
class Subscriber(object):
    socket = None

    def __init__(self, uri, timeout, master,
                 # call_back_func,
                 thread_func, logger=None):
        self.master = master
        self.uri = uri
        self.name_rout = route.namespace(master)
        self.timeout = timeout
        self.lock = RLock()
        self.thread = None
        self.running = False
        self.logger = logger
        self.reset()
        self.call_back_func = None
        if thread_func is None:
            self.logger.info('thread_func is Nonethread_func is None')
        self.thread_func = thread_func
        self.logger.info('+++++++++++++++++++++++++++++++++++++++')

    def register_call_func(self, call_back_func):
        self.call_back_func = call_back_func

    def reset(self):
        self.close()
        self.socket = zmq.Context().socket(zmq.SUB)
        self.socket.setsockopt(zmq.LINGER, 0)
        self.socket.connect(self.uri)
        self.start()

    def subscriber(self, code_array):
        for code in code_array:
            self.socket.subscribe(code)

    def start(self):
        self.running = True
        self.thread = Thread(target=self.run)
        self.thread.start()

    def stop(self):
        if self.thread is not None:
            self.running = False
            self.thread.join()
            self.thread = None

    def close(self):
        self.stop()
        if self.socket is not None:
            self.socket.close()
            self.socket = None

    def run(self):
        self.logger.info('+++++++++++++++++++++++++++++++++++++++start run subscriber')
        while self.running:
            if self.socket.poll(timeout=500):
                item = self.socket.recv_multipart()
                if len(item) != 2:
                    continue
                topic, msg = item
                data = msgpack.unpackb(msg, raw=False)
                topic = topic.decode().split('.', 1)[0]
                # 内部回调
                self.name_rout.emit(topic, data)
                # 外部回调
                if self.call_back_func is not None:
                    self.call_back_func.emit(topic, data)
            # 把外部的schedule任务调用放在这里
            if self.thread_func is not None:
                self.thread_func()


class JsqData(object):
    def __init__(self,
                 pub_uri,
                 strategy_account,
                 strategy_id,
                 request,
                 # call_back_func_obj,
                 logger=None):
        self.pub_uri = pub_uri
        # if call_back_func_obj is not None:
        #     self.call_back_func = route.namespace(call_back_func_obj)
        # else:
        self.call_back_func = None
        self.logger = logger or logging.getLogger('JsqClient')
        self.strategy_account = strategy_account
        self.request = request
        self.strategy_id = strategy_id
        self.scheduler = Scheduler()
        self.Subscriber = Subscriber(self.pub_uri, 500, self,
                                     self.scheduler.run_pending, self.logger.getChild('sub'))
        self.bar_maker = BarMaker(self)

        # data
        self.lock = RLock()
        self.account_info = {}
        self.strategy_info = {}
        self.position = {}
        # 运行订阅任务
        self.Subscriber.reset()
        self.Subscriber.subscriber([f'on_bar.{self.strategy_id}',
                                    'on_tick',
                                    f'on_position.{self.strategy_account}',
                                    f'on_account.{self.strategy_account}',
                                    f'on_open.{self.strategy_id}',
                                    f'on_strategy_info.{self.strategy_id}',
                                    f'on_strategy_position.{self.strategy_id}'])
        self.run()

    def stop(self):
        self.Subscriber.close()

    def register_call_func(self, call_back_func_obj):
        self.call_back_func = route.namespace(call_back_func_obj)
        self.Subscriber.register_call_func(self.call_back_func)

    def subscriber_topic(self, topic):
        self.Subscriber.subscriber([topic])

    def run(self):
        # 查询初始数据
        self.account_info = self.request.call('query_account', self.strategy_account)



        # 更新总持仓
        position_array_info = self.request.call('query_position', self.strategy_account)
        if position_array_info is not None:
            for position_info in position_array_info:
                key = position_info['code'], position_info['direction']
                self.position[key] = position_info


        self.scheduler.every("20:55").do(self.clean_positions)

    def register_task(self, time_str, task):
        self.scheduler.every(time_str).do(task)

    def query_position(self, code):
        long_pos = self.position.get((code, BUY), {})
        short_pos = self.position.get((code, SELL), {})
        return long_pos.get('volume', 0) - short_pos.get('volume', 0)

    def query_all_position(self):
        with self.lock:
            _rtn_dic = {}
            code_list = set(x[0] for x in self.position.keys())
            for inst in code_list:
                long_pos = self.position.get((inst, BUY), {})
                short_pos = self.position.get((inst, SELL), {})
                _rtn_dic.update({inst: long_pos.get('volume', 0) - short_pos.get('volume', 0)})
            return _rtn_dic

    def query_strategy_position(self, code):
        with self.lock:
            pos = self.strategy_position.get(code, {})
            volume = pos.get('volume', 0)
            if pos.get("direction", 0) == BUY:
                return volume
            else:
                return -volume

    def query_strategy_position_detail(self, code):
        with self.lock:
            return self.strategy_position.get(code, {})

    def query_all_strategy_position(self):
        with self.lock:
            pos_dict = {}
            # instrument_list = set(x[0] for x in self.strategy_position.keys())
            self.logger.info(f"query_all_strategy_position strategy_position:{self.strategy_position}")
            for instrument, info in self.strategy_position.items():
                if info.get("direction", 0) == BUY:
                    volume = info.get('volume', 0)
                else:
                    volume = -info.get('volume', 0)
                pos_dict.update({instrument: volume})
            return pos_dict

    def query_account(self):
        return self.account_info.copy()

    def query_strategy_info(self):
        return self.strategy_info.copy()

    def clean_positions(self):
        with self.lock:
            self.position.clear()

    @route('on_tick')
    def on_tick(self, data):
        self.bar_maker.on_tick(data)

    @route('on_position')
    def on_position(self, position):
        self.logger.info(f'call on_position: {position}.')
        with self.lock:
            key = position['code'], position['direction']
            self.position[key] = position

    @route('on_strategy_position')
    def on_strategy_position(self, strategy_position):
        self.logger.info(f'call on_strategy_position: {strategy_position}.')
        with self.lock:
            key = strategy_position['code']
            self.strategy_position[key] = strategy_position

    @route('on_account')
    def on_account(self, account):
        self.logger.info(f'call on_account: {account}.')
        with self.lock:
            if self.account_info is not None:
                self.account_info.update(account)
            else:
                self.account_info = account

    @route('on_strategy_info')
    def on_strategy_info(self, strategy_info):
        self.logger.info(f'call on_strategy_info: {strategy_info}.')
        with self.lock:
            if self.strategy_info is not None:
                self.strategy_info.update(strategy_info)
            else:
                self.strategy_info = strategy_info


class JsqClient(object):
    socket = None

    def __init__(self,
                 strategy_account,
                 strategy_id,
                 *,
                 logger=None):
        self.req_uri = TRADE_SERVER_URL
        self.pub_uri = TRADE_PUB_URL
        self.logger = logger or logging.getLogger('JsqClient')
        self.lock = RLock()
        # 请求
        self.requestor = self.create_requestor()
        # 订阅
        self.jsq_data = JsqData(self.pub_uri, strategy_account, strategy_id, self.requestor,
                                self.logger.getChild('JsqData'))
        # call_back_object, self.logger.getChild('JsqData'))
        # data
        self.strategy_account = strategy_account
        self.strategy_id = strategy_id
        self.logger.info(f'strategy_id:{strategy_id}')
        print('client init done.')

    def stop(self):
        self.requestor.close()
        self.jsq_data.stop()

    def register_task(self, time_str, task):
        self.jsq_data.register_task(time_str, task)

    def register_call_func(self, call_back_func_obj):
        self.jsq_data.register_call_func(call_back_func_obj)

    def create_requestor(self):
        return Requestor(self.req_uri, 500, self.logger)

    def call(self, *args, **kwargs):
        return self.requestor.call(*args, **kwargs)

    # Api begin
    # 订阅广播topic
    def subscriber_topic(self, topic):
        return self.jsq_data.subscriber_topic(topic)

    # 设置策略权益
    @route('set_strategy_fund')
    def set_strategy_fund(self, strategy_fund):
        with self.lock:
            self.logger.info(f'set strategy[{self.strategy_id}] fund:{strategy_fund} account:{self.strategy_account}')
            self.call('set_strategy_fund', {
                'strategy_id': self.strategy_id,
                'fund_value': strategy_fund,
                'account_id': self.strategy_account
            })

    # 增加权益
    @route('add_strategy_fund')
    def add_strategy_fund(self, add_fund):
        with self.lock:
            self.logger.info(f'add strategy[{self.strategy_id}] fund:{add_fund}')
            self.call('add_strategy_fund', {
                'strategy_id': self.strategy_id,
                'fund_value': add_fund,
                'account_id': self.strategy_account
            })

    # 变更策略权益
    @route('change_strategy_fund')
    def change_strategy_fund(self, target_fund):
        now_fund = self.get_strategy_info()['net_fund_value']
        now_available = self.get_strategy_info()['available_funds']
        if target_fund < now_available:
            self.logger.info(
                f'Target fund[{target_fund}] is less than available fund[{now_available}], please reduce margin first.')

        to_add_fund = target_fund - now_fund
        self.add_strategy_fund(to_add_fund)
        self.logger.info(f'Add {to_add_fund}, strategy fund added up to {target_fund}.')

    # 获取账户信息
    @route('get_account')
    def get_account(self):
        return self.jsq_data.query_account()

    # 获取策略信息
    @route('get_strategy_info')
    def get_strategy_info(self):
        return self.jsq_data.query_strategy_info()

    # 获取账户合约持仓
    @route('get_position_value')
    def get_position_value(self, code):
        return self.jsq_data.query_position(code)

    # 获取所有账户持仓
    @route('get_all_position_value')
    def get_all_position_value(self):
        return self.jsq_data.query_all_position()

    # 获取策略合约持仓
    @route('get_strategy_position_value')
    def get_strategy_position_value(self, code):
        return self.jsq_data.query_strategy_position(code)

    # 获取策略所有合约持仓
    @route('get_all_strategy_position_value')
    def get_all_strategy_position_value(self):
        return self.jsq_data.query_all_strategy_position()

    # 获取策略合约持仓信息
    @route('query_strategy_position_detail')
    def query_strategy_position_detail(self, code):
        return self.jsq_data.query_strategy_position_detail(code)

    # 查询策略报价状态
    @route('query_strategy_match_order')
    def query_strategy_match_order(self):
        return self.call('req_strategy_order', self.strategy_id)

    # 获取策略报价是否全部完成
    @route('strategy_match_order_status')
    def strategy_match_order_status(self):
        # 查询策略批量单是否完成, 返回False未完成，true完成
        _rtn_sta = self.query_strategy_match_order()
        for m_order_id, sep_lst in _rtn_sta.items():
            for sep_dic in sep_lst:
                if sep_dic['status'] not in (0, 2):
                    self.logger.info(f'call req_strategy_order: {sep_dic}')
                    return False
        return True

    # 目标持仓报价接口接口
    @route('order_target_pos')
    def order_target_pos(self, code: str, pos: int):
        self.logger.info(
            "@order_target_pos order: (strategy_id)%s, (user_account)%s, (code)%s (pos)%i",
            self.strategy_id, self.strategy_account, code, pos)
        parm_dict = dict({
            'code': code,
            'target_pos': pos,
            'strategy_id': self.strategy_id,
            'user_account': self.strategy_account
        })
        try:
            self.call(
                'insert_pos_order', parm_dict)
        except Exception as exc:
            self.logger.error(f"failure in inserting order: %s", exc)

    # 目标持仓报价接口接口

    @route('auction_target_pos')
    def auction_target_pos(self, code: str, pos: int):
        self.logger.info(
            "@auction_target_pos order: (strategy_id)%s, (user_account)%s, (code)%s (pos)%i",
            self.strategy_id, self.strategy_account, code, pos)
        parm_dict = dict({
            'code': code,
            'target_pos': pos,
            'strategy_id': self.strategy_id,
            'user_account': self.strategy_account
        })
        try:
            self.call(
                'req_target_pos_auction_order', parm_dict)
        except Exception as exc:
            self.logger.error(f"failure in inserting order: %s", exc)

    @route('cancel_strategy_auction_order')
    def cancel_strategy_auction_order(self):
        """
        撤销集合竞价报价
        :return:
        """
        self.call('cancel_strategy_all_order', self.strategy_id)

    @route('cancel_expire_code_pos')
    def cancel_expire_code_pos(self, code_list, order_type):
        self.logger.info(
            "@cancel_expire_code_pos order: (strategy_id)%s, (user_account)%s, (code_list)%s",
            self.strategy_id, self.strategy_account, code_list)
        parm_dict = dict({
            'codes': code_list,
            'strategy_id': self.strategy_id,
            'account_id': self.strategy_account,
            'order_type': order_type
        })
        try:
            self.call(
                'cancel_expire_code_pos', parm_dict)
        except Exception as exc:
            self.logger.error(f"failure in inserting order: %s", exc)

    # 普通报价接口
    @route('insert_order')
    def insert_order(self, code, volume, price=0, order_type='market'):
        self.logger.info("@insert order: (code)%s (volume)%i",
                         code, volume)
        if volume == 0:
            return
        parm_dict = dict({
            'code': code,
            'volume': volume,
            'order_type': 'match',
            'strategy_id': self.strategy_id,
            'user_account': self.strategy_account
        })
        if price != 0:
            parm_dict['price'] = price
        if order_type is not None:
            parm_dict['order_type'] = order_type
        else:
            parm_dict['order_type'] = 'market'

        try:
            self.call('insert_order', parm_dict)
        except Exception as exc:
            self.logger.error(f"failure in inserting order: %s", exc)

    # 撮合报单接口
    @route('insert_match_smart_order')
    def insert_match_smart_order(self, code, volume, order_type=None, expired_time=0):
        self.logger.info(
            "@insert order: (strategy_id)%s, (user_account)%s, (code)%s (volume)%i",
            self.strategy_id, self.strategy_account, code, volume)
        if volume == 0:
            return
        parm_dict = dict({
            'code': code,
            'volume': volume,
            'strategy_id': self.strategy_id,
            'user_account': self.strategy_account
        })
        if expired_time != 0:
            parm_dict['expired_time'] = expired_time
        if order_type is not None:
            parm_dict['order_type'] = order_type
        else:
            parm_dict['order_type'] = 'match'
        try:
            self.call(
                'insert_match_smart_order', parm_dict)
        except Exception as exc:
            self.logger.error(f"failure in inserting order: %s", exc)

    # 行情订阅接口
    @route('subscribe')
    def subscribe(self, code):
        self.logger.info("@subscribe: (code)%s", code)
        try:
            if isinstance(code, str):
                self.call('subscribe', {
                    'strategy_id': self.strategy_id,
                    'codes': [code]
                })
            elif isinstance(code, list):
                self.call('subscribe', {
                    'strategy_id': self.strategy_id,
                    'codes': code
                })
        except Exception as exc:
            self.logger.error(f"failure in subscribe: %s", exc)

    @route('cancel_strategy_all_order')
    def cancel_strategy_all_order(self):
        self.logger.info("@cancel_strategy_order: (strategy_id)%s", self.strategy_id)
        try:
            self.call('cancel_strategy_all_order', self.strategy_id)
        except Exception as exc:
            self.logger.error(f"failure in cancel_strategy_order: %s", exc)

    @route('cancel_strategy_order')
    def cancel_strategy_order(self, strategy_order_id):
        self.logger.info("@cancel_strategy_order: (strategy_order_id)%s", strategy_order_id)
        try:
            self.call('cancel_strategy_order', strategy_order_id)
        except Exception as exc:
            self.logger.error(f"failure in strategy_order_id: %s", exc)

    @route('req_external_trade')
    def req_external_trade(self, code, volume, price):
        self.logger.info(f"@req_external_trade: code:{code}, volume:{volume}, price:{price}")
        try:
            self.call('req_external_trade',
                      {'strategy_id': self.strategy_id,
                       'user_account': self.strategy_account,
                       'code': code,
                       'volume': volume,
                       'price': price})
        except Exception as exc:
            self.logger.error(f"failure in req_external_trade: %s", exc)
