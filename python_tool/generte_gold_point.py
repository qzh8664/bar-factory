import numpy as np
import pandas as pd
import pymongo
from python_tool.common.bar_data import bar_data
from python_tool.common.mysql_client import *


if __name__ == '__main__':
    mongo_client = pymongo.MongoClient('mongodb://admin:GHfC6@172.10.19.26:27018')
    mysql_client = mysql_client({
        'host': "172.10.19.26",
        'port': 3307,
        'user': "root",
        'password': "92rU4QGqMus6eEoZ",
        'database': "ctp"})
    bar = bar_data(mongo_client)