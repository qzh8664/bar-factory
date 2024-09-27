

class exchange:
    def __init__(self):
        self.positon = list()
        self.high = 0
        self.low = 0
        self.volume = 0
        self.trade = list()
        self.profit = list()
        pass

    def order(self, time, code, price, flag):
        if flag == 'BUY':
            if self.volume > 0:
                return
            elif self.volume == 0:
                self.open_pos(time, code, price, flag)
            elif self.volume < 0:
                self.close_pos(time, code, price)
        elif flag == 'SELL':
            if self.volume < 0:
                return
            elif self.volume == 0:
                self.open_pos(time, code, price, flag)
            elif self.volume > 0:
                self.close_pos(time, code, price)
        if self.volume == 0:
            self.high = 0
            self.low = 0
        else:
            self.high = price
            self.low = price

    def get_position(self):
        if self.volume == 0:
            return
        return self.positon[len(self.positon) - 1]

    def get_max_profit(self, tick):
        if self.volume == 0:
            return 0
        if self.volume > 0:
            return self.high - tick['AskPrice1']
        else:
            return tick['BidPrice1'] - self.low

    def on_tick(self, tick):
        if self.high < tick['LastPrice']:
            self.high = tick['LastPrice']

        if self.low > tick['LastPrice']:
            self.low = tick['LastPrice']

    def close_pos(self, time, code, price):
        if self.volume == 0:
            return
        close_volume = -self.volume
        price_type = 'BUY' if self.volume == 1 else 'SELL'
        last_position = self.positon[len(self.positon) - 1]
        self.trade.append({
            'type': price_type,
            'open_time': last_position['time'],
            'close': time,
            'open_price': last_position['price'],
            'close_price': price,
            'profit': (price - last_position['price']) * self.volume * 100
        }
        )
        # print(f"close at price:{price},profit:{(price - last_position['price']) * self.volume * 100}")
        self.positon.append({
            'code': code,
            'time': time,
            'volume': close_volume,
            'price': price,
            'type': 'close'
        })
        self.volume = 0
        print(self.trade[len(self.trade) - 1])

    def if_close_pos(self, time, code, price, flag):
        if self.volume == 0:
            return False
        pos_price_type = 'BUY' if self.volume == 1 else 'SELL'
        if pos_price_type != flag:
            self.close_pos(time, code, price)
            return True
        return False

    def open_pos(self, time, code, price, flag):
        self.volume = 1 if flag == 'BUY' else -1
        self.positon.append({
            'code': code,
            'time': time,
            'volume': self.volume,
            'price': price,
            'type': 'open'
        })

    def all_close(self, time, code, price):
        price_type = 'BUY' if self.volume == 1 else 'SELL'
        if len(self.positon) == 0:
            return
        last_position = self.positon[len(self.positon) - 1]
        last_price = last_position['price']
        if (self.volume == 1 and price - last_price >= 3) or \
                (self.volume == -1 and last_price - price >= 3):
            self.close_pos(time, code, price)

        # if (self.volume == -1 and price - last_price >=20) or \
        #         (self.volume == 1 and last_price - price >= 20):
        #     self.close_pos(time, code, price)

    def put_trade(self):
        all_profilt = 0
        a = 0
        for trade in self.trade:
            all_profilt += trade['profit']
            if trade['profit'] <= 0:
                pass
            a += 1
        print(len(self.trade))
        print(all_profilt)
        print(a)

