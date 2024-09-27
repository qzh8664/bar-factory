# -*- coding: utf-8 -*-

from abc import ABC, ABCMeta, abstractmethod
from dataclasses import dataclass
from datetime import datetime, timedelta
from email import header
from enum import Enum, IntEnum
from json import JSONEncoder, dumps
import json
from logging import DEBUG, INFO, Formatter, Logger, getLogger
import logging
from logging.handlers import RotatingFileHandler
from os import makedirs
from signal import signal
import sys
import threading
import time
import traceback
from typing import Optional, Union
import uuid
from pika import exchange_type, exceptions
import pika
from pika.adapters.blocking_connection import BlockingChannel
from .signal_base import *
from pika.spec import (
    Basic,
    BasicProperties,
)
from pika.channel import Channel

from .rabbitmq_asynchronous_consumer import AsyncConsumer


@dataclass
class MQConfig:
    """消息队列配置"""
    Type: str = "rabbitmq"
    Host: str = ""
    Port: int = 5672
    Username: str = ""
    Password: str = ""


@dataclass
class Signal:
    """交易信号"""

    """ trade: 开平标识, 1开, 2平
        direction: 买卖方向, 1买, 2卖
    """
    requestId: str = None
    strategyName: str = ""
    exchange: str = ""
    symbolName: str = ""
    trade: TradeOffsetType = TradeOffsetType.NONE
    direction: DirectionType = DirectionType.NONE
    handCount: float = 0
    type: SignalType = SignalType.NONE
    openPrice: float = None
    stopPrice: float = None
    takeProfitPrice: float = None
    ykAmount: float = None
    ykPoints: float = None
    remarks: str = None
    closePrice: float = None
    pos: int = None
    avg_price: float = None
    openPositionTime: datetime = None
    operationTime: datetime = None


class _SignalDataEncoder(JSONEncoder):
    """自定义JSON序列化"""

    def default(self, obj):
        if isinstance(obj, datetime):
            return obj.strftime("%Y-%m-%d %H:%M:%S")
        elif isinstance(obj, Enum):
            return obj.value
        elif isinstance(obj, Signal):
            return obj.__dict__
        elif isinstance(obj, MQConfig):
            return obj.__dict__
        else:
            return JSONEncoder.default(self, obj)


@dataclass
class _SignalPerformance:
    whole_took: Optional[timedelta] = None
    log_took: Optional[timedelta] = None
    read_took: Optional[timedelta] = None
    net_took: Optional[timedelta] = None
    copy_took: Optional[timedelta] = None
    ack_took: Optional[timedelta] = None

    def to_string(self):
        tmp = {
            "整体耗时": f"{self.whole_took}",
            "写log耗时": f"{self.log_took}",
            "采集信号耗时": f"{self.read_took}",
            "网络传输耗时": f"{self.net_took}",
            "跟单耗时": f"{self.copy_took}",
            "Ack耗时": f"{self.ack_took}",
        }
        s = dumps(tmp, ensure_ascii=False)
        return s


class SignalHub:
    """接收交易信号"""

    MQ_EXCHANGE = "am.trade_hub"
    MQ_ROUTING_KEY = "signal.#"
    MQ_QUEUE = "vnpy_trade_hub"
    channel_list = []

    def __init__(self, logger: Logger):
        self._handler = None
        self._logger = logger

        # 管理RabbitMQ重连
        self._reconnect_delay = 0
        # RabbitMQ异步消费模块
        self._stoping: bool = True
        self._mq_worker: threading.Thread = None

    def init(
            self,
            mq_config: MQConfig,
            mq_exchange: str = None,
            routing_key: str = None,
            mq_queue: str = None,
    ):
        self._mq_config = mq_config
        if mq_exchange is not None:
            self.MQ_EXCHANGE = mq_exchange
        if routing_key is not None:
            self.MQ_ROUTING_KEY = routing_key
        if mq_queue is not None:
            self.MQ_QUEUE = mq_queue
        self._logger.info(
            f"准备初始化交易信号接收器 mq_config[{self._mq_config}], exchange[{self.MQ_EXCHANGE}], routing_key[{self.MQ_ROUTING_KEY}], mq_queue[{self.MQ_QUEUE}]"
        )
        self._amqp_url = self._get_amqp_url()
        self._consumer = AsyncConsumer(
            self._amqp_url, self.MQ_EXCHANGE, self.MQ_QUEUE, module_info="signal_hub"
        )
        self._consumer.add_on_message_callback(self._on_mq_callback)

    def register(self, channel_list: list):
        """注册信号处理器"""
        self.channel_list = channel_list
        for routing_key in self.channel_list:
            self._open_channel(routing_key)

    def start(self):
        """初始化交易信号Hub接收器"""
        if self._mq_worker is None:
            self._logger.info("准备开启RabbitMQ接收线程")
            self._stoping = False
            self._mq_worker = threading.Thread(target=self._create_mq_thread)
            self._mq_worker.start()
        else:
            self._logger.info("请勿重复启动RabbitMQ接收线程")

    def _get_amqp_url(self):
        url = f"amqp://{self._mq_config.Username}:{self._mq_config.Password}@{self._mq_config.Host}:{self._mq_config.Port}/%2F"
        return url

    def _open_channel(self, routing_key):
        """创建一个全新信道"""
        # TODO: 改为线程安全的方式
        ch = self._consumer.open_channel(routing_key)
        pass

    def _reopen_channels(self):
        """MQ重连之后重新打开信道"""
        for routing_key in self.channel_list:
            self._open_channel(routing_key)

    def _maybe_reconnect(self):
        if self._consumer.should_reconnect:
            self._consumer.stop()
            reconnect_delay = self._get_reconnect_delay()
            self._logger.info(f"Reconnecting after {reconnect_delay} seconds")
            time.sleep(reconnect_delay)
            self._consumer = AsyncConsumer(
                self._amqp_url,
                self.MQ_EXCHANGE,
                self.MQ_QUEUE,
                module_info="signal_hub reconn",
            )
            self._consumer.add_on_message_callback(self._on_mq_callback)
            self._reopen_channels()

    def _get_reconnect_delay(self) -> float:
        """动态调整重连间隔"""
        if self._consumer.was_consuming:
            self._reconnect_delay = 0
        else:
            self._reconnect_delay += 1
        if self._reconnect_delay > 30:
            self._reconnect_delay = 30
        return self._reconnect_delay

    def stop(self):
        """停止交易信号Hub接收"""
        if self._mq_worker is None:
            self._logger.info("RabbitMQ接收线程未运行")
        else:
            self._stoping = True
            # self._consumer.stop_consuming()
            self._consumer.stop()
            self._mq_worker.join()
            self._mq_worker = None
            self._logger.info("RabbitMQ接收线程停止")

    def _create_mq_thread(self):
        need_reconnect = True
        while need_reconnect and not self._stoping:
            try:
                self._consumer.run()
            except KeyboardInterrupt:
                self._consumer.stop()
                break
            finally:
                pass
            self._maybe_reconnect()
        self._logger.info(f"RabbitMQ接收线程退出")

        pass

    def _on_mq_callback(
            self, ch: Channel, method: Basic.Deliver, props: BasicProperties, body: bytes
    ):
        # 不同时区的datetime不能参与计算,因此要先统一时区.
        recv_time: datetime = datetime.now().astimezone(tz=None)  # 跟单模块收到数据的时间
        try:
            self._logger.info("收到MQ数据")
            obj = json.loads(body)
            RequestId = obj.get("RequestId", "")
            signal = Signal(
                requestId=RequestId,
                strategyName=obj.get("StrategyName", None),
                exchange=obj.get("Exchange", None),
                symbolName=obj.get("SymbolName", None),
                trade=obj.get("Trade", None),
                direction=obj.get("Direction", None),
                handCount=obj.get("HandCount", None),
                type=obj.get("Type", None),
                openPrice=obj.get("OpenPrice", None),
                stopPrice=obj.get("StopPrice", None),
                takeProfitPrice=obj.get("TakeProfitPrice", None),
                ykAmount=obj.get("YkAmount", None),
                ykPoints=obj.get("YkPoints", None),
                remarks=obj.get("Remarks", None),
                closePrice=obj.get("ClosePrice", None),
                openPositionTime=obj.get("OpenPositionTime", None),
                operationTime=obj.get("OperationTime", None),
                pos=obj.get("pos", None),
                avg_price=obj.get("avg_price", None),
            )

            try:
                ch.basic_ack(delivery_tag=method.delivery_tag)
                self._handler(signal)
            except Exception as ex:
                self._logger.error(
                    f"执行信号处理程序出错 Ex[{ex}] \n {traceback.format_exc()}"
                )
        except Exception as ex:
            ch.basic_ack(delivery_tag=method.delivery_tag)
            self._logger.error(f"MQ信号 [{body}]")
            self._logger.error(f"执行出错 Ex[{ex}]\n {traceback.format_exc()}")


def init_logger(
        logger: Union[Logger, None] = None, logname: str = "signal-hubpy-"
) -> Logger:
    if logger is None:
        logger = getLogger(name=logname)
    # logger.setLevel(level=INFO)
    logger.setLevel(level=DEBUG)
    logdir = ".logs"
    subfix = datetime.now().strftime("%Y-%m-%d")
    makedirs(logdir, exist_ok=True)
    handler = RotatingFileHandler(
        f"%s/{logname}-%s.log" % (logdir, subfix),
        maxBytes=32 * 1024 * 1024,
        backupCount=3,
        encoding="utf8",
    )
    formatter = Formatter(
        "%(asctime)s %(levelname)s [%(filename)15s:%(lineno)5s - %(funcName)20s() ] - %(message)s"
    )
    handler.setFormatter(formatter)
    logger.addHandler(handler)
    stream_handler = logging.StreamHandler(sys.stdout)
    stream_handler.setFormatter(formatter)
    logger.addHandler(stream_handler)
    return logger
