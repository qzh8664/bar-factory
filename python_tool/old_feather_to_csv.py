import os
import time
import argparse
import datetime
import pandas as pd
from multiprocessing import Process


def read_feather_to_csv(feather_fullname, csv_fullname):
    tick_df = pd.read_feather(feather_fullname)
    tick_df.drop(columns=['date', 'open', 'high', 'low', 'prev_settlement', 'limit_up', 'limit_down',
                          'a2', 'a3', 'a4', 'a5', 'b2', 'b3', 'b4', 'b5', 'change_rate', 'trade_time', 'DATE',
                          'a2_v', 'a3_v', 'a4_v', 'a5_v', 'b2_v', 'b3_v', 'b4_v', 'b5_v'], inplace=True)
    tick_df.to_csv(csv_fullname, sep=',', index=False, header=False, mode='a')


class LoadTickToBar(Process):
    def __init__(self, base, day_str):
        super().__init__()
        self.base = base
        self.day_str = day_str

    def run(self):
        file_list = list()
        csv_path = f'/sdb_data/tick_data/tick_csv/{self.day_str[0:4]}'
        if not os.path.exists(csv_path):
            os.makedirs(csv_path)
        csv_fullname = f'{csv_path}/tick_feather_{self.day_str}.csv'
        if os.path.exists(csv_fullname):
            os.remove(csv_fullname)

        for exchange in ["SHFE_Tick", "CFFEX_Tick", "CZCE_Tick", "INE_Tick", "DCE_Tick", 'GFEX_Tick']:
            feather_fullname = f'{self.base}/{exchange}/{self.day_str}.feather'
            if os.path.exists(feather_fullname):
                read_feather_to_csv(feather_fullname, csv_fullname)
            else:
                continue


if __name__ == '__main__':
    # read_feather_to_csv("/data1/old_tick/DCE_Tick/20130104.feather", '')
    # exit(0)
    parser = argparse.ArgumentParser(description='命令行传入开始结束时间')
    parser.add_argument('begin', type=str, help='开始时间 20230104')
    parser.add_argument('end', type=str, help='结束时间 20230104')
    args = parser.parse_args()
    begin_day_str = args.begin
    end_day_str = args.end
    begin_day = datetime.datetime.strptime(begin_day_str, '%Y%m%d')
    end_day = datetime.datetime.strptime(end_day_str, '%Y%m%d')
    pros = []
    cpu_count = 5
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
        process = LoadTickToBar("//sdb_data/tick_data/old/", begin_day.strftime('%Y%m%d'))
        process.start()
        pros.append(process)
        begin_day = begin_day + datetime.timedelta(days=1)
        if begin_day > end_day:
            break
    for i in pros:
        i.join()
    print("load end")
