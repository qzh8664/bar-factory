class EventEngine:

    def __init__(self, datasource, exchange, strategy, ctx):
        self._datasource = datasource
        self._exchange = exchange
        self._strategy = strategy
        self.init_ctx(ctx)
        print('engine inited.')

    def init_ctx(self, ctx):
        for _obj in ['_exchange', '_strategy']:
            obj = getattr(self, _obj)
            if obj is not None:
                obj.init_ctx(ctx)
        print('ctx initiated.')

    def start(self):
        while True:
            now, bars, done = self._datasource.next()
            # self._exchange.next(now, bars)

            # strategy on bar
            self._strategy.now = now
            for bar in bars:
                self._strategy.on_bar(bar, self._datasource)
            self._strategy.on_eachtime()

            # process strategy events
            self._exchange.process(now, bars, self._strategy._pendings)
            self._exchange.settle()
            self._strategy._pendings.clear()

            # self._strategy.on_settle()
            if done:
                self._strategy.on_end()
                self._exchange.settle_on_end()
                # self._exchange.settle_on_end_single()
                break
