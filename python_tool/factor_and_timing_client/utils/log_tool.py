import logging
import os
import re
from logging.handlers import TimedRotatingFileHandler
class LogTool:
    def __init__(self, log_path, title, log_name):
        logging.basicConfig()
        self.logger = logging.getLogger(title)
        for hand in self.logger.handlers:
            hand.close()
        self.logger.setLevel(logging.INFO)
        logs_path = os.path.join(log_path, f'{log_name}.log')
        print(logs_path)
        file_handler = TimedRotatingFileHandler(filename=logs_path,
                                                when='D',
                                                interval=1,
                                                backupCount=7)
        file_handler.setLevel(logging.INFO)
        formatter = logging.Formatter('[%(asctime)-15s][%(levelname)8s][%(name)s] - %(threadName)s - %(message)s')
        file_handler.setFormatter(formatter)
        self.logger.addHandler(file_handler)

    def __call__(self, *args, **kwargs):
        return self.logger
