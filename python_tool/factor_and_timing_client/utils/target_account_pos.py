import pymongo
import datetime

from .account_info import DATABASE

SIGNAL_COLLECTION = 'signal_strategy_pos'


class AccountInfo:
    last_up_time = None
    base_time = None

    def __init__(self, mongo_client, logger, base_time, last_up_time):
        self.mongo_client = mongo_client
        self.logger = logger
        self.last_up_time = last_up_time
        self.base_time = base_time

    def query_new_signal(self):
        query_result = []
        collection = self.mongo_client.get_database(DATABASE).get_collection(SIGNAL_COLLECTION)
        if self.last_up_time is None:
            conf_time = self.base_time
        else:
            conf_time = max(self.base_time, self.last_up_time)
        results = collection.find({'update_time': {'$gt': conf_time}}, {'_id': 0})
        for result in results:
            query_result.append(result.copy())
            self.last_up_time = result['update_time']
            self.logger.info(f"get strategy_pos {result}")
