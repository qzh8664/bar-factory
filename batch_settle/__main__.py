import argparse
import datetime
import sys
from .batch_settle import BatchSettle


def main(param):
    try:
        app = BatchSettle(param)
        app.run()
    except ValueError:
        pass


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--debug', action='store_true')
    params = parser.parse_args()
    main(params)
