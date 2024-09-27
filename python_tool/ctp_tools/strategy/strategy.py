from ..utils.namespace import route
import random
import datetime
import time


class Strategy:
    def __init__(self, logger, client):
        self.logger = logger
        self.client = client
        self.direct = dict()
        self.Instrument_list = ['c2209', 'ru2209', 'fu2209', 'CF209', 'hc2210', 'MA209', 'ag2212', 'al2208', 'eg2209',
                                'i2209', 'pp2209', 'l2209', 'jd2209', 'c2209', 'j2209', 'TA209', 'FG209', 'au2212',
                                'lh2209', 'SR209']

    def on_init(self):
        self.client.subscribe(self.Instrument_list)

    @route('on_open')
    def on_open(self, date):
        self.logger.info(f'on_open date:{date}')

    @route('on_bar')
    def on_bar(self, date):
        self.logger.info("get 111on_bar:%r", date)
        for key, value in date.items():
            # if value["high"] == value["low"]:
            #     self.logger.info("high = low ,don't send")
            #     continue
            # if key not in self.Instrument_list:
            #     self.logger.info(f"key:{key} not in Instrument_list")
            #     continue
            pos = self.client.get_position_value(key)
            if pos == 0:
                continue
            # if key not in self.direct:
            #     self.direct[key] = 1
            # if pos is None:
            #     pos = int(0)
            # if pos > int(10):
            #     self.direct[key] = -1
            # elif pos < int(-10):
            #     self.direct[key] = 1
            # elif pos == int(0):
            #     self.direct[key] = 1
            volume = - pos
            self.client.insert_match_smart_order(key, volume)
            self.logger.info(f"insert_match_smart_order code:{key} volume:{volume} ")

        # volume = random.randint(-200, 0)

        # time.sleep(5)
        # self.client.insert_match_smart_order(key, -volume)
        # time.sleep(5)
        # self.client.insert_match_smart_order(key, -volume)
        # time.sleep(5)
        # self.client.insert_match_smart_order(key, volume)
        # time.sleep(5)
        # self.client.insert_match_smart_order(key, -volume)

    @route('tick')
    def on_tick(self, date):
        self.logger.info('on_tick')

    def on_switch_day(self):
        self.logger.info('on_switch_day')
