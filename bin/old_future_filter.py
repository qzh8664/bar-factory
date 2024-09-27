import os
import time
import argparse
import datetime
from multiprocessing import Process


class LoadTickToBar(Process):
    def __init__(self, base, day_str):
        super().__init__()
        self.base = base
        self.day_str = day_str

    def run(self):
        zip_flag = False
        exe_cmd = './future_filter '
        file_list = list()
        for exchange in ["shfe", "cffex", "czce", "ine", "dce", "gfex"]:
        # for exchange in ["gfex"]:
            csv_fullname = f'{exchange}_{self.day_str}.csv'
            xz_fullname = f'{self.base}/{exchange}/{self.day_str[0:4]}/{exchange}_{self.day_str}.tgz'
            if not os.path.exists(csv_fullname):
                if os.path.exists(xz_fullname):
                    cmd = f'tar -zxvf {xz_fullname} {csv_fullname}'
                    os.system(cmd)
                    zip_flag = True
                else:
                    print(f'can\'t find the file csv:{csv_fullname}  or xz:{xz_fullname}')
                    continue
            file_list.append(csv_fullname)
        load_cmd = f'{exe_cmd} {self.day_str}'
        os.system(load_cmd)
        if zip_flag:
            for file in file_list:
                os.remove(file)
            file_list.clear()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='命令行传入开始结束时间')
    parser.add_argument('begin', type=str, help='开始时间 20230104')
    parser.add_argument('end', type=str, help='结束时间 20230104')
    args = parser.parse_args()
    begin_day_str = args.begin
    end_day_str = args.end
    begin_day = datetime.datetime.strptime(begin_day_str, '%Y%m%d')
    end_day = datetime.datetime.strptime(end_day_str, '%Y%m%d')
    pros = []
    cpu_count = os.cpu_count()
    while True:
        if len(pros) >= 5:
            for i in pros:
                if not i.is_alive():
                    pros.remove(i)
            time.sleep(1)
            continue
        week_day = begin_day.isoweekday()
        if week_day == 6 or week_day == 7:
            begin_day = begin_day + datetime.timedelta(days=1)
            continue
        print(f"begin to load bar for day:{begin_day.strftime('%Y%m%d')}")
        process = LoadTickToBar("/home/ctp_dev/tick_data/history_tick/", begin_day.strftime('%Y%m%d'))
        process.start()
        pros.append(process)
        begin_day = begin_day + datetime.timedelta(days=1)
        if begin_day > end_day:
            break
    for i in pros:
        i.join()
    print("load end")
