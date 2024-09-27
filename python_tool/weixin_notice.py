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
MONGO_URL = 'mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27018'
# 融航通知URL
# URL= "https://qyapi.weixin.qq.com/cgi-bin/webhook/send?key=669c81b9-ab82-458f-b21a-37b24e6a792a"

URL = "https://qyapi.weixin.qq.com/cgi-bin/webhook/send?key=997eb97d-9e7d-4b3e-8fb9-a9baaf167262"
MAIL_HOST = 'smtp.163.com'
MAIL_USER = 'loshen2003'
# MAIL_PASS = 'Ll26974776'
MAIL_PASS = 'DBZTYGLVELMHDMJU'
MAIL_SENDER = 'loshen2003@163.com'
DB_LIST = ['share_db']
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
    print(data)
    data = json.dumps(data, ensure_ascii=False)
    data = data.encode(encoding="utf-8")
    r = requests.post(url=url, data=data)
    print(r.text)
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


class weixin_notice:
    def __init__(self):
        self.mongo_client = pymongo.MongoClient(MONGO_URL)

    def run(self):
        while True:
            for db in DB_LIST:
                print('run db weixin_notice')
                collection = self.mongo_client[db]['weixin_notice']
                results = collection.find({'status': 1})
                for result in results:
                    if 'msg_type' in result and 'content' in result:
                        msg_type = result['msg_type']
                        content = result['content']
                        content_type = result['type']
                        insert_time = result['insert_time']
                        content += "\n\n\n"
                        content += "通知类型:"
                        if content_type == 1:
                            content += "消息"
                        elif content_type == 2:
                            content += "告警"
                        elif content_type == 3:
                            content += "错误"
                        content += "\n"
                        content += f'通知时间:{insert_time}'
                        if content.find('初始化') == -1:
                            if msg_type == 'text':
                                text(content)
                            elif msg_type == 'markdown':
                                markdown(content)
                    row_id = result['_id']
                    collection.update_one({'_id': ObjectId(row_id)}, {'$set': {'status': 0}})
            print('sleep')
            time.sleep(5)


if __name__ == '__main__':
    notice = weixin_notice()
    try:
        notice.run()
    except Exception as e:
        print(traceback.format_exc())
        print(f"notice.run err")
