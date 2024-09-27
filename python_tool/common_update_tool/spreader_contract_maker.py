"""
Spreader合约构建器
"""

from dataclasses import dataclass, field
from datetime import date
from enum import Enum
import math
import re
import traceback

from price_formula_parser import parse_leg_ratio, parse_root_operator
from objs import ContractBasicInfo, SpreaderContractInfo, DominateInfo


class SpreaderContractType(Enum):
    """
    Spreader合约类型
    """

    # 跨期价差组合
    SPD = "spd"
    # 跨品价差种组合
    SPC = "spc"
    # 比值组合(specific value)
    SPS = "sps"


class SpreaderContractTag(Enum):
    """
    Spreader合约标签
    每个Spreader合约拥有多个标签
    """

    # 主力跨期组合
    SPDM = "spdm"
    # 主力跨固定月份组合
    SPDF = "spdf"


# @dataclass
# class SpreaderContractTemplate:
#     """
#     Spreader合约模板
#     """

#     # 模板名称
#     template_name: str


# 将两个时间段序列归并排序, 并标记开始和结束
class _TimeNode:
    def __init__(self, time_str: str, is_start: bool) -> None:
        self.time_str = time_str
        self.is_start = is_start
        # 时间字符串转换为整数的时分秒格式, 便于比较
        self.sort_key = (
                int(time_str[0:2]) * 10000 + int(time_str[3:5]) * 100 + int(time_str[6:8])
        )
        pass


class SpreaderContractMaker:
    """
    构建Spreader合约的工具
    """

    def __init__(self) -> None:

        pass

    def make(
            self,
            name: str,
            legs: list[ContractBasicInfo],
            price_formula: str,
            contract_tags: list[str],
    ) -> SpreaderContractInfo | None:
        """
        构建Spreader合约
        :param name: Spreader组合名称
        :param legs: 构成腿的合约列表
        :param price_formula: 定价公式
        :return: Spreader合约
        """
        if not self._check_price_formula(legs, price_formula):
            leg_codes = [leg.instrument_id for leg in legs]
            print(f"定价公式错误 price_formula:{price_formula}, legs:{leg_codes}")
            return None

        try:
            ratio_dict: dict = parse_leg_ratio(price_formula)

            code: str = "--".join([leg.instrument_id for leg in legs])
            products: list[str] = [leg.product_id for leg in legs]
            spreader_type: SpreaderContractType | None = self._get_spreader_type(
                products, price_formula
            )
            if spreader_type is None:
                print(f"生成Spreader symbol失败")
                return None

            leg_list: list[str] = [legs[0].instrument_id]
            leg_details: dict[str, ContractBasicInfo] = {legs[0].instrument_id: legs[0]}
            # 腿的比例列表
            ratio_list: list[float] = [ratio_dict.get("leg1", 1)]
            # 最小变动价, 各腿最小变动价的最大公约数
            price_tick: float = legs[0].price_tick
            # 合约乘数, 各腿合约乘数的最小公倍数
            volume_multiple: float = legs[0].volume_multiple
            # 上市日, 取各腿的最大上市日
            open_date: date = legs[0].open_date
            # 退市日, 取各腿的最小退市日
            expire_date: date = legs[0].expire_date
            # 夜盘时间段, 取各腿可交易时段的交集
            night_trading_time: list[tuple] = legs[0].night_trading_time
            # 日盘时间段, 取各腿可交易时段的交集
            day_trading_time: list[tuple] = legs[0].day_trading_time
            for i in range(1, len(legs)):
                leg = legs[i]
                placeholder = f"leg{i + 1}"
                ratio = ratio_dict.get(placeholder, 1)
                ratio_list.append(ratio)
                leg_list.append(leg.instrument_id)
                leg_details[leg.instrument_id] = leg
                price_tick = self._calc_price_tick(price_tick, leg.price_tick)
                volume_multiple = self._calc_volume_multiple(
                    volume_multiple, leg.volume_multiple
                )
                open_date = max(open_date, leg.open_date)
                expire_date = min(expire_date, leg.expire_date)
                night_trading_time = self._intersect_time(
                    night_trading_time, leg.night_trading_time
                )
                day_trading_time = self._intersect_time(
                    day_trading_time, leg.day_trading_time
                )

            symbol: str = f"{spreader_type.value}_"
            if spreader_type == SpreaderContractType.SPD:
                if all([math.isclose(ratio, 1) for ratio in ratio_list]):
                    symbol += products[0]
                else:
                    # 非1:1的跨期价差, 构造比值字串, 小数点用小写字母p代替
                    ratio_str_list: list[str] = [
                        str(ratio).replace(".", "p") for ratio in ratio_list
                    ]
                    symbol += f"{products[0]}__{'_'.join(ratio_str_list)}"
            else:
                # 跨品种没有合约乘数的概念
                volume_multiple = 1
                # 构造比值字串, 小数点用小写字母p代替
                ratio_str_list: list[str] = [
                    str(ratio).replace(".", "p") for ratio in ratio_list
                ]
                symbol += f"{'_'.join(products)}__{'_'.join(ratio_str_list)}"

            sp_contract = SpreaderContractInfo(
                name=name,
                code=code,
                symbol=symbol,
                exchange_id="SPREAD",
                price_tick=price_tick,
                volume_multiple=volume_multiple,
                open_date=open_date,
                expire_date=expire_date,
                deliv_date=expire_date,
                night_trading_time=night_trading_time,
                day_trading_time=day_trading_time,
                leg_list=leg_list,
                ratio_list=ratio_list,
                price_formula=price_formula,
                leg_details=leg_details,
                contract_tags=contract_tags,
            )
            return sp_contract
        except ValueError as e:
            print(f"生成Spreader合约失败 ex: {e}")
            print(f"Traceback: {traceback.format_exc()}")
            return None
        except Exception as e:
            print(f"生成Spreader合约失败 ex: {e}")
            print(f"Traceback: {traceback.format_exc()}")
            return None

    def _get_spreader_type(
            self, products: list[str], price_formula: str
    ) -> SpreaderContractType | None:
        """
        通过品种列表和定价公式提取Spreader类型
        相同产品跨期价差: spd
        不同产品跨品价差: spc
        价格比: sps
        """
        if not products:
            print(f"产品代码为空")
            return None

        # 从定价公式中提取根运算符
        root_operator = parse_root_operator(price_formula)
        if root_operator is None:
            print(f"定价公式有误 {price_formula}")
            return None

        unique_products: list[str] = list(set(products))
        if root_operator == "division":
            return SpreaderContractType.SPS
        if len(unique_products) > 1:
            return SpreaderContractType.SPC
        return SpreaderContractType.SPD

    def _calc_volume_multiple(self, volume_multiple: float, volume_multiple_2: float):
        """
        计算两个合约组合情况下的合约乘数
        """
        FACTOR = 10000
        v1: int = int(volume_multiple * FACTOR)
        v2: int = int(volume_multiple_2 * FACTOR)
        v: int = math.lcm(v1, v2)
        result = v / FACTOR
        return result

    def _calc_price_tick(self, price_tick_1: float, price_tick_2: float):
        """
        计算两个合约组合情况下的最小变动价
        """
        FACTOR = 10000
        p1: int = int(price_tick_1 * FACTOR)
        p2: int = int(price_tick_2 * FACTOR)
        p: int = math.gcd(p1, p2)
        price_tick = p / FACTOR
        return price_tick

    def _check_price_formula(
            self, legs: list[ContractBasicInfo], price_formula: str
    ) -> bool:
        """
        检查定价公式是否正确
        """
        try:
            # 通过输入的合约和比例生成占位符
            leg_placeholders = {f"leg{i + 1}": 1.0 for i in range(len(legs))}
            locals().update(leg_placeholders)
            result: any = eval(price_formula)
            return True
        except Exception as e:
            print(f"定价公式错误 {price_formula} ex: {e}")
            print(f"Traceback: {traceback.format_exc()}")
            pass

        return False

    def _diff_month(self, std_code1: str, std_code2: str) -> int:
        """
        计算两个合约的月份差
        合约代码格式: "ag2501", "FG409"
        """
        year1, month1 = int(std_code1[-3:-2]), int(std_code1[-2:])
        year2, month2 = int(std_code2[-3:-2]), int(std_code2[-2:])
        return (year2 - year1) * 12 + (month2 - month1)

    def _intersect_time(self, time1: list[tuple], time2: list[tuple]) -> list[tuple]:
        """
        交集时间段
        """
        if not time1 or not time2:
            return []

        time_seq1: list[_TimeNode] = []
        for item in time1:
            time_seq1.append(_TimeNode(item[0], True))
            time_seq1.append(_TimeNode(item[1], False))
        time_seq2: list[_TimeNode] = []
        for item in time2:
            time_seq2.append(_TimeNode(item[0], True))
            time_seq2.append(_TimeNode(item[1], False))
        time_seq: list[_TimeNode] = sorted(
            time_seq1 + time_seq2, key=lambda x: x.sort_key
        )

        # 遍历时间序列, 找出交集时间段
        intersect_time: list[tuple] = []
        curr_start_time: str = None
        for i, node in enumerate(time_seq):
            if node.is_start:
                curr_start_time = node.time_str
            else:
                if curr_start_time:
                    intersect_time.append((curr_start_time, node.time_str))
                    curr_start_time = None
        return intersect_time


class SpreaderContractManager:
    """
    Spreader合约管理器,
    将调用SpreaderContractMaker生成的Spreader合约
    """

    # 默认的跨期组合定价公式
    _DEFAULT_FORMULA_SPD = "1*leg1 - 1*leg2"

    def __init__(self) -> None:
        self.contract_maker = SpreaderContractMaker()
        # 跨期组合定价公式, 若不指定则使用默认的定价公式
        self.formula_spd: str = None
        pass

    def make_spd(
            self, legs: list[ContractBasicInfo], dominate_list: list[DominateInfo]
    ) -> list[SpreaderContractInfo]:
        """
        生成跨期组合
        :param legs: 构成腿的合约列表, 要求是同一品种的合约
        :param dominate_list: 主力合约信息, 要求是同一品种的合约且按照到期日期排序
        :return: Spreader合约列表
        """
        if not legs:
            print(f"legs为空")
            return []
        if len(dominate_list) < 2:
            print(f"dominate_list长度不足")
            return []

        leg_dict: dict[str, ContractBasicInfo] = {
            leg.instrument_id: leg for leg in legs
        }

        # 确定定价公式
        price_formula = self.formula_spd or self._DEFAULT_FORMULA_SPD

        # 依据换月表找出对应的主力-次主力配对, 再依据定价公式生成Spreader合约
        spdm_list: list[list[ContractBasicInfo]] = []
        for i in range(1, len(dominate_list) - 1):
            std_code_prev: str = dominate_list[i - 1].std_code
            std_code_curr: str = dominate_list[i].std_code

            first_leg = leg_dict.get(std_code_prev, None)
            second_leg = leg_dict.get(std_code_curr, None)
            if first_leg is None or second_leg is None:
                print(f"找不到合约 legs:{std_code_prev} {std_code_curr}")
                continue

            if first_leg.product_id != second_leg.product_id:
                print(
                    f"两条腿品种不一致 legs:{first_leg.product_id} {second_leg.product_id}"
                )
                continue
            spdm_list.append([first_leg, second_leg])

        sp_contract_list: list[SpreaderContractInfo] = []
        for spdm in spdm_list:
            name = f"{spdm[0].product_id}主力跨期"
            contract_tags: list[str] = []
            contract_tags.append(
                f"{SpreaderContractTag.SPDM.value}_{spdm[0].product_id}"
            )
            spdf_tag: str | None = self._get_spdf_tag(spdm)
            if spdf_tag:
                contract_tags.append(spdf_tag)
            sp_contract = self.contract_maker.make(
                name, spdm, price_formula, contract_tags
            )
            if sp_contract is None:
                print(f"生成Spreader合约失败 legs:{spdm} price_formula:{price_formula}")
                continue
            sp_contract_list.append(sp_contract)
            pass

        return sp_contract_list

    def _get_spdf_tag(self, spdm: list[ContractBasicInfo]) -> str | None:
        """
        为跨期组合生成SPDF标签, 格式为: spdf_{product_id}_{month_delta}
        若两个标的品种不同, 则不生成SPDF标签
        若两个合约的月份差不大于1, 则不生成SPDF标签
        """
        if len(spdm) != 2:
            return None
        first_leg = spdm[0]
        second_leg = spdm[1]

        if first_leg.product_id != second_leg.product_id:
            return None

        month_delta: int = self.contract_maker._diff_month(
            first_leg.instrument_id, second_leg.instrument_id
        )
        if month_delta < 2:
            return None

        spdf = f"{SpreaderContractTag.SPDF.value}_{first_leg.product_id}_{month_delta}"
        return spdf


if __name__ == "__main__":
    maker = SpreaderContractMaker()
    formula_list = [
        "1*leg1 - 1*leg2",
        "1*leg1 - 2*leg2 + 3.5*leg3",
        "leg1 - 2.5*leg2 + 3.5*leg3",
        "-leg1 + 2.5*leg2 - 4.5*leg3",
    ]
    for formula in formula_list:
        coefficients = maker.extract_coefficients(formula)
        print(f"公式: {formula}, 系数: {coefficients}")
    print("*" * 20)
    for formula in formula_list:
        coefficients = maker.parse_formula(formula)
        print(f"公式: {formula}, 系数: {coefficients}")
