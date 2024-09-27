import pandas as pd
import numpy as np
from pymongo import MongoClient

from .utils import get_brief_code


class EffectTradeCode:
    def __init__(self):
        self.symbol_dict = dict()
        self.second_symbol_dict = dict()

    def init(self, mongo: MongoClient, effect_date):
        dominate_collection = mongo.get_database('share_db').get_collection('dominate')
        symbol_info_list = dominate_collection.find({})
        for symbol_info in symbol_info_list:
            symbols = symbol_info['data']
            symbol = symbol_info['symbol']
            self.symbol_dict[symbol] = symbols[-1]['std_code']
            start_date = symbols[-1]['start']
            if start_date >= effect_date:
                if len(symbols) >= 2:
                    self.second_symbol_dict[symbol] = symbols[-2]['std_code']

    def get_effect_code_set(self, symbol_list) -> set:
        effect_code_set = set()
        for item in symbol_list:
            if isinstance(item, str):
                symbol = item
                if symbol.upper() in self.symbol_dict:
                    effect_code_set.add(self.symbol_dict[symbol.upper()])
                if symbol.upper() in self.second_symbol_dict:
                    effect_code_set.add(self.second_symbol_dict[symbol.upper()])
            elif isinstance(item, list) or isinstance(item, set):
                temp_list = item
                for symbol in temp_list:
                    if symbol.upper() in self.symbol_dict:
                        effect_code_set.add(self.symbol_dict[symbol.upper()])
                    if symbol.upper() in self.second_symbol_dict:
                        effect_code_set.add(self.second_symbol_dict[symbol.upper()])
        print(effect_code_set)
        return effect_code_set

    def get_domain_code_set(self, symbol_list) -> set:
        effect_code_set = set()
        for item in symbol_list:
            if isinstance(item, str):
                symbol = item
                if symbol.upper() in self.symbol_dict:
                    effect_code_set.add(self.symbol_dict[symbol.upper()])
            elif isinstance(item, list) or isinstance(item, set):
                temp_list = item
                for symbol in temp_list:
                    if symbol.upper() in self.symbol_dict:
                        effect_code_set.add(self.symbol_dict[symbol.upper()])
        return effect_code_set