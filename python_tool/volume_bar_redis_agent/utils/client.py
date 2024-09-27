import os
import time
import logging
import traceback
from os import environ
from os.path import abspath, expanduser
from functools import partial
from threading import RLock, Thread, Event
from datetime import datetime

import zmq
import msgpack


from volume_bar_redis_agent.utils.namespace import route
from volume_bar_redis_agent.utils.schedule import Scheduler

from volume_bar_redis_agent.config import MD_PUB_URL

HOME = abspath(expanduser(environ.get('JSQPY_HOME') or '~/.zmq_ipc_conn'))


class ClientError(Exception):

    def __init__(self, reason):
        super().__init__(reason)
        self.reason = reason


# 请求者
class Requester(object):
    socket = None

    def __init__(self, factor_id, timeout, logger):
        self.logger = logger
        self.factor_id = factor_id
        if '://' in factor_id:
            self.uri = factor_id
        else:
            self.uri = f'ipc://{HOME}//{factor_id}_server.sock'
        if not os.path.exists(f'{HOME}/'):
            os.makedirs(f'{HOME}/')
        self.timeout = timeout
        self.lock = RLock()
        self.reset()

    def reset(self):
        self.close()
        self.logger.info(f'connect to:{self.uri}')
        ctx = zmq.Context()
        self.socket = ctx.socket(zmq.REQ)
        self.socket.setsockopt(zmq.LINGER, 500)
        self.socket.setsockopt(zmq.SNDTIMEO, 500)
        self.socket.connect(self.uri)

    def close(self):
        if self.socket is not None:
            self.socket.close()
            self.socket = None

    def send(self, cmd, data):
        # data = {"args": args, "kwargs": kwargs}
        # self.logger.info(f'send to server cmd:{cmd} msg:{data}')
        request = [cmd.encode(), msgpack.packb(data)]
        self.socket.send_multipart(request)

    def call(self, cmd, *args, **kwargs):
        data = {"args": args, "kwargs": kwargs}
        self.logger.info(f'cmd:{cmd}data:{data}')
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
                    self.logger.info(data['reason'])
                    return None
            else:
                self.reset()
                self.logger.info('无法连接到柜台，请确认柜台是否正常启动')
                return None

    def receive(self):
        if self.socket.poll(timeout=self.timeout):
            raw_data = self.socket.recv()
            data = msgpack.unpackb(raw_data, raw=False)
            if data['status'] == 'ok':
                return data['data']
            else:
                self.logger.info(data['reason'])
                return None
        else:
            self.reset()
            self.logger.info('处理结果超时')
            return None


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
        self.socket.setsockopt(zmq.TCP_KEEPALIVE, 1)
        self.socket.setsockopt(zmq.TCP_KEEPALIVE_IDLE, 120)
        self.socket.setsockopt(zmq.TCP_KEEPALIVE_INTVL, 1)
        self.socket.connect(self.uri)
        self.start()

    def subscriber(self, code_array):
        for code in code_array:
            self.socket.subscribe(code)

    def start(self):
        self.running = True
        self.thread = Thread(target=self.run)
        self.thread.start()

    def join(self):
        self.thread.join()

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
            try:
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
            except Exception as e:
                self.logger.error(traceback.format_exc())
                self.logger.error(f"loop emit err")

            # if self.call_back_func is not None:
            #     self.call_back_func.emit('scheduler_task', None)


class JsqData(object):
    def __init__(self,
                 pub_uri,
                 logger=None):
        self.pub_uri = pub_uri
        self.call_back_func = None
        self.logger = logger or logging.getLogger('JsqClient')
        self.scheduler = Scheduler()
        self.Subscriber = Subscriber(self.pub_uri, 500, self,
                                     self.scheduler.run_pending, self.logger.getChild('sub'))

        # data
        self.lock = RLock()
        # 运行订阅任务
        self.Subscriber.reset()
        self.Subscriber.subscriber(['on_volume_bar'])

    def stop(self):
        self.Subscriber.close()

    def register_call_func(self, call_back_func_obj):
        self.call_back_func = route.namespace(call_back_func_obj)
        self.Subscriber.register_call_func(self.call_back_func)

    def subscriber_topic(self, topic):
        self.Subscriber.subscriber([topic])

    def register_task(self, time_str, task):
        self.scheduler.every(time_str).do(task)

    def join(self):
        self.Subscriber.join()


class JsqClient(object):
    def __init__(self,
                 *,
                 logger=None):
        self.pub_uri = MD_PUB_URL
        self.logger = logger or logging.getLogger('JsqClient')
        self.lock = RLock()
        # 订阅
        self.jsq_data = JsqData(self.pub_uri, self.logger.getChild('JsqData'))

    def stop(self):
        self.jsq_data.stop()

    def join(self):
        self.jsq_data.join()

    def register_task(self, time_str, task):
        self.jsq_data.register_task(time_str, task)

    def register_call_func(self, call_back_func_obj):
        self.jsq_data.register_call_func(call_back_func_obj)

    def subscriber_topic(self, topic):
        return self.jsq_data.subscriber_topic(topic)


# 服务方
class Server(object):
    socket = None

    def __init__(self, uri, logger, call_obj):
        self.call_obj = call_obj
        self.name_rout = route.namespace(call_obj)
        self.logger = logger
        self.uri = uri
        self.lock = RLock()
        self.running = False
        self.ctx = None
        self.thread = None
        self.reset()

    def reset(self):
        self.logger.info(f'server thread reset')
        self.close()
        self.ctx = zmq.Context()
        self.socket = self.ctx.socket(zmq.REP)
        self.socket.setsockopt(zmq.LINGER, 500)
        self.socket.setsockopt(zmq.SNDTIMEO, 500)
        self.logger.info(f'server at :{self.uri}')
        self.socket.bind(self.uri)
        self.start()

    def start(self):
        self.logger.info(f'server thread start')
        self.running = True
        self.thread = Thread(target=self.run)
        self.thread.start()

    def join(self):
        self.thread.join()

    def stop(self):
        if self.thread is not None:
            self.running = False
            self.thread.join()
            self.thread = None

    def close(self):
        if self.socket is not None:
            self.running = False
            self.socket.close()
            self.socket = None

    def send(self, data):
        # data = {"args": args, "kwargs": kwargs}
        request = msgpack.packb(data)
        self.socket.send(request)

    def run(self):
        self.logger.info(f'server begin run')
        while self.running:
            if self.socket.poll(timeout=5000):
                item = self.socket.recv_multipart()
                if len(item) != 2:
                    continue
                topic, msg = item
                data = msgpack.unpackb(msg, raw=False)
                topic = topic.decode().split('.', 1)[0]
                # self.logger.info(f'recv topic:{topic} msg:{data}')
                # 内部回调
                self.name_rout.emit(topic, self, data)
        print('server begin end')


class ZmqServer(object):
    def __init__(self,
                 factor_id,
                 strategy_obj,
                 logger=None):
        self.server_uri = f'ipc://{HOME}//{factor_id}_server.sock'
        if not os.path.exists(f'{HOME}/'):
            os.makedirs(f'{HOME}/')
        self.logger = logger or logging.getLogger('JsqClient')
        self.lock = RLock()
        # 起服务
        self.server = Server(self.server_uri, self.logger.getChild('server'), strategy_obj)

    def stop(self):
        self.server.stop()

    def join(self):
        self.server.join()
