import asyncio
import json
import struct
import time
import logging
from os import environ
from os.path import abspath, expanduser
from functools import partial
from threading import RLock, Thread, Event
from datetime import datetime

import zmq
import msgpack
import socket
from struct import pack, unpack

HOME = abspath(expanduser(environ.get('JSQPY_HOME') or '~/.jsqpy'))


class ClientError(Exception):

    def __init__(self, reason):
        super().__init__(reason)
        self.reason = reason


BUY = '0'
SELL = '1'


class socket_client(asyncio.Protocol):
    def __init__(self, loop, call_back):
        super().__init__()
        self.loop = loop
        self.call_back = call_back  # 指示状态用

    def connection_made(self, transport) -> None:
        print('connection_made')
        """asyncio.create_connection()会调用这个方法以开始连接。同样要在这里完成客户端主要的事情"""
        self.transport = transport
        self.address = transport.get_extra_info('peername')
        self.log = logging.getLogger('EchoClient_{}_{}'.format(*self.address))
        self.log.debug('connecting to {} port {}'.format(*self.address))

    def data_received(self, data) -> None:
        self.log.debug(f'received {data!r}')
        struct_data = struct.unpack(f"cccchhhhihh{len(data) - 20}s", data)
        self.log.debug(struct_data[11].decode('utf-8'))

    def eof_received(self):
        """把这个函数删掉以后还是会正常结束（帮助文档里连这个函数都没写）"""
        self.log.debug('received EOF')
        self.transport.close()

    def connection_lost(self, exc) -> None:
        self.log.debug('server closed connection')
        self.transport.close()
        super().connection_lost(exc)  # 同样将exc交给父类处理

    def send_json(self, msg):
        request = json.dumps(msg).encode('utf-8')
        buffer = struct.pack(f"cccchhhhihh{len(request)}s", b'a', b'a', b'0', b'0', len(request), 0, 0, 0, 0, 1, 1,
                             request)
        self.transport.write(buffer)


async def create_socket_client(loop, call_back, ip_addr, port):
    await loop.create_connection(
        lambda: socket_client(loop=loop, call_back=call_back), ip_addr, port)


class strategy:
    def __init__(self):
        pass

    def call_back(self, call_date):
        print(call_date)


# 请求者
class request(object):
    def __init__(self, event_loop, ip_addr, port, account_id):
        self.ip_addr = ip_addr
        self._loop = event_loop
        self.port = port
        self.account_id = account_id
        self.strategy = strategy()
        self.client = socket_client(self._loop, self.strategy.call_back)
        self.reset()

    def reset(self):
        print(f'connect to:{self.ip_addr}:{self.port}')
        self._loop.run_until_complete(
            create_socket_client(self._loop, lambda: socket_client(self._loop, self.strategy.call_back), self.ip_addr,
                                 self.port))

    def call(self, msg):
        self.client.send_json(msg)


if __name__ == '__main__':
    loop = asyncio.get_event_loop()
    cc = request(loop, '127.0.0.1', 9079, '9999')
    json_msg = {"account_id": "9999", "condition_order_id": "OR230331000009",
                "price_type": "limit_price",
                "code": "rb2305", "direct": "BUY", "volume": 2, "price": 4170,
                "condition_type": 5, "stop_price": 4191, "take_profit_price": 4196}
    time.sleep(1)
    cc.call(json_msg)
    loop.run_forever()
