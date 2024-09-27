import pymongo
import datetime
import sys
if __name__ == "__main__":
    collection = sys.argv[1]
    data_cache = list()
    source_client = pymongo.MongoClient('mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27019')
    target_client = pymongo.MongoClient('mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27017')
    target_col = target_client['share_db'][collection]
    results = source_client['share_db'][collection].find({}, {'_id': 0})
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
