# -*- coding: utf-8 -*-

import datetime
from logging import Logger
import logging
import os
import threading
from time import sleep
from typing import Optional
import uuid
from pika.adapters.blocking_connection import BlockingConnection
from pika.credentials import PlainCredentials
from pika.connection import ConnectionParameters

from pika.exchange_type import ExchangeType
from pika.channel import Channel


def get_mac_address() -> str:
    mac = uuid.UUID(int=uuid.getnode()).hex[-12:]
    return ":".join([mac[e : e + 2] for e in range(0, 11, 2)])


def create_logger(log_path: str, logger_name: str):
    if not os.path.exists(log_path) or not os.path.isdir(log_path):
        os.mkdir(
            log_path,
        )

    _logger = logging.getLogger(logger_name)
    _logger.setLevel(level=logging.INFO)
    cur_time = datetime.datetime.now()
    log_start_time_str = cur_time.strftime("%Y-%m-%d")
    logger_file_handler = logging.FileHandler(
        log_path + "/%s-%s.log" % (logger_name, log_start_time_str), encoding="utf8"
    )
    logger_formatter = logging.Formatter(
        "%(asctime)s-%(module)s-%(funcName)s-%(lineno)d - %(levelname)s : %(message)s"
    )
    logger_file_handler.setFormatter(logger_formatter)
    _logger.addHandler(logger_file_handler)
    return _logger


class _PublisherImpl(threading.Thread):
    """
    内部实现
    长期运行的线程安全的RabbitMQ发布者客户端
    """

    # 定义各种默认参数值
    DEFAULT_CONNECTION_NAME: str = "AsyncPublisher"
    DEFAULT_MAX_CHANNELS: int = 2048

    # 定义参数
    curr_exchange: str = "message"
    exchange_type: ExchangeType = ExchangeType.topic

    def __init__(self, logger: Logger, *args, **kwargs) -> None:
        super().__init__(*args, **kwargs)
        self.is_running: bool = True
        self._logger: Logger = logger
        self._host: str = "localhost"
        self._port: int = 5672
        self._username: str = ""
        self._password: str = ""
        self._connection_name: str = ""
        self._mac: str = get_mac_address()
        self._connection: Optional[BlockingConnection] = None

    def init(
        self,
        username: str,
        password: str,
        host: Optional[str] = None,
        port: Optional[int] = None,
        exchange: Optional[str] = None,
    ) -> None:
        self._username = username
        self._password = password
        if host is not None:
            self._host = host
        if port is not None:
            self._port = port
        if exchange is not None:
            self.curr_exchange = exchange

        self._on_init()

    def stop(self) -> None:
        self._logger.info("Stopping...")
        self.is_running = False
        # Wait until all the data events have been processed
        if self._connection is None:
            return
        self._connection.process_data_events(time_limit=1)
        if self._connection.is_open:
            self._connection.close()
        self._logger.info("Stopped")

    def publish(self, routing_key: str, message: str) -> None:
        """
        线程安全的消息发布接口
        """
        self._connection.add_callback_threadsafe(
            lambda: self._inner_publish(routing_key, message)
        )

    def run(self) -> None:
        """
        线程执行的回调函数
        """
        while self.is_running:
            try:
                self._connection.process_data_events(time_limit=1)
            except Exception as ex:
                self._logger.warning(f"MQ发布者连接断开 EX[{ex}]")
                self._connection = None
                self._on_init()

    def _on_init(self) -> None:
        self._logger.info(
            f"MQ发布者参数已初始化 host[{self._host}],port[{self._port}],username[{self._username}]"
        )
        credentials: PlainCredentials = PlainCredentials(self._username, self._password)
        parameters: ConnectionParameters = ConnectionParameters(
            host=self._host, port=self._port, credentials=credentials
        )
        self._connection_name = (
            f"{self.DEFAULT_CONNECTION_NAME} {self._mac} {uuid.uuid4()}"
        )
        parameters.client_properties = {"connection_name": self._connection_name}
        parameters.channel_max = self.DEFAULT_MAX_CHANNELS
        self._connection = BlockingConnection(parameters=parameters)
        self._channel: Channel = self._connection.channel()
        self._channel.exchange_declare(
            self.curr_exchange, self.exchange_type, durable=True, auto_delete=False
        )
        self._logger.info(f"MQ发布者已成功连接服务端")

    def _inner_publish(self, routing_key: str, message: str) -> None:
        """
        在IO线程内部执行
        """
        self._channel.basic_publish(
            exchange=self.curr_exchange, routing_key=routing_key, body=message.encode()
        )


class Publisher(object):
    """
    长期运行的线程安全的RabbitMQ发布者客户端
    """

    def __init__(
        self,
        logger: Logger,
        username: str,
        password: str,
        host: Optional[str] = None,
        port: Optional[int] = None,
        exchange: Optional[str] = None,
    ) -> None:
        self._impl: _PublisherImpl = _PublisherImpl(logger)
        self._impl.init(username, password, host, port, exchange)

    def start(self) -> None:
        return self._impl.start()

    def stop(self) -> None:
        return self._impl.stop()

    def join(self) -> None:
        return self._impl.join()

    def publish(self, routing_key: str, message: str) -> None:
        return self._impl.publish(routing_key, message)


if __name__ == "__main__":
    """测试代码"""
    logger: Logger = create_logger("logs/", "rabbitmq_publisher")
    publisher: Publisher = Publisher(
        logger, "user", "password", "host", 5672, "exchange"
    )
    publisher.start()
    try:
        for i in range(5):
            msg = f"Message {i} 第{i}条消息"
            logger.info(f"Publishing: {msg!r}")
            publisher.publish("monitor.quota.status", msg)
            sleep(1)
    except KeyboardInterrupt:
        publisher.stop()
    finally:
        publisher.join()
