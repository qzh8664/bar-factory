import pymongo
import datetime

from .signal_hub import Signal
from ..common import *


class TargetAccountPos:
    last_up_time = None
    base_time = None
    request_map = set()

    def __init__(self, logger):
        self.mongo_client = None
        self.logger = logger
        self.base_time = BASE_TIME
        self.init()

    def get_last_up_time(self):
        mongo_client = pymongo.MongoClient(TARGET_MONGO_URL)
        collection = mongo_client.get_database(TARGET_DATABASE).get_collection(MQ_MSG_COLLECTION)
        now = datetime.datetime.now()
        if now.hour >= 20:
            conf_time = now.strftime("%Y-%m-%d") + " 20:00:00"
        else:
            conf_time = (now + datetime.timedelta(days=-1)).strftime("%Y-%m-%d") + " 20:00:00"
        results = collection.distinct("requestId",
                                      {'operationTime': {'$gt': conf_time}})
        for result in results:
            self.request_map.add(result)

    def init(self):
        self.mongo_client = pymongo.MongoClient(SOURCE_MONGO_URL)
        self.get_last_up_time()

    def query_new_signal(self):
        query_result = []
        now = datetime.datetime.now()
        if now.hour >= 20:
            conf_time = now.strftime("%Y-%m-%d") + " 20:00:00"
        else:
            conf_time = (now + datetime.timedelta(days=-1)).strftime("%Y-%m-%d") + " 20:00:00"
        collection = self.mongo_client.get_database(SOURCE_DATABASE).get_collection(MQ_MSG_COLLECTION)
        results = collection.find({'operationTime': {'$gt': conf_time}}, {'_id': 0})
        for result in results:
            signal = Signal(
                requestId=result.get("requestId", None),
                strategyName=result.get("strategyName", None),
                exchange=result.get("exchange", None),
                symbolName=result.get("symbolName", None),
                trade=result.get("trade", None),
                direction=result.get("direction", None),
                handCount=result.get("handCount", None),
                type=result.get("type", None),
                openPrice=result.get("openPrice", None),
                stopPrice=result.get("stopPrice", None),
                takeProfitPrice=result.get("takeProfitPrice", None),
                ykAmount=result.get("kkAmount", None),
                ykPoints=result.get("ykPoints", None),
                remarks=result.get("remarks", None),
                closePrice=result.get("closePrice", None),
                openPositionTime=result.get("openPositionTime", None),
                operationTime=result.get("operationTime", None),
                pos=result.get("pos", None),
                avg_price=result.get("avg_price", None),
            )
            if signal.requestId not in self.request_map:
                query_result.append(signal)
                self.request_map.add(signal.requestId)
            self.last_up_time = result.get("operationTime", None)
            # self.logger.info(f"get strategy_pos {result}")
        return query_result
