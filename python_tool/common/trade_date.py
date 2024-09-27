import pymongo
from dateutil.relativedelta import relativedelta
import datetime
import pandas as pd


class trade_date_tool:
    def __init__(self):
        self.trade_date_set = set()
        self.trade_date_list = list()
        self.trade_next_date_dict = dict()
        self.code_df = pd.DataFrame()

    def init(self, mongo_client):
        self.load_trade_date(mongo_client)
        self.load_code_info(mongo_client)

    def load_code_info(self, mongo_client):
        all_code_list = list()
        collection = mongo_client['share_db']['basic_info']
        result = collection.find_one({'table': 'future_info'})
        if result is None:
            return
        all_code_info = result['data']
        for symbol, value in all_code_info.items():
            code = symbol.upper()
            all_code_list.append({'symbol': code, 'multiplier': value['multiplier'], 'tick_size': value['tick_size']})
        self.code_df = pd.DataFrame(all_code_list)
        return self.code_df

    # 加载交易日列表,只加载过去N年之后的日期
    def load_trade_date(self, mongo_client):
        collection = mongo_client['share_db']['basic_info']
        result = collection.find_one({'table': 'trading_calendar'})
        if result is None:
            return
        all_trade_data = result['data']
        for trade_data in all_trade_data:
            time = datetime.datetime.strptime(trade_data, '%Y%m%d')
            self.trade_date_set.add(time.strftime('%Y-%m-%d'))
            self.trade_date_list.append(time.strftime('%Y-%m-%d'))
        # for trade_data in self.trade_date_set:
        #     self.trade_next_date_dict[trade_data] = self.get_next_trade_date(trade_data)

    def get_trade_date(self, check_time="18:00"):
        trade_date = datetime.datetime.now()
        if trade_date.strftime('%H:%M') >= check_time:
            trade_date = trade_date + relativedelta(days=1)
        while trade_date.strftime('%Y-%m-%d') not in self.trade_date_set:
            trade_date = trade_date + relativedelta(days=1)
        return trade_date.strftime('%Y-%m-%d')

    def get_last_n_trade_date(self, n, trade_date=None):
        if trade_date is None:
            last_trade_date = datetime.datetime.now().strftime('%Y-%m-%d')
        else:
            last_trade_date = trade_date
        while n > 0:
            last_trade_date = self.get_last_trade_date(last_trade_date)
            n -= 1
        return last_trade_date

    def get_last_trade_date(self, trade_date):
        last_trade_date = datetime.datetime.strptime(trade_date, '%Y-%m-%d') + relativedelta(days=-1)
        while last_trade_date.strftime('%Y-%m-%d') not in self.trade_date_set:
            last_trade_date = last_trade_date + relativedelta(days=-1)
        return last_trade_date.strftime('%Y-%m-%d')

    def get_next_trade_date(self, trade_date):
        last_trade_date = datetime.datetime.strptime(trade_date, '%Y-%m-%d') + relativedelta(days=1)
        if trade_date > '2024-12-29':
            return trade_date
        while last_trade_date.strftime('%Y-%m-%d') not in self.trade_date_set:
            last_trade_date = last_trade_date + relativedelta(days=1)
        return last_trade_date.strftime('%Y-%m-%d')

    def get_next_trade_date_1(self, trade_date):
        return self.trade_next_date_dict[trade_date]

    def is_holiday(self):
        now = datetime.datetime.now()
        if now.hour >= 3:
            if now.strftime('%Y-%m-%d') not in self.trade_date_set:
                return True
        else:
            if now.isoweekday() == 6:
                return True
        return False

    def str_is_holiday(self, date_str):
        if date_str not in self.trade_date_set:
            return True
        return False

    def get_between_date(self, begin_date, end_date):
        between_date = [element for element in self.trade_date_list if begin_date <= element <= end_date]
        return between_date
