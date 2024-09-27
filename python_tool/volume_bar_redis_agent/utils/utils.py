import json
import os
import re
from functools import lru_cache

import yaml

fmt = "%Y-%m-%d %H:%M:%S"

product = re.compile('([a-zA-Z]+)')

root = os.path.join(os.path.dirname(__file__), "..")


def get_brief_code(code):
    model = re.compile('[0-9]+')
    pos = model.search(code).span()
    return code[0:pos[0]]


@lru_cache(None)
def read_strategy_info(name=None):
    '''读取期货信息'''
    if name is not None:
        config = read_strategy_info()
        if name in config:
            return config[name]
        else:
            return None
    else:
        here = os.path.dirname(__file__)
        info_path = os.path.join(here, '../strategy_conf.yaml')
        with open(info_path, encoding='utf-8') as f:
            return yaml.load(f, Loader=yaml.FullLoader)


def is_same_sign2(x, y):
    if x > 0 and y > 0:
        return True
    if x < 0 and y < 0:
        return True


def is_same_sign3(x, y, z):
    if x > 0 and y > 0 and z > 0:
        return True
    if x < 0 and y < 0 and z < 0:
        return True


def is_same_sign4(x, y, z, d):
    if x > 0 and y > 0 and z > 0 and d > 0:
        return True
    if x < 0 and y < 0 and z < 0 and d < 0:
        return True
