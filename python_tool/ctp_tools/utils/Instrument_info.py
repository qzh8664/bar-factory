import pymongo

from ..utils.namespace import route
import random
import datetime
import re


class InstrumentInfo:
    def __init__(self, uri, db_name, account_id, strategy_id, logger):
        self.logger = logger
        self.mongo_client = pymongo.MongoClient(uri)
        self.db_name = db_name
        self.account_id = account_id
        self.strategy_id = strategy_id
        self.night_tick_info = {}
        self.instrument_info = {}
        self.commission_rate_info = {}

    # 加载结算价信息
    def load_settle_price(self):
        collection = self.mongo_client[self.db_name]['instrument_settle_price']
        results = collection.find()
        for result in results:
            if result['InstrumentID'] in self.instrument_info:
                self.instrument_info[result['InstrumentID']]['SettlePrice'] = result['SettlementPrice']

    # 加载夜盘结算信息
    def load_night_tick_info(self):
        self.night_tick_info.clear()
        collection = self.mongo_client[self.db_name]['night_tick_info']
        now = datetime.datetime.now().strftime('%Y%m%d')
        results = collection.find({'trade_day': now})
        for result in results:
            self.night_tick_info[result['code']] = result

    def get_night_tick_info(self, code):
        if code in self.night_tick_info:
            return self.night_tick_info[code]
        else:
            return None

    # 加载合约信息
    def load_instrument_info(self):
        self.instrument_info.clear()
        collection = self.mongo_client[self.db_name]['margin_rate']
        results = collection.find({'AccountID': self.account_id})
        for result in results:
            self.instrument_info[result['InstrumentID']] = result

    # 加载合约手续费
    def load_commission_rate(self):
        self.commission_rate_info.clear()
        collection = self.mongo_client[self.db_name]['commission_rate']
        results = collection.find({'AccountId': self.account_id})
        for result in results:
            self.commission_rate_info[result['InstrumentID']] = result

    def init(self):
        self.load_night_tick_info()
        self.load_instrument_info()
        self.load_commission_rate()
        self.load_settle_price()
        # self.logger.info(f"night_tick_info size:{len(self.night_tick_info)}")
        # self.logger.info(f"instrument_info size:{len(self.instrument_info)}")
        # self.logger.info(f"commission_rate_info size:{len(self.commission_rate_info)}")

    # 获取合约简称
    def get_brief_code(self, code):
        model = re.compile('[0-9]+')
        pos = model.search(code).span()
        return code[0:pos[0]]

    # 获取保证金标准
    def get_margin_rate(self, code):
        return self.instrument_info[code]['SettlePrice'] * \
               self.instrument_info[code]['LongMarginRatioByMoney'] * \
               self.instrument_info[code]['VolumeMultiple']

    # 获取一手的市值
    def get_value(self, code):
        return self.instrument_info[code]['SettlePrice'] * \
               self.instrument_info[code]['VolumeMultiple']

    # 获取手续费
    def get_commission_rate(self, code):
        if code in self.commission_rate_info:
            commission = self.commission_rate_info[code]
        else:
            brief_code = self.get_brief_code(code)
            commission = self.commission_rate_info[brief_code]
        return {'open': commission['OpenRatioByVolume'] + commission['OpenRatioByMoney'] * self.instrument_info[code][
            'SettlePrice']
            , 'close': commission['CloseRatioByVolume'] + commission['CloseRatioByMoney'] * self.instrument_info[code][
                'SettlePrice']
            , 'close_today': commission['CloseTodayRatioByVolume'] + commission['CloseTodayRatioByMoney'] *
                             self.instrument_info[code]['SettlePrice']}

    # 获取持仓
    def get_interest(self, code):
        return self.night_tick_info[code]['all_interest']

    # 获取市值
    def get_market_value(self, code):
        return self.instrument_info[code]['SettlePrice'] * \
               self.instrument_info[code]['VolumeMultiple'] * \
               self.night_tick_info[code]['all_interest']

    # 获取结算价
    def get_settle_price(self, code):
        return self.instrument_info[code]['SettlePrice']

    def get_night_code_list(self):
        return list(self.night_tick_info.keys())
