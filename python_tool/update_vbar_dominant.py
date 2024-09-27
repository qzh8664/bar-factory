import pymongo
import datetime
import pandas as pd

MONGO_URL = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018'
client = pymongo.MongoClient(MONGO_URL)
global_data = dict()


def get_dominant_list(start_date: str):
    rets = client.get_database('share_db').get_collection("dominate").find({'symbol': {'$nin': ['LR', 'JR']}})
    for detail in list(rets):
        datas = detail["data"]
        for data in datas:
            code = data['std_code']
            start = data['start']
            end = data['end']
            if end is None and start < start_date:
                continue
            if end is None:
                end = datetime.datetime.now().strftime('%Y-%m-%d')
            if end < start_date:
                continue
            update_dominant(start, end, code)


def update_dominant(start, end, code):
    global global_data
    begin_day = datetime.datetime.strptime(start, '%Y-%m-%d')
    end_day = datetime.datetime.strptime(end, '%Y-%m-%d')
    while True:
        week_day = begin_day.isoweekday()
        if week_day == 6 or week_day == 7:
            begin_day = begin_day + datetime.timedelta(days=1)
            continue
        # collection = client.get_database('share_db').get_collection("volume_bar")
        trade_str = begin_day.strftime('%Y-%m-%d')
        # collection.update_many({'code': code, 'trade_date': trade_str}, {'$set': {'isdomain': 1}})
        if trade_str not in global_data:
            global_data[trade_str] = list()
        global_data[trade_str].append(code)
        begin_day = begin_day + datetime.timedelta(days=1)
        if begin_day > end_day:
            break


get_dominant_list('2019-01-01')
collection = client.get_database('share_db').get_collection("volume_bar")
for trade_date, code_list in global_data.items():
    print(f"trade_date:{trade_date} code_list:{code_list}")
    collection.update_many({'code': {'$in': code_list}, 'trade_date': trade_date},
                           {'$set': {'is_domain': 1}})
