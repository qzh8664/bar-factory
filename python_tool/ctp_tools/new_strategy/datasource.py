import csv
import datetime
from dataclasses import dataclass
from collections import defaultdict, OrderedDict

import pymongo
import datetime
from dateutil.relativedelta import relativedelta
import pandas as pd


@dataclass
class DayBar:
    update: datetime.datetime
    code: str
    open: float
    close: float
    high: float
    low: float
    settle: float
    oi: int
    vol: int
    symbol: str


class DataSource:

    def __init__(self, begin_date):
        self._begin_date = begin_date
        self._size = 0
        self._idx = 0
        self.share_db_name = 'share_db'
        self.mongo_client = pymongo.MongoClient('mongodb://admin:GHfC667teH@114.80.156.126:27018')
        self.trade_date_list = list()
        self.trade_date_set = set()
        self.trade_date_dict = dict()
        self.all_bar_info = list()
        self.symbol_list = ['CU', 'C', 'SC', 'FG', 'AU', 'B', 'ZC', 'OI', 'NI', 'AG', 'M', 'JM', 'SR', 'TA', 'I',
                            'PP', 'BB', 'HC', 'PB', 'BU', 'P', 'JD', 'AP', 'L', 'SN', 'CS', 'EG', 'V', 'WR', 'ZN', 'RU',
                            'FB', 'J', 'PM', 'MA', 'AL', 'RB', 'CY', 'SM', 'A', 'Y', 'FU', 'RM', 'SF',
                            'WH', 'SP', 'CF']
        self.sma_info_list = list()
        self.sma_info_pos = dict()
        self.init_from_db()
        self.load_sma_info()

    def load_sma_info(self):
        print("load_sma_info begin")
        collection = self.mongo_client['ctp_dev']['bar_ma']
        sma_info = list()
        results = collection.find({})
        for result in results:
            sma_info.append(result)
        self.sma_info_list = sorted(sma_info, key=lambda s: (s['code'], s['trade_date']))
        for i in range(len(self.sma_info_list)):
            self.sma_info_pos[self.sma_info_list[i]['code'], self.sma_info_list[i]['trade_date']] = i
        print("load_sma_info end")
        collection = self.mongo_client[self.share_db_name]['day_bar']
        bar_results = collection.find({})
        for bar in bar_results:
            if (bar['code'], bar['trade_date']) in self.sma_info_pos:
                pos = self.sma_info_pos[bar['code'], bar['trade_date']]
                self.sma_info_list[pos]['colse'] = bar['close']

    def get_sma_30(self, code, trade_date, trade_price):
        cur_pos = self.sma_info_pos[code, trade_date]
        last_gold_pos = 0
        cycle_times = 0
        high = 0
        low = 1000000
        high_pos = 0
        low_pos = 0
        this_sma = self.sma_info_pos[cur_pos]
        if this_sma['MA20'] > trade_price:
            cur_flag = 'low'
            flag = 'low'
        else:
            cur_flag = 'high'
            flag = 'high'
        length = 0
        while length < 100:
            loop_pos = cur_pos - length
            loop_sma = self.sma_info_pos[loop_pos]
            if loop_pos < 0 or self.sma_info_pos[loop_pos]['code'] != self.sma_info_pos[cur_pos]['code']:
                break
            if last_gold_pos == 0:
                if cur_flag == 'low':
                    if loop_sma['MA20'] < loop_sma['close']:
                        last_gold_pos = length
                else:
                    if loop_sma['MA20'] > loop_sma['close']:
                        last_gold_pos = length
            if length < 30:
                if flag == 'low':
                    if loop_sma['MA20'] < loop_sma['close']:
                        cycle_times += 1
                        flag = 'high'
                else:
                    if loop_sma['MA20'] > loop_sma['close']:
                        cycle_times += 1
                        flag = 'low'
                if loop_sma['close'] > high:
                    high = loop_sma['close']
                    high_pos = length
                if loop_sma['low'] < low:
                    low = loop_sma['close']
                    low_pos = length
            length += 1
        return last_gold_pos, cycle_times, cur_flag, low, low_pos, high, high_pos

    # 加载交易日列表,只加载过去N年之后的日期
    def load_trade_date(self, begin_date):
        ValidDate = datetime.datetime.now() + relativedelta(days=-3)
        strValidDate = ValidDate.strftime('%Y%m%d')
        collection = self.mongo_client[self.share_db_name]['basic_info']
        result = collection.find_one({'table': 'trading_calendar'})
        if result is None:
            return
        all_trade_data = result['data']
        for trade_data in all_trade_data:
            time = datetime.datetime.strptime(trade_data, '%Y%m%d')
            if begin_date <= trade_data < strValidDate:
                self.trade_date_list.append(time.strftime('%Y-%m-%d'))
            self.trade_date_set.add(time.strftime('%Y-%m-%d'))

    # 获取上一个
    def get_last_trade_date(self, trade_date):
        last_trade_date = datetime.datetime.strptime(trade_date, '%Y-%m-%d') + relativedelta(days=-1)
        while last_trade_date.strftime('%Y-%m-%d') not in self.trade_date_set:
            last_trade_date = last_trade_date + relativedelta(days=-1)
        return last_trade_date

    def get_trade_day_bar_info(self, trade_date, code):
        if (code, trade_date) in self.trade_date_dict:
            return self.trade_date_dict[code, trade_date]

    def load_trade_instrument(self, trade_date):
        collection = self.mongo_client[self.share_db_name]['day_bar']
        settle_price_info = dict()
        trade_instrument_list = list()
        results = collection.find({'trade_date': trade_date})
        # 只加载成交量最多的
        for result in results:
            # print(f"result['symbol'] :{result['symbol']}")
            if result['symbol'] not in self.symbol_list:
                continue
            if result['symbol'] not in settle_price_info:
                settle_price_info[result['symbol']] = result
            else:
                pre_info = settle_price_info[result['symbol']]
                if pre_info['volume'] < result['volume']:
                    settle_price_info[result['symbol']] = result
            if result['turnover'] < 500000000:
                continue
        for info in settle_price_info.values():
            trade_instrument_list.append(
                DayBar(
                    code=info['code'],
                    update=trade_date,
                    open=float(info['open']),
                    close=float(info['close']),
                    high=float(info['high']),
                    low=float(info['low']),
                    settle=float(info['settle']),
                    oi=int(float(info['openint'])),
                    vol=int(float(info['volume'])),
                    symbol=str(info['symbol']),
                )
            )
        return trade_instrument_list

    def init_from_db(self):
        self.load_trade_date(self._begin_date)
        for trade_date in self.trade_date_list:
            trade_instrument_list = self.load_trade_instrument(trade_date)
            for instrument in trade_instrument_list:
                code = instrument.code
                update = instrument.update
                self.trade_date_dict[code, update] = instrument
            self.all_bar_info.append(trade_instrument_list)
        self._size = len(self.all_bar_info)

    def next(self):
        bars = []
        if self._idx >= self._size:
            return None, bars, True
        bar = self.all_bar_info[self._idx]
        now = bar[0].update
        self._idx += 1
        if self._idx > self._size:
            flag = True
        else:
            flag = False
        return now, bars, flag
