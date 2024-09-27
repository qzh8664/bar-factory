import datetime
from dateutil.relativedelta import relativedelta
import logging
import os
import mysql.connector
import numpy
import talib
from python.utils.util import mysql_client

from ctp_client.utils.his_information import his_information
import pymongo
from ctp_client.strategy.new_day_strategy import Strategy


class sim_client:
    def __init__(self, master):
        self.strategy_account = ''
        self.strategy_id = ''
        self.pos_cache = dict()
        self.master = master
        self.trade_log = list()
        self.total = 0

    def insert_match_smart_order(self, instrument, volume, time, pos):
        if instrument not in self.pos_cache.keys():
            self.pos_cache[instrument] = dict()
            if volume > 0:
                self.pos_cache[instrument]['direction'] = '0'
                self.pos_cache[instrument]['volume'] = volume
            elif volume < 0:
                self.pos_cache[instrument]['direction'] = '1'
                self.pos_cache[instrument]['volume'] = -volume
            self.pos_cache[instrument]['code'] = instrument
            self.pos_cache[instrument]['open_price'] = self.master.get_cur_price(instrument)
            self.pos_cache[instrument]['open_time'] = time
            self.pos_cache[instrument]['open_pos'] = pos
        else:
            open_direction = self.pos_cache[instrument]['direction']
            close_price = self.master.get_cur_price(instrument)
            flag = (self.pos_cache[instrument]['open_price'] < close_price and open_direction == '0') \
                   or (self.pos_cache[instrument]['open_price'] > close_price and open_direction == '1')
            self.trade_log.append({'code': instrument,
                                   'flag': flag,
                                   'open_price': self.pos_cache[instrument]['open_price'],
                                   'open_time': self.pos_cache[instrument]['open_time'],
                                   'direction': open_direction,
                                   'close_price': self.master.get_cur_price(instrument),
                                   'close_time': time})
            if open_direction == '0':
                self.total += close_price - self.pos_cache[instrument]['open_price']
            else:
                self.total += self.pos_cache[instrument]['open_price'] - close_price
            if self.pos_cache[instrument]['direction'] == '0':
                self.pos_cache[instrument]['volume'] += volume
            else:
                self.pos_cache[instrument]['volume'] = -self.pos_cache[instrument]['volume'] + volume
            if self.pos_cache[instrument]['volume'] > 0:
                self.pos_cache[instrument]['direction'] = '0'
            elif self.pos_cache[instrument]['volume'] < 0:
                self.pos_cache[instrument]['direction'] = '1'
                self.pos_cache[instrument]['volume'] = -self.pos_cache[instrument]['volume']
            else:
                del self.pos_cache[instrument]
            return
        self.pos_cache[instrument]['open_price'] = self.master.get_cur_price(instrument)

    def print_log(self):
        for log in self.trade_log:
            self.master.logger.info(f"close_pos code:{log}")
        self.master.logger.info(f"total code:{self.total}")
        print(len(self.trade_log))
        print(self.total)

    def get_all_strategy_position_value(self):
        pos_dict = {}
        for instrument, pos_info in self.pos_cache.items():
            if pos_info.get("direction", 0) == '0':
                volume = pos_info.get('volume', 0)
            else:
                volume = -pos_info.get('volume', 0)
            pos_dict.update({instrument: volume})
        return pos_dict

    def query_strategy_position_detail(self, instrument):
        if instrument in self.pos_cache:
            return self.pos_cache[instrument]
        else:
            return dict()

    def get_strategy_position_value(self, instrument):
        if instrument in self.pos_cache.keys():
            if self.pos_cache[instrument]['direction'] == '0':
                return self.pos_cache[instrument]['volume']
            else:
                return -self.pos_cache[instrument]['volume']
        else:
            return 0


class content:
    def __init__(self):
        self.mongo_client = pymongo.MongoClient('mongodb://admin:GHfC667teH@114.80.156.126:27018')


class sim_test_tool:
    def __init__(self):
        self.share_db_name = 'share_db'
        logging.basicConfig(level=logging.DEBUG
                            , filename=f'{os.path.dirname(__file__)}/strategy.log'
                            , filemode="a"
                            , format='[%(asctime)-15s][%(levelname)8s][%(name)s] - %(threadName)s - %(message)s'
                            , datefmt="%Y-%m-%d %H:%M:%S")
        self.logger = logging.getLogger('cta')
        self.m_content = content()
        self.client = sim_client(self)
        # self.strategy = Strategy(self.logger, self.client)
        self.symbol_list = ['CU', 'C', 'SC', 'FG', 'AU', 'B', 'ZC', 'OI', 'NI', 'AG', 'M', 'JR', 'JM', 'SR', 'TA', 'I',
                            'PP', 'BB', 'HC', 'PB', 'BU', 'P', 'JD', 'AP', 'L', 'SN', 'CS', 'EG', 'V', 'WR', 'ZN', 'RU',
                            'FB', 'J', 'RI', 'PM', 'MA', 'RS', 'AL', 'RB', 'LR', 'CY', 'SM', 'A', 'Y', 'FU', 'RM', 'SF',
                            'WH', 'SP', 'CF']
        self.cur_price = dict()
        self.trade_date_list = list()
        self.trade_date_set = set()
        self.mysql_client1 = mysql.connector.connect(
            host="114.80.156.126",
            user="ctp",
            passwd="s43LK2yteWZopNv9",
            database="ctp"
        )

    def set_cur_price(self, code, price):
        self.cur_price[code] = price

    def get_cur_price(self, code):
        return self.cur_price[code]

    def load_last_bar(self, trade_date, code):
        collection = self.m_content.mongo_client[self.share_db_name]['day_bar']
        print(f'trade_date:{trade_date} code:{code}')
        results = collection.find({'trade_date': trade_date, 'code': code})
        for result in results:
            return {'code': result['code'],
                    'close': result['close'],
                    'open': result['open'],
                    'low': result['low'],
                    'high': result['high'],
                    'symbol': result['symbol']}

    def load_trade_instrument(self, trade_date):
        collection = self.m_content.mongo_client[self.share_db_name]['day_bar']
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
            trade_instrument_list.append({'code': info['code'],
                                          'close': info['close'],
                                          'open': info['open'],
                                          'low': info['low'],
                                          'high': info['high'],
                                          'symbol': info['symbol']})
        return trade_instrument_list

    # 加载交易日列表,只加载过去N年之后的日期
    def load_trade_date(self, begin_date):
        ValidDate = datetime.datetime.now() + relativedelta(days=-3)
        strValidDate = ValidDate.strftime('%Y%m%d')
        collection = self.m_content.mongo_client[self.share_db_name]['basic_info']
        result = collection.find_one({'table': 'trading_calendar'})
        if result is None:
            return
        all_trade_data = result['data']
        for trade_data in all_trade_data:
            time = datetime.datetime.strptime(trade_data, '%Y%m%d')
            if begin_date <= trade_data < strValidDate:
                self.trade_date_list.append(time.strftime('%Y-%m-%d'))
            self.trade_date_set.add(time.strftime('%Y-%m-%d'))

    # 获取上一个3AKx4sEgzZySFhQT
    def get_last_trade_date(self, trade_date):
        last_trade_date = datetime.datetime.strptime(trade_date, '%Y-%m-%d') + relativedelta(days=-1)
        while last_trade_date.strftime('%Y-%m-%d') not in self.trade_date_set:
            last_trade_date = last_trade_date + relativedelta(days=-1)
        return last_trade_date

    def get_this_trade_bar_info(self, trade_date, code):
        his_day_bar_info = dict()
        collection = self.m_content.mongo_client['share_db']['fu_minbar']
        results = collection.find({'code': code, 'trade_date': trade_date})
        for result in results:
            del result['_id']
            str_time = str(result['time']).zfill(6)
            if str_time not in his_day_bar_info:
                his_day_bar_info[str_time] = list()
            his_day_bar_info[str_time].append(result)
        time_list = list(his_day_bar_info.keys())
        if '213000' in time_list:
            cur_close_price = his_day_bar_info['213000'][0]['open']
        else:
            cur_close_price = his_day_bar_info['093000'][0]['open']
        return cur_close_price

    def get_last_trade_bar_info(self, last_trade_date, code):
        last_open_interest = 0
        his_day_bar_info = dict()
        close_price = 0
        rice_price = 0
        drop_price = 0
        rice_interest = 0
        drop_interest = 0
        collection = self.m_content.mongo_client['share_db']['fu_minbar']
        results = collection.find({'code': code, 'trade_date': last_trade_date})
        for result in results:
            del result['_id']
            str_time = str(result['time']).zfill(6)
            if str_time not in his_day_bar_info:
                his_day_bar_info[str_time] = list()
            his_day_bar_info[str_time].append(result)
        time_list = list(his_day_bar_info.keys())
        if '210100' in time_list:
            open_price = his_day_bar_info['210100'][0]['open']
        else:
            if '090100' not in time_list:
                open_price = 0
            else:
                open_price = his_day_bar_info['090100'][0]['open']
        open_interest = his_day_bar_info['150000'][0]['open_interest'] - his_day_bar_info['140000'][0]['open_interest']
        last_hour_price = his_day_bar_info['150000'][0]['close'] - his_day_bar_info['140000'][0]['close']
        index_13 = time_list.index('140000')
        index_15 = time_list.index('150000')
        all_info = list()
        for time in time_list[index_13:index_15]:
            time_bar_info = his_day_bar_info[time]
            for time_bar in time_bar_info:
                time_bar_info_dict = dict()
                time_bar_info_dict[time_bar['code']] = time_bar
                self.set_cur_price(time_bar['code'], time_bar['close'])
                if time_bar['volume'] > time_bar['open_interest'] * 0.006 and \
                        abs(time_bar['open_interest'] - last_open_interest) > time_bar['open_interest'] * 0.001:
                    all_info.append({'time': time_bar['time'],
                                     'code': time_bar['code'],
                                     'open_interest': time_bar['open_interest'] - last_open_interest,
                                     'volume': time_bar['volume'],
                                     'price': time_bar['close'] - time_bar['open']
                                     })
                last_open_interest = time_bar['open_interest']
                if time_bar['time'] == 145800:
                    close_price = time_bar['close']
        all_open_interest = 0
        all_price = 0
        all_open_drop_interest = 0
        all_drop_price = 0
        for aa in all_info:
            if aa['time'] == 140000 or aa['time'] == 90100:
                continue
            if aa['open_interest'] > 0:
                all_open_interest += aa['open_interest']
                all_price += aa['open_interest'] * aa['price']
            elif aa['open_interest'] < 0:
                all_open_drop_interest += abs(aa['open_interest'])
                all_drop_price += abs(aa['open_interest']) * aa['price']
        if all_open_interest > 0:
            rice_price = all_price / all_open_interest
        if all_open_drop_interest != 0:
            drop_price = all_drop_price / abs(all_open_drop_interest)
        return last_hour_price, open_interest, close_price - open_price, close_price, rice_price, all_open_interest, drop_price, all_open_drop_interest

    # 做数据统计
    def loop(self):
        for trade_date in self.trade_date_list:
            trade_instrument_list = self.load_trade_instrument(trade_date)
            last_trade_date = self.get_last_trade_date(trade_date)
            print(f"trade_date:{trade_date} last_trade_date:{last_trade_date.strftime('%Y-%m-%d')}")
            for instrument in trade_instrument_list:
                code = instrument['code']
                last_hour_price, open_interest, last_tick, close_price, rice_price, all_open_interest, drop_price, all_open_drop_interest = \
                    self.get_last_trade_bar_info(last_trade_date.strftime('%Y-%m-%d'), code)
                cur_close_price = self.get_this_trade_bar_info(trade_date, code)
                cursor = self.mysql_client1.cursor()
                sql_buf = "INSERT INTO test_info(symbol,code,trade_date,close_price,last_close_price,rice_price," \
                          "all_open_interest,drop_price,all_open_drop_interest,open_price,last_tick,cur_close_price,open_interest,last_hour_price) VALUES(" \
                          "%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s)"
                value_fields_tuple = tuple(
                    [instrument['symbol'], code, trade_date, instrument['close'], close_price, rice_price,
                     all_open_interest, drop_price, all_open_drop_interest,
                     instrument['open'], last_tick, cur_close_price, open_interest,
                     last_hour_price])
                cursor.execute(sql_buf, value_fields_tuple)
                self.mysql_client1.commit()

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
            self.logger.info(f'on_db_insert error{repr(e)} and try re_connect_mysql')
        except Exception as e:
            self.logger.info(f'on_db_insert error{repr(e)}')

    # 做数据统计
    def loop2(self):
        bar_dict = dict()
        for trade_date in self.trade_date_list:
            trade_instrument_list = self.load_trade_instrument(trade_date)
            for instrument in trade_instrument_list:
                bar_dict[instrument['code'], trade_date] = instrument
                last_trade_date = datetime.datetime.strptime(trade_date, '%Y-%m-%d')
                instrument['trade_date'] = trade_date
                i = 1
                while i <= 3:
                    last_trade_date = self.get_last_trade_date(last_trade_date.strftime('%Y-%m-%d'))
                    if (instrument['code'], last_trade_date.strftime('%Y-%m-%d')) in bar_dict:
                        last_bar = bar_dict[instrument['code'], last_trade_date.strftime('%Y-%m-%d')]
                        instrument[f'open_{i}'] = last_bar['open']
                        instrument[f'close_{i}'] = last_bar['close']
                        instrument[f'low_{i}'] = last_bar['low']
                        instrument[f'high_{i}'] = last_bar['high']
                        i += 1
                    else:
                        break

                    # last_bar = self.load_last_bar(last_trade_date.strftime('%Y-%m-%d'), instrument['code'])
                    # instrument[f'open_{i}'] = last_bar['open']
                    # instrument[f'close_{i}'] = last_bar['close']
                    # instrument[f'low_{i}'] = last_bar['low']
                    # instrument[f'high_{i}'] = last_bar['high']
                    # i += 1
                if i == 4:
                    date = dict()
                    date['table'] = 'test_bar'
                    date['detail'] = instrument
                    self.on_db_insert(date)
                else:
                    code = instrument['code']
                    print(f'code:{code} times:{i}')

    # 加载一天行情
    def run(self):
        last_open_interest = 0
        all_info = list()
        collection = self.m_content.mongo_client['share_db']['fu_minbar']
        last_trade_date = '2022-01-14'
        his_day_bar_info = dict()
        for code, info in self.strategy.his_instrument_info.instrument_info.items():
            bar_info_list = list()
            results = collection.find({'code': code, 'trade_date': last_trade_date})
            for result in results:
                del result['_id']
                str_time = str(result['time']).zfill(6)
                if str_time not in his_day_bar_info:
                    his_day_bar_info[str_time] = list()
                his_day_bar_info[str_time].append(result)

        time_list = list(his_day_bar_info.keys())
        if '210100' in time_list:
            index_21 = time_list.index('210100')
        else:
            index_21 = 0
        index_09 = time_list.index('090100')
        index_13 = time_list.index('133100')
        index_15 = time_list.index('150000')
        if index_21 != 0:
            pass
        #     for time in time_list[index_21:]:
        #         time_bar_info = his_day_bar_info[time]
        #         for time_bar in time_bar_info:
        #             time_bar_info_dict = dict()
        #             time_bar_info_dict[time_bar['code']] = time_bar
        #             self.set_cur_price(time_bar['code'], time_bar['close'])
        #             # self.strategy.on_bar(time_bar_info_dict)
        #             if time_bar['open_interest'] > last_open_interest and \
        #                     time_bar['volume'] > time_bar['open_interest'] * 0.004:
        #                 all_info.append({'time': time_bar['time'],
        #                                  'code': time_bar['code'],
        #                                  'open_interest': time_bar['open_interest'] - last_open_interest,
        #                                  'volume': time_bar['volume'],
        #                                  'price': time_bar['close'] - time_bar['open']
        #                                  })
        #             last_open_interest = time_bar['open_interest']
        # if index_09 != 0:
        #     for time in time_list[:index_09 - 1]:
        #         time_bar_info = his_day_bar_info[time]
        #         for time_bar in time_bar_info:
        #             time_bar_info_dict = dict()
        #             time_bar_info_dict[time_bar['code']] = time_bar
        #             self.set_cur_price(time_bar['code'], time_bar['close'])
        #             # self.strategy.on_bar(time_bar_info_dict)
        #             if time_bar['open_interest'] > last_open_interest and \
        #                     time_bar['volume'] > time_bar['open_interest'] * 0.004:
        #                 all_info.append({'time': time_bar['time'],
        #                                  'code': time_bar['code'],
        #                                  'open_interest': time_bar['open_interest'] - last_open_interest,
        #                                  'volume': time_bar['volume'],
        #                                  'price': time_bar['close'] - time_bar['open']
        #                                  })
        #             last_open_interest = time_bar['open_interest']

        for time in time_list[index_13:index_15]:
            time_bar_info = his_day_bar_info[time]
            for time_bar in time_bar_info:
                time_bar_info_dict = dict()
                time_bar_info_dict[time_bar['code']] = time_bar
                self.set_cur_price(time_bar['code'], time_bar['close'])
                if time_bar['volume'] > time_bar['open_interest'] * 0.006 and \
                        abs(time_bar['open_interest'] - last_open_interest) > time_bar['open_interest'] * 0.001:
                    all_info.append({'time': time_bar['time'],
                                     'code': time_bar['code'],
                                     'open_interest': time_bar['open_interest'] - last_open_interest,
                                     'volume': time_bar['volume'],
                                     'price': time_bar['close'] - time_bar['open']
                                     })
                last_open_interest = time_bar['open_interest']
        self.client.print_log()
        all_open_interest = 0
        all_price = 0
        all_open_drop_interest = 0
        all_drop_price = 0
        for aa in all_info:
            if aa['time'] == 133100 or aa['time'] == 90100:
                continue
            if aa['open_interest'] > 0:
                all_open_interest += aa['open_interest']
                all_price += aa['open_interest'] * aa['price']
            elif aa['open_interest'] < 0:
                all_open_drop_interest += abs(aa['open_interest'])
                all_drop_price += abs(aa['open_interest']) * aa['price']
            print(aa)
        if all_open_interest > 0:
            print(f'rice:{all_price / all_open_interest, all_price, all_open_interest}')
        else:
            print(f'rice:0')
        if all_open_drop_interest != 0:
            print(f'drop:{all_drop_price / abs(all_open_drop_interest), all_drop_price, all_open_drop_interest}')
        else:
            print(f'drop:0')


if __name__ == '__main__':
    # mongo_client = pymongo.MongoClient('mongodb://admin:GHfC667teH@114.80.156.126:27018')
    # collection = mongo_client['share_db']['day_bar']
    # symbol_info = set()
    # out_buf = ''
    # results = collection.find({'trade_date': '2019-01-09'})
    # for result in results:
    #     if result['exchange'] != 'CFFEX':
    #         symbol_info.add(result['symbol'])
    #
    # for i in symbol_info:
    #     out_buf = out_buf + '\'' + i + '\','
    # print(out_buf)
    tool = sim_test_tool()
    tool.load_trade_date('20190101')
    tool.loop2()
