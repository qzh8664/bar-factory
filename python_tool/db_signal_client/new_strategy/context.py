
class Context:
    def __init__(self):
        self.props = dict()

    def set_cash(self,fund):
        self.props['init_cash'] = fund

    def set_stgy_name(self,stgy_name):
        self.props['stgy_name'] = stgy_name
    pass