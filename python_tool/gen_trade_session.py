import os
import time
import argparse
import datetime
import pandas as pd
from multiprocessing import Process

import pymongo

target_url = 'mongodb://admin:GHfC6@172.10.19.26:27018'
target_db = 'share_db'


def read_feather_to_csv(csv_path):
    result_list = dict()
    list_dirs = os.listdir(csv_path)
    for file in list_dirs:
        csv_file_path = os.path.join(csv_path, file)
        tick_df = pd.read_csv(csv_file_path)
        bar_dict = tick_df.to_dict('records')
        session_list = dict()
        session_dict = dict()
        last_minute = str()
        last_day = str()
        print(file)
        for bar in bar_dict:
            symbol = bar['symbol']
            bar_time = bar['datetime']
            begin = datetime.datetime.strptime(bar_time, '%Y-%m-%d %H:%M:%S')
            end = begin + datetime.timedelta(minutes=5)
            if ('20:00' < end.strftime('%H:%M') or '03:00' < end.strftime(
                    '%H:%M') < '10:00') and '20:00' > last_minute > '14:00':
                if len(session_dict) != 0:
                    session_list[last_day] = session_dict.copy()
                    session_dict.clear()
            last_minute = end.strftime('%H:%M')
            last_day = end.strftime('%Y-%m-%d')
            if symbol not in session_dict:
                session_dict[symbol] = [{'begin': begin, 'end': end}]
            else:
                last_session_info = session_dict[symbol][-1]
                if last_session_info['end'] == begin:
                    last_session_info['end'] = end
                else:
                    session_dict[symbol].append({'begin': begin, 'end': end})
        for trade_date, session_detail in session_list.items():
            for symbol, session_aa in session_detail.items():
                temp_list = list()
                for session in session_aa:
                    temp_list.append(
                        {'begin': session['begin'].strftime('%H:%M'), 'end': session['end'].strftime('%H:%M')})
                result_list[(trade_date, symbol)] = {'trade_date': trade_date, 'symbol': symbol,
                                                     'session_list': temp_list}
    target_client = pymongo.MongoClient(target_url)
    col = target_client.get_database('share_db').get_collection("code_session_info")
    col.insert_many(list(result_list.values()))

    # tick_df.to_csv(csv_fullname, sep=',', index=False, header=False, mode='a')


class LoadTickToBar(Process):
    def __init__(self, path):
        super().__init__()
        self.path = path

    def run(self):
        read_feather_to_csv(self.path)


if __name__ == '__main__':
    base_path = '/data1/data_5m'
    time_list = list()
    list_dirs = os.listdir(base_path)
    for file in list_dirs:
        time_list.append(os.path.join(base_path, file))
    pros = []
    cpu_count = os.cpu_count()
    while True:
        if len(pros) >= 8:
            for i in pros:
                if not i.is_alive():
                    pros.remove(i)
            time.sleep(1)
            continue
        begin_day = time_list.pop()
        print(f"LoadTickToBar begin_day:{begin_day}")
        process = LoadTickToBar(begin_day)
        process.start()
        pros.append(process)
        if len(time_list) == 0:
            break
    for i in pros:
        i.join()
    print("load end")
