from datetime import datetime


class BarMaker(object):

    def __init__(self, master):
        self.cache = {}
        self.master = master

    def on_tick(self, tick):
        code = tick['code']
        if code not in self.cache:
            self.cache[code] = {
                'code': code,
                'exchange': tick['exchange'],
                'open': tick['last'],
                'high': tick['last'],
                'low': tick['last'],
                'first_tick': tick,
                'last_tick': tick,
            }
        else:
            bar = self.cache[code]
            bar['high'] = max(bar['high'], tick['last'])
            bar['low'] = max(bar['low'], tick['last'])
            bar['last_tick'] = tick

    def make_bars(self, recvtime):

        bars = {}
        # self.master.logger.info(f'barmaker cache: {self.cache}')

        for code, bar in self.cache.items():
            first_tick = bar.pop('first_tick')
            last_tick = bar.pop('last_tick')
            bar['close'] = last_tick['last']
            bar['volume'] = last_tick['volume'] - first_tick['volume']
            bar['open_interest'] = last_tick['open_interest'] - first_tick['open_interest']
            bar['upper_limit'] = last_tick['upper_limit']
            bar['lower_limit'] = last_tick['lower_limit']
            bar['datetime'] = datetime.fromtimestamp(recvtime)
            bars[code] = bar
        self.cache.clear()

        return bars
