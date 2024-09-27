import traceback

from .common import *
from .utils.signal_hub import SignalHub, MQConfig, Signal, TradeOffsetType, DirectionType, MsgStatus
import time
from .utils.account_info import *
import pymongo


class SignalTrade:
    def __init__(self, logger, db_client):
        self.logger = logger
        self.mongo_client = db_client
        self.account_info = AccountInfo(self.mongo_client, self.logger)
        self.signal_hub = SignalHub(logger=self.logger)
        self.trade_handle_list = list()
        self.all_code_set = set()

    def update_code_set(self, code_set):
        self.all_code_set.update(code_set)

    def add_trade_handle(self, trade_handle):
        self.trade_handle_list.append(trade_handle)

    def init(self):
        self.account_info.init()
        self.all_code_set = set(self.account_info.get_all_pos().keys()).copy()
        self.logger.info(f"get all_code_set:{self.all_code_set}")
        self.init_signal_hub()

    def init_signal_hub(self):
        pass
        config = MQConfig()
        config.Host = '101.132.26.122'
        config.Port = 5672
        config.Username = 'xyd_quant'
        config.Password = 'j(837V'
        mq_exchange: str = 'am.fork_hub'
        routing_key: str = 'signal.#'
        mq_queue: str = 'queue_sim_test'
        self.signal_hub.init(config, mq_exchange, routing_key, mq_queue)
        self.signal_hub._handler = self.on_trade_signal
        self.signal_hub.register(CHANNEL_LIST)
        self.signal_hub.start()

    def on_trade_signal(self, data: Signal):
        self.logger.info(f'on on_trade_signal {data}')
        try:
            self.log_rabbitmq_msg(data)
            if datetime.datetime.strptime(data.operationTime, '%Y-%m-%d %H:%M:%S') \
                    + datetime.timedelta(minutes=2) < datetime.datetime.now():
                self.logger.info(f'消息过时,不处理 {data}')
                self.update_rabbitmq_msg_result(data, MsgStatus.TIME_OUT, "消息过时,不处理")
                return
            strategy_name = data.strategyName
            target_pos = self.account_info.update_and_get_target_pos(strategy_name, data.symbolName, data.pos)
            self.update_rabbitmq_msg_result(data, MsgStatus.ORDER, "报单")
            self.logger.info(f'发起报单 strategy:{data.strategyName} '
                             f'code:{data.symbolName} '
                             f'target_pos:{target_pos}')
            for trade_handle in self.trade_handle_list:
                if data.symbolName not in self.all_code_set:
                    trade_handle.subscribe([data.symbolName])
                    time.sleep(1)
                    self.all_code_set.add(data.symbolName)
                trade_handle.order_target_pos(data.symbolName, target_pos)
        except Exception as e:
            self.logger.error(traceback.format_exc())
            self.logger.error(f"on_trade_signal exec err")

    def log_rabbitmq_msg(self, data: Signal):
        collection = self.mongo_client.get_database(DATABASE).get_collection('rabbitmq_msg_log')
        data_dict = data.__dict__.copy()
        data_dict['ret'] = MsgStatus.NEW
        data_dict['info'] = '新插入'
        collection.insert_one(data_dict)

    def update_rabbitmq_msg_result(self, data: Signal, ret, info):
        collection = self.mongo_client.get_database(DATABASE). \
            get_collection('rabbitmq_msg_log')
        data_dict = data.__dict__.copy()
        data_dict['ret'] = ret
        data_dict['info'] = info
        collection.replace_one({'requestId': data.requestId, 'strategyName': data.strategyName},
                               data_dict, upsert=True)

    def on_rabbitmq_msg(self, date: Signal):
        direction = date.direction
        code = date.symbolName
        HandCount = date.handCount
        volume = HandCount if direction == DirectionType.Buy else -HandCount
        self.account_info.update(date.strategyName, code, volume)
