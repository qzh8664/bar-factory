import pymongo
import pandas as pd
from ..utils.namespace import route
import random
import datetime
from dateutil.relativedelta import relativedelta
import re


# 合约指标信息
class instrument_info:
    def __init__(self):
        # 合约代码
        self.code = str()
        # 合约简称
        self.brief_code = str()
        # 保证金标准
        self.margin_rate = 0.0
        # 一手市值
        self.market_value = 0.0
        # 合约上一结算价
        self.pre_settle_price = 0.0
        # 一个tick的价格
        self.price_tick = 0.0
        # 合约乘数
        self.volume_multiple = 0.0
        # 手续费
        self.open_commission_rate = 0.0
        self.close_commission_rate = 0.0
        self.close_today_commission_rate = 0.0
        # 上一收盘价
        self.pre_close_price = 0.0
        # 上一开盘价
        self.pre_open_price = 0.0
        # 上一最低价
        self.pre_low_price = 0.0
        # 上一最高价
        self.pre_high_price = 0.0
        # 最高价 最低价的先后顺序,高在前为真
        self.is_high_begin = False
        # 上一天波动率,后续再计算
        self.pre_volatility = 0
        # 历史最高价
        self.his_high = 0
        # 历史最低价
        self.his_low = 0
        # 30天最低价
        self.his_10_low = 0
        # 30天最高价
        self.his_10_high = 0
        # 10天 最高价 最低价的先后顺序,高在前为真
        self.is_10_high_begin = False
        self.pre_10_day_bar = []


class his_information:
    def __init__(self, content, symbol_list, db_name, account_id, strategy_id, trade_date):
        self.share_db_name = 'share_db'
        self.db_name = db_name
        self.trade_date = trade_date
        self.account_id = account_id
        self.strategy_id = strategy_id
        self.content = content
        self.trade_date_set = set()
        self.load_trade_date()
        self.instrument_info = dict()
        self.load_settle_price(symbol_list)
        self.load_pre_bar()
        self.load_instrument_info()
        self.load_commission_rate()
        self.load_pre_day_bar()
        # for info in self.instrument_info.values():
        #     print(f"code:{info.code}")
        #     print(f"margin_rate:{info.margin_rate}")
        #     print(f"market_value:{info.market_value}")
        #     print(f"open_commission_rate:{info.open_commission_rate}")
        #     print(f"close_commission_rate:{info.close_commission_rate}")
        #     print(f"close_today_commission_rate:{info.close_today_commission_rate}")
        #     print(f"his_high:{info.his_high}")
        #     print(f"his_low:{info.his_low}")
        #     print(f"his_10_low:{info.his_10_low}")
        #     print(f"his_10_high:{info.his_10_high}")
        #     print(f"pre_low_price:{info.pre_low_price}")
        #     print(f"pre_high_price:{info.pre_high_price}")
        #     print(f"pre_open_price:{info.pre_open_price}")
        #     print(f"pre_close_price:{info.pre_close_price}")
        #     print(f"is_high_begin:{info.is_high_begin}")
        #     print(f"price_tick:{info.price_tick}")
        #     print(f"volume_multiple:{info.volume_multiple}")

    def get_instrument_basic_tick(self, code):
        info = self.instrument_info[code]
        return info.price_tick * info.volume_multiple

    def get_instrument_info(self, code):
        return self.instrument_info[code]

    def get_trade_code_list(self):
        return list(self.instrument_info.keys())

    def load_pre_day_bar(self):
        n_last_trade_date = self.get_n_last_trade_date(10)
        collection = self.content.mongo_client[self.share_db_name]['day_bar']
        for code in self.instrument_info.keys():
            high = 0
            low = 1000000
            high_10 = 0
            low_10 = 1000000
            high_10_time = ''
            low_10_time = ''
            results = collection.find({'code': code})
            for result in results:
                if result['close'] > high:
                    high = result['close']
                if result['close'] < low:
                    low = result['close']
                if result['trade_date'] in n_last_trade_date:
                    if result['close'] > high_10:
                        high_10 = result['close']
                        high_10_time = result['trade_date']
                    if result['close'] < low_10:
                        low_10 = result['close']
                        low_10_time = result['trade_date']
                    result.pop('_id')
                    self.instrument_info[code].pre_10_day_bar.append(result)
            self.instrument_info[code].pre_10_day_bar = \
                sorted(self.instrument_info[code].pre_10_day_bar, key=lambda info: info['trade_date'])
            self.instrument_info[code].his_high = high
            self.instrument_info[code].his_low = low
            self.instrument_info[code].his_10_high = high_10
            self.instrument_info[code].his_10_low = low_10
            if high_10_time < low_10_time:
                self.instrument_info[code].is_10_high_begin = True
            else:
                self.instrument_info[code].is_10_high_begin = False

    # 加载交易日列表,只加载过去一年之后的日期
    def load_trade_date(self):
        ValidDate = datetime.datetime.now() + relativedelta(months=-12)
        strValidDate = ValidDate.strftime('%Y%m%d')
        collection = self.content.mongo_client[self.share_db_name]['basic_info']
        result = collection.find_one({'table': 'trading_calendar'})
        if result is None:
            return
        all_trade_data = result['data']
        for trade_data in all_trade_data:
            if trade_data > strValidDate:
                self.trade_date_set.add(trade_data)

    # 获取过去N个交易日列表
    def get_n_last_trade_date(self, n):
        trade_date = datetime.datetime.now() + relativedelta(days=-1)
        last_trade_date_list = []
        while n > 0:
            if trade_date.strftime('%Y%m%d') in self.trade_date_set:
                last_trade_date_list.append(trade_date.strftime('%Y-%m-%d'))
                n = n - 1
            trade_date = trade_date + relativedelta(days=-1)
        return last_trade_date_list

    # 获取当前交易日
    def get_trade_date(self):
        trade_date = datetime.datetime.now()
        if trade_date.strftime("%H%M") >= "2030":
            trade_date = trade_date + relativedelta(days=1)
        while trade_date.strftime('%Y%m%d') not in self.trade_date_set:
            trade_date = trade_date + relativedelta(days=1)
        return trade_date

    # 获取上一个
    def get_last_trade_date(self):
        last_trade_date = datetime.datetime.now()
        if last_trade_date.strftime("%H%M") < "2030":
            last_trade_date = last_trade_date + relativedelta(days=-1)
        while last_trade_date.strftime('%Y%m%d') not in self.trade_date_set:
            last_trade_date = last_trade_date + relativedelta(days=-1)
        return last_trade_date

    # 加载结算价信息
    def load_settle_price(self, symbol_list):
        collection = self.content.mongo_client[self.share_db_name]['day_bar']
        last_trade_date = self.get_last_trade_date()
        settle_price_info = dict()
        results = collection.find({'trade_date': last_trade_date.strftime('%Y-%m-%d')})
        # 只加载成交量最多的
        for result in results:
            if result['symbol'] not in symbol_list:
                continue
            # if result['volume'] < 100000:
            #     continue
            if result['symbol'] not in settle_price_info:
                settle_price_info[result['symbol']] = result
            else:
                pre_info = settle_price_info[result['symbol']]
                if pre_info['volume'] < result['volume']:
                    settle_price_info[result['symbol']] = result
        self.instrument_info.clear()
        for info in settle_price_info.values():
            info.pop('_id')
            obj_info = instrument_info()
            obj_info.code = info['code']
            obj_info.pre_settle_price = info['settle']
            obj_info.pre_close_price = info['close']
            obj_info.pre_open_price = info['open']
            obj_info.pre_low_price = info['low']
            obj_info.pre_high_price = info['high']
            obj_info.brief_code = self.get_brief_code(info['code'])
            self.instrument_info[info['code']] = obj_info

    # 加载上一天的bar数据，计算各项指标,后续再添加
    def load_pre_bar(self):
        collection = self.content.mongo_client[self.share_db_name]['fu_minbar']
        last_trade_date = self.get_last_trade_date()
        for code, info in self.instrument_info.items():
            bar_info_list = list()
            results = collection.find({'code': code, 'trade_date': last_trade_date.strftime('%Y-%m-%d')})
            for result in results:
                del result['_id']
                info = result
                str_p = str(info['date']) + ' ' + str(info['time']).zfill(6)
                info['trade_time'] = datetime.datetime.strptime(str_p, '%Y%m%d %H%M%S')
                bar_info_list.append(info)
            bar_info_list = sorted(bar_info_list, key=lambda quota1: quota1['trade_time'])
            high_time = last_trade_date
            high = 0.0
            low_time = last_trade_date
            low = 1000000
            for bar_info in bar_info_list:
                if bar_info['close'] > high:
                    high = bar_info['close']
                    high_time = bar_info['trade_time']
                if bar_info['close'] < low:
                    low = bar_info['close']
                    low_time = bar_info['trade_time']
            print(f"code:{code} low_time:{low_time} high_time:{high_time}")
            if high_time < low_time:
                self.instrument_info[code].is_high_begin = True
            else:
                self.instrument_info[code].is_high_begin = False

    # 加载合约信息
    def load_instrument_info(self):
        collection = self.content.mongo_client[self.db_name]['margin_rate']
        results = collection.find({'AccountID': self.account_id})
        for result in results:
            if result['InstrumentID'] in self.instrument_info:
                self.instrument_info[result['InstrumentID']].margin_rate = \
                    self.instrument_info[result['InstrumentID']].pre_settle_price * result['LongMarginRatioByMoney'] * \
                    result['VolumeMultiple']

                self.instrument_info[result['InstrumentID']].market_value = \
                    self.instrument_info[result['InstrumentID']].pre_settle_price * result['VolumeMultiple']

                self.instrument_info[result['InstrumentID']].price_tick = result['PriceTick']
                self.instrument_info[result['InstrumentID']].volume_multiple = result['VolumeMultiple']

    # 加载合约手续费
    def load_commission_rate(self):
        collection = self.content.mongo_client[self.db_name]['commission_rate']
        results = collection.find({'AccountId': self.account_id})
        for result in results:
            for code, value in self.instrument_info.items():
                if value.brief_code != result['InstrumentID']:
                    continue
                self.instrument_info[code].open_commission_rate = \
                    result['OpenRatioByVolume'] + result['OpenRatioByMoney'] * \
                    self.instrument_info[code].pre_settle_price

                self.instrument_info[code].close_commission_rate = \
                    result['CloseRatioByVolume'] + result['CloseRatioByMoney'] * \
                    self.instrument_info[code].pre_settle_price

                self.instrument_info[code].close_today_commission_rate = \
                    result['CloseTodayRatioByVolume'] + result['CloseTodayRatioByMoney'] * \
                    self.instrument_info[code].pre_settle_price
                if self.instrument_info[code].close_today_commission_rate < 1:
                    self.instrument_info[code].close_today_commission_rate = \
                        self.instrument_info[code].close_commission_rate

    # 获取合约简称
    def get_brief_code(self, code):
        model = re.compile('[0-9]+')
        pos = model.search(code).span()
        return code[0:pos[0]]
