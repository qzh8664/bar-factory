from ctp_client.new_strategy.engine import EventEngine
from ctp_client.new_strategy.strategy import Strategy
from cta_test.util.exchange import Exchange
from ctp_client.new_strategy.context import Context
from ctp_client.new_strategy.datasource import DataSource

if __name__ == '__main__':
    context = Context()
    context.set_cash(5000000)
    context.set_stgy_name('first_strategy')
    strategy = Strategy(context)
    exchange = Exchange(context)
    dataSource = DataSource('20140101')
    engine = EventEngine(dataSource, exchange, strategy, context)
    engine.init_ctx(context)
    engine.start()
