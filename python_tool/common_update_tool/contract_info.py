from dataclasses import dataclass, field, fields
from datetime import date, datetime
from datetime import timedelta

import pandas as pd
import pymongo as py
# import os
# import sys
from time import perf_counter

# sys.path.append(os.path.abspath("."))


from .objs import ContractBasicInfo
from common.trade_date import trade_date_tool
from .tq_data_feeder import TqDatafeeder


def get_third_friday(year, months):
    # 获取指定月份的第一天
    first_day_of_month = date(int(year), int(months), 1)

    # 计算第一个周五的日期
    first_friday = first_day_of_month + timedelta(days=(4 - first_day_of_month.weekday()))
    if first_friday.weekday() != 4:
        first_friday += timedelta(days=7)

    # 计算第三个周五的日期
    third_friday = first_friday + timedelta(days=14)

    return third_friday


def get_delivery_date(year, months):
    third_friday = get_third_friday(year, months)


class ContractInfo:
    def __init__(self, log_parm, mongodb_client: py.MongoClient):
        self.logger = log_parm
        self.mongo_client = mongodb_client
        self.date_tool = trade_date_tool()
        self.date_tool.init(mongodb_client)

    def get_delivery_date(self, year, months):
        third_friday = get_third_friday(year, months)
        if self.date_tool.str_is_holiday(third_friday.strftime("%Y-%m-%d")):
            return self.date_tool.get_next_trade_date(third_friday.strftime("%Y-%m-%d"))
        return third_friday.strftime("%Y-%m-%d")

    def load_code_detail(self):
        collection = self.mongo_client.get_database('share_db').get_collection('day_bar')
        sort_list = dict([("trade_date", py.DESCENDING)])
        result = collection.aggregate([
            {"$sort": sort_list},
            {"$group": {"_id": "$code",
                        "last_trade_date": {"$last": "$trade_date"}}},
            {"$project": {"code": "$_id", "last_trade_date": 1}},
        ])
        return {row['code']: row['last_trade_date'] for row in list(result)}

    def load_tq_data(self):
        data_feeder = TqDatafeeder(self.logger)
        detail = data_feeder.query_symbol_detail()
        data_feeder.close_api()
        return detail

    def ger_contract_info(self):
        contract_list: list[ContractBasicInfo] = []
        df_tq = self.load_tq_data()
        code_start_map = self.load_code_detail()
        for row in df_tq.to_dict("records"):
            code = row["code"]
            if code not in code_start_map:
                continue
            start_trade_date = code_start_map[code]
            contract = ContractBasicInfo(
                instrument_id=row["code"],
                ins_class=row["ins_class"],
                product_id=row["product_id"],
                exchange_id=row["exchange_id"],
                price_tick=row["price_tick"],
                volume_multiple=row["volume_multiple"],
                open_date=datetime.strptime(start_trade_date, "%Y-%m-%d"),
                expire_date=datetime.fromtimestamp(row["expire_datetime"]),
                deliv_date=datetime.strptime(self.get_delivery_date(row["delivery_year"],
                                                                    row["delivery_month"]),
                                             "%Y-%m-%d"),
                night_trading_time=row['trading_time_night'],
                day_trading_time=row['trading_time_day'],
                instrument_name=row["instrument_name"],
            )
            print(contract)
            contract_list.append(contract)
        return contract_list


if __name__ == "__main__":
    log = LogTool("contract_info")
    mongo_client = py.MongoClient('mongodb://xyd_quant:9hYiAs21@101.132.26.122:27017/?authMechanism=DEFAULT')
    aa = ContractInfo(log(), mongo_client)
    aa.ger_contract_info()
