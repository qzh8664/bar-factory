import datetime

CHANNEL_LIST = ['signal.#']

TRADE_SERVER_URL = 'tcp://127.0.0.1:25001'
TRADE_PUB_URL = 'tcp://127.0.0.1:25002'
BASE_TIME = "2024-01-02 20:00:00"

SOURCE_MONGO_URL = 'mongodb://root:gpxuB5n70QH25iCP@71.131.244.138:27018'
SOURCE_DATABASE = "ctp_factor_dev"
# TARGET_MONGO_URL = 'mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27018'

# TARGET_MONGO_URL = 'mongodb://admin:GHfC6@172.10.19.26:27018'
TARGET_MONGO_URL = 'mongodb://root:gpxuB5n70QH25iCP@71.131.244.138:27018'
TARGET_DATABASE = 'ctp_simnow'

SIGNAL_COLLECTION = 'signal_strategy_pos'
MQ_MSG_COLLECTION = 'rabbitmq_msg_log'


def sum_dict(a, b):
    temp = dict()
    for key in a.keys() | b.keys():
        temp[key] = sum([d.get(key, 0) for d in (a, b)])
    return temp
