CHANNEL_LIST = ['signal.#']
MONGO_URL = 'mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27018'
TRADE_SERVER_URL = 'tcp://127.0.0.1:25001'
TRADE_PUB_URL = 'tcp://127.0.0.1:25002'


def sum_dict(a, b):
    temp = dict()
    for key in a.keys() | b.keys():
        temp[key] = sum([d.get(key, 0) for d in (a, b)])
    return temp
