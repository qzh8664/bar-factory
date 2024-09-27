import pymongo
import datetime

source_url = 'mongodb://share_query:gpxuB5n70QH25iCP@127.0.0.1:27018/share_db'
source_db = 'share_db'
target_url = 'mongodb://xyd_quant:9hYiAs21@101.132.26.122:27017'
target_db = 'share_db'
collection = 'day_bar'


def copy_day_bar():
    data_cache = list()
    str_now_dt = datetime.datetime.now().strftime('%Y-%m-%d')
    source_client = pymongo.MongoClient(source_url)
    target_client = pymongo.MongoClient(target_url)
    target_col = target_client[target_db][collection]
    target_col.delete_many({'trade_date': str_now_dt})
    results = source_client[source_db][collection].find({'trade_date': str_now_dt}, {'_id': 0})
    for result in results:
        data_cache.append(result)
        if len(data_cache) >= 5000:
            target_col.insert_many(data_cache)
            data_cache.clear()
    target_col.insert_many(data_cache)
    data_cache.clear()
