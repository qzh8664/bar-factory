from datetime import datetime, timedelta
import pandas as pd
import os
import re
import math

import pymongo


class num_interval:
    def __init__(self, low, high, base_line_multiplier):
        self.low = abs(low)
        self.high = abs(high)
        self.base_line_multiplier = base_line_multiplier

    def is_between(self, price, num):
        return self.low * round(price / self.base_line_multiplier, 3) \
               <= abs(round(num, 3)) <= \
               self.high * round(price / self.base_line_multiplier, 3)


def get_brief_code(code):
    model = re.compile('[0-9]+')
    pos = model.search(code).span()
    return code[0:pos[0]]


def get_top_dir(path, n):
    temp = path
    for i in range(n):
        temp = os.path.dirname(temp)
    return temp


def trans_time(time):
    hour = math.floor(time / 10000)
    minute = math.floor((time % 10000) / 100)
    sec = time % 100
    return '%(hour)02d:%(minute)02d:%(sec)02d' % {"hour": hour, "minute": minute, 'sec': sec}


def get_final_factor_id(factor_id, params):
    if len(params) == 0:
        return factor_id
    final_factor_id = factor_id + '_'
    for key, value in params.items():
        final_factor_id += key + str(value)
    return final_factor_id


g_symbol_list = ["CU", "AL", "ZN", "PB", "AU", "AG", "RB", "RU", "BU", "HC", "NI", "SN", "FU", "JD", "LH",
                 "A", "C", "M", "Y", "P", "L", "V", "J", "JM", "I", "PP", "CS", "EG", "PG", "SF", "AP", "PF",
                 "SR", "CF", "TA", "MA", "RM", "OI", "FG", "ZC", "EB", "SA", "SM", "PK", "SP", "CJ", "UR", "SS"]


def make_connection():
    db_uri = 'mongodb://admin:GHfC667teH@114.80.156.126:27018'
    client = pymongo.MongoClient(db_uri)
    return client['share_db']


def qry_data(coll, qry, proj=None, sort=None):
    db = make_connection()
    return list(db[coll].find(qry, projection=proj, sort=sort))


def get_dominant_list(start_date):
    fmt = "%Y-%m-%d"
    first = True
    db = make_connection()

    for symbol in g_symbol_list:
        if first:
            domin_df = pd.DataFrame(list(db["dominate"].find({"symbol": symbol}))[0]["data"])
            domin_df.iloc[-1].end = datetime.strftime(datetime.now() + timedelta(days=10), fmt)
            domin_df.insert(0, 'symbol', symbol)
            first = False
        else:
            temp_df = pd.DataFrame(list(db["dominate"].find({"symbol": symbol}))[0]["data"])
            temp_df.iloc[-1].end = datetime.strftime(datetime.now() + timedelta(days=10), fmt)
            temp_df.insert(0, 'symbol', symbol)
            domin_df = domin_df.append(temp_df)

    domin_df = domin_df[domin_df["end"] > start_date]
    out_list = []
    for key, item in domin_df.iterrows():
        out_list.append(item['std_code'])
    return out_list


def get_effect_code_list(start_day):
    return get_dominant_list(start_date=start_day)


def month_being_and_end(any_day):
    next_month = any_day.replace(day=28) + timedelta(days=4)  # this will never fail
    end = next_month - timedelta(days=next_month.day)
    begin = end.replace(day=1)
    return begin, end


def get_final_factor_id(factor_id, params):
    if len(params) == 0:
        return factor_id
    else:
        final_factor_id = factor_id + '_'
        for key, value in params.items():
            final_factor_id += key + str(value)
        return final_factor_id


def get_final_factor_name(factor_name, params):
    if len(params) == 0:
        return factor_name
    final_factor_desc = factor_name + '(参数:'
    for key, value in params.items():
        final_factor_desc += key + ':' + str(value) + '_'
    final_factor_desc += ')'
    return final_factor_desc

