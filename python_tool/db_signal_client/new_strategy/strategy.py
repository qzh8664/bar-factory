import datetime


class Strategy:

    def __init__(self,ctx):
        self.ctx = ctx
        self._pendings = []
        self._order_id = 0
        self.now = None
        print('base strategy inited.')
        self.position = dict()

    def init_ctx(self, ctx):
        self.ctx = ctx

    def close_pos(self, code):
        if code in self.position:
            volume = self.position[code]
            self.order_insert(code, -volume, 'close')
            del self.position[code]

    def open_pos(self, code, volume):
        self.order_insert(code, volume, 'close')
        self.position[code] = volume

    def order_insert(self, symbol, volume, price_type):
        self._pendings.append({
            'type': 'order_insert',
            'data': {
                'code': symbol,
                'volume': volume,
                'p_type': price_type
            }
        })

    def on_bar(self, bar, data_source):
        i = 1
        self.close_pos(bar.code)
        last_trade_date = datetime.datetime.strptime(bar.update, '%Y-%m-%d')
        last_bar_list = []
        while i <= 3:
            last_trade_date = data_source.get_last_trade_date(last_trade_date.strftime('%Y-%m-%d'))
            last_bar = data_source.get_trade_day_bar_info(bar.code, last_trade_date.strftime('%Y-%m-%d'))
            if last_bar is None:
                last_bar_list.append(last_bar)
            i += 1
        if len(last_bar_list) != 3:
            print(f'len(last_bar_list:{len(last_bar_list)}')
            return
        this_jump = bar.open - last_bar_list[0].close
        this_raise = bar.close - bar.open
        last_raise = last_bar_list[0].close - last_bar_list[0].open
        print(f"this_jump:{this_jump} this_raise:{this_raise} last_raise:{last_raise}")
        if this_jump > 0 and this_raise > 0 and last_raise > 0:
            self.open_pos(bar.code, 1)
        if this_jump < 0 and this_raise < 0 and last_raise < 0:
            self.open_pos(bar.code, -1)

    def on_fill(self, trade):
        pass

    def on_eachtime(self):
        pass

    def on_end(self):
        pass
