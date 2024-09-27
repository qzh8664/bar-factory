from datetime import datetime

import numpy as np
import pandas as pd
import pymongo
from matplotlib import ticker

import matplotlib.pyplot as plt
from python_tool.common.bar_data import bar_data
import matplotlib.dates as mdates
from python_tool.common.mysql_client import mysql_client

DKX_LENGTH = 16
MA_DKX_LENGTH = 10


def calc_dkx(bar_info):
    all_count = 0
    for i in range(DKX_LENGTH):
        if i == 0:
            all_count += bar_info['MID1'] * ((DKX_LENGTH + 4) - i)
        else:
            mid_tag = f'MID1{i}'
            if bar_info[mid_tag] == 0:
                break
            all_count += bar_info[mid_tag] * ((DKX_LENGTH + 4) - i)
    return round(all_count / 200, 2)


def parse_to_df2():
    print('begin load')
    being_time = datetime.now()
    mongo_client = pymongo.MongoClient('mongodb://admin:GHfC6@172.10.19.26:27018')
    bar = bar_data(mongo_client)
    bar.load_all_day_bar()
    bar_df = bar.get_day_bar()
    bar_df = bar_df.sort_values(by=['code', 'trade_date'], ascending=[True, True])
    print('end load')
    # bar_df = bar_df[bar_df['code'] == 'rb2305']
    # bar_df = bar_df.reset_index(drop=True)
    bar_df = bar_df[bar_df['code'].apply(lambda x: len(x) <= 6)]
    bar_df.loc[bar_df['close'] == 0, 'close'] = bar_df['pre_settle']
    bar_df.loc[bar_df['open'] == 0, 'open'] = bar_df['pre_settle']
    bar_df.loc[bar_df['high'] == 0, 'high'] = bar_df['pre_settle']
    bar_df.loc[bar_df['low'] == 0, 'low'] = bar_df['pre_settle']
    bar_df['MID1'] = round((3 * bar_df['close'] + bar_df['open'] + bar_df['low'] + bar_df['high']) / 6, 2)
    bar_df['DKD'] = (bar_df['open'] + bar_df['close']) / 2
    # CALC DKX
    for i in range(DKX_LENGTH):
        if i == 0:
            continue
        mid_tag = f'MID1{i}'
        bar_df[mid_tag] = bar_df['MID1'].shift(i)
    bar_df['code_temp'] = bar_df['code'].shift(DKX_LENGTH)
    bar_df = bar_df[bar_df['code_temp'] == bar_df['code']]
    bar_df = bar_df.drop('code_temp', axis=1)
    bar_df['DKX'] = bar_df.apply(calc_dkx, axis=1)
    print(bar_df)
    for i in range(DKX_LENGTH):
        if i == 0:
            continue
        mid_tag = f'MID1{i}'
        bar_df = bar_df.drop(mid_tag, axis=1)
    bar_df['MADKX_1'] = bar_df.DKX.rolling(window=2).mean()
    bar_df['MADKX1'] = bar_df['MADKX_1'] / 0.96
    bar_df['MADKX2'] = bar_df['MADKX_1'] / 1.04
    bar_df['MADKX_3'] = bar_df.close.rolling(window=3).mean()
    bar_df['MADKX_6'] = bar_df.close.rolling(window=6).mean()
    bar_df['MADKX_12'] = bar_df.close.rolling(window=12).mean()
    bar_df['MADKX_16'] = bar_df.close.rolling(window=16).mean()
    bar_df['BBIBOLL'] = (bar_df['MADKX_3'] + bar_df['MADKX_6'] + bar_df['MADKX_12'] + bar_df['MADKX_16']) / 4
    bar_df['BBIBOLL_STD_10'] = bar_df.BBIBOLL.rolling(window=10).std()
    bar_df['UPR'] = bar_df['BBIBOLL'] + 1.98 * bar_df['BBIBOLL_STD_10']
    bar_df['DWN'] = bar_df['BBIBOLL'] - 1.98 * bar_df['BBIBOLL_STD_10']
    bar_df = bar_df.dropna()
    bar_df = bar_df.reset_index()
    print(bar_df)
    end = datetime.now()
    delt = (end - being_time).seconds
    print(delt)
    bar.set_parse_day_bar(bar_df)


def parse_to_df():
    M = 10
    result_list = list()
    DXD_list = list()
    mongo_client = pymongo.MongoClient('mongodb://admin:GHfC6@172.10.19.26:27018')
    # client = mysql_client({
    #     'host': "172.10.19.26",
    #     'port': 3307,
    #     'user': "root",
    #     'password': "92rU4QGqMus6eEoZ",
    #     'database': "ctp"})
    bar = bar_data(mongo_client)
    bar.load_all_day_bar()
    bar_df = bar.get_day_bar()
    bar_df = bar_df[bar_df['code'].apply(lambda x: len(x) <= 6)]

    # bar_df = bar_df[bar_df['code'] == 'rb2305']

    bar_df.loc[bar_df['close'] == 0, 'close'] = bar_df['pre_settle']
    bar_df.loc[bar_df['open'] == 0, 'open'] = bar_df['pre_settle']
    bar_df.loc[bar_df['high'] == 0, 'high'] = bar_df['pre_settle']
    bar_df.loc[bar_df['low'] == 0, 'low'] = bar_df['pre_settle']
    # bar_df['close'] = bar_df['close'] if bar_df['close'] != 0 else bar_df['pre_settle']
    # bar_df['open'] = bar_df['open'] if bar_df['open'] != 0 else bar_df['pre_settle']
    # bar_df['high'] = bar_df['high'] if bar_df['high'] != 0 else bar_df['pre_settle']
    # bar_df['low'] = bar_df['low'] if bar_df['low'] != 0 else bar_df['pre_settle']
    bar_df['MID1'] = round((3 * bar_df['close'] + bar_df['open'] + bar_df['low'] + bar_df['high']) / 6, 2)
    bar_df['DKD'] = (bar_df['open'] + bar_df['close']) / 2
    bar_df['DKX'] = 0
    bar_df = bar_df.reset_index(drop=True)
    # bar_df.apply(lambda x: print(x), axis=1)
    # exit(0)
    print('begin loop')
    last_code = str()
    start_index = 1
    for row_index, row in bar_df.iterrows():
        DKX = 0
        trade_date = row['trade_date']
        code = row['code']
        MID1 = row['MID1']
        DKD = row['DKD']
        if code != last_code:
            start_index = row_index
        code_row_count = row_index - start_index + 1
        code_row_count = 20 if code_row_count > 19 else code_row_count
        all_count = 0
        count = 0
        for i in range(code_row_count):
            count += 20 - i
            this_mid1 = bar_df.iloc[row_index - i]['MID1']
            all_count += (20 - i) * this_mid1
        if code_row_count == 0:
            DKX = MID1
        else:
            DKX = all_count / count
        DXD_list.append(DKX)
        last_code = code
    bar_df['DKX'] = np.array(DXD_list)
    last_code = str()
    start_index = 1
    MA_DKX_list = list()
    MA_DKD_list = list()
    for row_index, row in bar_df.iterrows():
        MID1 = row['MID1']
        DKD = row['DKD']
        DKX = row['DKX']
        if row['code'] != last_code:
            start_index = row_index
        code_row_count = row_index - start_index + 1
        M_RANGE = 10 if code_row_count > 10 else code_row_count
        MA_DKX = 0
        MA_DKD = 0
        for i in range(M_RANGE):
            MA_DKX += bar_df.iloc[row_index - i]['DKX']
            MA_DKD += bar_df.iloc[row_index - i]['DKD']
        if M_RANGE == 0:
            MA_DKX = DKX
            MA_DKD = DKD
            MA_DKX_list.append(MA_DKX)
            MA_DKD_list.append(MA_DKD)
        else:
            MA_DKX = round(MA_DKX / M_RANGE, 2)
            MA_DKD = round(MA_DKD / M_RANGE, 2)
            MA_DKX_list.append(MA_DKX)
            MA_DKD_list.append(MA_DKD)
        last_code = row['code']
    bar_df['MADKX'] = np.array(MA_DKX_list)
    bar_df['MADKX2'] = bar_df['MADKX'] / 0.96
    bar_df['MADKX3'] = np.array(MA_DKD_list) / 1.04
    bar.set_parse_day_bar(bar_df)
    # print(bar_df)


def print_gold_point():
    mongo_client = pymongo.MongoClient('mongodb://admin:GHfC6@172.10.19.26:27018')
    client = mysql_client({
        'host': "172.10.19.26",
        'port': 3307,
        'user': "root",
        'password': "92rU4QGqMus6eEoZ",
        'database': "ctp"})
    bar = bar_data(mongo_client)
    df_bar = bar.get_parse_day_bar()
    print(df_bar[['close', 'DKX']])
    fig = plt.figure()
    locator = mdates.HourLocator(interval=1)
    locator.MAXTICKS = 10000
    # ax = fig.add_subplot(111)
    # ax.xaxis.set_minor_locator(locator)
    df_bar_rb = df_bar[df_bar['code'] == 'rb2310']
    print_df = df_bar_rb[df_bar_rb['trade_date'] == '2023-01-12']
    # for item in print_df:
    print(print_df.iloc[0])
    plt.plot(df_bar_rb["trade_date"], df_bar_rb["MADKX1"], label='MADKX1', color='green')
    plt.plot(df_bar_rb["trade_date"], df_bar_rb["MADKX2"], label='MADKX2', color='red')
    plt.plot(df_bar_rb["trade_date"], df_bar_rb["BBIBOLL"], label='BBIBOLL')
    plt.plot(df_bar_rb["trade_date"], df_bar_rb["close"], label='close')
    plt.plot(df_bar_rb["trade_date"], df_bar_rb["UPR"], label='UPR')
    plt.plot(df_bar_rb["trade_date"], df_bar_rb["DWN"], label='DWN')
    # ax.set_ylabel('trade_date')
    plt.legend()

    # ax.xaxis.set_major_locator(ticker.MaxNLocator(3000))
    # ax.xaxis.set_major_formatter(ticker.FuncFormatter(format_date))
    # plt.setp(plt.gca().get_xticklabels(), rotation=45, horizontalalignment='right')
    plt.show()


def calc_gold_point():
    result = list()
    mongo_client = pymongo.MongoClient('mongodb://admin:GHfC6@172.10.19.26:27018')
    client = mysql_client({
        'host': "172.10.19.26",
        'port': 3307,
        'user': "root",
        'password': "92rU4QGqMus6eEoZ",
        'database': "ctp"})
    bar = bar_data(mongo_client)
    bar_df = bar.get_parse_day_bar()
    last_code = ""
    last_sign = None
    # bar_df = bar_df[bar_df['code'] == 'rb2305']
    bar_df.loc[bar_df['high'] > bar_df['UPR'], 'status'] = 1
    bar_df.loc[(bar_df['BBIBOLL'] < bar_df['close']) & (bar_df['close'] < bar_df['UPR']), 'status'] = 2
    bar_df.loc[(bar_df['BBIBOLL'] > bar_df['close']) & (bar_df['close'] > bar_df['DWN']), 'status'] = 3
    bar_df.loc[bar_df['low'] < bar_df['DWN'], 'status'] = 4
    # bar_df['pre_status'] = bar_df['status'].shift(1)
    # bar_df['pre_code'] = bar_df['code'].shift(1)
    # bar_df = bar_df[bar_df['pre_code'] == bar_df['code']]
    # bar_df = bar_df.drop('pre_code', axis=1)
    # bar_df = bar_df[bar_df['pre_status'] != bar_df['status']]
    bar_df['op_price'] = bar_df['open'].shift(-1)
    bar_df['op_trade_date'] = bar_df['trade_date'].shift(-1)
    bar_df['op_close'] = bar_df['close'].shift(-1)
    bar_df['op_high'] = bar_df['high'].shift(-1)
    bar_df['op_low'] = bar_df['low'].shift(-1)
    bar_df = bar_df.dropna(axis=0, how='any')
    # bar_df.loc[(bar_df['pre_status'] != 4) & (bar_df['status'] == 4), 'op'] = 'BUY_OPEN'
    # bar_df.loc[(bar_df['pre_status'] > 2) & (bar_df['status'] == 2), 'op'] = 'BUY_CLOSE'
    # bar_df.loc[(bar_df['pre_status'] != 1) & (bar_df['status'] == 1), 'op'] = 'SELL_OPEN'
    # bar_df.loc[(bar_df['pre_status'] < 3) & (bar_df['status'] == 3), 'op'] = 'SELL_CLOSE'
    # bar_df = bar_df.dropna(axis=0, how='any')
    # print(bar_df)
    code_pos = 0
    open_info = dict()
    for row_index, row in bar_df.iterrows():
        # if row['code'] == 'rb2310' and '2023-03-18'>=row['trade_date'] >= '2023-03-04':
        #     print(row)
        # continue
        if row_index % 10000 == 0:
            print(row_index)
        # pre_status = row['pre_status']
        status = row['status']
        if row['code'] != last_code:
            last_code = row['code']
            code_pos = 0
            continue
        # 平仓
        # if status >= 2 and pre_status <= 3 and code_pos > 0:
        #     result.append({'code': row['code'], 'open_trade_date': open_info['trade_date'],
        #                    'close_trade_date': row['op_trade_date'],
        #                    'direct': 'BUY',
        #                    'open': open_info['price'],
        #                    'close': row['op_price'], 'spreads': row['op_price'] - open_info['price']})
        #     code_pos = 0
        #     open_info = dict()
        # if pre_status <= 2 and status >= 3 and code_pos < 0:
        #     result.append({'code': row['code'], 'open_trade_date': open_info['trade_date'],
        #                    'close_trade_date': row['op_trade_date'],
        #                    'direct': 'SELL',
        #                    'open': open_info['price'],
        #                    'close': row['op_price'], 'spreads': open_info['price'] - row['op_price']})
        #     code_pos = 0
        #     open_info = dict()
        # 开仓
        if status == 4:
            result.append({'code': row['code'], 'open_trade_date': row['op_trade_date'],
                           'direct': 'BUY',
                           'open': row['op_price'],
                           'close': row['op_close'], 'spreads': row['op_close'] - row['op_price'],
                           'spreads_all': row['op_high'] - row['op_price']})

        if status == 1:
            result.append({'code': row['code'], 'open_trade_date': row['op_trade_date'],
                           'direct': 'SELL',
                           'open': row['op_price'],
                           'close': row['op_close'], 'spreads': (row['op_close'] - row['op_price'])*-1,
                           'spreads_all': (row['op_low'] - row['op_price'])*-1})

        last_code = row['code']
        if len(result) > 1000:
            client.insert_data_frame(pd.DataFrame(result), 'day_bar_gold_point')
            result.clear()
    print(result)
    # client.insert_data_frame(pd.DataFrame(result), 'day_bar_gold_point')
    # result.clear()


if __name__ == '__main__':
    # parse_to_df2()
    calc_gold_point()
    #print_gold_point()
