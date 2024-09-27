import datetime

# from common.schedule import *
# from common.trade_date import *
import time
import smtplib
import traceback

from bson.objectid import ObjectId
import pymongo
import hashlib
import requests
import json
import base64
from email.mime.text import MIMEText

# MONGO_URL = 'mongodb://root:X1suipwKVfDlPGgx@123.60.182.154:27018'
from common.schedule import Scheduler
from common.trade_date import trade_date_tool

# MONGO_URL = 'mongodb://admin:GHfC667teH@114.80.156.126:27018'
MONGO_URL = 'mongodb://root:gpxuB5n70QH25iCP@71.131.244.138:27018'
# 融航通知URL
# URL= "https://qyapi.weixin.qq.com/cgi-bin/webhook/send?key=669c81b9-ab82-458f-b21a-37b24e6a792a"

URL = "https://qyapi.weixin.qq.com/cgi-bin/webhook/send?key=997eb97d-9e7d-4b3e-8fb9-a9baaf167262"
MAIL_HOST = 'smtp.163.com'
MAIL_USER = 'loshen2003'
# MAIL_PASS = 'Ll26974776'
MAIL_PASS = 'DBZTYGLVELMHDMJU'
MAIL_SENDER = 'loshen2003@163.com'
DB_LIST = ['ctp_simnow', 'zhong_ctp']
MAIL_RECEIVERS = ['loushengbiao@hwqh.com.cn']


def send_mail(msg: str):
    message = MIMEText(msg, 'plain', 'utf-8')
    message['Subject'] = 'ctp交易通知'
    message['From'] = MAIL_SENDER
    message['To'] = ','.join(i for i in MAIL_RECEIVERS)
    mail_obj = smtplib.SMTP()
    mail_obj.connect(MAIL_HOST, 25)
    mail_obj.login(MAIL_USER, MAIL_PASS)
    mail_obj.sendmail(MAIL_SENDER, MAIL_RECEIVERS, message.as_string())


def post(url, data=None):
    """发送POST请求"""
    data = json.dumps(data, ensure_ascii=False)
    data = data.encode(encoding="utf-8")
    r = requests.post(url=url, data=data)
    r = json.loads(r.text)
    return r


def text(content, mentioned_list=None, mentioned_mobile_list=None):
    """文本类型
    :param content: 文本内容
    :param mentioned_list: user_id列表，@某人，@all为提醒所有人
    :param mentioned_mobile_list: 手机号列表，@某人，@all为提醒所有人
    """
    if mentioned_mobile_list is None:
        mentioned_mobile_list = []
    if mentioned_list is None:
        mentioned_list = []
    data = {
        "msgtype": "text",
        "text": {
            "content": content,
            "mentioned_list": mentioned_list,
            "mentioned_mobile_list": mentioned_mobile_list
        }
    }
    return post(URL, data)


def markdown(content, mentioned_list=None):
    """Markdown类型
    :param mentioned_list: user_id列表，@某人，@all为提醒所有人
    :param content: Markdown内容。支持标题、加粗、链接、行内代码、引用、字体颜色
    """
    if mentioned_list is None:
        mentioned_list = []
    data = {
        "msgtype": "markdown",
        "markdown": {
            "content": content,
            "mentioned_list": mentioned_list
        }
    }
    return post(URL, data)


class monitor_app:
    scheduler = Scheduler()
    is_run = True
    data_tool = trade_date_tool()
    signal_check_time = datetime.datetime.now()

    def run(self):
        while self.is_run:
            self.scheduler_task()
            time.sleep(1)

    def scheduler_task(self):
        try:
            self.scheduler.run_pending()
        except Exception as e:
            print(traceback.format_exc())
            print(f"notice.run err")

    def __init__(self):
        mongo_client = pymongo.MongoClient(MONGO_URL)
        self.data_tool.init(mongo_client)
        self.init_task()

    def init_task(self):
        self.scheduler.clear()
        # self.scheduler.every('18:30:00').do(self.check_w_holding)
        # self.scheduler.every('21:02:00').do(self.check_trade)
        self.scheduler.every('15:28:00').do(self.check_min_bar)
        self.scheduler.every('09:07:00').do(self.check_factor_data)
        self.scheduler.every('21:07:00').do(self.check_factor_data)
        self.scheduler.every(15).minute.do(self.check_factor_data)

    def is_weekend(self):
        today = datetime.datetime.today().weekday()
        return today >= 5

    def check_w_holding(self):
        if self.is_weekend():
            return
        mongo_client = pymongo.MongoClient(MONGO_URL)
        collection = mongo_client['portfolio_holdings']['portfolio']
        trade_date = self.data_tool.get_trade_date()
        doc_count = collection.count_documents({'trade_date': trade_date})
        insert_time = datetime.datetime.now().strftime('%Y/%m/%d-%H:%M:%S')
        if doc_count == 0:
            if datetime.datetime.now().hour < 21:
                self.scheduler.after(30).minute.do(self.check_w_holding)
            markdown(
                f'S115交易系统 持仓生成:\n## 交易日:{trade_date} 持仓未生成\n\n\n通知类型:<font color="warning">错误</font>\n通知时间:{insert_time}')
        else:
            markdown(
                f'S115交易系统 持仓生成:\n## 交易日:{trade_date} 持仓生成,条数:{doc_count}\n\n\n通知类型:<font color="info">消息</font>\n通知时间:{insert_time}')

    def check_trade(self):
        if self.is_weekend():
            return
        if datetime.datetime.now().hour > 21:
            mongo_client = pymongo.MongoClient(MONGO_URL)
            strategy_orders_collection = mongo_client['ctp_factor_db']['strategy_orders']
            trade_date = self.data_tool.get_trade_date()
            doc_count = strategy_orders_collection.count_documents({'TradeDate': trade_date,
                                                                    'account_name': 'wan_account',
                                                                    'status': '0',
                                                                    'insert_time': {'$lt': trade_date}})
            doc_fail_count = strategy_orders_collection.count_documents({'TradeDate': trade_date,
                                                                         'account_name': 'wan_account',
                                                                         'status': {'$ne': '0'},
                                                                         'insert_time': {'$lt': trade_date}})
            trades_collection = mongo_client['ctp_factor_db']['trades']
            trade_count = trades_collection.count_documents({'TradingDay': trade_date.replace('-', ''),
                                                             'user_account': 'wan_account',
                                                             'TradeTime': {'$gt': '20:00:00'}})
            insert_time = datetime.datetime.now().strftime('%Y/%m/%d-%H:%M:%S')

            markdown(
                f'S115交易系统 交易结果:\n## 交易日:{trade_date} 夜盘:\n '
                f'## 报价成功:{doc_count} 条\n'
                f'## 报价失败:{doc_fail_count} 条\n'
                f'## 成交量:{trade_count} 条\n\n '
                f'通知类型:<font color="info">消息</font>\n'
                f'通知时间:{insert_time}')
        else:
            mongo_client = pymongo.MongoClient(MONGO_URL)
            strategy_orders_collection = mongo_client['ctp_factor_db']['strategy_orders']
            trade_date = self.data_tool.get_trade_date()
            doc_count = strategy_orders_collection.count_documents({'TradeDate': trade_date,
                                                                    'account_name': 'wan_account',
                                                                    'status': '0',
                                                                    'insert_time': {'$gt': trade_date}})
            doc_fail_count = strategy_orders_collection.count_documents({'TradeDate': trade_date,
                                                                         'account_name': 'wan_account',
                                                                         'status': {'$ne': '0'},
                                                                         'insert_time': {'$gt': trade_date}})
            trades_collection = mongo_client['ctp_factor_db']['trades']
            trade_count = trades_collection.count_documents({'TradingDay': trade_date.replace('-', ''),
                                                             'user_account': 'wan_account',
                                                             'TradeTime': {'$lt': '20:00:00'}})
            insert_time = datetime.datetime.now().strftime('%Y/%m/%d-%H:%M:%S')

            markdown(
                f'S115交易系统 交易结果:\n## 交易日:{trade_date} 日盘:\n'
                f'## 报价成功:{doc_count} 条\n'
                f'## 报价失败:{doc_fail_count} 条\n'
                f'## 成交量:{trade_count} 条\n\n '
                f'通知类型:<font color="info">消息</font>\n'
                f'通知时间:{insert_time}')

    def check_signal_trade(self):
        msg_url = 'mongodb://root:gpxuB5n70QH25iCP@71.131.244.138:27018'
        mongo_url_350 = 'mongodb://admin:GHfC6@172.10.19.26:27018'
        mongo_client = pymongo.MongoClient(mongo_url_350)
        collection = mongo_client.get_database('ctp_prod').get_collection('rabbitmq_msg_log')
        collection.find()

    def check_min_bar(self):
        msg_url = 'mongodb://root:gpxuB5n70QH25iCP@71.131.244.138:27018'
        mongo_url_350 = 'mongodb://admin:GHfC6@172.10.19.26:27018'
        mongo_client = pymongo.MongoClient(mongo_url_350)
        strategy_orders_collection = mongo_client['share_db']['fu_minbar']
        trade_date = self.data_tool.get_trade_date()
        doc_count = strategy_orders_collection.count_documents({'trade_date': trade_date})
        if doc_count < 200000:
            content = f'<font color="warning">S350分钟数据 生成告警:</font>\n## 交易日:{trade_date}\n## 分钟K线:{doc_count} 条\n'
            content_type = 3
        else:
            content = f'<font color="info">S350分钟数据 生成消息:</font>\n## 交易日:{trade_date}\n## 分钟K线:{doc_count} 条\n'
            content_type = 1

        msg_client = pymongo.MongoClient(msg_url)
        notice_collection = msg_client['share_db']['weixin_notice']
        insert_time = datetime.datetime.now().strftime('%Y/%m/%d-%H:%M:%S')
        notice_collection.insert_one({'msg_type': 'markdown',
                                      'content': content,
                                      'type': content_type,
                                      'insert_time': insert_time,
                                      'status': 1})

    def check_factor_data(self):
        if self.data_tool.is_holiday():
            return
        factor_data_url = 'mongodb://admin:zkagGYrmY7DL@101.132.26.122:27017/?authMechanism=DEFAULT'
        trade_date = self.data_tool.get_trade_date()
        trade_date = datetime.datetime.strptime(trade_date,'%Y-%m-%d').strftime('%Y%m%d')
        now = datetime.datetime.now()
        cur_time = now.strftime('%H:%M:')
        if not (cur_time >= '21:00' or '09:00' <= cur_time <= '10:15'
                or '10:35' <= cur_time <= '11:30' or '13:35' <= cur_time <= '15:15'):
            return
        mongo_client = pymongo.MongoClient(factor_data_url)
        db = mongo_client.get_database('vbar_factordb')
        v_bar_col = db.get_collection('vba_factors')
        check_time = now + datetime.timedelta(minutes=-15)
        check_time_str = check_time.strftime('%Y%m%d %H:%M:%S')
        v_bar_count = v_bar_col.count_documents({'trade_date': trade_date, 'time': {'$gt': check_time_str}})
        t_bar_col = db.get_collection('tba_factors')
        t_bar_count = t_bar_col.count_documents({'trade_date': trade_date, 'time': {'$gt': check_time_str}})
        insert_time = datetime.datetime.now().strftime('%Y/%m/%d-%H:%M:%S')
        if v_bar_count < 1000 or t_bar_count < 1000:
            markdown(
                f'因子生成系统 实时校验:\n '
                f'## 15分钟内生成因子数量 \n'
                f'## 交易日:{trade_date}:\n '
                f'## vbar:{v_bar_count} 条\n'
                f'## tbar:{t_bar_count} 条\n'
                f'通知类型:<font color="warning">错误</font>\n'
                f'通知时间:{insert_time}')


if __name__ == '__main__':
    app = monitor_app()
    app.run()
