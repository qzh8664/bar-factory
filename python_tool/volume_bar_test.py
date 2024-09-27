import pprint

import pymongo
import pandas as pd

# source_url = 'mongodb://admin:GHfC6@172.10.19.26:27018'
# source_db = 'ctp_data'
# target_url = 'mongodb://xyd_quant:9hYiAs21@101.132.26.122:27017'
# target_db = 'mddb'
# collection = 'volume_bar'

source_url = 'mongodb://admin:GHfC6@172.10.19.26:27018'
source_db = 'share_db'
collection = 'volume_bar'
code = 'nr2401'
if __name__ == "__main__":
    data_cache = list()
    source_client = pymongo.MongoClient(source_url)
    # results = source_client[source_db][collection].find({'window': 100, 'is_domain': 1,
    #                                                      'trade_date': {'$gt': '2023-07-01'}},
    #                                                     {'_id': 0, 'code': 1, 'trade_date': 1,
    #                                                      'high': 1, 'close': 1,
    #                                                      'open': 1, 'v_delta': 1,
    #                                                      'volume': 1})
    #
    # df = pd.DataFrame(list(results))
    # df.to_feather("d:/2023_volume_bar.feather")
    # exit(0)
    results = source_client[source_db]['day_bar'].find({'trade_date': {'$gt': '2023-01-01'},
                                                        'symbol': 'SP'})
    day_bar = pd.DataFrame(list(results))
    day_bar.set_index(['code', 'trade_date'], inplace=True)
    df = pd.read_feather("d:/2023_volume_bar.feather")
    df.loc[(df['v_delta'] < 0), ['calc1']] = df['v_delta']
    df.loc[(df['v_delta'] > 0), ['calc4']] = df['v_delta']
    df.loc[df['v_delta'] < 0, ['all_calc1']] = df['v_delta']
    df.fillna(0, inplace=True)
    # df.loc[df['calc'] > 0, ['calc']] = 0
    # df.loc[df['close'] - df['open'] < 0, ['calc']] = -df['calc']
    # df['calc1'] = df['calc']
    # df.loc[df['close'] - df['open'] < 0, ['calc']] = -df['calc']
    groups = df.groupby(by=[df.code, df.trade_date]).sum()
    # groups['calc'] = groups.calc.abs()
    # groups['calc2'] = groups['calc1'] / groups['calc']
    ff = groups[['calc1','calc4','all_calc1']]
    ff = ff.join(day_bar, how='inner')
    ff['price'] = ff['close'] - ff['open']
    ff['this_raise'] = ff['price']
    ff = ff[['calc1',  'calc4', 'price', 'this_raise','all_calc1']]
    ff['next_raise'] = ff['price'].shift(-1)
    ff = ff[['calc1', 'calc4', 'this_raise', 'next_raise']]
    pd.set_option('display.max_columns', None)   #显示完整的列
    pd.set_option('display.max_rows', None)  #显示完整的行
    df.loc[df['v_delta'] < 0, ['all_calc1']] = df['v_delta']
    print(ff.tail(100))
    # data_cache = list()
    # source_client = pymongo.MongoClient(source_url)
    # results = source_client[source_db][collection].find({'code': code, 'window': 100},
    #                                                     {'_id': 0})
    #
    # df = pd.DataFrame(list(results))
    # df['calc'] = df['v_delta']
    # df.loc[df['close'] - df['open'] < 0, ['calc']] = -df['calc']
    # df['calc1'] = df['calc']
    # df.loc[df['close'] - df['open'] < 0, ['calc']] = -df['calc']
    # groups = df.groupby(by=[df.code, df.trade_date]).sum()
    # groups['calc'] = groups.calc.abs()
    # groups['calc2'] = groups['calc1']/groups['calc']
    # ff = groups[['calc','calc1','calc2']]
    # results = source_client[source_db]['day_bar'].find({'code': code,},
    #                                                    {'_id': 0})
    #
    # print(ff.tail(40))
