import datetime
import os
import lzma
import shutil
import sys
import time
import argparse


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


def bak_tick_csv():
    base_source_dir = '/data1/tick_csv'
    base_target_dir = '/data1/tick_zip'
    year_dir_list = get_all_dir(base_source_dir)
    last_year = max(year_dir_list)
    source_dir = f'{base_source_dir}/{last_year}'
    target_dir = f'{base_target_dir}/{last_year}'
    if not os.path.exists(target_dir):
        os.makedirs(target_dir)
    for tick_file in find_all_tick_file(source_dir, '.csv'):
        tick_file_name = tick_file[tick_file.rfind('/') + 1:tick_file.rfind('.')]
        target_file = f"{target_dir}/{tick_file_name}.xz"
        if not os.path.exists(target_file):
            cmd = f'xz -z -c -T 20 {tick_file} > {target_file}'
            os.system(cmd)


if __name__ == '__main__':
    bak_tick_csv()
