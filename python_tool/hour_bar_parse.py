import os
import re
from datetime import datetime

import numpy as np
import pandas as pd
import pymongo

from common.trade_date import trade_date_tool

from common.mysql_client import mysql_client

import matplotlib.pyplot as plt
# from common.bar_data import bar_data
import matplotlib.dates as mdates

mongo_url = 'mongodb://admin:GHfC6@172.10.19.26:27018'

g_model = re.compile('[0-9]+')


def get_symbol(code):
    pos = g_model.search(code).span()
    return code[0:pos[0]]


def parse_to_df():
    all_code_df = None
    mongo_client = pymongo.MongoClient(mongo_url)
    date_tool = trade_date_tool()
    date_tool.init(mongo_client)
    cycle_h5_file = pd.HDFStore(
        os.path.join(os.path.abspath(os.getcwd()), 'h5_data', f'minute_bar_60_all.h5'))
    now_date = datetime.now().strftime('%Y-%m-%d')
    trade_date_list_loc = list(filter(lambda x: '2022-01-01' < x < now_date, date_tool.trade_date_list))
    for trade_date in trade_date_list_loc:
        print(f"load bar trade_date:{trade_date}")
        csv_file = f"/data1/minute_csv_test/60/minute_bar_{trade_date}.csv"
        if not os.path.exists(csv_file):
            continue
        cycle_bar = pd.read_csv(csv_file,
                                names=['code', 'trade_date', 'date_time', 'date', 'time', 'open', 'close', 'high',
                                       'low', 'open_int', 'volume'],
                                dtype={'code': str, 'trade_date': str, 'date_time': np.int64, 'date': np.int64,
                                       'time': np.int64, 'open': np.float32, 'close': np.float32,
                                       'high': np.float32,
                                       'low': np.float32, 'open_int': np.int64, 'volume': np.int64})
        if all_code_df is None:
            all_code_df = cycle_bar
        else:
            all_code_df = all_code_df.append(cycle_bar, ignore_index=True)
    all_code_df['symbol'] = all_code_df.apply(lambda x: get_symbol(x.code), axis=1)
    cycle_h5_file.append('/all_date', all_code_df,
                         data_columns=['code', 'trade_date', 'date_time',
                                       'date', 'time', 'open', 'close',
                                       'high', 'low', 'open_int', 'volume'],
                         append=False)
    # groups = all_code_df.groupby(all_code_df.code)
    # keys = groups.keys
    # keys = keys.drop_duplicates()
    # for code in keys:
    #     print(f"dump code:{code}")
    #     code_bar = groups.get_group(code)
    #     code_bar = code_bar.sort_values(by=['date_time'])
    #     store_key = f'/{code}'
    #     cycle_h5_file.append(store_key, code_bar,
    #                          data_columns=['code', 'trade_date', 'date_time',
    #                                        'date', 'time', 'open', 'close',
    #                                        'high', 'low', 'open_int', 'volume'],
    #                          append=False)


trade_list = list()
last_code = None
close_trade_list = list()
client = mysql_client({
    'host': "172.10.19.26",
    'port': 3307,
    'user': "root",
    'password': "92rU4QGqMus6eEoZ",
    'database': "ctp"})


def calc_trade(bar):
    global last_code
    global trade_list
    global client
    high = bar['high']
    low = bar['low']
    close = bar['close']
    code = bar['code']
    if last_code is None:
        print(f'code:{code}')
        last_code = bar['code']
        return 0
    if last_code != bar['code']:
        print(f'code:{code}')
        client.insert_data_frame(pd.DataFrame(close_trade_list), 'day_bar_gold_point')
        trade_list.clear()
        last_code = bar['code']
        return 0
    time_str = '%s %d' % (bar['trade_date'], bar['time'])
    # 平仓
    pos = 0
    while pos < len(trade_list):
        trade = trade_list[pos]
        if trade['direct'] == 'BUY':
            trade['best_price'] = bar['high'] if bar['high'] > trade['best_price'] else trade['best_price']
            if trade['price'] - bar['close'] > bar['close'] * 0.01 \
                    or bar['MA6'] < bar['close']:
                # 平仓
                close_trade_list.append({'code': bar['code'],
                                         'open_trade_date': trade['time'],
                                         'close_trade_date': time_str,
                                         'direct': trade['direct'],
                                         'open': trade['price'],
                                         'close': bar['close'],
                                         'spreads': bar['close'] - trade['price'],
                                         'spreads_all': trade['best_price'] - trade['price']})
                trade_list.pop(pos)
                pos -= 1
        elif trade['direct'] == 'SELL':
            trade['best_price'] = bar['low'] if bar['low'] < trade['best_price'] else trade['best_price']
            if bar['close'] - trade['price'] > bar['close'] * 0.01 \
                    or bar['MA6'] > bar['close']:
                # 平仓
                close_trade_list.append({'code': bar['code'],
                                         'open_trade_date': trade['time'],
                                         'close_trade_date': time_str,
                                         'direct': trade['direct'],
                                         'open': trade['price'],
                                         'close': bar['close'],
                                         'spreads': (bar['close'] - trade['price']) * -1,
                                         'spreads_all': (trade['best_price'] - trade['price']) * -1})
                trade_list.pop(pos)
                pos -= 1
        pos += 1
        # 开仓
    if bar['up1'] >= high >= bar['up2']:
        trade_list.append({'code': bar['code'], 'price': bar['close'], 'time': time_str,
                           'direct': 'SELL', 'best_price': bar['close']})
    elif bar['low2'] <= low <= bar['low1']:
        trade_list.append({'code': bar['code'], 'price': bar['close'], 'time': time_str,
                           'direct': 'BUY', 'best_price': bar['close']})
    return 0


def print_gold_point(df_bar):
    fig = plt.figure()
    locator = mdates.HourLocator(interval=1)
    locator.MAXTICKS = 10000
    # ax = fig.add_subplot(111)
    # ax.xaxis.set_minor_locator(locator)
    df_bar_rb = df_bar[df_bar['code'] == 'm2309']
    df_bar_rb = df_bar_rb[df_bar_rb['trade_date'] >= '2023-04-12']
    # print(df_bar_rb[['trade_date','time','close']])
    # for item in print_df:
    plt.plot(df_bar_rb["date_time"], df_bar_rb["up1"], label='up1', color='green')
    plt.plot(df_bar_rb["date_time"], df_bar_rb["up2"], label='up2', color='red')
    plt.plot(df_bar_rb["date_time"], df_bar_rb["low1"], label='low1')
    plt.plot(df_bar_rb["date_time"], df_bar_rb["close"], label='close')
    plt.plot(df_bar_rb["date_time"], df_bar_rb["low2"], label='low2')
    # plt.plot(df_bar_rb["trade_date"], df_bar_rb["MA6"], label='MA6')
    # ax.set_ylabel('trade_date')
    plt.legend()

    # ax.xaxis.set_major_locator(ticker.MaxNLocator(3000))
    # ax.xaxis.set_major_formatter(ticker.FuncFormatter(format_date))
    # plt.setp(plt.gca().get_xticklabels(), rotation=45, horizontalalignment='right')
    plt.show()


def calc_gold_point():
    global trade_list
    global client
    cycle_h5_file = pd.HDFStore(
        os.path.join(os.path.abspath(os.getcwd()), 'h5_data', f'minute_bar_60_all.h5'))
    bar_df = cycle_h5_file.get('/all_date')
    bar_df = bar_df.sort_values(by=['code', 'date_time'])
    bar_df['MA6'] = bar_df.close.rolling(window=9).mean()
    bar_df['up1'] = bar_df['MA6'] * (1 + 0.0618 / 2.10)
    bar_df['up2'] = bar_df['MA6'] * (1 + 0.0382 / 3.10)
    bar_df['low1'] = bar_df['MA6'] * (1 - 0.0382 / 3.10)
    bar_df['low2'] = bar_df['MA6'] * (1 - 0.0618 / 2.10)
    bar_df['temp_code'] = bar_df['code'].shift(10)
    bar_df = bar_df[bar_df['code'] == bar_df['temp_code']]
    bar_df = bar_df[bar_df['trade_date'] >= '2022-05-01']
    bar_df = bar_df[bar_df['code'] == 'sc2307']
    print(bar_df)
    # print_gold_point(bar_df)
    bar_df.apply(lambda x: calc_trade(x), axis=1)
    client.insert_data_frame(pd.DataFrame(close_trade_list), 'day_bar_gold_point')
    trade_list.clear()
    # print(bar_df)


if __name__ == '__main__':
    # parse_to_df2()
    # parse_to_df()
    calc_gold_point()
    # print_gold_point()
