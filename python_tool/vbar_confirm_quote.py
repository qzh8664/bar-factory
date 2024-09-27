import pandas as pd
import numpy as np

from datetime import datetime, timedelta
from typing import List

from pymongo import ASCENDING, MongoClient, ReplaceOne
from pymongo.database import Database
from pymongo.cursor import Cursor
from pymongo.collection import Collection
from pymongo.results import DeleteResult

from pymongo import ASCENDING, MongoClient
from pymongo.collection import Collection
from pymongo.database import Database
import os

SHFE_product_list = ["ag", "al", "ao", "au", "br", "bu", "cu", "fu", "hc", "ni", "pb", "rb", "ru", "sn", "sp", "ss", "zn"]  #
DCE_product_list = ["a", "b", "c", "cs", "eb","eg", "i", "j", "jd", "jm", "l", "lh", "m", "p", "pg", "pp", "v", "y"]  # "rr",
CZCE_product_list = ["AP", "CF", "CJ", "FG", "MA", "OI", "PF", "PK", "RM", "SA", "SF", "SM", "SR", "TA", "UR"]  #"RS", "PX", "SH",  "CY",
CFFEX_product_list = ["IC", "IF", "IH", "IM", ]  # "T", "TF", "TL", "TS"
INE_product_list = ["bc", "lu", "nr", "sc"]  # "ec", 

# SHFE_product_list = ["hc", "rb"]  #
# DCE_product_list = ["i", "j", "jm"]  #
# CZCE_product_list = []  #
# CFFEX_product_list = []  #
# INE_product_list = []  #

#total_product_list = ["al", "ao", "cu", "ni", "pb", "sn", "ss", "zn"] # SHFE_product_list + DCE_product_list + CZCE_product_list + INE_product_list  # CFFEX_product_list +
total_product_list = INE_product_list

big_disk_db_config = {
    "db_name": "share_db",
    "db_host": "192.168.1.126",
    "db_port": 27018,
    "db_username": "root",
    "db_password": "gpxuB5n70QH25iCP"
}

dominate_client: MongoClient = MongoClient(
    host=big_disk_db_config["db_host"],
    port=big_disk_db_config["db_port"],
    tz_aware=True,
    username=big_disk_db_config["db_username"],
    password=big_disk_db_config["db_password"],
    # tzinfo=DB_TZ
)
client = MongoClient('mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018/')
share_db = client['share_db']
dominate_collection: Collection = share_db["dominate"]
fu_minbar_collection: Collection = share_db["fu_minbar"]
fu_minbar_insert_collection: Collection = share_db["fu_minbar_insert"]

client_44 = MongoClient("mongodb://admin:GHfC667teH@114.80.156.126:27018")  # 连接到 MongoDB mongodb://root:gpxuB5n70QH25iCP@192.168.1.44:27019/
share_db_44 = client_44['share_db']
volume_bar_collection: Collection = share_db_44["volume_bar"]


def get_symbol_day_min(symbol):
    # only day
    only_day_symbol = ['ec',  # 'wr',
                       'jd', 'lh',  # 'bb', 'fb',
                       'AP', 'CJ', 'PK', 'SM', 'SF', 'UR']  # , 'WH', 'PM', 'JR', 'LR', 'RS',

    if symbol in only_day_symbol:
        only_day = True
    nonferrous_metals = ['ao', 'cu', 'al', 'pb', 'zn', 'ni', 'sn', "ss", "bc"]
    product_trade_until230 = ['au', 'ag', 'sc']

    if symbol in ["IF", "IH", "IC", "IM"]:
        day_min = 240
    elif symbol in ["T", "TF", "TL", "TS"]:
        day_min = 255
    elif symbol in only_day_symbol:
        day_min = 225
    elif symbol in nonferrous_metals:
        day_min = 465
    elif symbol in product_trade_until230:
        day_min = 555
    else:
        day_min = 345

    return day_min


def get_code_dict(symbol, date_be_list):
    code_dict = {}
    dominate_data = pd.DataFrame(list(dominate_collection.find({"symbol": symbol.upper()}, {"data": 1})))
    for symbol_dominate_data in dominate_data["data"].iloc[-1]:
        start_str = symbol_dominate_data['start']
        end_str = symbol_dominate_data['end']
        code = symbol_dominate_data['std_code']

        start_date = datetime.strptime(start_str, "%Y-%m-%d")
        end_date = datetime.strptime(end_str, "%Y-%m-%d") if (end_str != None) else datetime.strptime(up_date,"%Y-%m-%d")

        current_date = start_date
        trade_date_list = []
        while current_date <= end_date:
            current_date_str = current_date.strftime('%Y-%m-%d')
            if (date_be_list["begin"] <= current_date_str <= date_be_list["end"]) & (current_date_str in trading_days_list): #
                trade_date_list.append(current_date_str)
            current_date += timedelta(days=1)

        if len(trade_date_list) > 0:
            code_dict[code] = trade_date_list
        # print(symbol, code, [start_str, end_str], (end_str != None), trade_date_list)
    return code_dict


def get_daily_error_list(code_dict, day_min, window=1):
    error_list = []
    trade_day_num = 0
    for code, trade_date_list in code_dict.items():
        trade_day_num += len(trade_date_list)
        for num in range(1, len(trade_date_list)):
            trade_date_str = trade_date_list[num]
            last_trade_date_str = trade_date_list[num-1]
            trade_date = datetime.strptime(trade_date_str, "%Y-%m-%d")
            last_trade_date = datetime.strptime(last_trade_date_str, "%Y-%m-%d")

            dif_dt = trade_date - last_trade_date

            filter: dict = {
            "trade_date": trade_date_str,
            "code": code,
            "window": window
            }

            project = {
                'open': 1,
                'high': 1,
                'low': 1,
                'close': 1,

                'code': 1,
                'begin_time': 1,
                'end_time': 1,
                "dur_sec": 1,
            }
            sort = list({'begin_time': 1}.items())
            query_result = list(volume_bar_collection.find(filter, projection=project, sort=sort))
            if len(query_result) > 0:
                #判断当日是否只有日盘
                holiday = (dif_dt > timedelta(days=3)) | (dif_dt == timedelta(days=2))
                only_day_2020 = (query_result[-1]['end_time'].year == 2020) & (query_result[-1]['end_time'].month in [2,3,4])
                before_201904 = trade_date_str < "2019-04-01"
                only_day_before_201904 = before_201904 & (symbol in ['c', 'cs', 'eg', 'l', 'pp', 'v', 'fu'])
                only_day = (day_min < 300) | (holiday|only_day_2020|only_day_before_201904)

                #判断非接续时间
                query_result_df = pd.DataFrame(query_result)
                query_result_df["end_time_shift"] = query_result_df["end_time"].shift(1)
                not_continues = query_result_df[query_result_df["begin_time"] != query_result_df["end_time_shift"]]

                #判断首尾时间
                if symbol not in CFFEX_product_list:
                    day_start = (query_result[0]['begin_time'].hour == 9) & (query_result[0]['begin_time'].minute == 0) & (query_result[0]['begin_time'].second <= 0)
                else:
                    day_start = (query_result[0]['begin_time'].hour == 9) & (query_result[0]['begin_time'].minute == 30) & (query_result[0]['begin_time'].second <= 0)

                night_start = (query_result[0]['begin_time'].hour == 21) & (query_result[0]['begin_time'].minute == 0) & (query_result[0]['begin_time'].second <= 0)

                if symbol not in ["T", "TF", "TL", "TS"]:
                    normal_end = (query_result[-1]['end_time'].hour == 15)
                else:
                    normal_end = (query_result[-1]['end_time'].hour == 15) & (query_result[0]['begin_time'].minute == 15)

                if day_min == 555:
                    night_end_time = pd.to_datetime('2:30:00').time()
                elif day_min == 465:
                    night_end_time = pd.to_datetime('1:00:00').time()
                else:
                    night_end_time = pd.to_datetime('23:00:00').time()


                if symbol not in CFFEX_product_list:
                    day_begin_time = pd.to_datetime('09:00:00').time()
                else:
                    day_begin_time = pd.to_datetime('09:30:00').time()

                begin_times = query_result_df['begin_time'].dt.time
                end_times = query_result_df['end_time'].dt.time
                contains_night_end_time = night_end_time in list(end_times)
                contains_day_begin_time = day_begin_time in list(begin_times)


                #判断非交易时间数据
                market_all_end_time = pd.to_datetime('15:30:00').time()
                market_all_start_time = pd.to_datetime('20:59:59').time()

                market_all_end_time2 = pd.to_datetime('03:00:00').time()
                market_all_start_time2 = pd.to_datetime('08:59:59').time()

                dur_market_close1_cond = (query_result_df['begin_time'].dt.time >= market_all_end_time) & (query_result_df['begin_time'].dt.time <= market_all_start_time)
                dur_market_close2_cond = (query_result_df['begin_time'].dt.time >= market_all_end_time2) & (query_result_df['begin_time'].dt.time <= market_all_start_time2)

                dur_market_close_df = query_result_df[dur_market_close1_cond|dur_market_close2_cond]
                no_market_off_quote = len(dur_market_close_df) == 0

                if only_day:
                    if (len(not_continues) == 1) & day_start & normal_end & no_market_off_quote:
                        pass
                    else:
                        not_continues = not_continues.drop(not_continues.index[0])
                        quote_error_dict = {"code":code,
                                            "trade_date":trade_date_str,
                                            "only_day":only_day,
                                            "len_not_continues":len(not_continues),
                                            "begin":query_result[0]['begin_time'],
                                            "end":query_result[-1]['end_time'],
                                            "error_type":"",
                                            }
                        if not day_start:
                            quote_error_dict["error_type"] += "day_start_error"
                        if not normal_end:
                            quote_error_dict["error_type"] += "_normal_end_error"
                        if not no_market_off_quote:
                            quote_error_dict["error_type"] += "_dur_market_close_error"
                            # print(dur_market_close_df)
                        if len(not_continues) != 0:
                            quote_error_dict["error_type"] += "_not_continues_error"
                            # print(not_continues)

                        error_list.append(quote_error_dict)
                        print(quote_error_dict)
                else:
                    if (len(not_continues) == 2) & night_start & normal_end & contains_night_end_time & contains_day_begin_time & no_market_off_quote:
                        pass
                    else:
                        not_continues = not_continues.drop(not_continues.index[0])
                        quote_error_dict = {"code":code,
                                            "trade_date":trade_date_str,
                                            "only_day":only_day,
                                            "len_not_continues":len(not_continues),
                                            "begin":query_result[0]['begin_time'],
                                            "end":query_result[-1]['end_time'],
                                            "error_type":"",
                                            }
                        if not night_start:
                            quote_error_dict["error_type"] += "night_start_error"
                        if not normal_end:
                            quote_error_dict["error_type"] += "_normal_end_error"
                        if not contains_night_end_time:
                            quote_error_dict["error_type"] += "_not_contain_night_end_error"
                        if not contains_day_begin_time:
                            quote_error_dict["error_type"] += "_not_contains_day_begin_error"
                        if not no_market_off_quote:
                            quote_error_dict["error_type"] += "_dur_market_close_error"
                            print(dur_market_close_df)
                        if len(not_continues) != 1:
                            quote_error_dict["error_type"] += "_not_continues_error"
                            if len(not_continues) > 0:
                                print(not_continues)
                        error_list.append(quote_error_dict)
                        print(quote_error_dict)

    return error_list
if __name__ == "__main__":
    ml_client = MongoClient("mongodb://ml:ml123456@192.168.1.198:27017/")  # 连接到 MongoDB
    live_trading = ml_client["live_trading"]
    trading_days_connect= live_trading["tradingdays"]
    trading_days = pd.DataFrame(list(trading_days_connect.find({})))

    last_year_num = 6
    back_date_num = int(last_year_num*365)
    trading_days = trading_days[trading_days["is_open"]=="1"]
    trading_days_list_X = list(trading_days['cal_date'])[:back_date_num]
    trading_days_list_X = [date.replace('/', '-') for date in trading_days_list_X]

    trading_days_list = []
    for date in trading_days_list_X:
        parts = date.split('-')
        formatted_date = '-'.join([part.zfill(2) for part in parts])
        trading_days_list.append(formatted_date)

    date_be_list = {
                       "begin": "2024-08-08",
                       "end": "2024-08-08",
    }
    up_date = datetime.now().strftime('%Y-%m-%d')

    for symbol in total_product_list:
        day_min = get_symbol_day_min(symbol) # 240 #
        print(symbol)
        code_dict = get_code_dict(symbol, date_be_list)
        for window in [1, 5, 15, 30, 60]: #
            error_list = get_daily_error_list(code_dict, day_min, window)
            error_df = pd.DataFrame(error_list)
            print(error_df)
            # if len(error_df) > 0:
            #     volume_bar_window_error_path = '/minit_workspace/quote_factor/vbar_error/window_'+str(window)
            #     if not os.path.exists(volume_bar_window_error_path):
            #         os.makedirs(volume_bar_window_error_path)
            #     print(len(error_df), volume_bar_window_error_path + '/quote_error_'+symbol+'.csv')
            #     error_df.to_csv(volume_bar_window_error_path + '/quote_error_'+symbol+'.csv')


