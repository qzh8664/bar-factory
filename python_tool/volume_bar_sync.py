import pymongo
import datetime

source_url = 'mongodb://root:gpxuB5n70QH25iCP@127.0.0.18:27018'
source_db = 'share_db'
target_url = 'mongodb://admin:zkagGYrmY7DL@101.132.26.122:27017/?authMechanism=DEFAULT'
target_db = 'vbar_factordb'
collection = 'volume_bar'

if __name__ == '__main__':
    source_client = pymongo.MongoClient(source_url)
    target_client = pymongo.MongoClient(target_url)
    source_collection = source_client.get_database(source_db).get_collection(collection)
    target_collection = target_client.get_database(target_db).get_collection(collection)
    last_row = source_collection.find({}).sort({'_id': -1}).limit(1)
    new_trade_date = last_row['trade_date']
    source_count = source_collection.count_documents({'trade_date': new_trade_date})
    target_count = target_collection.count_documents({'trade_date': new_trade_date})
    if source_count != target_count:
        data_cache = list()
        target_collection.delete_many({'trade_date': new_trade_date})
        results = source_collection.find({'trade_date': new_trade_date},
                                         {'_id': 0})
        for result in results:
            data_cache.append(result)
            if len(data_cache) >= 5000:
                try:
                    print("insert 5000")
                    target_collection.insert_many(data_cache)
                except:
                    target_collection.insert_many(data_cache)
                    print('error')
                data_cache.clear()
        if len(data_cache) != 0:
            target_collection.insert_many(data_cache)
            data_cache.clear()
