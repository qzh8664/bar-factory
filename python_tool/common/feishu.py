from bson.objectid import ObjectId
import pymongo
import hashlib
import requests
import json
import base64
from email.mime.text import MIMEText
import datetime

# from common.schedule import *
# from common.trade_date import *
import time
import smtplib
import traceback
from enum import Enum

# MONGO_URL = 'mongodb://root:X1suipwKVfDlPGgx@123.60.182.154:27018'
from urllib.parse import urlparse

# MONGO_URL = 'mongodb://admin:GHfC667teH@114.80.156.126:27018'
MONGO_URL = 'mongodb://root:gpxuB5n70QH25iCP@71.131.244.138:27018'
# 融航通知URL
# URL= "https://qyapi.weixin.qq.com/cgi-bin/webhook/send?key=669c81b9-ab82-458f-b21a-37b24e6a792a"

URL = "https://qyapi.weixin.qq.com/cgi-bin/webhook/send?key=997eb97d-9e7d-4b3e-8fb9-a9baaf167262"
FEI_SHU_URL = 'https://open.feishu.cn/open-apis/bot/v2/hook/cbd62884-d385-43aa-9cbd-a3e88093ea67'
MAIL_HOST = 'smtp.163.com'
MAIL_USER = 'loshen2003'
# MAIL_PASS = 'Ll26974776'
MAIL_PASS = 'DBZTYGLVELMHDMJU'
MAIL_SENDER = 'loshen2003@163.com'
DB_LIST = ['ctp_simnow', 'zhong_ctp']
MAIL_RECEIVERS = ['loushengbiao@hwqh.com.cn']


class Mailer:
    def __init__(self, log):
        self.log = log
        self.mail_host = MAIL_HOST
        self.mail_user = MAIL_USER
        self.mail_pass = MAIL_PASS
        self.mail_sender = MAIL_SENDER

    def set_mail_info(self, host, user, passwd, sender):
        self.mail_host = host
        self.mail_user = user
        self.mail_pass = passwd
        self.mail_sender = sender

    def send_mail(self, msg: str, receivers: list):
        message = MIMEText(msg, 'plain', 'utf-8')
        message['Subject'] = 'ctp交易通知'
        message['From'] = MAIL_SENDER
        message['To'] = ','.join(i for i in receivers)
        mail_obj = smtplib.SMTP()
        mail_obj.connect(self.mail_host, 25)
        mail_obj.login(self.mail_user, self.mail_pass)
        mail_obj.sendmail(self.mail_sender, receivers, message.as_string())


class NoticeTYPE(Enum):
    INFO = 0
    WARNING = 1


class FeiShuService:
    def __init__(self, url):
        self.url = url

    def post(self, data=None):
        """发送POST请求"""
        data = json.dumps(data, ensure_ascii=False)
        data = data.encode(encoding="utf-8")
        r = requests.post(url=self.url, data=data)
        r = json.loads(r.text)
        return r

    def fei_shu_card(self, title, text_template):
        """ 通过webhook给自定义机器人发送卡片消息
        """
        headers: dict[str, str] = {
            "Content-Type": "application/json"
        }
        body = {
            "msg_type": "interactive",
            "card": text_template,
        }
        try:
            rsp = requests.post(
                self.url,
                headers=headers,
                json=body, timeout=5)
            if not rsp.ok:
                print(f"推送飞书卡片消息失败{json.loads(rsp.content)}")
            return rsp.ok
        except Exception as ex:
            print(f"Failed post to feishu robot_webhook[{self.url}], data[{body}], ex[{ex}]")
            return False

    def fei_shu_text(self, title, content, notice_type=NoticeTYPE.INFO):
        """ 通过webhook给自定义机器人发送卡片消息
        """
        parsed_uri = urlparse(self.url)
        headers: dict[str, str] = {
            'Content-Type': 'application/json',
            'Accept': '*/*',
            'Host': parsed_uri.hostname,
            'Connection': 'keep-alive'
        }
        body = {
            "msg_type": "post",
            "content": {
                "post": {
                    "zh_cn": {
                        "title": f'CTP:{title}',
                        "content": [
                            [{
                                "tag": "text",
                                "text": content
                            }
                            ]
                        ]
                    }
                }
            }
        }
        if notice_type == NoticeTYPE.WARNING:
            body["content"]["post"]["zh_cn"]["content"][0].append({
                "tag": "at",
                "user_id": "all"
            })
        try:
            rsp = requests.post(
                self.url,
                headers=headers,
                json=body, timeout=5)
            if not rsp.ok:
                print(f"推送飞书文本消息失败{rsp.text}")
            return True
        except Exception as ex:
            print(f"Failed post to feishu robot_webhook[{self.url}], data[{body}], ex[{ex}]")
            print(f"{parsed_uri.hostname}{parsed_uri.path}")
        return False

    def text(self, content, mentioned_list=None, mentioned_mobile_list=None):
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
        return self.post(data)

    def markdown(self, content, mentioned_list=None):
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
        return self.post(data)
