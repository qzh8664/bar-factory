from enum import IntEnum


class TradeOffsetType(IntEnum):
    ''' 开平标识类型
    '''
    NONE = 0
    OPEN = 1
    CLOSE = 2


class MsgStatus(IntEnum):
    ''' 开平标识类型
    '''
    NEW = 0
    TIME_OUT = 1
    NO_POS = 2,
    ORDER = 3


class DirectionType(IntEnum):
    ''' 买卖方向类型
    '''
    NONE = 0
    Buy = 1
    Sell = 2


class SignalType(IntEnum):
    ''' 信号类型
    '''
    NONE = 0
    BackTesting = 1
    ForwardTesting = 2
    RealTrading = 3
    ManualTrading = 4
    VirtualTrading = 5
