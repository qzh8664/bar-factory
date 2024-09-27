import datetime
import time

import chinese_calendar
import pymongo
import pandas as pd
import matplotlib.pyplot as plt
from python_tool.common.bar_data import bar_data
import matplotlib.dates as mdates
import requests
from urllib import parse
import datetime
import ast
import time
while True:
    time.sleep(1)
def print_tick(trade_date, code):
    mongo_client = pymongo.MongoClient('mongodb://admin:GHfC6@172.10.19.26:27018')
    tick_bar_info = mongo_client['share_db']['fu_minbar'] \
        .find({'trade_date': trade_date, 'code': code}, {'_id': 0})
    tick_bar_list = list(tick_bar_info)
    tick_bar_date = pd.DataFrame(tick_bar_list)
    tick_bar_date = tick_bar_date.sort_values(by='datetime')
    tick_bar_date = tick_bar_date.reset_index()
    fig = plt.figure()
    print(tick_bar_date)
    plt.plot(tick_bar_date.index, tick_bar_date["close"], label='close')
    plt.legend()
    plt.show()


appid = "myUA9l3t6iOFoG5I"
secret = "4G3nnO6VCGYtlKEiB6klunhNnj5tbYg6"
token_url = f"https://140.206.242.218:8082/token/generate?appid={appid}&secret={secret}"


# headers = {"User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/113.0.0.0 Safari/537.36 Edg/113.0.1774.50"}

def get_token():
    token_req_rst = requests.post(token_url, verify=False).content
    print(token_req_rst)
    rst = ast.literal_eval(token_req_rst.decode(encoding="utf-8"))
    expire_time = datetime.datetime.fromtimestamp(rst["expireAt"] / 1000).strftime("%Y-%m-%d %H:%M:%S")
    print(f'token expire at {expire_time}')
    return rst["token"]


def get_api_dic():
    requestUrl = 'https://140.206.242.218:8082/api/finance_dic'
    headers = {
        'Content-Type': 'application/x-www-form-urlencoded',
        'Authorization': get_token()
    }
    formData = {"start": 0}
    data = parse.urlencode(formData, True)
    response = requests.post(requestUrl, headers=headers, data=data, verify=False)
    print(f"response code: {response.status_code}")
    return response.text


def get_api_data():
    df = pd.read_csv("D:\Program Files\WeChat Files\wxid_wwvy1o93i16t22\FileStorage\File"
                "\2024-02\net_pos_corr\tol_pos_corr.csv")
    print(df)

if __name__ == '__main__':
    # print_tick('2022-05-18', 'rb2210')
    # # start_time = datetime.date(2022, 1, 1)
    # # end_time = datetime.date(2022, 12, 1)
    # # hd = pd.DataFrame(chinese_calendar.get_holidays(start_time,end_time))
    # # for i in hd.index:  # hd 取法见前文
    # #     a = hd.at[i, 0]
    # #     hd.at[i, 1] = chinese_calendar.get_holiday_detail(a)[1]
    get_api_data()
