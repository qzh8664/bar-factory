CHANNEL_LIST = ['signal.#']
MONGO_URL = 'mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27018'
#数据库配置
DATABASE = 'timing_factor_dev'

MQ_COLLECTION ='rabbitmq_msg_log'
SIGNAL_COLLECTION = 'signal_strategy_pos'


TRADE_SERVER_URL = 'tcp://127.0.0.1:25001'
TRADE_PUB_URL = 'tcp://127.0.0.1:25002'
# 时序系数
TIMING_MULTIPLIER = 1
# MQ配置
MQ_CONFIG = {
    'Type': "rabbitmq",
    'Host': '101.132.26.122',
    'Port': 5672,
    'Username': 'xyd_quant',
    'Password': 'j(837V'
}
MQ_EXCHANGE = 'am.fork_hub_test'
ROUTING_KEY = 'signal.#'
MQ_QUEUE = 'queue_sim_multi'

def sum_dict(a, b):
    temp = dict()
    for key in a.keys() | b.keys():
        temp[key] = sum([d.get(key, 0) for d in (a, b)])
    return temp
