import argparse
import datetime
import sys
from .get_code_data import GetCodeData


def main(param):
    try:
        app = GetCodeData(param)
        app.run()
    except ValueError:
        pass


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--debug', action='store_true')
    params = parser.parse_args()
    main(params)
