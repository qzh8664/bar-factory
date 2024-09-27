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
    parser.add_argument('strategy', help="策略ID", type=str)
    parser.add_argument('type', help="操作类型 1:close_all 2: open 3:close ", type=str)
    # args = parser.parse_args()
    # if args.type != 'close_all':
    parser.add_argument('-c', '--code', help='合约代码', type=str)
    parser.add_argument('-v', '--volume', help='开/平仓数量', type=int)
    parser.add_argument('--debug', action='store_true')
    args = parser.parse_args()
    main(args)
