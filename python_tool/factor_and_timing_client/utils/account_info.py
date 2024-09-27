import pymongo
import datetime

from ..common import SIGNAL_COLLECTION, DATABASE


class AccountInfo:
    strategy_pos = dict()

    # max_update_time = None

    def __init__(self, mongo_client, logger):
        self.mongo_client = mongo_client
        self.logger = logger

    def get_all_pos(self):
        position = dict()
        for strategy_name, value in self.strategy_pos.items():
            for code, volume in value.items():
                if code not in position:
                    position[code] = 0
                position[code] += volume
        return position

    def init(self):
        collection = self.mongo_client.get_database(DATABASE).get_collection(SIGNAL_COLLECTION)
        results = collection.find({})
        for result in results:
            if result['volume'] == 0:
                continue
            strategy = result['strategy']
            if strategy not in self.strategy_pos:
                self.strategy_pos[strategy] = dict()
            code = result['code']
            volume = result['volume']
            self.logger.info(f"strategy_pos strategy:{strategy} code:{code} volume:{volume}")
            self.strategy_pos[strategy][result['code']] = result['volume']
        self.logger.info(f"strategy_pos {self.strategy_pos}")

    def update_and_get_target_pos(self, strategy_name, code, pos):
        target_pos = 0
        if strategy_name in self.strategy_pos:
            self.strategy_pos[strategy_name][code] = pos
        else:
            self.strategy_pos[strategy_name] = dict()
            self.strategy_pos[strategy_name][code] = pos
        for strategy_name_key, code_pos in self.strategy_pos.items():
            for code_key, strategy_pos in code_pos.items():
                if code_key == code:
                    target_pos += strategy_pos
        collection = self.mongo_client.get_database(DATABASE).get_collection(SIGNAL_COLLECTION)
        collection.replace_one({'strategy': strategy_name, 'code': code},
                               {'code': code, 'strategy': strategy_name,
                                'volume': pos,
                                'update_time': datetime.datetime.now()}, upsert=True)
        return target_pos

    def update(self, strategy_name, code, volume):
        if strategy_name in self.strategy_pos:
            if code in self.strategy_pos[strategy_name]:
                self.strategy_pos[strategy_name][code] += volume
            else:
                self.strategy_pos[strategy_name][code] = volume
        else:
            self.strategy_pos[strategy_name] = dict()
            self.strategy_pos[strategy_name][code] = volume
        collection = self.mongo_client.get_database(DATABASE).get_collection(SIGNAL_COLLECTION)
        collection.replace_one({'strategy': strategy_name, 'code': code},
                               {'code': code, 'strategy': strategy_name,
                                'volume': self.strategy_pos[strategy_name][code],
                                'update_time': datetime.datetime.now()}, upsert=True)
