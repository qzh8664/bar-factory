import os
import re
import time
import argparse
import datetime
import pandas as pd
from multiprocessing import Process

BASE_PATH = '/data1/tick_csv_2/2015'

if __name__ == '__main__':
    holidy_day_list = []
    begin_day = datetime.datetime.strptime('20160501', '%Y%m%d')
    end = datetime.datetime.strptime('20161201', '%Y%m%d')
    while begin_day < end:
        week_day = begin_day.isoweekday()
        if week_day == 6 or week_day == 7:
            begin_day = begin_day + datetime.timedelta(days=1)
            continue
        this_day_str = begin_day.strftime('%Y%m%d')
        csv_fullname = f'{BASE_PATH}/tick_feather_{this_day_str}.csv'
        if not os.path.exists(csv_fullname):
            holidy_day_list.append(begin_day.strftime('%Y-%m-%d'))
        begin_day = begin_day + datetime.timedelta(days=1)
    print(holidy_day_list)

