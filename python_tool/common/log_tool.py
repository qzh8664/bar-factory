import logging
import os
from logging.handlers import TimedRotatingFileHandler


class LogTool:
    def __init__(self, log_name):
        logging.basicConfig()
        self.logger = logging.getLogger(__name__)
        self.logger.setLevel(logging.INFO)
        script_path = os.path.abspath(__file__)
        log_path = os.path.dirname(os.path.dirname(script_path))
        logs_path = os.path.join(log_path, 'log')
        if not os.path.exists(logs_path):
            os.makedirs(logs_path)
        logs_file = os.path.join(logs_path, f'{log_name}.log')
        file_handler = TimedRotatingFileHandler(filename=logs_file,
                                                when='D',
                                                interval=1,
                                                backupCount=7)
        file_handler.setLevel(logging.INFO)
        formatter = logging.Formatter('%(asctime)s - %(name)s - %(levelname)s - %(message)s')
        file_handler.setFormatter(formatter)
        self.logger.addHandler(file_handler)

    def __call__(self, *args, **kwargs):
        return self.logger
