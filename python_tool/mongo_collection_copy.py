import re

import pymongo
import datetime
import pandas as pd

# source_url = 'mongodb://admin:GHfC6@172.10.19.26:27018'
# source_db = 'ctp_data'
# target_url = 'mongodb://xyd_quant:9hYiAs21@101.132.26.122:27017'
# target_db = 'mddb'
# collection = 'volume_bar'

# source_url = 'mongodb://root:gpxuB5n70QH25iCP@71.131.244.138:27018'
# source_url = 'mongodb://admin:GHfC667teH@114.80.156.126:27018'
# source_url = 'mongodb://admin:GHfC667teH@114.80.156.126:27018'
# source_db = 'share_db'
# target_url = 'mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27018'
# source_url = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.44:27019'
# source_db = 'share_db'
# target_url = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018'
# target_db = 'share_db'
# collection = 'volume_bar'
# mongodb://xyd_quant:9hYiAs21@192.168.1.4:27017/admin
# source_url = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018'
# source_db = 'share_db'
# source_url = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.44:27019'
# tac_url = mongodb://admin:BYpg7fEBXXv6V3e8@1.94.67.26:27019
# common_url = 'mongodb://xyd_quant:9hYiAs21@101.132.26.122:27017'
# old_vbar_url = 'mongodb://admin:XydMongo%40123999@1.94.16.48:27017/admin?appName=FutureMd'
# tac_vnpy = 'mongodb://admin:zkagGYrmY7DL@113.44.68.125:9090/'
source_url = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018'
source_db = 'share_db'
# target_url = 'mongodb://admin:XydMongo%40123999@1.94.16.48:27017/admin?appName=FutureMd'
# target_url = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.44:27019'
target_url = 'mongodb://xyd_quant:9hYiAs21@192.168.1.4:27017/admin'
target_db = 'share_db'
collection = 'fu_windows_min_bar'
# collection = 'fu_windows_min_bar'

pd.option_context('display.max_rows', None,
                  'display.max_columns', None,
                  'display.precision', 3,
                  )


# source_url = 'mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27018'
# source_db = 'share_db'
# # target_url = 'mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27018'
# target_url = 'mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27018'
# target_db = 'share_db'
# collection = 'volume_bar'
# source_url = 'mongodb://root:gpxuB5n70QH25iCP@71.131.244.138:27018'
# source_db = 'share_db'
# # target_url = 'mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27018'
# target_url = 'mongodb://admin:XydMongo%40123999@1.94.16.48:27017/admin?appName=FutureMd'
# target_db = 'share_db'
# collection = 'volume_bar'
def trans_czcz_code(trade_date):
    source_client = pymongo.MongoClient('mongodb://admin:GHfC667teH@114.80.156.126:27018')
    collection = source_client['share_db']['day_bar']
    ret = collection.find({'trade_date': trade_date, 'exchange': 'CZCE'})
    for result in list(ret):
        if len(result['std_code']) == 5:
            result['std_code'] = result['std_code'][:2] + '2' + result['std_code'][2:]
            collection.replace_one({'_id': result['_id']}, result)


def trans_day_bar():
    source_client = pymongo.MongoClient('mongodb://admin:GHfC667teH@114.80.156.126:27018')
    collection = source_client['share_db']['basic_info']
    result = collection.find_one({'table': 'future_info'})
    if result is None:
        return
    all_code_list = []
    all_code_info = result['data']
    for symbol, value in all_code_info.items():
        code = symbol.upper()
        all_code_list.append(
            {'symbol': code, 'code': f'{symbol}999', 'multiplier': value['multiplier'],
             'tick_size': value['tick_size']})
    code_df = pd.DataFrame(all_code_list)

    collection = source_client['share_db']['day_bar']
    ret = collection.find({})
    df = pd.DataFrame(list(ret))
    df['high_sum'] = df['high'] * df['openint']
    df['low_sum'] = df['low'] * df['openint']
    df['open_sum'] = df['open'] * df['openint']
    df['close_sum'] = df['close'] * df['openint']
    agg_ret = df.groupby(['trade_date', 'exchange', 'symbol']).agg(
        {'high_sum': 'sum', 'volume': 'sum', 'openint': 'sum', 'turnover': 'sum',
         'low_sum': 'sum', 'open_sum': 'sum', 'close_sum': 'sum'})
    agg_ret['high'] = agg_ret['high_sum'] / agg_ret['openint']
    agg_ret['low'] = agg_ret['low_sum'] / agg_ret['openint']
    agg_ret['open'] = agg_ret['open_sum'] / agg_ret['openint']
    agg_ret['close'] = agg_ret['close_sum'] / agg_ret['openint']
    agg_ret.reset_index(inplace=True)
    cc = pd.merge(agg_ret, code_df, on=['symbol'])
    cc['close'] = cc['close'] / cc['tick_size']
    cc['close'] = cc['close'].round() * cc['tick_size']
    cc['open'] = cc['open'] / cc['tick_size']
    cc['open'] = cc['open'].round() * cc['tick_size']
    cc['high'] = cc['high'] / cc['tick_size']
    cc['high'] = cc['high'].round() * cc['tick_size']
    cc['low'] = cc['low'] / cc['tick_size']
    cc['low'] = cc['low'].round() * cc['tick_size']
    cc.drop(columns=['multiplier', 'tick_size', 'high_sum', 'low_sum', 'open_sum', 'close_sum', 'symbol', 'exchange'],
            inplace=True)
    cc['datetime'] = cc['trade_date'] + ' ' + '08:00:00'
    cc.rename(columns={'openint': 'open_interest', 'turnover': 'money'}, inplace=True)
    cc['windows'] = 60 * 24
    cc['is_domain'] = 1
    cc['datetime'] = pd.to_datetime(cc['datetime'])
    target_c = pymongo.MongoClient('mongodb://admin:BYpg7fEBXXv6V3e8@1.94.67.26:27019')
    c = target_c['test_db']['fu_windows_min_bar']
    c.insert_many(cc.to_dict('records'))


def get_brief_code(code):
    model = re.compile('[0-9]+')
    pos = model.search(code).span()
    return code[0:pos[0]]


def domain_day_bar():
    source_client = pymongo.MongoClient('mongodb://admin:GHfC667teH@114.80.156.126:27018')
    dominate_list = list()
    dominate_collection = source_client.get_database('share_db').get_collection('dominate')
    symbol_info_list = dominate_collection.find({})
    for symbol_info in symbol_info_list:
        symbols = symbol_info['data']
        for detail in symbols:
            code = detail['std_code']
            start = detail['start']
            symbol = symbol_info['symbol']
            # if symbol != 'bb':
            #     continue
            end = detail['end']
            if end is None:
                end = datetime.datetime.now().strftime('%Y-%m-%d')
            while start < end:
                dominate_list.append({'trade_date': start, 'code': code, 'symbol': symbol,
                                      'd_code': get_brief_code(code) + '888'})
                temp = datetime.datetime.strptime(start, '%Y-%m-%d') + datetime.timedelta(days=1)
                start = temp.strftime('%Y-%m-%d')
    code_df = pd.DataFrame(dominate_list)
    # code_df = code_df[(code_df['trade_date'] == '2024-07-15') & (code_df['symbol'] == 'BB')]
    code_df['is_domain'] = 1
    collection2 = source_client['share_db']['day_bar']
    ret = collection2.find({}, {'_id': 0})
    df = pd.DataFrame(list(ret))
    cc = pd.merge(df, code_df, on=['trade_date', 'code', 'symbol'], how='inner')
    cc.drop(columns=['symbol', 'exchange', 'pre_settle', 'settle', 'std_code', 'code'],
            inplace=True)
    cc['datetime'] = cc['trade_date'] + ' ' + '08:00:00'
    cc.rename(columns={'openint': 'open_interest', 'turnover': 'money', 'd_code': 'code'}, inplace=True)
    cc['windows'] = 60 * 24
    cc['is_domain'] = 1
    cc['datetime'] = pd.to_datetime(cc['datetime'])
    # print(cc.columns)
    target_c = pymongo.MongoClient('mongodb://admin:GHfC6@172.10.19.26:27018')
    c = target_c['share_db']['fu_windows_min_bar']
    c.insert_many(cc.to_dict('records'))


def update_min_bar_domain(update_date: str, mong_client):
    affect_code_list = list()
    dominate_collection = mong_client.get_database('share_db').get_collection('dominate')
    symbol_info_list = dominate_collection.find({})
    for symbol_info in symbol_info_list:
        symbols = symbol_info['data']
        for detail in symbols:
            code = detail['std_code']
            start = detail['start']
            symbol = symbol_info['symbol']
            end = detail['end']
            if end is None:
                end = datetime.datetime.now().strftime('%Y-%m-%d')
            if start <= update_date <= end:
                affect_code_list.append(code)

    min_bar_collection = mong_client.get_database('share_db').get_collection('volume_bar')
    min_bar_collection.update_many({'trade_date': update_date}, {'$set': {'is_domain': 0}})
    min_bar_collection.update_many({'trade_date': update_date, 'code': {'$in': affect_code_list}},
                                   {'$set': {'is_domain': 1}})


# if __name__ == "__main__":
#     # trans_day_bar()
#     domain_day_bar()
#     exit(0)
#     data_cache = list()
#     begin = '2024-02-29'
#     end = '2024-07-18'
#     begin_day = datetime.datetime.strptime(begin, '%Y-%m-%d')
#     end_day = datetime.datetime.strptime(end, '%Y-%m-%d')
#     source_client = pymongo.MongoClient(source_url)
#     target_client = pymongo.MongoClient(target_url)
#     while True:
#         if begin_day > end_day:
#             break
#         week_day = begin_day.isoweekday()
#         if week_day == 6 or week_day == 7:
#             begin_day = begin_day + datetime.timedelta(days=1)
#             continue
#         day_str = begin_day.strftime('%Y-%m-%d')
#         target_col = target_client[target_db][collection]
#         results = source_client[source_db][collection].find({'trade_date': day_str},
#                                                             {'_id': 0})
#         for result in results:
#             data_cache.append(result)
#             if len(data_cache) >= 5000:
#                 try:
#                     print("insert 5000")
#                     target_col.insert_many(data_cache)
#                 except:
#                     target_col.insert_many(data_cache)
#                     print('error')
#                 data_cache.clear()
#         if len(data_cache) != 0:
#             target_col.insert_many(data_cache)
#             data_cache.clear()
#         print(f'day_str:{day_str} end')
#         begin_day = begin_day + datetime.timedelta(days=1)
# if __name__ == "__main__":
#     data_cache = list()
#     source_client = pymongo.MongoClient('mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018')
#     trade_date = '2024-08-01'
#     while trade_date <= '2024-08-23':
#         print(trade_date)
#         update_min_bar_domain(trade_date, source_client)
#         trade_date_datetime = datetime.datetime.strptime(trade_date, '%Y-%m-%d') + datetime.timedelta(days=1)
#         trade_date = trade_date_datetime.strftime('%Y-%m-%d')
if __name__ == "__main__":
    data_cache = list()
    trade_date = '2024-09-04'
    while trade_date <= '2024-09-06':
        print(trade_date)
        source_client = pymongo.MongoClient(source_url)
        target_client = pymongo.MongoClient(target_url)
        target_col = target_client[target_db][collection]
        target_col.delete_many({'trade_date': trade_date})
        results = source_client[source_db][collection].find({'trade_date': trade_date},
                                                            {'_id': 0})
        for result in results:
            data_cache.append(result)
            if len(data_cache) >= 5000:
                print(f'insert number:{len(data_cache)}')
                try:
                    target_col.insert_many(data_cache)
                except:
                    target_col.insert_many(data_cache)
                    print('error')
                print(f'end insert number:{len(data_cache)}')
                data_cache.clear()
        if len(data_cache) > 0:
            print(f'insert number:{len(data_cache)}')
            target_col.insert_many(data_cache)
            data_cache.clear()
        trade_date_datetime = datetime.datetime.strptime(trade_date, '%Y-%m-%d') + datetime.timedelta(days=1)
        trade_date = trade_date_datetime.strftime('%Y-%m-%d')

# if __name__ == "__main__":
#     data_cache = list()
#     cache = dict()
#     source_client = pymongo.MongoClient(source_url)
#     source_col = source_client["ctp_factor_db"]["strategy_orders"]
#     results = source_col.find({'account_name': 'ZC_tb', 'status': '4'},
#                               {'_id': 0})
#     for result in results:
#         begin_time = result['insert_time']
#         update_time = result['update_time']
#         d1 = datetime.datetime.strptime(update_time, '%Y-%m-%d %H:%M:%S')
#         d2 = datetime.datetime.strptime(begin_time, '%Y-%m-%d %H:%M:%S')
#         key = round((d1 - d2).seconds/10)
#         if key not in cache:
#             cache[key] = 0
#         cache[key] += 1
#         # print(f'begin_time:{begin_time} update_time:{update_time} {(d1 - d2).seconds}')
#     new_cache = sorted(cache)
#     for key in new_cache:
#         print(f'key:{key} {cache[key]}')
# code_list = ['IC2208',
#              'IC2209', 'IC2212',
#              'IC2303', 'IF2208',
#              'IF2209',
#              'IF2212',
#              'IF2303',
#              'IH2208',
#              'IH2209',
#              'IH2212',
#              'IH2303',
#              'T2209',
#              'T2212',
#              'T2303',
#              'TF2209',
#              'TF2212',
#              'TF2303',
#              'TS2209',
#              'TS2212',
#              'TS2303']
# if __name__ == "__main__":
#     data_cache = list()
#     cache = dict()
#     count = 0
#     source_client = pymongo.MongoClient(source_url)
#     target_client = pymongo.MongoClient(target_url)
#     source_col = source_client["share_db"]["fu_minbar"]
#     target_col = target_client['share_db']["fu_minbar_2024"]
#     results = source_col.find({'trade_date': '2024-02-19'}, {'_id': 0})
#     for result in results:
#         data_cache.append(result)
#         if len(data_cache) >= 5000:
#             print(f'insert number:{len(data_cache)}')
#             try:
#                 target_col.insert_many(data_cache)
#             except:
#                 target_col.insert_many(data_cache)
#                 print('error')
#             print(f'end insert number:{len(data_cache)}')
#             data_cache.clear()
#     if len(data_cache) > 0:
#         print(f'insert number:{len(data_cache)}')
#         target_col.insert_many(data_cache)
#         data_cache.clear()
# if __name__ == "__main__":
#     data_cache = list()
#     cache = dict()
#     count = 0
#     source_client = pymongo.MongoClient(source_url)
#     target_client = pymongo.MongoClient(target_url)
#     source_col = source_client["share_db"]["basic_info"]
#     target_col = target_client['share_db']["basic_info"]
#     results = source_col.find({'trade_date': '2022-07-20', 'code': {'$in': code_list}}, {'_id': 0})
#     df = pd.DataFrame(list(results))
#     df.sort_values(by=['code', 'datetime'], inplace=True)
#     df['last_volume'] = df['volume'].shift(1)
#     df['last_code'] = df['code'].shift(1)
#     df.loc[df.code != df.last_code, ['last_volume']] = 0
#     df.fillna(0, inplace=True)
#     df['volume'] = df['volume'] - df['last_volume']
#     df.drop(columns=['last_volume', 'last_code'],inplace=True)
#     # print(df[df.code == 'IC2208'].to_dict('records'))
#     target_col.insert_many(df.to_dict('records'))
# if __name__ == "__main__":
#     data_cache = list()
#     cache = dict()
#     count = 0
#     source_client = pymongo.MongoClient(source_url)
#     target_client = pymongo.MongoClient(target_url)
#     source_col = source_client[source_db]['fu_minbar_3']
#     target_col = target_client[target_db][collection]
#     results = source_col.find({'trade_date': '2024-07-25'}, {'_id': 0})
#     for result in results:
#         data_cache.append(result)
#         if len(data_cache) >= 5000:
#             print(f'insert number:{len(data_cache)}')
#             try:
#                 target_col.insert_many(data_cache)
#             except:
#                 print('error')
#             print(f'end insert number:{len(data_cache)}')
#             data_cache.clear()
#     if len(data_cache) > 0:
#         print(f'insert number:{len(data_cache)}')
#         target_col.insert_many(data_cache)
#         data_cache.clear()

# if __name__ == "__main__":
#     data_cache = list()
#     cache = dict()
#     count = 0
#     source_client = pymongo.MongoClient(source_url)
#     target_client = pymongo.MongoClient(target_url)
#     source_col = source_client[source_db][collection]
#     target_col = target_client[target_db][collection]
#     results = source_col.find({'trade_date': {'$lt': '2020-01-01'}}, {'_id': 0})
#     for result in results:
#         data_cache.append(result)
#         if len(data_cache) >= 5000:
#             print(f'insert number:{len(data_cache)}')
#             try:
#                 target_col.insert_many(data_cache)
#             except:
#                 print('error')
#             print(f'end insert number:{len(data_cache)}')
#             data_cache.clear()
#     if len(data_cache) > 0:
#         print(f'insert number:{len(data_cache)}')
#         target_col.insert_many(data_cache)
#         data_cache.clear()
