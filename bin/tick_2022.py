import os
import time
import argparse
import datetime
from multiprocessing import Process

base_dir = '/data1/history_tick/20220630-20230101'


def get_all_dir(dir_path):
    dir_list = []
    for dir_root, dirs, files in os.walk(dir_path):
        for file_dir in dirs:
            dir_list.append(file_dir)
    return dir_list


def get_all_file(dir_path):
    file_list = []
    for dir_root, dirs, files in os.walk(dir_path):
        for file in files:
            file_list.append(file)
    return file_list


def find_all_tick_file(base, filter_flag):
    for root, ds, fs in os.walk(base):
        for f in fs:
            if f.endswith(filter_flag):
                fullname = os.path.join(root, f)
                yield fullname


def get_tick_rar():
    exchange_dir_list = get_all_dir(base_dir)
    for exchange in exchange_dir_list:
        source_dir = f'{base_dir}/{exchange}'
        for tick_file in find_all_tick_file(source_dir, '.rar'):
            cmd = f'unrar e {tick_file} ./test/'
            os.system(cmd)
            for csv_tick_file in find_all_tick_file('./test', '.csv'):
                parse_cmd = f'./tick_data_tidy {exchange} {csv_tick_file}'
                os.system(parse_cmd)
                os.remove(csv_tick_file)


if __name__ == '__main__':
    get_tick_rar()
