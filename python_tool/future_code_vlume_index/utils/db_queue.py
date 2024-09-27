import time
from queue import Empty, Queue
from datetime import datetime
from dateutil import parser
MSG_INFO = 1
MSG_WARRING = 2
MSG_ERROR = 3
MSG_TYPE_SEND_NOTICE = "send_notice"


class DbQueue:
    queue = Queue()

    def __init__(self, db_client):
        self.db_client = db_client

    def push(self, db_type: str, data):
        self.queue.put({'db_type': db_type, 'data': data.copy()})

    def dump_queue_to_db(self):
        while not self.queue.empty():
            data = self.queue.get_nowait()
            if data is not None:
                self.dump_to_db(data)

    def dump_to_db(self, data):
        db_type = data['db_type']
        data = data['data']
        if db_type == 'index_volume_bar':
            self.indev_volume_bar(data)

    def indev_volume_bar(self, volume_bar):
        volume_bar['begin_time'] = datetime.strptime(volume_bar['begin_time'], '%Y%m%d %H:%M:%S')
        volume_bar['end_time'] = datetime.strptime(volume_bar['end_time'], '%Y%m%d %H:%M:%S')
        volume_bar['openint'] = volume_bar['open_interest']
        del volume_bar['open_interest']
        self.db_client['share_db']['volume_bar'].insert_one(volume_bar)
