import pymongo as py
import pandas as pd
import numpy as np
import datetime
import time

from pandas.testing import assert_frame_equal

source_mongo_url = "mongodb://root:gpxuB5n70QH25iCP@192.168.1.44:27019"
target_mongo_url = "mongodb://xyd_quant:9hYiAs21@192.168.1.4:27017/admin"


def get_all_dominate_code():
    effect_code_list = []
    client = py.MongoClient(source_mongo_url)
    collection = client.get_database('share_db').get_collection("dominate")
    symbol_info_list = collection.find({})
    for symbol_info in symbol_info_list:
        data = symbol_info['data']
        effect_code_list.append(data[-1]['std_code'])
    return effect_code_list


def load_data(effect_code_list, mongo_url, trade_date):
    client = py.MongoClient(mongo_url)
    collection = client.get_database('share_db').get_collection("volume_bar")
    ret = collection.find({'code': {'$in': effect_code_list}, 'window': 1, 'trade_date': trade_date})
    df = pd.DataFrame(list(ret))
    df.sort_values(by=['code', 'begin_time'], inplace=True)
    df.reset_index(drop=True, inplace=True)
    return df


if __name__ == '__main__':
    print(int(datetime.datetime.now().timestamp()%100))
    exit(0)
    datetime_now = datetime.datetime.now()
    week_day = datetime_now.isoweekday()
    if week_day == 6 or week_day == 7:
        exit(0)
    code_list = get_all_dominate_code()
    now_date = datetime_now.strftime("%Y-%m-%d")
    source_df = load_data(code_list, source_mongo_url, now_date)
    target_df = load_data(code_list, target_mongo_url, now_date)
    assert_frame_equal(source_df, target_df)
