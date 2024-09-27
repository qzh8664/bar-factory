class AccountInfo(object):
    def __init__(self, account_id, user, password, uri, broker, app_id, auth_code, product_info):
        self.account_id = account_id
        self.user = user
        self.password = password
        self.uri = uri
        self.broker = broker
        self.app_id = app_id
        self.auth_code = auth_code
        self.product_info = product_info
        self.source_name = "ctp"


class AccountConfig(object):
    account_dict = {
        'signal_day_mul_1': 10007,
        'signal_day_mul_2': 11002,
    }
    uri = 'tcp://127.0.0.1:9070'
    broker = "9999"
    password = "b123456"
    auth_code = "0000000000000000"
    app_id = "simnow_client_test"
    product_info = "mytest"

    def __init__(self):
        self.account_map = dict()

    def init_account(self, account_name_list: list):
        for account_name in account_name_list:
            if account_name not in self.account_dict.keys():
                continue
            self.account_map[account_name] = AccountInfo(account_id=account_name,
                                                         user=str(self.account_dict[account_name]),
                                                         password=self.password, uri=self.uri, broker=self.broker,
                                                         app_id=self.app_id, auth_code=self.auth_code,
                                                         product_info=self.product_info)
