import functools
import traceback
import zmq
import msgpack
from copy import deepcopy


class ZmqError(Exception):
    pass


class ZmqConnectionError(ZmqError):
    pass


class ZmqServerError(ZmqError):
    pass


class Socket:
    def __init__(self, uri, debug=False, timeout=1000, zmq_module=None):
        if zmq_module is None:
            zmq_module = zmq
        self.uri = uri
        self.timeout = timeout
        self.debug = debug
        self.zmq = zmq_module

    def _kwargs(self):
        return {
            'uri': self.uri,
            'timeout': self.timeout,
            'debug': self.debug,
            'zmq': self.zmq
        }

    def push(self):
        return Pusher(is_bind=False, **self._kwargs())

    def pull(self):
        return Puller(is_bind=True, **self._kwargs())

    def pub(self):
        return Publisher(is_bind=True, **self._kwargs())

    def sub(self):
        return Subscriber(is_bind=False, **self._kwargs())

    def reply(self):
        return Replier(is_bind=True, **self._kwargs())

    def req(self):
        return Requester(is_bind=False, **self._kwargs())


class SocketBase(object):

    SOCKET_TYPE = None

    def __init__(self, uri, is_bind, timeout, debug, zmq):
        self.uri = uri
        self.is_bind = is_bind
        self.timeout = timeout
        self.debug = debug
        self.zmq = zmq

        if self.SOCKET_TYPE is None:
            raise TypeError("Can't instantiate abstract class `SocketBase`")

        self.reset()

    def reset(self):
        self.socket = self.zmq.Context.instance().socket(self.SOCKET_TYPE)
        if self.is_bind:
            self.socket.bind(self.uri)
        else:
            self.socket.connect(self.uri)

    def close(self, *args, **kwargs):
        self.socket.close(*args, **kwargs)


class Pusher(SocketBase):

    SOCKET_TYPE = zmq.PUSH

    def __call__(self, data, topic=''):
        self.socket.send_multipart([topic.encode(), msgpack.packb(data)])


class Publisher(Pusher):
    
    SOCKET_TYPE = zmq.PUB


class Puller(SocketBase):

    SOCKET_TYPE = zmq.PULL

    def __iter__(self):
        while True:
            data = self.recv()
            if data is None:
                continue
            yield data

    def recv(self):
        if self.socket.poll(timeout=self.timeout):
            topic, msg = self.socket.recv_multipart()
            data = msgpack.unpackb(msg, raw=False)
            return topic.decode(), data


class Subscriber(Puller):

    SOCKET_TYPE = zmq.SUB

    def subscribe(self, *args, **kwargs):
        return self.socket.subscribe(*args, **kwargs)
    
    def unsubscribe(self, *args, **kwargs):
        return self.socket.unsubscribe(*args, **kwargs)


class Replier(Puller):

    SOCKET_TYPE = zmq.REP

    def __init__(self, *args, **kwargs):
        super().__init__(*args, **kwargs)
        self.callbacks = {}

    def register(self, f, endpoint=None):
        if endpoint is None:
            endpoint = f.__name__
        self.callbacks[endpoint] = f

    def reply(self, data):
        self.socket.send(msgpack.packb(data))

    def run_once(self):
        response = self.recv()
        if response is None:
            return
        topic, data = response
        try:
            result = self.callbacks[topic](*data['args'], **data['kwargs'])
        except Exception as exc:
            if self.debug:
                reason = traceback.format_exc()
            else:
                reason = str(exc)
            result = {
                "status": "err",
                "reason": reason
            }
        else:
            result = {"status": "ok", "data": result}
        finally:
            self.reply(result)


class RequestProxy:

    def __init__(self, requester):
        self._requester = requester

    @functools.lru_cache(None)
    def __getattr__(self, cmd):
        return functools.partial(self._requester.__call__, cmd)


class Requester(SocketBase):

    SOCKET_TYPE = zmq.REQ

    def reset(self):
        super().reset()
        self.socket.linger = 500

    def __call__(self, cmd, *args, **kwargs):
        data = {"args": args, "kwargs": kwargs}
        self.socket.send_multipart([cmd.encode(), msgpack.packb(data)])
        if self.socket.poll(timeout=self.timeout):
            raw_data = self.socket.recv()
            data = msgpack.unpackb(raw_data, raw=False)
            if data['status'] == 'ok':
                return data['data']
            else:
                raise ZmqServerError(data['reason'])
        else:
            self.socket.close()
            self.reset()
            raise ZmqConnectionError("Resource temporarily unavailable: timeout")

    def proxy(self):
        return RequestProxy(self)


class PullerHub:
    def __init__(self, timeout=1000, zmq_module=None):
        if zmq_module is None:
            zmq_module = zmq
        self.poller = zmq_module.Poller()
        self.timeout = timeout

    def register(self, puller):
        self.poller.register(puller.socket, zmq.POLLIN)
        print("register successfully!")

    def unregister(self, puller):
        self.poller.unregister(puller.socket)

    def recv(self):
        for socket, _ in self.poller.poll(timeout=self.timeout):
            topic, msg = socket.recv_multipart()
            data = msgpack.unpackb(msg, raw=False)
            yield topic.decode(), data
