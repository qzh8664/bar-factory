import math

import numpy
import pymongo
import talib
import datetime
from dateutil.relativedelta import relativedelta
import logging
import os
import mysql.connector
from python.utils.util import mysql_client


class bar_tag:
    ma_5 = []
    ma_10 = []
    ma_20 = []
    ma_40 = []
    ma_60 = []


class ma:
    def __init__(self):
        self.ma_5 = {}
        self.ma_10 = {}
        self.ma_20 = {}
        self.share_db_name = 'share_db'
        self.mongo_client = pymongo.MongoClient('mongodb://admin:GHfC667teH@114.80.156.126:27018')
        self.cur_price = dict()
        self.trade_date_list = list()
        self.trade_date_set = set()
        self.symbol_list = ['CU', 'C', 'SC', 'FG', 'AU', 'B', 'ZC', 'OI', 'NI', 'AG', 'M', 'JM', 'SR', 'TA', 'I',
                            'PP', 'BB', 'HC', 'PB', 'BU', 'P', 'JD', 'AP', 'L', 'SN', 'CS', 'EG', 'V', 'WR', 'ZN', 'RU',
                            'FB', 'J', 'PM', 'MA', 'RS', 'AL', 'RB', 'CY', 'SM', 'A', 'Y', 'FU', 'RM', 'SF', 'SP', 'CF']
        self.mysql_client1 = mysql.connector.connect(
            host="114.80.156.126",
            user="ctp",
            passwd="s43LK2yteWZopNv9",
            database="ctp"
        )

    def calc_ma(self):
        close = numpy.random.random(100)

    def load_ma(self):
        pass

    def load_trade_instrument(self, trade_date):
        collection = self.mongo_client[self.share_db_name]['day_bar']
        settle_price_info = dict()
        trade_instrument_list = list()
        results = collection.find({'trade_date': trade_date})
        # 只加载成交量最多的
        for result in results:
            trade_instrument_list.append({'code': result['code'],
                                          'close': result['close'],
                                          'open': result['open'],
                                          'low': result['low'],
                                          'high': result['high'],
                                          'symbol': result['symbol']})
        return trade_instrument_list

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

    def on_db_insert(self, date):
        # self.logger.info(f'@on_db_insert:{date}')
        if 'table' not in date or 'detail' not in date:
            return
        table = date['table']
        detail = date['detail']
        if not isinstance(detail, dict):
            return
        fields = ""
        value_pos = ""
        value_fields = []
        for key, value in detail.items():
            fields += key + ','
            value_pos += '%s' + ','
            value_fields.append(value)
        fields = fields.strip(',')
        value_pos = value_pos.strip(',')

        sql_buf = f"INSERT INTO {table}({fields}) VALUES({value_pos})"
        value_fields_tuple = tuple(value_fields)
        # self.logger.info(f'on_db_insert sql_buf:{sql_buf} value:{value_fields_tuple}')
        try:
            cursor = self.mysql_client1.cursor()
            cursor.execute(sql_buf, value_fields_tuple)
            self.mysql_client1.commit()
        except mysql.connector.OperationalError as e:
            print(f'on_db_insert error{repr(e)} and try re_connect_mysql')
        except Exception as e:
            print(f'on_db_insert error{repr(e)}')

    # 做数据统计
    def loop2(self):
        bar_pos_dict = dict()
        bar_tag_dict = dict()
        bar_dict = dict()
        for trade_date in self.trade_date_list:
            trade_instrument_list = self.load_trade_instrument(trade_date)
            for instrument in trade_instrument_list:
                code = instrument['code']
                output = dict()
                output['code'] = instrument['code']
                output['symbol'] = instrument['symbol']
                output['close'] = instrument['close']
                output['trade_date'] = trade_date
                if code not in bar_dict:
                    bar_dict[code] = []
                bar_dict[code].append(output)
                bar_pos_dict[code, len(bar_dict[code]) - 1] = trade_date

        for code, bar_list in bar_dict.items():
            close_list = []
            for info in bar_list:
                close_list.append(info['close'])
            bar_tag_dict[code] = bar_tag()
            close__numpy_array = numpy.array(close_list)
            bar_tag_dict[code].ma_5 = talib.SMA(close__numpy_array, 5)
            bar_tag_dict[code].ma_10 = talib.SMA(close__numpy_array, 10)
            bar_tag_dict[code].ma_20 = talib.SMA(close__numpy_array, 20)
            bar_tag_dict[code].ma_40 = talib.SMA(close__numpy_array, 40)
            bar_tag_dict[code].ma_60 = talib.SMA(close__numpy_array, 60)

        for code, bar_list in bar_tag_dict.items():
            for index in range(len(bar_list.ma_5)):
                insert_info = dict()
                insert_info['code'] = code
                insert_info['trade_date'] = bar_pos_dict[code, index]
                if not math.isnan(bar_list.ma_5[index]):
                    insert_info['MA5'] = bar_list.ma_5[index]
                if not math.isnan(bar_list.ma_10[index]):
                    insert_info['MA10'] = bar_list.ma_10[index]
                if not math.isnan(bar_list.ma_20[index]):
                    insert_info['MA20'] = bar_list.ma_20[index]
                if not math.isnan(bar_list.ma_40[index]):
                    insert_info['MA40'] = bar_list.ma_40[index]
                if not math.isnan(bar_list.ma_60[index]):
                    insert_info['MA60'] = bar_list.ma_60[index]
                # date = {'table': 'bar_ma', 'detail': insert_info}
                collection = self.mongo_client['ctp_dev']['bar_ma']
                collection.insert_one(insert_info)
                # self.on_db_insert(date)


if __name__ == '__main__':
    tool = ma()
    tool.load_trade_date('20140101')
    tool.loop2()
