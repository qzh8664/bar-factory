import datetime
import logging
import os
import traceback
from logging.handlers import TimedRotatingFileHandler

import pymongo

source_url = 'mongodb://root:gpxuB5n70QH25iCP@71.131.244.138:27018'
target_url = 'mongodb://admin:GHfC6@127.0.0.1:27018'
source_client = pymongo.MongoClient(source_url)
target_client = pymongo.MongoClient(target_url)


def copy_bar(db_name, collection):
    total_len = 0
    now_date = datetime.datetime.now().strftime("%Y-%m-%d")
    data_cache = list()
    target_col = target_client[db_name][collection]
    target_col.delete_many({'trade_date': now_date})
    results = source_client[db_name][collection].find({'trade_date': now_date}, {'_id': 0})
    for result in results:
        data_cache.append(result)
        if len(data_cache) >= 5000:
            total_len += len(data_cache)
            target_col.insert_many(data_cache)
            data_cache.clear()
    if len(data_cache) != 0:
        total_len += len(data_cache)
        target_col.insert_many(data_cache)
        data_cache.clear()
    if total_len > 150000 or (total_len > 15000 and collection == "volume_bar_2024"):
        col = target_client.get_database(db_name).get_collection('minbar_status')
        col.insert_one({'trade_date': now_date, 'type': collection, 'bar_count': total_len})


if __name__ == "__main__":
    logging.basicConfig()
    logger = logging.getLogger("main")
    logger.setLevel(logging.INFO)
    logs_path = os.path.join('./', 'mulit_bar_copy.log')
    file_handler = TimedRotatingFileHandler(filename=logs_path,
                                            when='D',
                                            interval=1,
                                            backupCount=7)
    file_handler.setLevel(logging.INFO)
    formatter = logging.Formatter('%(asctime)s - %(name)s - %(levelname)s - %(message)s')
    file_handler.setFormatter(formatter)
    logger.addHandler(file_handler)
    try:
        # copy_bar('share_db', 'fu_windows_min_bar')
        copy_bar('share_db', 'fu_minbar')
        copy_bar('share_db', 'volume_bar')
        copy_bar('share_db', 'volume_bar_2024')
    except Exception as e:
        logger.error(traceback.format_exc())
        logger.error(f"on_minute_bar send err")
