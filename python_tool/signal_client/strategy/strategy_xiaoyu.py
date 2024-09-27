from ..utils.namespace import route
import random
import datetime
import time

import pandas as pd
import pymongo
import re

MONGO_S350_URI = "mongodb://share_query:gpxuB5n70QH25iCP@127.0.0.1:27018/share_db"
MONGO_YBFACTORDB_URI = "mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27018"
MONGO_PORTF_DBNAME = "portfolio_sim"
MONGO_SHAREDB_DBNAME = "share_db"


def query_portfolio(param):
    portf_db = pymongo.MongoClient(MONGO_YBFACTORDB_URI)[MONGO_PORTF_DBNAME]
    last_portf_date = max(portf_db["portfolio"].distinct("trade_date"))
    portf_qry_result = portf_db["portfolio"].find({"trade_date": last_portf_date,
                                                   'model': param,
                                                   'weight': {'$ne': 0}})
    return pd.DataFrame(portf_qry_result)


def sharedb_connection():
    return pymongo.MongoClient(MONGO_S350_URI)[MONGO_SHAREDB_DBNAME]


def qry_preclose():
    sdb = sharedb_connection()
    last_daybar_date = sdb["day_bar"].find_one({}, sort=[("trade_date", pymongo.DESCENDING)])["trade_date"]

    preclose_qry = {"trade_date": last_daybar_date}
    preclose_result = list(sdb["day_bar"].find(preclose_qry))
    if not preclose_result:
        raise RuntimeError("aquire daybar data failed!")

    return {bar["code"]: bar["close"] for bar in preclose_result}


def future_multi():
    sdb = sharedb_connection()
    future_info = sdb["basic_info"].find_one({"table": "future_info"})["data"]
    return {k: v["multiplier"] for k, v in future_info.items()}


class Strategy:
    def __init__(self, logger, client):
        self.logger = logger
        self.client = client

    def calc_target_pos(self, account_equity, param):
        # total_equity = 3000000
        total_equity = account_equity
        w_df = query_portfolio(param)

        pre_close = qry_preclose()

        w_df["symbol"] = w_df["code"].apply(lambda x: re.sub("[^a-zA-Z]", "", x))
        w_df["preclose"] = w_df["code"].apply(lambda x: pre_close[x])
        f_multi = future_multi()
        w_df["multi"] = w_df["symbol"].apply(lambda x: f_multi[x])
        w_df["lots"] = round(total_equity * w_df["weight"] / w_df["preclose"] / w_df["multi"])
        w_df.index = w_df.pop("code")
        result = w_df["lots"].to_dict()
        print(result)
        return result
