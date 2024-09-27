import datetime

import pymongo

# source_url = 'mongodb://admin:GHfC6@172.10.19.26:27018'
# source_db = 'ctp_data'
# target_url = 'mongodb://xyd_quant:9hYiAs21@101.132.26.122:27017'
# target_db = 'mddb'
# collection = 'volume_bar'

source_url = 'mongodb://admin:GHfC6@172.10.19.26:27018'
source_db = 'share_db'
target_url = 'mongodb://root:gpxuB5n70QH25iCP@71.131.244.138:27018'
target_db = 'share_db'
collection = 'day_bar'

if __name__ == "__main__":
    data_cache = list()
    now_date = datetime.datetime.now().strftime("%Y-%m-%d")
    source_client = pymongo.MongoClient(source_url)
    target_client = pymongo.MongoClient(target_url)
    target_col = target_client[target_db][collection]
    results = source_client[source_db][collection].find({'trade_date': now_date}, {'_id': 0})
    for result in results:
        target_col.replace_one({'trade_date': result['trade_date'], 'code': result['code']},
                               result, upsert=True)

    target_col = target_client[target_db]['dominate']
    results = source_client[source_db]['dominate'].find({}, {'_id': 0})
    for result in results:
        target_col.replace_one({'symbol': result['symbol']}, result, upsert=True)

    target_col = target_client[target_db]['basic_info']
    results = source_client[source_db]['basic_info'].find({}, {'_id': 0})
    for result in results:
        target_col.replace_one({'table': result['table']}, result, upsert=True)
