import datetime
import os
import lzma
import shutil
import sys
import time

'''
    TICK文件日终处理,TICK文件日终解析,包含CSV文件压缩,过期日志的的处理
'''


def find_all_log_file(base, filter_flag):
    for root, ds, fs in os.walk(base):
        for f in fs:
            if f.endswith(filter_flag):
                fullname = os.path.join(root, f)
                yield fullname


def bak_tick_csv(base):
    file_list = list()
    for year in ['2019', '2020', '2021', '2022', '2023']:
        file_dri = os.path.join(base, year)
        for file in find_all_log_file(file_dri, '.csv'):
            file_list.append(file)
        file_list.sort()
        if len(file_list) >= 3:
            bak_file_list = file_list[:len(file_list) - 2]
            for file in bak_file_list:
                fullname = file
                zip_name = file[0:file.rfind('.')] + str(".xz")
                cmd = f'xz -z -c -T 6 {fullname} > {zip_name}'
                os.system(cmd)
                # os.remove(fullname)


def del_dir(base, t=10):
    time_dur = t * 60 * 60 * 24
    for file in find_all_log_file(base, '.log'):
        print(file)
        if os.path.isfile(file):
            last = int(os.stat(file).st_mtime)
            now = int(time.time())
            if now - last >= time_dur:
                os.remove(file)


def tick_parse():
    exe_app = './tick_parse'
    now = datetime.datetime.now()
    week_day = now.isoweekday()
    if week_day == 6 or week_day == 7:
        return
    now_trade_day = datetime.datetime.now().strftime('%Y%m%d')
    run_cmd = f'{exe_app} {now_trade_day}'
    os.system(run_cmd)


if __name__ == '__main__':
    base_dir = sys.path[0]
    tick_parse()
    csv_path = os.path.join(base_dir, "tick_csv")
    log_path = os.path.join(base_dir, "log")
    bak_tick_csv(csv_path)
    del_dir(log_path, 30)
