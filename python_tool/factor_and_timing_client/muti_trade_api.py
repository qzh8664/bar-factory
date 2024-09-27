from .client import Requestor
import pandas as pd
import numpy as np

from .common import TRADE_SERVER_URL


class AccountInfo(object):
    def __init__(self):
        self.account_id = {}
        self.user = {}
        self.password = ""
        self.uri = ""
        self.broker = ""
        self.app_id = ""
        self.auth_code = ""
        self.product_info = ""
        self.source_name = "ctp"


class MultiTradeApi:
    def __init__(self, logger):
        self.request = Requestor(TRADE_SERVER_URL, 500, logger)
        self.strategy_id = 'test'
        self.logger = logger

    def reset_request(self):
        self.request.reset()

    def cancel_strategy_auction_order(self):
        """
        撤销集合竞价报价
        :return:
        """
        self.request.call('cancel_strategy_all_order', self.strategy_id)

    def subscriber(self, code_list):
        """
        向交易系统发送订阅所有策略需要的合约
        :param code_list: 所有策略需要的合约列表
        :return:
        """
        self.request.call('subscribe', {'strategy_id': self.strategy_id,
                                        'codes': code_list})

    def init_account(self, account_info: AccountInfo):
        """
        向交易系统发送订阅所有策略需要的合约
        :param account_info: 账号信息
        :return:
        """
        print(vars(account_info))
        self.request.call('account_login', account_info.__dict__)

    def cancel_expire_code_pos(self, account_id, code_list):
        """
        向交易系统发送所有有效合约,过期合约则平仓所有持仓
        :param account_id: 报价账号
        :param code_list: 所有有效合约
        :return:
        """
        self.request.call('cancel_expire_code_pos', {'account_id': account_id,
                                                     'strategy_id': self.strategy_id,
                                                     'codes': code_list})

    def auction_target_pos(self, account_id: str, code: str, pos: int):
        self.logger.info(
            "@auction_target_pos order: (strategy_id)%s, (user_account)%s, (code)%s (pos)%i",
            self.strategy_id, account_id, code, pos)
        parm_dict = dict({
            'code': code,
            'target_pos': pos,
            'strategy_id': self.strategy_id,
            'user_account': account_id
        })
        try:
            self.request.call(
                'req_target_pos_auction_order', parm_dict)
        except Exception as exc:
            self.logger.error(f"failure in inserting order: %s", exc)

    def pos_order(self, account_id: str, code, pos):
        """
        目标持仓报价接口
        :param account_id:
        :param code:合约代码
        :param pos:目标持仓
        :return:
        """
        self.request.call('insert_pos_order', {'user_account': account_id,
                                               'strategy_id': self.strategy_id,
                                               'code': code,
                                               'target_pos': pos})

    def pos_normal_hangup_order(self, account_id, code, pos):
        """
        目标持仓报价接口
        :param account_id:
        :param code:合约代码
        :param pos:目标持仓
        :return:
        """
        self.request.call('api_pos_hangup_order', {'user_account': account_id,
                                                   'code': code,
                                                   "price_type": "NORMAL",
                                                   'target_pos': pos})

    def pos_target_price_hangup_order(self, account_id, code, pos, target_price):
        """
        目标持仓报价接口
        :param account_id:
        :param target_price:挂单价格
        :param code:合约代码
        :param pos:目标持仓
        :return:
        """
        self.request.call('api_pos_hangup_order', {'user_account': account_id,
                                                   'code': code,
                                                   "price_type": "TARGET",
                                                   "target_price": target_price,
                                                   'target_pos': pos})

    def pos_k_line_hangup_order(self, account_id, code, pos):
        """
        目标持仓报价接口
        :param account_id:
        :param code:合约代码
        :param pos:目标持仓
        :return:
        """
        self.request.call('api_pos_hangup_order', {'user_account': account_id,
                                                   'code': code,
                                                   "price_type": "K_LINE",
                                                   'target_pos': pos})
