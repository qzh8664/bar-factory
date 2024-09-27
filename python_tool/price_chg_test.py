import numpy as np
import pandas as pd
import pymongo
from python_tool.common.bar_data import bar_data
from python_tool.common.mysql_client import *
import matplotlib.pyplot as plt
import matplotlib.dates as mdates


def load_price_chg(mongo_cli, code, trade_date):
    day_bar_info = mongo_cli['ctp_data']['price_chg'] \
        .find({'trade_date': trade_date, 'code': code}, {'_id': 0})
    day_bar_list = list(day_bar_info)
    day_bar_date = pd.DataFrame(day_bar_list)
    return day_bar_date


def calc_up_volume(x):
    return x['volume'] if x['direct'] == 'UP' else 0


def calc_down_volume(x):
    return x['volume'] if x['direct'] == 'DOWN' else 0


if __name__ == '__main__':
    client = pymongo.MongoClient('mongodb://admin:GHfC6@172.10.19.26:27018')
    day_bar_date = load_price_chg(client, 'rb2310', '20230421')
    day_bar_date['up_v'] = day_bar_date.apply(lambda x: x['chg_times'] if x['direct'] == 'UP' else 0, axis=1)
    day_bar_date['down_v'] = day_bar_date.apply(lambda x: x['chg_times'] if x['direct'] == 'DOWN' else 0, axis=1)
    day_bar_date['up_v'] = day_bar_date['up_v'].cumsum()
    day_bar_date['down_v'] = day_bar_date['down_v'].cumsum()

    day_bar_date['up_dur'] = day_bar_date.apply(lambda x: x['dur_sec'] if x['direct'] == 'UP' else 0, axis=1)
    day_bar_date['down_dur'] = day_bar_date.apply(lambda x: x['dur_sec'] if x['direct'] == 'DOWN' else 0, axis=1)
    day_bar_date['up_dur'] = day_bar_date['up_dur'].cumsum()
    day_bar_date['down_dur'] = day_bar_date['down_dur'].cumsum()
    # day_bar_date = day_bar_date.drop('up_v', axis=1)
    # day_bar_date = day_bar_date.drop('down_v', axis=1)
    fig = plt.figure()
    # plt.plot(day_bar_date["up_time"], day_bar_date["up_dur"], label='up_v', color='green')
    # plt.plot(day_bar_date["up_time"], day_bar_date["down_dur"], label='down_v', color='red')
    plt.plot(day_bar_date["up_time"], day_bar_date["up_v"], label='up_v', color='green')
    plt.plot(day_bar_date["up_time"], day_bar_date["down_v"], label='down_v', color='red')
    # ax.set_ylabel('trade_date')
    plt.legend()
    plt.show()
