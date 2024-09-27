import datetime
from dateutil.relativedelta import relativedelta
import logging
import os
import numpy
import pymongo
import queue
from ctp_client.utils.exchange import exchange
import pandas as pd


class strategy:
    def __init__(self):
        self.m_content = content()
        self.tick_list = list()
        self.open_check_tick_list = list()
        self.tick_hold_list = list()
        self.exchange = exchange()
        self.times = 0
        self.last_pos = 0
        self.ask_list = list()
        self.bid_list = list()
        self.ask_price_volume_dict = dict()
        self.bid_price_volume_dict = dict()
        self.volume_flag = 500

    @staticmethod
    def get_the_mu(tick_list):
        ask_mu = tick_list[0]['AskVolume1']
        bid_mu = tick_list[0]['BidVolume1']
        return ask_mu, bid_mu

    def check_open(self):
        length = len(self.open_check_tick_list)
        if length < 2:
            return
        if self.exchange.get_position() is not None:
            return
        this_price_tick = self.open_check_tick_list[length - 1]
        speed = this_price_tick['Volume'] / this_price_tick['tick_times']
        trade_time = datetime.datetime.strptime(this_price_tick['EndTime'], '%H:%M:%S')
        last_trade_time = datetime.datetime.strptime(
            self.tick_hold_list[len(self.tick_hold_list) - 2]['EndTime'], '%H:%M:%S')
        time_during = trade_time.__sub__(last_trade_time)
        if speed > 40 or (
                this_price_tick['type'] == self.open_check_tick_list[length - 2]['type'] and time_during.seconds < 300):
            flag = 'SELL' if this_price_tick['type'] == 'DOWN' else 'BUY'
            if flag == 'BUY':
                final_price = this_price_tick['AskPrice1'] + 0.5
            else:
                final_price = this_price_tick['BidPrice1'] - 0.5
            end_time = this_price_tick['EndTime']
            self.exchange.order(this_price_tick['EndTime'], this_price_tick['code'], final_price, flag)

    @staticmethod
    def get_tick_profit(self, volume, open_price, this_price):
        return volume * (this_price - open_price)

    @staticmethod
    def check_str_time_diff_in_range(begin_time, end_time, diff):
        begin = datetime.datetime.strptime(begin_time, '%H:%M:%S')
        end = datetime.datetime.strptime(end_time, '%H:%M:%S')
        delta = end - begin
        if delta.seconds < diff:
            return True
        else:
            return False

    def check_close(self, tick):
        pos = self.exchange.get_position()
        if pos is None:
            return
        if pos['volume'] > 0:
            final_price = tick['BidPrice1'] - 0.5
        else:
            final_price = tick['AskPrice1'] + 0.5
        profit = pos['volume'] * (final_price - pos['price'])
        trade_time = datetime.datetime.strptime(tick['EndTime'], '%H:%M:%S')

        self.exchange.close_pos(tick['EndTime'], tick['code'], final_price)

    def update_price_volume(self, price_tick):
        if price_tick['AskVolume1'] > 264 and price_tick['LastAskVolume'] > self.volume_flag and price_tick[
            'type'] == 'UP':
            if price_tick['AskPrice1'] in self.ask_price_volume_dict:
                price_volume = self.ask_price_volume_dict[price_tick['AskPrice1']]
                time = price_volume['time']
                if self.check_str_time_diff_in_range(time, price_tick['EndTime'], 300):
                    if price_volume['LastAskVolume'] < price_tick['LastAskVolume']:
                        price_volume['LastAskVolume'] = price_tick['LastAskVolume']
                        price_volume['time'] = price_tick['EndTime']
                else:
                    price_volume['LastAskVolume'] = price_tick['LastAskVolume']
                    price_volume['time'] = price_tick['EndTime']
            else:
                self.ask_price_volume_dict[price_tick['AskPrice1']] = dict()
                price_volume = self.ask_price_volume_dict[price_tick['AskPrice1']]
                price_volume['LastAskVolume'] = price_tick['LastAskVolume']
                price_volume['time'] = price_tick['EndTime']
        if price_tick['BidVolume1'] > 264 and price_tick['LastBidVolume'] > self.volume_flag and price_tick[
            'type'] == 'DOWN':
            if price_tick['BidPrice1'] in self.bid_price_volume_dict:
                price_volume = self.bid_price_volume_dict[price_tick['BidPrice1']]
                time = price_volume['time']
                if self.check_str_time_diff_in_range(time, price_tick['EndTime'], 300):
                    if price_volume['LastBidVolume'] < price_tick['LastBidVolume']:
                        price_volume['LastBidVolume'] = price_tick['LastBidVolume']
                        price_volume['time'] = price_tick['EndTime']
                else:
                    price_volume['LastBidVolume'] = price_tick['LastBidVolume']
                    price_volume['time'] = price_tick['EndTime']
            else:
                self.bid_price_volume_dict[price_tick['BidPrice1']] = dict()
                price_volume = self.bid_price_volume_dict[price_tick['BidPrice1']]
                price_volume['LastBidVolume'] = price_tick['LastBidVolume']
                price_volume['time'] = price_tick['EndTime']

    def check_if_price_soft(self, price_tick):
        if price_tick['type'] == 'UP':
            temp_price = price_tick['AskPrice1']
            while temp_price > price_tick['AskPrice1'] - 2:
                if temp_price in self.bid_price_volume_dict:
                    price_volume = self.bid_price_volume_dict[temp_price]
                    if self.check_str_time_diff_in_range(price_volume['time'], price_tick['EndTime'], 300):
                        return True
                temp_price -= 0.5
        if price_tick['type'] == 'DOWN':
            temp_price = price_tick['BidPrice1']
            while temp_price < price_tick['BidPrice1'] + 2:
                if temp_price in self.ask_price_volume_dict:
                    price_volume = self.ask_price_volume_dict[temp_price]
                    if self.check_str_time_diff_in_range(price_volume['time'], price_tick['EndTime'], 300):
                        return True
                temp_price += 0.5

    def on_price_tick(self, price_tick):

        self.exchange.on_tick(price_tick)
        self.update_price_volume(price_tick)
        flag = ''
        end_time = price_tick['EndTime']
        if price_tick['AskVolume1'] > 264 and price_tick['type'] == 'UP':
            list_len = len(self.ask_list)
            if list_len > 3:
                if price_tick['LastPrice'] < self.ask_list[list_len - 1]['LastPrice'] and price_tick[
                    'LastPrice'] < \
                        self.ask_list[list_len - 2]['LastPrice']:
                    last_time = datetime.datetime.strptime(self.ask_list[list_len - 2]['EndTime'], '%H:%M:%S')
                    this_time = datetime.datetime.strptime(price_tick['EndTime'], '%H:%M:%S')
                    delte = this_time - last_time
                    if delte.seconds < 300:
                        flag = 'SELL'

            self.ask_list.append(price_tick)
            # if self.check_if_price_soft(price_tick):
            #     flag = 'BUY'
            loop_num = 4
            for tick in reversed(self.bid_list):
                loop_num -= 1
                if loop_num == 0:
                    break
                # if tick['LastPrice'] < price_tick['AskPrice1'] and tick['LastBidVolume'] > 600:
                if tick['LastBidVolume'] > 500:
                    flag = 'BUY'
        elif price_tick['BidVolume1'] > 264 and price_tick['type'] == 'DOWN':
            list_len = len(self.bid_list)
            if list_len > 3:
                if price_tick['LastPrice'] > self.bid_list[list_len - 1]['LastPrice'] and price_tick[
                    'LastPrice'] > \
                        self.bid_list[list_len - 2]['LastPrice']:
                    last_time = datetime.datetime.strptime(self.bid_list[list_len - 2]['EndTime'], '%H:%M:%S')
                    this_time = datetime.datetime.strptime(price_tick['EndTime'], '%H:%M:%S')
                    delte = this_time - last_time
                    if delte.seconds < 300:
                        flag = 'BUY'

            self.bid_list.append(price_tick)
            # if self.check_if_price_soft(price_tick):
            #     flag = 'SELL'
            loop_num = 4
            for tick in reversed(self.ask_list):
                loop_num -= 1
                if loop_num == 0:
                    break
                # if tick['LastPrice'] > price_tick['AskPrice1'] and tick['LastAskVolume'] > 600:
                if tick['LastAskVolume'] > 500:
                    flag = 'SELL'
        if flag == 'BUY':
            final_price = price_tick['AskPrice1'] + 0.5
        else:
            final_price = price_tick['BidPrice1'] - 0.5

        if flag != '':
            if not self.exchange.if_close_pos(price_tick['EndTime'], price_tick['code'], final_price, flag):
                self.exchange.order(end_time, price_tick['code'], final_price, flag)
        return

    def put_trade(self):
        self.exchange.put_trade()
        print(f'self.times:{self.times}')

    def new(self, price_tick):
        self.tick_list.append(price_tick)
        if (price_tick['AskVolume1'] > 264 and price_tick['type'] == 'UP') \
                or (price_tick['BidVolume1'] > 264 and price_tick['type'] == 'DOWN'):
            # if price_tick['AskVolume1'] > 264 or price_tick['BidVolume1'] > 264:
            self.times += 1
            flag = 'BUY' if price_tick['type'] == 'UP' else 'SELL'
            if flag == 'BUY':
                final_price = price_tick['AskPrice1'] + 0.5
            else:
                final_price = price_tick['BidPrice1'] - 0.5
            self.exchange.if_close_pos(price_tick['EndTime'], price_tick['code'], final_price, flag)
            self.exchange.order(price_tick['EndTime'], price_tick['code'], final_price, flag)
            self.tick_hold_list.append(price_tick)


class content:
    def __init__(self):
        self.mongo_client = pymongo.MongoClient('mongodb://admin:GHfC667teH@114.80.156.126:27018')


class sim_test_tool:
    def __init__(self, strategy_info):
        self.share_db_name = 'share_db'
        logging.basicConfig(level=logging.DEBUG
                            , filename=f'{os.path.dirname(__file__)}/strategy.log'
                            , filemode="a"
                            , format='[%(asctime)-15s][%(levelname)8s][%(name)s] - %(threadName)s - %(message)s'
                            , datefmt="%Y-%m-%d %H:%M:%S")
        self.logger = logging.getLogger('cta')
        self.m_content = content()
        self.strategy = strategy_info
        # self.strategy = Strategy(self.logger, self.client)
        self.symbol_list = ['CU', 'C', 'SC', 'FG', 'AU', 'B', 'ZC', 'OI', 'NI', 'AG', 'M', 'JR', 'JM', 'SR', 'TA', 'I',
                            'PP', 'BB', 'HC', 'PB', 'BU', 'P', 'JD', 'AP', 'L', 'SN', 'CS', 'EG', 'V', 'WR', 'ZN', 'RU',
                            'FB', 'J', 'RI', 'PM', 'MA', 'RS', 'AL', 'RB', 'LR', 'CY', 'SM', 'A', 'Y', 'FU', 'RM', 'SF',
                            'WH', 'SP', 'CF']
        self.tick_list = list()

    def load_tick_info(self, trade_date, code, time):
        collection = self.m_content.mongo_client['ctp_dev']['fe_tick']
        print(f'trade_date:{trade_date} code:{code}')
        # results = collection.find(
        #     {'TradingDay': trade_date, 'InstrumentID': code,
        #      '$and': [{'BeginTime': {'$gt': '14:31'}}, {'BeginTime': {'$lt': '25:50'}}]},
        #     {'_id': 0})
        results = collection.find(
            {'TradingDay': trade_date,
             'InstrumentID': code,
             '$and': [{'BeginTime': {'$gt': '09:00'}},
                      {'BeginTime': {'$lt': '21:00'}},
                      {'Volume': {'$gt': 100}}]},
            {'_id': 0})
        code_up_volume_sum = dict()
        code_up_times_sum = dict()
        for result in results:
            self.tick_list.append({'code': result['InstrumentID'],
                                   'AskPrice1': result['AskPrice1'],
                                   'AskVolume1': result['AskVolume1'],
                                   'BidPrice1': result['BidPrice1'],
                                   'BidVolume1': result['BidVolume1'],
                                   'LastPrice': result['LastPrice'],
                                   'OpenInterest': result['OpenInterest'],
                                   'Volume': result['Volume'],
                                   'tick_times': result['tick_times'],
                                   'BeginTime': result['BeginTime'],
                                   'EndTime': result['EndTime'],
                                   'type': result['type'],
                                   'LastAskPrice': result['LastAskPrice'],
                                   'LastAskVolume': result['LastAskVolume'],
                                   'LastBidPrice': result['LastBidPrice'],
                                   'LastBidVolume': result['LastBidVolume']})
        # self.tick_list.sort(key=lambda x: x['BeginTime'])

    def loop(self):
        for tick in self.tick_list:
            self.strategy.on_price_tick(tick)

    def put_trade(self):
        self.strategy.put_trade()


def test_data_frame():
    data = [['Google', 10], ['Runoob', 12], ['Wiki', 13]]
    aa = pd.DataFrame(data, columns=['Site', 'Age'])
    aa.set_index("Site", inplace=True)
    aa = aa.stack()
    print(aa)


if __name__ == '__main__':
    strategy_obj = strategy()
    tool = sim_test_tool(strategy_obj)
    tool.load_tick_info('20220621', 'i2209', '21:00')
    tool.loop()
    tool.put_trade()
