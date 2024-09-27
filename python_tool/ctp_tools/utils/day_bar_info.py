import pymongo
import pandas as pd
from ..utils.namespace import route
import random
import datetime
from dateutil.relativedelta import relativedelta
import re


class day_bar:
    # 合约
    code = ""
    # 时间
    time = 0
    # 高
    low = 0
    # 低
    high = 0
    # 开始价格
    open = 0
    # 结束价格
    close = 0
    # 成交数量
    volume = 0
    # 仓位变化
    open_interest = 0
    price_length = 0
    wave_time = 0
    price_difference = 0


class day_bar_info:
    def __init__(self):
        self.day_bar_cache = dict()

    def switch_day(self):
        self.day_bar_cache.clear()

    def save_bar(self, date):
        bar = day_bar()
        # 合约
        bar.code = date["code"]
        # 时间
        if 'time' in date:
            bar.time = date["time"]
        else:
            bar.time = int((datetime.datetime.now() +
                            datetime.timedelta(minutes=-1)).strftime("%H%M"))
        # 高
        bar.low = date["low"]
        # 低
        bar.high = date["high"]
        # 开始价格
        bar.open = date["open"]
        # 结束价格
        bar.close = date["close"]
        # 成交数量
        bar.volume = date["open_interest"]
        # 仓位变化
        bar.open_interest = date["volume"]
        bar.price_length = date["price_length"]
        # 成交数量
        bar.wave_time = date["wave_time"]
        # 仓位变化
        bar.price_difference = date["price_difference"]
        if bar.code not in self.day_bar_cache:
            self.day_bar_cache[bar.code] = list()
        self.day_bar_cache[bar.code].append(bar)

    # 获取最近同方向的斜率，到最近最高或者最低点的斜率
    def get_recently_max_slope(self, code, pos, basic_price):
        code_bar_info = self.day_bar_cache[code]
        arr_len = len(code_bar_info);
        if arr_len < pos:
            pos = arr_len
        bar = code_bar_info[arr_len - 1]
        low, low_pos, high, high_pos = self.get_low_high_after_pos(code, pos, basic_price)
        # print(low, low_pos,code_bar_info[low_pos-1].time, high, high_pos,code_bar_info[high_pos-1].time, arr_len)
        if high_pos == low_pos or low_pos >= arr_len - 1 or high_pos >= arr_len - 1:
            return 0, 0, 0, 0, 0
        # if high_pos == arr_len - 1:
        #     return arr_len - 1 - low_pos, \
        #            ((bar.open + bar.close) / 2 - low) / (
        #                    arr_len - 1 - low_pos), \
        #            arr_len - 1 - high_pos, \
        #            0, \
        #            (high - low) / (high_pos - low_pos)
        # elif low_pos == arr_len - 1:
        #     return arr_len - 1 - low_pos, \
        #            0, \
        #            arr_len - 1 - high_pos, \
        #            ((bar.open + bar.close) / 2 - high) / (
        #                    arr_len - 1 - high_pos), \
        #            (high - low) / (high_pos - low_pos)
        if low_pos > high_pos:
            return arr_len - 1 - low_pos, \
                   ((bar.open + bar.close) / 2 - low) / (
                           arr_len - 1 - low_pos), \
                   arr_len - 1 - high_pos, \
                   ((bar.open + bar.close) / 2 - high) / (
                           arr_len - 1 - high_pos), \
                   (high - low) / (high_pos - low_pos)
        else:
            return arr_len - 1 - high_pos, \
                   ((bar.open + bar.close) / 2 - high) / (
                           arr_len - 1 - high_pos), \
                   arr_len - 1 - low_pos, \
                   ((bar.open + bar.close) / 2 - low) / (
                           arr_len - 1 - low_pos), \
                   (high - low) / (high_pos - low_pos)

    # 获取前N个BAR的斜率
    def get_n_bar_slope(self, code, n):
        day_bar_code = self.day_bar_cache[code]
        if len(day_bar_code) < n:
            n = len(day_bar_code)
        bar_begin = day_bar_code[len(day_bar_code) - n]
        bar_end = day_bar_code[len(day_bar_code) - 1]
        return ((bar_end.open + bar_end.close) / 2 - (bar_begin.open + bar_begin.close) / 2) / n

    # 获取前N个BAR的加权平均价格
    def get_n_bar_avg_weights_price(self, code, n):
        day_bar_code = self.day_bar_cache[code]
        if len(day_bar_code) < n:
            n = len(day_bar_code)
        all_value = 0.0
        all_volume = 0.0
        for length in range(n):
            bar = day_bar_code[length]
            all_value += ((bar.high + bar.low) / 2) * bar.volume
            all_volume += bar.volume
        return all_value / all_volume

    # 获取前N个BAR的平均价格
    def get_n_bar_avg_price(self, code, n):
        day_bar_code = self.day_bar_cache[code]
        if len(day_bar_code) < n:
            n = len(day_bar_code)
        all_price = 0.0
        for length in range(n):
            bar = day_bar_code[length]
            all_price += ((bar.high + bar.low) / 2)
        return all_price / n

    # 获取前N个BAR的最小和最大价格
    def get_n_bar_max(self, code, n):
        day_bar_code = self.day_bar_cache[code]
        if len(day_bar_code) < n:
            n = len(day_bar_code)
        max_price = 0.0
        max_min = 1000000
        for length in range(n):
            bar = day_bar_code[length]
            if bar.high > max_price:
                max_price = bar.high
            if bar.low < max_min:
                max_min = bar.low
        return max_min, max_price

    # 获取上一个价格的位置
    def get_price_pos(self, code, price):
        arr_len = len(self.day_bar_cache[code])
        code_bar = self.day_bar_cache[code]
        for length in range(arr_len):
            bar = code_bar[arr_len - 1 - length]
            if (bar.open > price > bar.close) or (bar.open < price < bar.close):
                return length
        return -1

    # 获取开仓价格后最低最高的价格
    def get_low_high_after_pos(self, code, pos, basic_price):
        high = 0
        high_pos = 0
        low = 1000000
        low_pos = 0
        arr_len = len(self.day_bar_cache[code])
        if pos > arr_len:
            pos = arr_len
        code_bar = self.day_bar_cache[code]
        if arr_len == 0:
            return 0, 0, 0, 0
        for length in range(arr_len - 1, arr_len - pos, -1):
            bar = code_bar[length]
            if bar.close > high:
                high = bar.close
                high_pos = length
            if bar.close < low:
                low = bar.close
                low_pos = length
            if high_pos != 0 and low_pos != 0 and high - low > basic_price * 1.2:
                return low, low_pos, high, high_pos
        return low, low_pos, high, high_pos

    # 获取价格的上下穿次数
    def get_price_time(self, code, price, pos):
        times = 0
        arr_len = len(self.day_bar_cache[code])
        if pos > arr_len:
            pos = arr_len
        code_bar = self.day_bar_cache[code]
        for length in range(arr_len - pos, arr_len):
            bar = code_bar[length]
            if bar.open >= price >= bar.close or bar.open <= price <= bar.close:
                times += 1
        return times

    # 获取获取前置盘整长度,在一个价格区间的震荡时间
    def get_pre_wave_length(self, code, basic_price):
        high = 0
        open = 0
        close = 0
        rise_times = 0
        decline_times = 0
        low = 1000000
        if code not in self.day_bar_cache:
            return 0, 0, 0
        code_bar = self.day_bar_cache[code]
        arr_len = len(code_bar)
        close = code_bar[arr_len - 1].close
        for length in range(arr_len - 1, 0, -1):
            bar = code_bar[length]
            if bar.close > high:
                high = bar.close
            if bar.close < low:
                low = bar.close
            if bar.close > bar.open:
                rise_times += 1
            elif bar.open > bar.close:
                decline_times += 1
            if high - low > basic_price:
                return arr_len - length, rise_times - decline_times, close - bar.open
        return 0, 0, 0

    # 获取前一个趋势
    def get_last_trend_befor_wave(self, code, pos):
        code_bar = self.day_bar_cache[code]
        arr_len = len(code_bar)
        if pos > arr_len:
            return
        for length in range(pos - 1, 0, -1):
            bar = code_bar[length]

    def get_pre_bar_info(self, code, pos):
        code_bar = self.day_bar_cache[code]
        arr_len = len(code_bar)
        if arr_len - 1 - pos < 0:
            return
        return self.day_bar_cache[code][arr_len - 1 - pos]
