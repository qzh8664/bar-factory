import json
import pymongo


class Mongo:
    def __init__(self):
        with open('./conf/sim_trader_server.json', 'r', encoding='utf8') as fp:
            json_data = json.load(fp)
            mongo_url = json_data["mongodb"]["common_uri"]
            self.db_client = pymongo.MongoClient(mongo_url)
            fp.close()

    def get_client(self):
        return self.db_client
