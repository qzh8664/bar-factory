from abc import abstractmethod
from collections import defaultdict
from collections.abc import Callable, Iterable
from copy import copy
from dataclasses import asdict, dataclass
from time import perf_counter
import traceback
from datetime import datetime, timedelta
from typing import Tuple, Any

from pymongo import ASCENDING, ReplaceOne
import pandas as pd

from ._core import _TZ_CHINA, DbBase, extract_product


# from future_basic_data.objs import BarDataBase

@dataclass
class BarDataBase:
    """
    K线类行情数据基类
    """


@dataclass
class ContractInfo:
    """
    期货合约信息
    """

    code: str
    ins_class: str
    instrument_name: str
    price_tick: float
    volume_multiple: float
    exchange_id: str
    product_id: str
    expired: bool
    expire_datetime: int
    expire_rest_days: int
    delivery_year: int
    delivery_month: int
    trading_time_day: list[tuple[str, str]] = None
    trading_time_night: list[tuple[str, str]] = None
    max_limit_order_volume: float = None
    max_market_order_volume: float = None
    upper_limit: float = None
    lower_limit: float = None
    pre_settlement: float = None
    pre_open_interest: float = None
    pre_close: float = None


class ContractInfoDb(DbBase):
    """
    期货合约信息数据库
    """

    def __init__(self, conn_str: str, db_name: str, collection_name: str) -> None:
        super().__init__(conn_str)
        self.db_name = db_name
        self.contract_collection_name = collection_name
        self._contract_collection = self.client[self.db_name][
            self.contract_collection_name
        ]
        self._default_projection = {
            "_id": 0,
            "code": 1,
            "ins_class": 1,
            "instrument_name": 1,
            "price_tick": 1,
            "volume_multiple": 1,
            "exchange_id": 1,
            "product_id": 1,
            "expired": 1,
            "expire_datetime": 1,
            "expire_rest_days": 1,
            "delivery_year": 1,
            "delivery_month": 1,
            "trading_time_day": 1,
            "trading_time_night": 1,
        }
        self.write_log(
            f"Connected to Contract DB {self.db_name}.{self.contract_collection_name}"
        )

    def fetch_contract(self, std_code: str) -> ContractInfo:
        """
        获取指定标准合约的信息
        """
        return self._load_one(std_code)

    # def fetch_contract_list(self, product_id: str, )

    def _load_one(self, std_code: str) -> ContractInfo:
        """
        加载一个合约信息
        """
        filter = {"code": std_code}
        sort = [("expire_datetime", ASCENDING)]

        result = self._contract_collection.find_one(
            filter=filter, sort=sort, projection=self._default_projection
        )

        if result is None:
            self.write_log(f"Contract info for std_code {std_code} not found")
            return None
        info = ContractInfo(**result)
        return info


@dataclass
class ContractBarsSummary:
    """
    期货合约K线信息汇总
    """

    # 合约代码
    code: str
    # 大写的品种代码
    product_upper: str
    # 交易所
    exchange: str
    # K线开始时间
    first_time: datetime
    # K线结束时间
    last_time: datetime
    # 支持的K线周期
    windows: list

    @property
    def product(self) -> str:
        return self.code[: len(self.product_upper)]


class BarsDBBase(DbBase):
    """
    K线数据库基类
    """

    def fetch_bars_summary(self, std_code: str) -> ContractBarsSummary:
        """
        获取指定标准合约的K线信息汇总
        """
        raise NotImplementedError

    @abstractmethod
    def fetch_bars(
            self,
            symbol: str,
            exchange: str,
            interval: str,
            start: datetime,
            end: datetime,
    ) -> list[BarDataBase]:
        """
        获取K线行情数据
        """
        raise NotImplementedError


class SpreaderSourceDb(BarsDBBase):
    """
    待迁移的Spreader数据源

    Requires the PyMongo package.
    https://api.mongodb.com/python/current
    """

    def __init__(self, conn_str: str, db_name: str, collection_name: str):
        if not conn_str:
            conn_str = "mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018/"
        super().__init__(conn_str)
        if not db_name:
            db_name = "share_db"
        if not collection_name:
            collection_name = "intertemporal_minbar"
        self.db_name = db_name
        self.collection_name = collection_name
        self._source_collection = self.client[self.db_name][self.collection_name]

        self.write_log(f"Connected to Source {self.db_name}.{self.collection_name}")

    def fetch_symbol_tags_map(self, symbol: str) -> dict[str, list]:
        """
        获取指定symbol下的所有Spreader合约的tag列表
        """
        self.write_log(f"Fetching tags map for symbol {symbol}")

        result = self._source_collection.aggregate(
            [
                {"$match": {"symbol": symbol}},
                {"$sort": {"end_time": ASCENDING, "datetime": ASCENDING}},
                {
                    "$group": {
                        "_id": "$code",
                        "code": {"$first": "$code"},
                        "symbol": {"$first": "$symbol"},
                        "exchange": {"$first": "$exchange"},
                        "tags": {"$addToSet": "$tag"},
                    }
                },
                {"$sort": {"code": ASCENDING}},
                {"$project": {"_id": 0}},
            ]
        )
        tags_map: dict = {}
        for i, item in enumerate(result):
            tags_map[item["code"]] = {
                "symbol": item["symbol"],
                "exchange": item["exchange"],
                "tags": item["tags"],
            }
        self.write_log(f"Tags map for symbol {symbol}: len={len(tags_map)}")
        return tags_map

    def fetch_spreader_data(self, code: str, interval: str) -> list:
        """
        获取指定code的所有Spreader数据
        """
        tp1 = perf_counter()
        filter = (
            {"code": code, "interval": {"$exists": True}}
            if interval is None
            else {"code": code, "interval": interval}
        )
        sort_list = dict([("end_time", ASCENDING), ("datetime", ASCENDING)])
        self.write_log(f"Fetching spreader data filter:{filter}, sort:{sort_list}")

        try:
            result = self._source_collection.aggregate(
                [
                    {"$match": filter},
                    {"$sort": sort_list},
                    {
                        "$group": {
                            "_id": {
                                "code": "$code",
                                "datetime": "$datetime",
                                "end_time": "$end_time",
                            },
                            "code": {"$first": "$code"},
                            "symbol": {"$first": "$symbol"},
                            "open_price": {"$first": "$open_price"},
                            "close_price": {"$first": "$close_price"},
                            "high_price": {"$first": "$high_price"},
                            "low_price": {"$first": "$low_price"},
                            "exchange": {"$first": "$exchange"},
                            "datetime": {"$first": "$datetime"},
                            "interval": {"$first": "$interval"},
                            "volume": {"$first": "$volume"},
                            "turnover": {"$first": "$turnover"},
                            "open_interest": {"$first": "$open_interest"},
                            "end_time": {"$first": "$end_time"},
                            "dur_sec": {"$first": "$dur_sec"},
                            "lift_volume": {"$first": "$lift_volume"},
                            "hit_volume": {"$first": "$hit_volume"},
                            "lift_OI_volume": {"$first": "$lift_OI_volume"},
                            "hit_OI_volume": {"$first": "$hit_OI_volume"},
                            "lift_open_OI": {"$first": "$lift_open_OI"},
                            "lift_close_OI": {"$first": "$lift_close_OI"},
                            "hit_open_OI": {"$first": "$hit_open_OI"},
                            "hit_close_OI": {"$first": "$hit_close_OI"},
                            "leg1_open": {"$first": "$leg1_open"},
                            "leg1_high": {"$first": "$leg1_high"},
                            "leg1_low": {"$first": "$leg1_low"},
                            "leg1_close": {"$first": "$leg1_close"},
                            "leg1_volume": {"$first": "$leg1_volume"},
                            "leg1_money": {"$first": "$leg1_money"},
                            "leg1_open_interest": {"$first": "$leg1_open_interest"},
                            "leg1_code": {"$first": "$leg1_code"},
                            "leg1_exchange": {"$first": "$leg1_exchange"},
                            "leg2_open": {"$first": "$leg2_open"},
                            "leg2_high": {"$first": "$leg2_high"},
                            "leg2_low": {"$first": "$leg2_low"},
                            "leg2_close": {"$first": "$leg2_close"},
                            "leg2_volume": {"$first": "$leg2_volume"},
                            "leg2_money": {"$first": "$leg2_money"},
                            "leg2_open_interest": {"$first": "$leg2_open_interest"},
                            "leg2_code": {"$first": "$leg2_code"},
                            "leg2_exchange": {"$first": "$leg2_exchange"},
                            "tag": {"$addToSet": "$tag"},
                        }
                    },
                    {"$sort": sort_list},
                    {"$project": {"_id": 0}},
                ],
                allowDiskUse=True,
            )
            data = list(result)
            tp2 = perf_counter()
            took = tp2 - tp1

            self.write_log(
                f"Spreader data for code {code}: len={len(data)}, took={took:.2f}秒"
            )
            return data
        except Exception as ex:
            self.write_log(f"fetch_spreader_data exception {ex}")
            self.write_log(f"Traceback: {traceback.format_exc()}")
            pass
        return []


class SpreaderSourceTickDb(BarsDBBase):
    """
    待迁移的由Tick生成的Spreader数据源

    Requires the PyMongo package.
    https://api.mongodb.com/python/current
    """

    def __init__(self, conn_str: str, db_name: str, collection_name: str) -> None:
        super().__init__(conn_str)
        self.db_name = db_name
        self.collection_name = collection_name
        self._source_collection = self.client[self.db_name][self.collection_name]

        self.write_log(
            f"Connected to Source Tick {self.db_name}.{self.collection_name}"
        )

    def fetch_symbol_tags_map(self, symbol: str) -> dict[str, list]:
        """
        获取指定symbol下的所有Spreader合约的tag列表
        """
        self.write_log(f"Fetching tags map for symbol {symbol}")

        result = self._source_collection.aggregate(
            [
                {"$match": {"symbol": symbol}},
                {"$sort": {"end_time": ASCENDING, "datetime": ASCENDING}},
                {
                    "$group": {
                        "_id": "$code",
                        "code": {"$first": "$code"},
                        "symbol": {"$first": "$symbol"},
                        "exchange": {"$first": "$exchange"},
                        "tags": {"$addToSet": "$tag"},
                    }
                },
                {"$sort": {"code": ASCENDING}},
                {"$project": {"_id": 0}},
            ]
        )
        tags_map: dict = {}
        for i, item in enumerate(result):
            tags_map[item["code"]] = {
                "symbol": item["symbol"],
                "exchange": item["exchange"],
                "tags": item["tags"],
            }
        self.write_log(f"Tags map for symbol {symbol}: len={len(tags_map)}")
        return tags_map

    def fetch_spreader_data(self, code: str, interval: str = None) -> list:
        """
        获取指定code的所有Spreader数据
        """
        tp1 = perf_counter()
        filter = (
            {"code": code, "interval": {"$exists": True}}
            if interval is None
            else {"code": code, "interval": interval}
        )
        sort_list = dict([("end_time", ASCENDING), ("datetime", ASCENDING)])
        self.write_log(f"Fetching spreader data filter:{filter}, sort:{sort_list}")

        try:
            result = self._source_collection.aggregate(
                [
                    {"$match": filter},
                    {"$sort": sort_list},
                    {
                        "$group": {
                            "_id": {
                                "code": "$code",
                                "interval": "$interval",
                                "datetime": "$datetime",
                                "end_time": "$end_time",
                            },
                            "code": {"$first": "$code"},
                            "symbol": {"$first": "$symbol"},
                            "open_price": {"$first": "$open_price"},
                            "close_price": {"$first": "$close_price"},
                            "high_price": {"$first": "$high_price"},
                            "low_price": {"$first": "$low_price"},
                            "exchange": {"$first": "$exchange"},
                            "datetime": {"$first": "$datetime"},
                            "interval": {"$first": "$interval"},
                            "volume": {"$first": "$volume"},
                            "turnover": {"$first": "$turnover"},
                            "open_interest": {"$first": "$open_interest"},
                            "end_time": {"$first": "$end_time"},
                            "dur_sec": {"$first": "$dur_sec"},
                            "lift_volume": {"$first": "$lift_volume"},
                            "hit_volume": {"$first": "$hit_volume"},
                            "lift_OI_volume": {"$first": "$lift_OI_volume"},
                            "hit_OI_volume": {"$first": "$hit_OI_volume"},
                            "lift_open_OI": {"$first": "$lift_open_OI"},
                            "lift_close_OI": {"$first": "$lift_close_OI"},
                            "hit_open_OI": {"$first": "$hit_open_OI"},
                            "hit_close_OI": {"$first": "$hit_close_OI"},
                            "leg1_open": {"$first": "$leg1_open"},
                            "leg1_high": {"$first": "$leg1_high"},
                            "leg1_low": {"$first": "$leg1_low"},
                            "leg1_close": {"$first": "$leg1_close"},
                            "leg1_volume": {"$first": "$leg1_volume"},
                            "leg1_money": {"$first": "$leg1_money"},
                            "leg1_open_interest": {"$first": "$leg1_open_interest"},
                            "leg1_code": {"$first": "$leg1_code"},
                            "leg1_exchange": {"$first": "$leg1_exchange"},
                            "leg1_last_price": {"$first": "$leg1_last_price"},
                            "leg1_ask_price": {"$first": "$leg1_ask_price"},
                            "leg1_ask_volume": {"$first": "$leg1_ask_volume"},
                            "leg1_bid_price": {"$first": "$leg1_bid_price"},
                            "leg1_bid_volume": {"$first": "$leg1_bid_volume"},
                            "leg2_open": {"$first": "$leg2_open"},
                            "leg2_high": {"$first": "$leg2_high"},
                            "leg2_low": {"$first": "$leg2_low"},
                            "leg2_close": {"$first": "$leg2_close"},
                            "leg2_volume": {"$first": "$leg2_volume"},
                            "leg2_money": {"$first": "$leg2_money"},
                            "leg2_open_interest": {"$first": "$leg2_open_interest"},
                            "leg2_code": {"$first": "$leg2_code"},
                            "leg2_exchange": {"$first": "$leg2_exchange"},
                            "leg2_last_price": {"$first": "$leg2_last_price"},
                            "leg2_ask_price": {"$first": "$leg2_ask_price"},
                            "leg2_ask_volume": {"$first": "$leg2_ask_volume"},
                            "leg2_bid_price": {"$first": "$leg2_bid_price"},
                            "leg2_bid_volume": {"$first": "$leg2_bid_volume"},
                            "tag": {"$addToSet": "$tag"},
                        }
                    },
                    {"$sort": sort_list},
                    {"$project": {"_id": 0}},
                ],
                allowDiskUse=True,
            )
            data = []
            for i, item in enumerate(result):
                item["datetime"] = item["datetime"].replace(tzinfo=_TZ_CHINA)
                end_time = item["end_time"]
                if end_time is not None:
                    item["end_time"] = end_time.replace(tzinfo=_TZ_CHINA)
                data.append(item)
            tp2 = perf_counter()
            took = tp2 - tp1

            self.write_log(
                f"Spreader data for code {code}: len={len(data)}, took={took:.2f}秒"
            )
            return data
        except Exception as ex:
            self.write_log(f"fetch_spreader_data exception {ex}")
            self.write_log(f"Traceback: {traceback.format_exc()}")
            pass
        return []


@dataclass
class ContractLifecycle:
    """
    合约生命周期数据结构定义
    """

    # 合约标识
    code: str
    # 合约代码
    symbol: str
    # 交易所
    exchange: str
    # 合约开始生效的日期
    start: datetime
    # 合约激活时间
    active_time: datetime
    # 成为主力合约的日期
    main_time: datetime
    # 从主力变为非主力合约的日期
    change_time: datetime
    # 最晚可开仓点
    last_trade_time: datetime
    # 强制平仓点
    approaching_delivery_time: datetime
    # 合约交割日期
    end: datetime


@dataclass
class ContractLifecycleX:
    """
    合约生命周期数据结构定义
    """

    # 合约标识
    code: str
    # 合约代码
    symbol: str
    # 交易所
    exchange: str
    # 合约开始生效的日期
    start: datetime
    # 合约激活时间
    active_time: datetime
    # 成为主力合约的日期
    main_time: datetime
    # 从主力变为非主力合约的日期
    change_time: datetime
    # 最晚可开仓点
    last_trade_time: datetime
    # 强制平仓点
    approaching_delivery_time: datetime
    # 合约交割日期
    end: datetime
    # 合约标识
    contract_tags: list


class IntertemporalPeriodDb(DbBase):
    """
    跨期合约生命周期数据库
    """

    def __init__(self, conn_str: str, db_name: str, collection_name: str, logger) -> None:
        super().__init__(conn_str, logger)

        self.db_name = db_name
        self.collection_name = collection_name
        self._source_collection = self.client[self.db_name][self.collection_name]

        self.write_log(f"Connected to Source {self.db_name}.{self.collection_name}")

    def fetch_contract_lifecycle(self, std_code: str) -> dict:
        """
        获取指定标准合约的生命周期信息
        """
        filter = {"code": std_code}
        sort = list({"main_time": 1, "code": 1}.items())
        projection = {"_id": 0}

        result = self._source_collection.find(
            filter=filter, sort=sort, projection=projection
        )
        data = list(result)
        if not data:
            self.write_log(f"Contract lifecycle for std_code {std_code} not found")
            return {}

        return data[-1]

    def fetch_all(self) -> list[dict]:
        """
        获取所有合约生命周期信息
        """
        filter = {}
        sort = list({"main_time": 1, "code": 1}.items())
        projection = {"_id": 0}

        result = self._source_collection.find(
            filter=filter, sort=sort, projection=projection
        )
        data = list(result)
        if not data:
            self.write_log(f"Contract lifecycle not found")
            return []

        return data


class ContractLifecycleDb(DbBase):
    """
    合约生命周期数据库
    """

    def __init__(self, conn_str: str, db_name: str, collection_name: str, logger) -> None:
        super().__init__(conn_str, logger)
        self.db_name = db_name
        self.lifecycle_collection_name = collection_name
        self.lifecycle_collection = self.client[self.db_name][
            self.lifecycle_collection_name
        ]
        self.write_log(
            f"Connected to Contract lifecycle {self.db_name}.{self.lifecycle_collection_name}"
        )
        self._build_index()

    def close_db(self):
        self.client.close()

    def _build_index(self) -> None:
        """
        创建索引
        """
        self.lifecycle_collection.create_index(
            [("code", ASCENDING), ("exchange", ASCENDING)], background=True
        )

    def update_lifecycle(self, lifecycle_list: Iterable[ContractLifecycle]) -> None:
        """
        更新合约生命周期信息
        """

        tp1 = perf_counter()
        write_requests: list[ReplaceOne] = []
        try:
            for i, lifecycle in enumerate(lifecycle_list):
                write_requests.append(
                    ReplaceOne(
                        filter={"code": lifecycle.code},
                        replacement=asdict(lifecycle),
                        upsert=True,
                    )
                )

                # std_code: str = "--".join(lifecycle.code.split("_"))
                # std_obj = copy(lifecycle)
                # std_obj.code = std_code
                # write_requests.append(
                #     ReplaceOne(
                #         filter={"code": std_obj.code}, replacement=asdict(std_obj), upsert=True
                #     )
                # )

            self.lifecycle_collection.bulk_write(write_requests, ordered=False)
        except Exception as ex:
            self.write_log(f"update_contract_lifecycle exception {ex}")
            self.write_log(f"Traceback: {traceback.format_exc()}")
            pass

        tp2 = perf_counter()
        took = tp2 - tp1
        self.write_log(
            f"Updated contract lifecycle: len={len(lifecycle_list)}, took={took:.2f}秒"
        )


class SpreaderTargetDb(DbBase):
    """
    迁移的目标数据库
    """

    def __init__(
            self, conn_str: str, db_name: str, collection_name: str = None
    ) -> None:
        super().__init__(conn_str)
        self.db_name = db_name
        self.collection_name = collection_name
        self.lifecycle_collection_name = "contract_lifecycle"
        if collection_name is not None:
            self._target_collection = self.client[self.db_name][self.collection_name]
            self.write_log(f"Connected to Target {self.db_name}.{self.collection_name}")
            self._build_index()

    def _build_index(self) -> None:
        """
        创建索引
        """
        tp1 = perf_counter()
        self.write_log(f"Building index for {self.db_name}.{self.collection_name}")

        # 唯一索引约束
        self._target_collection.create_index(
            [
                ("code", ASCENDING),
                ("exchange", ASCENDING),
                ("interval", ASCENDING),
                ("datetime", ASCENDING),
                ("end_time", ASCENDING),
            ],
            unique=True,
        )

        # 普通索引
        self._target_collection.create_index(
            [("code", ASCENDING), ("exchange", ASCENDING), ("datetime", ASCENDING)]
        )
        # self._target_collection.create_index(
        #     [
        #         ("code", ASCENDING),
        #         ("exchange", ASCENDING),
        #         ("datetime", ASCENDING),
        #         ("tag", ASCENDING),
        #     ]
        # )
        self._target_collection.create_index(
            [
                ("exchange", ASCENDING),
                ("datetime", ASCENDING),
                ("tag", ASCENDING),
            ]
        )

        tp2 = perf_counter()
        took = tp2 - tp1
        self.write_log(
            f"Index built for {self.db_name}.{self.collection_name}, took={took:.2f}秒"
        )

    def insert_spreader_data(self, data: list) -> None:
        """
        插入数据
        """
        if self.collection_name is None:
            self.write_log(f"collection_name is None, skip insert_spreader_data")
            return

        try:
            tp1 = perf_counter()
            self.write_log(f"Inserting data: len={len(data)}")
            # self._target_collection.insert_many(data)

            # 创建批量写入请求
            write_requests: list[ReplaceOne] = []
            for idx, item in enumerate(data):
                filter = {
                    "code": item["code"],
                    "exchange": item["exchange"],
                    "interval": item["interval"],
                    "datetime": item["datetime"],
                    "end_time": item["end_time"],
                }
                write_requests.append(
                    ReplaceOne(filter=filter, replacement=item, upsert=True)
                )
            self._target_collection.bulk_write(write_requests, ordered=False)
            tp2 = perf_counter()
            took = tp2 - tp1
            self.write_log(f"Inserted data: len={len(data)}, took={took:.2f}秒")
        except Exception as ex:
            self.write_log(f"insert_spreader_data exception {ex}")
            self.write_log(f"Traceback: {traceback.format_exc()}")
            pass
        return

    def update_contract_lifecycle(self, lifecycle_list: list[dict]) -> None:
        """
        更新合约生命周期信息
        """
        lifecycle_collection = self.client[self.db_name][self.lifecycle_collection_name]
        lifecycle_collection.create_index(
            [("code", ASCENDING), ("exchange", ASCENDING)], background=True
        )
        tp1 = perf_counter()
        self.write_log(f"Updating contract lifecycle: len={len(lifecycle_list)}")
        write_requests: list[ReplaceOne] = []
        for i, item in enumerate(lifecycle_list):
            try:
                lifecycle: ContractLifecycle = self._convert_lifecycle_fileds(item)

                write_requests.append(
                    ReplaceOne(
                        filter={"code": lifecycle.code}, replacement=asdict(lifecycle)
                    )
                )

                std_code: str = "--".join(lifecycle.code.split("_"))
                std_obj = copy(lifecycle)
                std_obj.code = std_code
                write_requests.append(
                    ReplaceOne(
                        filter={"code": std_obj.code},
                        replacement=asdict(std_obj),
                        upsert=True,
                    )
                )
            except Exception as ex:
                self.write_log(f"update_contract_lifecycle exception {ex}")
                self.write_log(f"Traceback: {traceback.format_exc()}")
                pass
        lifecycle_collection.bulk_write(write_requests, ordered=False)
        tp2 = perf_counter()
        took = tp2 - tp1
        self.write_log(
            f"Updated contract lifecycle: len={len(lifecycle_list)}, took={took:.2f}秒"
        )

    def _convert_lifecycle_fileds(self, item: dict) -> ContractLifecycle:
        """
        将字典表示的合约生命周期转换为ContractLifecycle对象
        """
        symbol = item.get("symbol", None)
        if symbol is None:
            code = item["code"]
            symbol_arr = code.split("_")
            product_arr = [extract_product(orig_symbol) for orig_symbol in symbol_arr]
            if (len(set(product_arr))) == 1:
                symbol = f"spd_{product_arr[0]}"
            else:
                symbol = f"spc_{'_'.join(product_arr)}"
        obj = ContractLifecycle(
            code=item["code"],
            symbol=symbol,
            exchange=item["exchange"],
            start=datetime.strptime(item["start"], "%Y-%m-%d").replace(
                tzinfo=_TZ_CHINA
            ),
            active_time=datetime.strptime(item["active_time"], "%Y-%m-%d").replace(
                tzinfo=_TZ_CHINA
            ),
            main_time=datetime.strptime(item["main_time"], "%Y-%m-%d").replace(
                tzinfo=_TZ_CHINA
            ),
            change_time=datetime.strptime(item["change_time"], "%Y-%m-%d").replace(
                tzinfo=_TZ_CHINA
            ),
            last_trade_time=datetime.strptime(
                item["last_trade_time"], "%Y-%m-%d"
            ).replace(tzinfo=_TZ_CHINA),
            approaching_delivery_time=datetime.strptime(
                item["approaching_delivery_time"], "%Y-%m-%d"
            ).replace(tzinfo=_TZ_CHINA),
            end=datetime.strptime(item["end"], "%Y-%m-%d").replace(tzinfo=_TZ_CHINA),
        )
        return obj


class SpreaderDataMigrator:
    """
    Spreader数据迁移器
    """

    def __init__(self, source: SpreaderSourceDb, target: SpreaderTargetDb) -> None:
        self.source = source
        self.target = target

    def migrate_spreader_data(
            self,
            code: str,
            interval: str = None,
            cleansing: Callable[[int, any], any] = None,
    ) -> None:
        """
        迁移指定code的Spreader数据
        cleansing: 数据清洗函数, 传入数据项的序数和数据项, 返回清洗后的数据项
        """
        data: list = self.source.fetch_spreader_data(code, interval)
        if cleansing is not None:
            data = [cleansing(i, item) for i, item in enumerate(data)]
        self.target.insert_spreader_data(data)


@dataclass
class DominateInfo:
    """
    换月表数据结构定义
    """

    # 具体合约的标识
    std_code: str
    # 成为主力合约的日期
    become_main_time: str
    # 从主力变为非主力合约的日期
    exit_main_time: str


class DominateDb(DbBase):
    """
    主力合约换月表数据库
    """

    def __init__(self, conn_str: str, db_name: str, collection_name: str) -> None:
        super().__init__(conn_str)
        self.db_name = db_name
        self.dominate_collection_name = collection_name
        self._dominate_collection = self.client[self.db_name][
            self.dominate_collection_name
        ]
        self.write_log(
            f"Connected to Dominate DB {self.db_name}.{self.dominate_collection_name}"
        )

    def fetch_product_dominate(self, product: str) -> list[DominateInfo]:
        """
        获取指定品种的主力合约换月表数据
        """
        filter = {"symbol": product.upper()}
        sort = [("start", ASCENDING)]
        result = self._dominate_collection.find(filter=filter, sort=sort)
        data = []
        for i, product_data in enumerate(result):
            product_upper = product_data["symbol"]
            code_list = product_data["data"]
            for n, item in enumerate(code_list):
                dominate = DominateInfo(
                    std_code=item["std_code"],
                    become_main_time=item["start"],
                    exit_main_time=item["end"],
                )
                data.append(dominate)

        return data

    def fetch_all(self) -> dict[str, list[DominateInfo]]:
        """
        获取所有换月表数据
        数据按品种的大写代码进行分组
        """
        filter = {}
        sort = [("symbol", ASCENDING)]
        result = self._dominate_collection.find(filter=filter, sort=sort)
        all_dominate: dict[str, list[DominateInfo]] = defaultdict(list)
        for i, product in enumerate(result):
            product_upper = product["symbol"]
            data = product["data"]
            for n, item in enumerate(data):
                dominate = DominateInfo(
                    std_code=item["std_code"],
                    become_main_time=datetime.strptime(
                        item["start"], "%Y-%m-%d"
                    ).replace(tzinfo=_TZ_CHINA),
                    exit_main_time=(
                        datetime.strptime(item["end"], "%Y-%m-%d").replace(
                            tzinfo=_TZ_CHINA
                        )
                        if item["end"]
                        else None
                    ),
                )
                all_dominate[product_upper].append(dominate)

        return all_dominate


class OutrightDailyQuote(DbBase):
    """
    Spreader_contract_info
    """

    def __init__(self, conn_str: str, db_name: str, collection_name: str, logger) -> None:
        super().__init__(conn_str, logger)
        self.db_name = db_name
        self.collection_name = collection_name
        self.daily_quote_collection = self.client[self.db_name][self.collection_name]
        self.write_log(
            f"Connected to Dominate DB {self.db_name}.{self.daily_quote_collection}"
        )
        self.data_cache = {}
        self.load_data_to_memory()
        self.close_db()

    def load_data_to_memory(self):
        print("begin load_data_to_memory")
        ret = self.daily_quote_collection.find({})
        df = pd.DataFrame(list(ret))
        print("load_data_to_memory load end begin sort")
        df.sort_values(by=['trade_date'], inplace=True)
        print("load_data_to_memory sort end begin groupby")
        group_df = df.groupby(df.code)
        keys = group_df.keys
        print("begin group by  load_data_to_memory")
        for code in list(dict.fromkeys(keys.values)):
            print("code:", code)
            code_bar = group_df.get_group(code).copy()
            self.data_cache[code] = code_bar.to_dict('records')
        print("end load_data_to_memory")

    def close_db(self):
        self.client.close()


class SpreaderInfoDB(DbBase):
    """
    Spreader_contract_info
    """

    def __init__(self, conn_str: str, db_name: str, collection_name: str, logger) -> None:
        super().__init__(conn_str, logger)
        self.db_name = db_name
        self.collection_name = collection_name
        self.spread_info_collection = self.client[self.db_name][self.collection_name]
        self.write_log(
            f"Connected to Dominate DB {self.db_name}.{self.spread_info_collection}"
        )

    def close_db(self):
        self.client.close()

    def fetch_code(self, data_cache):
        """
        获取指定品种的主力合约换月表数据
        """
        filter = {}
        sort = [("start", ASCENDING)]
        result = self.spread_info_collection.find(filter=filter, sort=sort)
        data = []
        lifecycle_dict = {}
        for i, product_data in enumerate(result):
            leg_list = product_data["leg_list"]
            leg_1 = leg_list[0]
            leg_2 = leg_list[1]
            code = product_data["code"]
            symbol = product_data["symbol"]
            exchange = product_data["exchange_id"]
            contract_tags = product_data["contract_tags"]
            leg_1_begin, leg_1_end = self.get_outright_trade_date(data_cache, leg_1)
            leg_2_begin, leg_2_end = self.get_outright_trade_date(data_cache, leg_2)
            if (leg_1_begin is not None) & (leg_2_begin is not None):
                print({"code": code, "begin": [leg_1_begin, leg_2_begin], "end": [leg_1_end, leg_2_end]})
                spread_begin = datetime.strptime(max(leg_1_begin, leg_2_begin), '%Y-%m-%d')
                spread_end = datetime.strptime(min(leg_1_end, leg_2_end), '%Y-%m-%d')
                data.append({"code": code, "begin": spread_begin, "end": spread_end})

                lifecycle = ContractLifecycleX(
                    code=code,
                    symbol=symbol,
                    exchange=exchange,
                    start=spread_begin,
                    active_time=spread_begin,
                    main_time=spread_begin,
                    change_time=spread_end,
                    last_trade_time=spread_end,
                    approaching_delivery_time=spread_end,
                    end=spread_end,
                    contract_tags=contract_tags,
                )
                lifecycle_dict[code] = lifecycle
            else:
                print("no_begin", code, )

        return lifecycle_dict

    def get_outright_trade_date(self, data_cache: dict, code):
        begin_trade = False
        outright_begin = None
        outright_end = None

        # code_filter = {"code": code}
        # day_bar_list = list(
        #     daily_quote_db.daily_quote_collection.find(filter=code_filter, sort=[("trade_date", ASCENDING)]))
        day_bar_list = data_cache.get(code, [])
        if len(day_bar_list) == 0:
            return outright_begin, outright_end

        # 解析datetime字段为datetime对象
        def parse_date(date_str):
            return datetime.strptime(date_str, '%Y-%m-%d')

        # 定义时间间隔阈值
        interval_threshold = timedelta(days=365)  # 一年的时间间隔

        for num in range(len(day_bar_list) - 1):
            current_date = parse_date(day_bar_list[num]["trade_date"])
            next_date = parse_date(day_bar_list[num + 1]["trade_date"])

            # 如果是第一个元素或者时间间隔大于阈值，则添加到结果列表
            if (next_date - current_date) > interval_threshold:
                day_bar_list = day_bar_list[num:]
                break

        max_volume_dict = max(day_bar_list, key=lambda item: item.get('volume', 0))
        max_volume = max_volume_dict['volume']
        peak_trade_date = max_volume_dict['trade_date']

        vol_threshold = max(2000, 0.01 * max_volume)

        for num in range(len(day_bar_list)):
            # if code == "RM505":
            #     print(code, day_bar_list[num]["trade_date"], begin_trade, day_bar_list[num]["volume"])
            if (not begin_trade) & (day_bar_list[num]["volume"] > vol_threshold):
                outright_begin = day_bar_list[num]["trade_date"]
                begin_trade = True

            if begin_trade & (day_bar_list[num]["trade_date"] >= peak_trade_date):
                if (day_bar_list[num]["volume"] < vol_threshold) | (num == len(day_bar_list) - 1):
                    outright_end = day_bar_list[num - 1]["trade_date"]
                    if num == len(day_bar_list) - 1:
                        outright_end_time = datetime.strptime(outright_end, '%Y-%m-%d')
                        outright_end_time += timedelta(days=10)
                        outright_end = outright_end_time.strftime('%Y-%m-%d')
                    break

        return outright_begin, outright_end


class OutrightVolumeBarDb(BarsDBBase):
    """
    Outright 合约Volume Bar数据库
    """

    def __init__(self, conn_str: str, db_name: str, collection_name: str) -> None:
        super().__init__(conn_str)
        self.db_name = db_name
        self.outright_vbar_collection_name = collection_name
        self._outright_vbar_collection = self.client[self.db_name][
            self.outright_vbar_collection_name
        ]
        self.write_log(
            f"Connected to Outright Volume Bar DB {self.db_name}.{self.outright_vbar_collection_name}"
        )
        # self._build_index()

    def _build_index(self) -> None:
        """
        创建索引
        """
        self._outright_vbar_collection.create_index(
            [
                # ("code", ASCENDING),
                ("begin_time", ASCENDING),
            ],
            background=True,
        )

    def fetch_bars_summary(self, std_code: str) -> ContractBarsSummary:
        """
        获取指定标准合约的K线信息汇总
        """
        result = self._outright_vbar_collection.aggregate(
            [
                {"$match": {"code": std_code}},
                {"$sort": {"begin_time": 1}},
                {
                    "$group": {
                        "_id": {"code": "$code"},
                        "code": {"$first": "$code"},
                        "product_upper": {"$first": "$symbol"},
                        "exchange": {"$first": "$exchange"},
                        "first_time": {"$first": "$begin_time"},
                        "last_time": {"$last": "$begin_time"},
                        "windows": {"$addToSet": "$window"},
                    }
                },
                {"$project": {"_id": 0}},
            ]
        )
        data = list(result)
        if not data:
            self.write_log(f"Contract bars summary for std_code {std_code} not found")
            return None

        bars_summary = ContractBarsSummary(**data[-1])
        return bars_summary


SHFE_product_list = [
    "ag",
    "al",
    "ao",
    "au",
    "br",
    "bu",
    "cu",
    "fu",
    "hc",
    "ni",
    "pb",
    "rb",
    "ru",
    "sn",
    "sp",
    "ss",
    "zn",
]  #
DCE_product_list = [
    "a",
    "b",
    "c",
    "cs",
    "eb",
    "eg",
    "i",
    "j",
    "jd",
    "jm",
    "l",
    "lh",
    "m",
    "p",
    "pg",
    "pp",
    "v",
    "y",
]  # "rr",
CZCE_product_list = [
    "AP",
    "CF",
    "CJ",
    "CY",
    "FG",
    "MA",
    "OI",
    "PF",
    "PK",
    "PX",
    "RM",
    "SA",
    "SF",
    "SH",
    "SM",
    "SR",
    "TA",
    "UR",
]  # "RS",
CFFEX_product_list = ["IC", "IF", "IH", "IM", "T", "TF", "TL", "TS"]  #
INE_product_list = ["bc", "ec", "lu", "nr", "sc"]  #
