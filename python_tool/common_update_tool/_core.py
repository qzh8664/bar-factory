from datetime import datetime
from logging import INFO, Formatter, Logger, StreamHandler, getLogger
from os import makedirs
import sys
from zoneinfo import ZoneInfo

from pymongo import MongoClient

from logger_helper import find_caller, log_make_record

_TZ_CHINA = ZoneInfo("Asia/Shanghai")


def extract_product(vt_symbol):
    product: str = ""
    for c in vt_symbol:
        if c.isdigit():
            break
        product += c
    return product


class DbBase:
    """
    Spreader数据库基类
    """

    def __init__(self, conn_str: str, logger) -> None:
        self.logger = logger
        self.client = MongoClient(conn_str, tz_aware=True, tzinfo=_TZ_CHINA)

    def write_log(self, msg: str, name: str = "spreader") -> None:
        """
        写日志
        """
        fn, lno, func, sinfo = find_caller(stacklevel=2)
        msg = log_make_record(name, fn, lno, func, msg, sinfo)
        # self.logs.append(msg)
        self.logger.info(msg)
