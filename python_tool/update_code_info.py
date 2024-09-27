import requests
import json
import datetime
from common.mysql_client import mysql_client
import pandas as pd
url = 'http://101.132.26.122:8501/aio-database/security_ctp.json'
mysql_client = mysql_client({
    'host': "114.80.156.126",
    'port': 3306,
    'user': "root",
    'password': "s43LK2yteWZopNv9",
    'database': "sim_trade"})

r = requests.get(url)
code_list = json.loads(r.text)
cur_time = int(datetime.datetime.now().strftime("%Y%m%d"))
info_list = list()
for code_detail in code_list:
    code_info = dict()
    code = code_detail['Symbol']
    if code_detail["MaturityDate"] < cur_time:
        continue
    if len(code) >= 8:
        continue
    exchange_id = code_detail['ExchangeName']
    margin_ratio_money = 0.1
    volume_multiple = code_detail['ContractMultiplier']
    price_tick = round(code_detail['PriceFactor'], 3)
    open_ration_by_money = 0.0001
    open_ration_by_volume = 0.0001
    close_ration_by_money = 0.0001
    close_ration_by_volume = 0.0001
    close_today_ration_by_money = 0.0001
    close_today_ration_by_volume = 0.0001
    begin_day = '2023-01-01'
    end_day = '2023-01-01'
    code_info['code'] = code
    code_info['exchange_id'] = exchange_id
    code_info['margin_ratio_money'] = margin_ratio_money
    code_info['volume_multiple'] = volume_multiple
    code_info['price_tick'] = price_tick
    code_info['open_ration_by_money'] = open_ration_by_money
    code_info['open_ration_by_volume'] = open_ration_by_volume
    code_info['close_ration_by_money'] = close_ration_by_money
    code_info['close_ration_by_volume'] = close_ration_by_volume
    code_info['close_today_ration_by_money'] = close_today_ration_by_money
    code_info['close_today_ration_by_volume'] = close_today_ration_by_volume
    code_info['begin_day'] = begin_day
    code_info['end_day'] = end_day
    info_list.append(code_info)
mysql_client.insert_data_frame(pd.DataFrame(info_list),'t_code_info')

