import argparse
import datetime
import sys
from .app import CtaApp


def main(strategy_info):
    try:
        app = CtaApp(strategy_info)
        app.run()
    except ValueError:
        pass


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    args = parser.parse_args()
    main(args)
