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
        exe_cmd = './csv_tick_parse '
        parse_cmd = f'{exe_cmd} {self.day_str}'
        os.system(parse_cmd)


# if __name__ == '__main__':
#     time_list = ["20230821"]
#     pros = []
#     cpu_count = os.cpu_count()
#     while True:
#         if len(pros) >= 8:
#             for i in pros:
#                 if not i.is_alive():
#                     pros.remove(i)
#             time.sleep(1)
#             continue
#         begin_day = time_list.pop()
#         print(f"LoadTickToBar begin_day:{begin_day}")
#         process = LoadTickToBar("./parse_cmd", begin_day)
#         process.start()
#         pros.append(process)
#         if len(time_list) == 0:
#             break
#     for i in pros:
#         i.join()
#     print("load end")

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
        if len(pros) >= 8:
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
        process = LoadTickToBar("./parse_cmd", begin_day.strftime('%Y%m%d'))
        process.start()
        pros.append(process)
        begin_day = begin_day + datetime.timedelta(days=1)
        if begin_day > end_day:
            break
    for i in pros:
        i.join()
    print("load end")
