import datetime

import pymongo

from common.trade_date import trade_date_tool

MONGO_URL = 'mongodb://root:gpxuB5n70QH25iCP@71.131.244.138:27018'


class VolumeBarCheck:
    def __init__(self):
        self.date_tool = trade_date_tool()
        self.mongo_client = pymongo.MongoClient(MONGO_URL)
        self.date_tool.init(self.mongo_client)
        self.main_code_dict = dict()
        self.load_dominate()

    def load_dominate(self):
        print('load start')
        collection = self.mongo_client.get_database('share_db').get_collection('dominate')
        results = collection.find()
        for result in results:
            symbol = result['symbol']
            if symbol not in ["AG", "AL", "AO", "AU", "BR", "BU", "CU", "FU", "HC", "NI", "PB", "RB", "RU", "SN", "SP",
                              "SS",
                              "ZN", "A", "B", "C", "CS", "EB", "EG", "I", "J", "JD", "JM", "L", "LH", "M", "P", "PG",
                              "PP", "V", "Y",
                              "AP", "CF", "CJ", "FG", "MA", "OI", "PF", "PK", "PX", "RM", "SA", "SF", "SH", "SM",
                              "SR",
                              "TA", "UR", "IC", "IF", "IH", "IM", "T", "TF", "TL", "BC", "EC", "LU", "NR", "SC"]:
                continue
            for detail in result['data']:
                start = detail['start']
                end = detail['end']
                code = detail['std_code']
                if type(end) is not str:
                    end = '2024-03-11'
                if end < '2019-01-01':
                    continue
                while start <= end:
                    if start in self.date_tool.trade_date_set:
                        if symbol not in self.main_code_dict:
                            self.main_code_dict[symbol] = dict()
                        self.main_code_dict[symbol][start] = code
                    trade_date = (datetime.datetime.strptime(start, '%Y-%m-%d')
                                  + datetime.timedelta(days=1))
                    start = trade_date.strftime('%Y-%m-%d')
        print('load end')

    def run(self):
        start = '2019-01-01'
        end = '2024-03-11'
        collection = self.mongo_client.get_database('share_db').get_collection('volume_bar_350')
        while start <= end:
            for key, item in self.main_code_dict.items():
                if start in self.date_tool.trade_date_set and start in item:
                    # print(f'query trade_date: {start} window:{1} code:{item[start]}')
                    count = collection.count_documents({'trade_date': start, 'code': item[start],
                                                        'window': 15})
                    if count == 0:
                        print(f'trade_date: {start} count:{count} code:{item[start]}')
            trade_date = (datetime.datetime.strptime(start, '%Y-%m-%d')
                          + datetime.timedelta(days=1))
            start = trade_date.strftime('%Y-%m-%d')


obj = VolumeBarCheck()
obj.run()
