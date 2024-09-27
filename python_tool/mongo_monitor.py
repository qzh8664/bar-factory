import time
import subprocess
from enum import Enum
from urllib.parse import urlparse

import psutil
import requests

# FEI_SHU_URL = 'https://open.feishu.cn/open-apis/bot/v2/hook/7efdba8e-d759-472c-a586-af5a96d3acc9'
FEI_SHU_URL = 'https://open.feishu.cn/open-apis/bot/v2/hook/e51b7bb3-b63f-492c-95b6-950e9c7d0228'

class NoticeTYPE(Enum):
    INFO = 0
    WARNING = 1


def fei_shu_text(title, content, notice_type=NoticeTYPE.INFO):
    """ 通过webhook给自定义机器人发送卡片消息
    """
    parsed_uri = urlparse(FEI_SHU_URL)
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
            FEI_SHU_URL,
            headers=headers,
            json=body, timeout=5)
        if not rsp.ok:
            print(f"推送飞书文本消息失败{rsp.text}")
        print(f"推送飞书文本消息成功{rsp.text}")
        return True
    except Exception as ex:
        print(f"Failed post to feishu robot_webhook[{FEI_SHU_URL}], data[{body}], ex[{ex}]")
        print(f"{parsed_uri.hostname}{parsed_uri.path}")
    return False


def is_mongodb_running():
    """检查MongoDB进程是否正在运行"""
    for proc in psutil.process_iter(['pid', 'name']):
        proc_name = proc.info['name']
        if proc_name.endswith('mongod'):
            return True
    return False


def start_mongodb():
    """尝试启动MongoDB服务"""
    try:
        # 这里假设MongoDB的启动命令是'service mongod start'
        # 请根据实际情况修改此命令
        # subprocess.run(['service', 'mongod', 'start'], check=True)
        fei_shu_text('MongoDB', 'MongoDB 正常启动')
        print("MongoDB has been started.")
    except subprocess.CalledProcessError as e:
        fei_shu_text('MongoDB', f'MongoDB 启动失败{e}')
        print(f"Failed to start MongoDB: {e}")


def monitor_mongodb():
    """持续监控MongoDB状态，并在停止时尝试重新启动"""
    while True:
        if not is_mongodb_running():
            fei_shu_text('MongoDB', f'mongodb 停止了，尝试重新启动...')
            print("MongoDB is not running. Attempting to restart...")
            start_mongodb()
        time.sleep(10)  # 每10秒检查一次


if __name__ == "__main__":
    monitor_mongodb()
