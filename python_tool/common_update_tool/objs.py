from dataclasses import dataclass, field
from datetime import date, datetime
from enum import Enum


@dataclass
class ContractTradeHistory:
    """
    合约历史交易参数
    """

    # 合约代码
    instrument_id: str
    # 交易日
    trading_day: date

    # 合约名称
    instrument_name: str
    # 合约类型, FUTURE: 期货,CONT: 主连,COMBINE: 组合,INDEX: 指数,,OPTION: 期权,STOCK: 股票
    ins_class: str
    # 品种代码
    product_id: str
    # 交易所代码
    exchange_id: str
    # 合约价格变动单位
    price_tick: float
    # 合约乘数
    volume_multiple: float

    # 第一交易日(上市日)
    open_date: date
    # 到期日
    expire_date: date
    # 开始交割日
    start_deliv_date: date
    # 最后交割日
    end_deliv_date: date

    # 挂盘基准价（挂牌基准价）
    basis_price: float

    # 保证金率
    spec_longmargin_ratio: float
    spec_shortmargin_ratio: float
    # 持仓限额

    # 涨停板（幅度）
    upper_value: float
    # 跌停板（幅度）
    lower_value: float
    # 涨停板价位
    # 跌停板价位

    # 结算价
    # 交易手续费率(千分之几)
    trade_fee_ration: float
    # 交易手续费额(元/手)
    trade_fee_unit: float
    # 平今折扣率(%)
    intraday_discount_rate: float
    # 平今仓手续费
    intraday_trdfee_ration: float
    # 交割手续费率(‰)
    delivery_fee_ration: float
    # 交割手续费额(元/手)
    delivery_fee_unit: float

    # 夜盘可交易时间段
    night_trading_time: list[tuple]
    # 日盘可交易时间段
    day_trading_time: list[tuple]

    # 数据更新时间
    update_date: datetime


@dataclass
class ContractBasicInfo:
    """
    期货合约基本信息
    """

    # 合约代码
    instrument_id: str
    # 合约类型, FUTURE: 期货,CONT: 主连,COMBINE: 组合,INDEX: 指数,,OPTION: 期权,STOCK: 股票
    ins_class: str
    # 品种代码
    product_id: str
    # 交易所代码
    exchange_id: str
    # 合约价格变动单位
    price_tick: float
    # 合约乘数
    volume_multiple: float

    # 第一交易日(上市日)
    open_date: date
    # 到期日
    expire_date: date
    # 交割日(或最后交割日)
    deliv_date: date

    # 夜盘可交易时间段
    night_trading_time: list[tuple]
    # 日盘可交易时间段
    day_trading_time: list[tuple]

    # 合约名称
    instrument_name: str
    # 合约年份（过期年份）, 主要用于区分郑商所的合约
    year: int = field(default=None, init=True)

    def __post_init__(self):
        if self.year is None:
            self.year = self.expire_date.year
            pass

        # 处理时间段 数据类型
        if self.night_trading_time:
            if isinstance(self.night_trading_time[0], list):
                self.night_trading_time = [tuple(x) for x in self.night_trading_time]
        if self.day_trading_time:
            if isinstance(self.day_trading_time[0], list):
                self.day_trading_time = [tuple(x) for x in self.day_trading_time]


@dataclass
class SpreaderContractInfoBase:
    """
    Spreader合约基础信息
    """

    # 合约名称, 例如: 白银主力跨期
    name: str
    # 合约标识, 例如: ag2402--ag2406
    code: str
    # 合约代码, 例如: spd_ag
    symbol: str
    # 交易所代码, 例如: SPREADER
    exchange_id: str
    # 合约价格变动单位
    price_tick: float
    # 合约乘数
    volume_multiple: float

    # 组合上市日, 构成Spreader的所有合约可以同时交易日的日期
    open_date: date
    # 组合退市日, 构成Spreader的任意合约退市的日期
    expire_date: date
    # 组合交割日
    deliv_date: date

    # 组合可交易时间段, 取各腿可交易时段的交集
    # 夜盘时间段
    night_trading_time: list[tuple]
    # 日盘时间段
    day_trading_time: list[tuple]

    # 合约年份（过期年份）, 主要用于区分郑商所的合约
    year: int = field(default=None, init=True)

    def __post_init__(self):
        if self.year is None:
            self.year = self.expire_date.year
            pass

        # 处理时间段 数据类型
        if self.night_trading_time:
            if isinstance(self.night_trading_time[0], list):
                self.night_trading_time = [tuple(x) for x in self.night_trading_time]
        if self.day_trading_time:
            if isinstance(self.day_trading_time[0], list):
                self.day_trading_time = [tuple(x) for x in self.day_trading_time]


@dataclass
class SpreaderContractInfo(SpreaderContractInfoBase):
    """
    Spreader合约
    """

    # 构成Spreader的合约列表
    leg_list: list[str] = field(default_factory=list)
    # 腿的比例列表, 与leg_list一一对应
    ratio_list: list[float] = field(default_factory=list)

    # 定价公式, 用占位符表示, 例如: "ratio1 * leg1 - ratio2 * leg2"
    price_formula: str = field(default=None)

    # 构成详情, 合约列表所对应的合约详情
    leg_details: dict[str, ContractBasicInfo] = field(default_factory=dict)

    # 合约标签
    contract_tags: list[str] = field(default_factory=list)


@dataclass
class BarDataBase:
    """
    K线类行情数据基类
    """


@dataclass
class OutrightBarData(BarDataBase):
    """
    单腿合约K线数据
    """

    # 合约代码
    symbol: str
    # 交易所代码
    exchange: str
    # K线开始时间
    datetime: datetime
    # K线结束时间
    end_time: datetime  # type: ignore
    # 交易日
    trading_day: date

    # K线周期
    interval: str
    # 开盘价
    open_price: float
    # 最高价
    high_price: float
    # 最低价
    low_price: float
    # 收盘价
    close_price: float

    # 成交量
    volume: float
    # 成交额
    turnover: float
    # close oi
    open_interest: float

    def __post_init__(self):
        """
        转换交易日数据类型
        """
        if isinstance(self.trading_day, int):
            self.trading_day = date(
                self.trading_day // 10000,
                self.trading_day // 100 % 100,
                self.trading_day % 100,
            )
        elif isinstance(self.trading_day, str):
            self.trading_day = datetime.strptime(self.trading_day, "%Y%m%d").date()
        elif isinstance(self.trading_day, datetime):
            self.trading_day = self.trading_day.date()
        else:
            pass


@dataclass
class Spreader2LegsBarData(BarDataBase):
    """
    2腿Spreader合约K线数据
    """

    # 合约代码
    code: str
    # Spreader类别
    symbol: str
    # 交易所代码
    exchange: str

    # K线开始时间
    datetime: datetime
    # K线结束时间
    end_time: datetime  # type: ignore
    # 交易日
    trading_day: date

    # K线周期
    interval: str
    # 开盘价
    open_price: float
    # 最高价
    high_price: float
    # 最低价
    low_price: float
    # 收盘价
    close_price: float

    # 成交量
    volume: float
    # 成交额
    turnover: float
    # close oi
    open_interest: float

    dur_sec: int
    lift_volume: float
    hit_volume: float
    lift_OI_volume: float
    hit_OI_volume: float
    lift_open_OI: float
    lift_close_OI: float
    hit_open_OI: float
    hit_close_OI: float

    # 腿1开盘价
    leg1_open: float
    # 腿1最高价
    leg1_high: float
    # 腿1最低价
    leg1_low: float
    # 腿1收盘价
    leg1_close: float
    # 腿1成交量
    leg1_volume: float
    # 腿1成交额
    leg1_money: float
    # 腿1持仓量
    leg1_open_interest: float
    # 腿1合约代码
    leg1_code: str
    # 腿1交易所代码
    leg1_exchange: str

    # 腿2开盘价
    leg2_open: float
    # 腿2最高价
    leg2_high: float
    # 腿2最低价
    leg2_low: float
    # 腿2收盘价
    leg2_close: float
    # 腿2成交量
    leg2_volume: float
    # 腿2成交额
    leg2_money: float
    # 腿2持仓量
    leg2_open_interest: float
    # 腿2合约代码
    leg2_code: str
    # 腿2交易所代码
    leg2_exchange: str


@dataclass
class DominateInfo:
    """
    换月表数据结构定义
    """

    # 具体合约的标识
    std_code: str
    # 成为主力合约的日期
    become_main_time: str
    # 从主力变为非主力合约的日期
    exit_main_time: str


class SpreaderContractTag(Enum):
    """
    Spreader合约标签
    每个Spreader合约拥有多个标签
    """

    # 主力跨期组合
    SPDM = "spdm"
    # 主力跨固定月份组合
    SPDF = "spdf"

@dataclass
class DominateInfo:
    """
    换月表数据结构定义
    """

    # 具体合约的标识
    std_code: str
    # 成为主力合约的日期
    become_main_time: str
    # 从主力变为非主力合约的日期
    exit_main_time: str