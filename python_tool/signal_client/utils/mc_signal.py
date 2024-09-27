# -*- coding: utf-8 -*-
"""
Created on Wed Aug 31 13:23:49 2022

@author: Administrator
"""

from datetime import date, datetime
from enum import Enum
from json import JSONEncoder, dumps
import numpy as np
import pandas as pd
import os

from pydantic import BaseModel
from vnpy_ctastrategy import (
    CtaTemplate,
    StopOrder,
    TickData,
    BarData,
    TradeData,
    OrderData,
    BarGenerator,
)

from vnpy_ctastrategy.base import (
    Interval,
)

from .signal_hub import (
    SignalHandler,
    Signal,
    DirectionType,
    TradeOffsetType,
    signalhub_logger,
    signalhub,
)


def to_json(obj: any, indent=4) -> str:
    class __Default(JSONEncoder):
        """自定义JSON序列化扩展"""

        def default(self, obj: any) -> any:
            if isinstance(obj, datetime):
                return obj.strftime("%Y-%m-%d %H:%M:%S")
            elif isinstance(obj, date):
                return obj.strftime("%Y-%m-%d")
            elif isinstance(obj, Enum):
                return obj.value
            elif isinstance(obj, np.bool_):
                return bool(obj)
            elif isinstance(obj, set):
                return list(obj)
            elif issubclass(type(obj), BaseModel):
                return obj.model_dump_json(indent=indent)
            elif hasattr(obj, "__dict__"):
                return obj.__dict__
            else:
                return JSONEncoder.default(self, obj)

    return dumps(obj, ensure_ascii=False, indent=indent, cls=__Default)


from xyd_support.Utility.json_serializable import to_json


class McSignal(CtaTemplate, SignalHandler):
    """MC策略执行工作单元"""

    # 策略作者
    author = "mc worker"

    # 定义参数

    # 定义变量
    signal_cnt = 0  # 信号计数器
    mp = 0

    limit_up = 0
    limit_down = 0
    get_limit = False

    enable_evaluation = True

    # 添加参数和变量名到对应的列表
    parameters = ["enable_evaluation"]
    variables = ["signal_cnt", "mp"]

    def __init__(self, cta_engine, strategy_name, vt_symbol, setting):
        """"""
        super().__init__(cta_engine, strategy_name, vt_symbol, setting)
        self.vt_symbol = vt_symbol
        self.bg30 = BarGenerator(self.on_bar, 30, self.on_30min_bar, Interval.MINUTE)
        self._s, self._l = self.strategy_name.split(".")
        self._c1, self._c2 = self.vt_symbol.split(".")
        self._logger = signalhub_logger
        self.last_tick = None

        self.init = False
        self.order_send = False
        self.unusual_cancel = False

        self.sync_data()

    def on_init(self):
        """
        当策略被初始化时调用该函数。
        """
        # 输出个日志信息，下同
        self.write_log("策略初始化")

        # 加载10天的历史数据用于初始化回放
        # self.load_bar(1)
        self.write_log("策略初始化END")

    def on_start(self):
        """
        当策略被启动时调用该函数。
        """
        self.write_log("策略启动---")
        # 一切就绪，准备接收交易信号
        signalhub.register(self)

        # 通知图形界面更新（策略最新状态）
        # 不调用该函数则界面不会变化
        self.put_event()

    def on_stop(self):
        """
        当策略被停止时调用该函数。
        """
        self.write_log("策略停止")
        self.put_event()

    def on_tick(self, tick: TickData):
        """
        通过该函数收到Tick推送。
        """
        self.last_tick = tick
        # self.bg30.update_tick(tick)

        if not self.get_limit:
            self.limit_up = tick.limit_up
            self.limit_down = tick.limit_down
            self.get_limit = True

    def on_bar(self, bar: BarData):
        """
        通过该函数收到新的1分钟K线推送。
        """

        if self.trading & (not self.init):
            print("init_time", self.ins, self.m1_quote.datetime[-1])
            self.init = True

            self.sync_data()

        self.bg30.update_bar(bar)
        # cancel_all_at_end(bar, self)

    def on_30min_bar(self, bar):
        self._logger.info(f"更新30分钟K线 bar[{to_json(bar)}]")
        self.put_event()

    def on_order(self, order: OrderData):
        """
        通过该函数收到委托状态更新推送。
        """
        # if OrderData.status.SUBMITTING:
        # get_unfilled_order(self, order)
        # re_cover(order, self)
        # self.unusual_cancel = unusual_cancel(order, self)

        self.put_event()
        pass

    def on_trade(self, trade: TradeData):
        """
        通过该函数收到成交推送。
        """
        self.put_event()

    def on_stop_order(self, stop_order: StopOrder):
        """
        通过该函数收到本地停止单推送。
        """
        pass

    def on_trade_signal(self, signal: Signal) -> list[str]:
        """信号接收函数"""
        self.signal_cnt += 1
        vnpy_orderids: list[str] = []

        self._logger.info(
            f"信号累计{self.signal_cnt}条 当前信号 {signal.strategyName} {signal.exchange} {signal.symbolName}"
        )
        self._logger.info(f"{signal}")

        # if s==signal.·strategyName and c1==signal.symbolName:
        self._logger.info(
            f"{signal.operationTime} 策略名称{self._s}  交易合约 {self._c1} {signal.handCount} {signal.direction} {signal.openPrice} {signal.closePrice}"
        )
        self._logger.info(
            f"{self._c1==signal.symbolName and self._s==signal.strategyName}"
        )

        if self._c1 == signal.symbolName and self._s == signal.strategyName:
            # self._logger.info(f"{self.pos>=0 and signal.direction == DirectionType.Buy and signal.trade==TradeOffsetType.OPEN}")
            if (
                self.pos >= 0
                and signal.direction == DirectionType.Buy
                and signal.trade == TradeOffsetType.OPEN
            ):
                price = signal.openPrice
                lots = signal.handCount

                # self.write_log(self.strategy_name,signal.direction)
                self.mp = 1
                self._logger.info(
                    f"buy{signal.operationTime} 策略名称{self._s}  交易合约 {self._c1} {signal.handCount} {signal.direction} {signal.openPrice} {signal.closePrice}"
                )
                result = self.buy(price, lots, request_id=signal.requestId)
                if result is None or len(result) == 0:
                    self._logger.warn(f"开多单失败")
                else:
                    vnpy_orderids += result
                    self._logger.info(f"开多单成功,vnpy订单ID {result}")
                pass
            self._logger.info(
                f"{self.pos<=0 and signal.direction == DirectionType.Sell and signal.trade==TradeOffsetType.OPEN}"
            )
            # if self.pos<=0 and signal.direction == DirectionType.sell and signal.trade==TradeOffsetType.OPEN:
            if (
                self.pos <= 0
                and signal.direction == DirectionType.Sell
                and signal.trade == TradeOffsetType.OPEN
            ):
                # TradeOffsetType.CLOSE
                # signal.handCount

                price = signal.openPrice
                lots = signal.handCount
                self.mp = -1

                result = self.short(price, lots, request_id=signal.requestId)
                self._logger.info(
                    f"short {signal.operationTime} 策略名称{self._s}  交易合约 {self._c1} {signal.handCount} {signal.direction} {signal.openPrice} {signal.closePrice}"
                )
                if result is None or len(result) == 0:
                    self._logger.warn(f"开空单失败")
                else:
                    vnpy_orderids += result
                    self._logger.info(f"开空单成功,vnpy订单ID {result}")
                pass

            if (
                self.mp == 1
                and self.pos > 0
                and signal.direction == DirectionType.Sell
                and signal.trade == TradeOffsetType.CLOSE
            ):
                # # self.cancel_all()
                # get_cancel(self)

                price = signal.closePrice
                lots = self.pos
                self.mp = 0
                result = self.sell(
                    price - 20 * self.get_pricetick(), lots, request_id=signal.requestId
                )
                self._logger.info(
                    f"sell{signal.operationTime} 策略名称{self._s}  交易合约 {self._c1} {signal.handCount} {signal.direction} {signal.openPrice} {signal.closePrice}"
                )
                if result is None or len(result) == 0:
                    self._logger.warn(f"平多仓失败")
                else:
                    vnpy_orderids += result
                    self._logger.info(f"平多仓成功,vnpy订单ID {result}")

                pass

            if (
                self.mp == -1
                and self.pos < 0
                and signal.direction == DirectionType.Buy
                and signal.trade == TradeOffsetType.CLOSE
            ):
                # # self.cancel_all()
                # get_cancel(self)

                price = signal.closePrice
                lots = abs(self.pos)
                self.mp = 0
                self._logger.info(
                    f"cover{signal.operationTime} 策略名称{self._s}  交易合约 {self._c1} {signal.handCount} {signal.direction} {signal.openPrice} {signal.closePrice}"
                )
                result = self.cover(
                    price + 20 * self.get_pricetick(), lots, request_id=signal.requestId
                )
                if result is None or len(result) == 0:
                    self._logger.warn(f"平空仓失败")
                else:
                    vnpy_orderids += result
                    self._logger.info(f"平空仓成功,vnpy订单ID {result}")

                pass

        self.put_event()
        return vnpy_orderids

    def close_all_position(self):
        if (self.pos != 0) and (self.last_tick is not None):
            if self.pos > 0:
                # 计算平仓价格
                if self.last_tick.limit_up:
                    price = self.last_tick.limit_down
                else:
                    price = self.last_tick.bid_price_1 - 5 * self.get_pricetick()
                self.sell(price, abs(self.pos))
            if self.pos < 0:
                # 计算平仓价格
                if self.last_tick.limit_up:
                    price = self.last_tick.limit_up
                else:
                    price = self.last_tick.ask_price_1 + 5 * self.get_pricetick()
                self.cover(price, abs(self.pos))

            dt_now = datetime.now()
            dt_year = str(dt_now.year)
            temp_month = str(dt_now.month)
            dt_month = temp_month if len(temp_month) > 1 else str(0) + temp_month
            temp_day = str(dt_now.day)
            dt_day = temp_day if len(temp_day) > 1 else str(0) + temp_day
            temp_hour = str(dt_now.hour)
            dt_hour = temp_hour if len(temp_hour) > 1 else str(0) + temp_hour
            temp_minute = str(dt_now.minute)
            dt_minute = temp_minute if len(temp_minute) > 1 else str(0) + temp_minute
            file_folder = "../subject/" + dt_year + dt_month + "/"
            if not os.path.exists(file_folder):
                os.makedirs(file_folder)
            file_name = (
                self.strategy_name
                + "_"
                + dt_year
                + dt_month
                + dt_day
                + dt_hour
                + dt_minute
                + ".csv"
            )
            df = pd.DataFrame()
            df.to_csv(file_folder + file_name)
