import pymongo
import datetime

DATABASE = 'ctp_data'
COLLECTION = 'signal_pos'
SIGNAL_COLLECTION = 'signal_strategy_pos'


class AccountInfo:
    strategy_pos = dict()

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
        # collection = self.mongo_client.get_database(DATABASE).get_collection(COLLECTION)
        # results = collection.find({})
        # for result in results:
        #     self.position[result['code']] = result['volume']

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
        for strategy_name, code_pos in self.strategy_pos.items():
            for code_key, pos in code_pos.items():
                if code_key == code:
                    target_pos += pos
        collection = self.mongo_client.get_database(DATABASE).get_collection(SIGNAL_COLLECTION)
        collection.replace_one({'strategy': strategy_name, 'code': code},
                               {'code': code, 'strategy': strategy_name,
                                'volume': self.strategy_pos[strategy_name][code],
                                'update_time': datetime.datetime.now()}, upsert=True)
        return target_pos

    def can_close(self, strategy_name, code, volume):
        if strategy_name not in self.strategy_pos:
            self.logger.info(f"strategy_name not in self.strategy_pos"
                             f"value {strategy_name}, {code}, {volume}")
            return False
        if code not in self.strategy_pos[strategy_name]:
            self.logger.info(f"code:{code} not in self.strategy_pos:{self.strategy_pos[strategy_name]}"
                             f"value {strategy_name}, {code}, {volume}")
            return False
        cur_pos = self.strategy_pos[strategy_name][code]
        if abs(cur_pos) < abs(volume):
            self.logger.info(f"cur_pos:{cur_pos} < volume :{self.strategy_pos[strategy_name]}"
                             f"value {strategy_name}, {code}, {volume}")
            return False
        if (cur_pos > 0 and volume > 0) or (cur_pos < 0 and volume < 0):
            self.logger.info(f"cur_pos:{cur_pos} < volume:{volume} "
                             f":{self.strategy_pos[strategy_name]}"
                             f"value {strategy_name}, {code}, {volume}")
            return False
        return True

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
        # if code in self.position:
        #     self.position[code] += volume
        # else:
        #     self.position[code] = volume
        # collection = self.mongo_client.get_database(DATABASE).get_collection(COLLECTION)
        # collection.replace_one({'code': code},
        #                        {'code': code, 'volume': self.position[code],
        #                         'update_time': datetime.datetime.now()}, upsert=True)
