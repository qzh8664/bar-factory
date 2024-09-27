import json
import re
import traceback
from datetime import datetime, timedelta

import pymongo as py
import requests
from dataclasses import asdict
from pymongo import ReplaceOne

from .contract_info import ContractInfo
from .objs import SpreaderContractInfo, DominateInfo, ContractBasicInfo, SpreaderContractTag
from .spreader_contract_maker import SpreaderContractManager
from .migrate_spreaddata import (
    ContractLifecycle,
    ContractLifecycleDb,
    DominateDb,
    SpreaderInfoDB,
    OutrightDailyQuote,
    DominateInfo,
    OutrightVolumeBarDb,
)


def get_brief_code(code):
    model = re.compile('[0-9]+')
    pos = model.search(code).span()
    return code[0:pos[0]], int(code[pos[0]:])


def get_nex_code(code: str, month: int):
    brief_code, num = get_brief_code(code)
    if month < 0:
        month += 12
    num += month
    if num % 100 > 12:
        num -= 12
        num += 100
    return f'{brief_code}{num:03d}'


class MakeSpreedContract:
    def __init__(self, logger, mong_client: py.MongoClient, mongodb_url: str):
        self.logger = logger
        self.mong_client = mong_client
        self.mongodb_url = mongodb_url
        self.contract_info = ContractInfo(logger, self.mong_client)

    def make_contract_info(self):
        spreader_manager = SpreaderContractManager()
        contract_info = self.contract_info.ger_contract_info()
        spreader_list = spreader_manager.make_spd(contract_info, self.get_dominate())
        try:
            write_requests: list[ReplaceOne] = []
            for _, sp_contract in enumerate(spreader_list):
                write_requests.append(
                    ReplaceOne(
                        filter={
                            "code": sp_contract.code,
                            "symbol": sp_contract.symbol,
                            "exchange_id": sp_contract.exchange_id,
                            "year": sp_contract.year,
                        },
                        replacement=asdict(sp_contract),
                        upsert=True,
                    )
                )
            self.mong_client.get_database('share_db').get_collection('spreader_contract_info').bulk_write(
                write_requests, ordered=False
            )
            return True
        except Exception as ex:
            self.logger.error(f"插入合约交易参数出错 ex:{ex}")
            self.logger.error(f"Traceback: {traceback.format_exc()}")
            return False

    def make_spread_contract_lifecycle(self):
        spreader_contract_info_db = SpreaderInfoDB(
            self.mongodb_url ,
            "share_db",
            "spreader_contract_info",
            self.logger
        )

        outright_daily_code_db = OutrightDailyQuote(
            'mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27019',
            "share_db",
            "day_bar",
            self.logger
        )

        spread_life_list: dict = spreader_contract_info_db.fetch_code(outright_daily_code_db.data_cache)

        # 待写入的目标生命周期数据库, 仅操作生命周期表
        lifecycle_db = ContractLifecycleDb(
            self.mongodb_url,
            "share_db",
            "spreader_contract_lifecycle",
            self.logger
        )
        lifecycle_db.update_lifecycle(spread_life_list.values())
        lifecycle_db.close_db()
        outright_daily_code_db.close_db()
        spreader_contract_info_db.close_db()

    def get_dominate(self):
        r = requests.get("https://files.shinnytech.com/continuous_table.json")
        r = json.loads(r.text)
        result_list = list()
        data = []
        for key, value in r.items():
            last_loop_map = dict()
            last_code = None
            for item in value:
                start_date = datetime.strptime(item[0], '%Y%m%d')
                str_start = start_date.strftime('%Y-%m-%d')
                last_end = (start_date + timedelta(days=-1)).strftime('%Y-%m-%d')
                code = item[1].split('.')[1]
                if last_code is None:
                    last_code = code
                else:
                    last_loop_map[int(last_code[-2:])] = int(code[-2:])
                    last_code = code
                if len(result_list) != 0:
                    data[-1].exit_main_time = last_end
                dominate = DominateInfo(
                    std_code=code,
                    become_main_time=str_start,
                    exit_main_time='',
                )
                data.append(dominate)
            if int(data[-1].std_code[-2:]) in last_loop_map.keys():
                month = last_loop_map[int(data[-1].std_code[-2:])] - int(data[-1].std_code[-2:])
            elif data[-1].std_code[:2] == data[-2].std_code[:2]:
                month = int(data[-1].std_code[-2:]) - int(data[-2].std_code[-2:])
            else:
                month = 0

            if month != 0:
                if data[-1].exit_main_time != '':
                    continue
                data[-1].exit_main_time = (datetime.now() + timedelta(days=10)).strftime('%Y-%m-%d')
                next_code = get_nex_code(data[-1].std_code, month)
                dominate = DominateInfo(
                    std_code=next_code,
                    become_main_time=(datetime.now() + timedelta(days=11)).strftime('%Y-%m-%d'),
                    exit_main_time=(datetime.now() + timedelta(days=15)).strftime('%Y-%m-%d'),
                )
                data.append(dominate)
        return data
