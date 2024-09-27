import traceback

from .common import *
from .utils.signal_hub import SignalHub, MQConfig, Signal, TradeOffsetType, DirectionType, MsgStatus
import time
from .utils.account_info import *
import pymongo


class SignalTrade:
    _extra_pos: dict

    def __init__(self, logger, db_client):
        self.logger = logger
        self.mongo_client = db_client
        self.account_info = AccountInfo(self.mongo_client, self.logger)
        self.signal_hub = SignalHub(logger=self.logger)
        self.trade_handle_dict = dict()
        self.all_code_set = set()

    def set_extra_pos(self, factor_id, pos: dict):
        self.trade_handle_dict[factor_id]['extra_pos'] = pos.copy()

    def update_code_set(self, code_set):
        self.all_code_set.update(code_set)

    def add_trade_handle(self, factor_id, trade_handle):
        self.trade_handle_dict[factor_id] = trade_handle

    def init(self):
        self.account_info.init()
        self.all_code_set = set(self.account_info.get_all_pos().keys()).copy()
        self.logger.info(f"get all_code_set:{self.all_code_set}")
        self.init_signal_hub()

    def init_signal_hub(self):
        config = MQConfig(**MQ_CONFIG)
        self.logger.info(f'get config:{config}')
        self.signal_hub.init(config, MQ_EXCHANGE, ROUTING_KEY, MQ_QUEUE)
        self.signal_hub._handler = self.on_trade_signal
        self.signal_hub.register(CHANNEL_LIST)
        self.signal_hub.start()

    def on_trade_signal(self, data: Signal):
        self.logger.info(f'on on_trade_signal {data}')
        try:
            self.log_rabbitmq_msg(data)
            strategy_name = data.strategyName
            target_pos = self.account_info.update_and_get_target_pos(strategy_name, data.symbolName, data.pos)
            self.update_rabbitmq_msg_result(data, MsgStatus.ORDER, "报单")
            self.logger.info(f'发起报单 strategy:{data.strategyName} '
                             f'code:{data.symbolName} '
                             f'target_pos:{target_pos}')
            for factor_id, account_detail in self.trade_handle_dict.items():
                multi = 1
                if 'multi' in account_detail.get('param'):
                    multi = account_detail.get('param').get('multi', 1)
                if multi == 0:
                    continue
                order_target_pos = target_pos * multi
                if data.symbolName in account_detail['extra_pos']:
                    order_target_pos = target_pos * multi + account_detail['extra_pos'][data.symbolName]
                    self.logger.info(f'code:{data.strategyName}  in_extra_pos target_pos:{target_pos}')
                else:
                    self.logger.info(f'code:{data.strategyName} not in _extra_pos')
                trade_handle = account_detail['client_handle']
                trade_handle.order_target_pos(data.symbolName, order_target_pos)
        except Exception as e:
            self.logger.error(traceback.format_exc())
            self.logger.error(f"on_trade_signal exec err")

    def log_rabbitmq_msg(self, data: Signal):
        collection = self.mongo_client.get_database(DATABASE).get_collection(MQ_COLLECTION)
        data_dict = data.__dict__.copy()
        data_dict['ret'] = MsgStatus.NEW
        data_dict['info'] = '新插入'
        collection.insert_one(data_dict)

    def update_rabbitmq_msg_result(self, data: Signal, ret, info):
        collection = self.mongo_client.get_database(DATABASE). \
            get_collection(MQ_COLLECTION)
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
