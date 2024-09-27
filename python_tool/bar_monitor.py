import os.path
import traceback
import pandas as pd
from common.schedule import Scheduler
from datetime import datetime, timedelta, date
import time
from common.trade_date import trade_date_tool
import pymongo as py
from common.feishu import FeiShuService, NoticeTYPE
from common.log_tool import LogTool
from common.common import get_brief_code

FEI_SHU_URL = 'https://open.feishu.cn/open-apis/bot/v2/hook/88a4137c-b92e-4ece-ac19-ac0945790e39'
CHECK_ENV = {
    '测试环境126': {
        'mongo_url': 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018',
        'check_list': ['day_bar', 'fu_windows_min_bar']
    },
    '张江机房44': {
        'mongo_url': 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.44:27019',
        'check_list': ['day_bar', 'volume_bar_split_tick', 'fu_windows_min_bar']
    },
    '中金.4': {
        'mongo_url': 'mongodb://xyd_quant:9hYiAs21@192.168.1.4:27017/admin',
        'check_list': ['day_bar', 'volume_bar_split_tick', 'fu_windows_min_bar']
    },
    'TAC新环境': {
        'mongo_url': 'mongodb://admin:BYpg7fEBXXv6V3e8@1.94.67.26:27019',
        'check_list': ['day_bar', 'volume_bar', 'fu_windows_min_bar']
    },
    'TAC_VNPY环境': {
        'mongo_url': 'mongodb://admin:zkagGYrmY7DL@113.44.68.125:9090',
        'check_list': ['volume_bar_split_tick', 'fu_windows_min_bar']
    }
}


def get_dominant_list(start_date: str):
    dominant_list = list()
    if start_date is None:
        start_date = date.today().strftime('%Y-%m-%d')
    mongo_client = py.MongoClient('mongodb://xyd_quant:9hYiAs21@101.132.26.122:27017')
    rets = (mongo_client.get_database('share_db').
            get_collection("dominate").find({'symbol': {'$nin': ['RS', 'LR', 'JR', 'PR', 'BB', 'RR',
                                                                 'ZC', 'RI', 'PM', 'WH',
                                                                 'WR', 'CY', 'RR', 'FB', 'BC']}}))
    for ret in list(rets):
        datas = ret["data"]
        for data in datas:
            code = data['std_code']
            start = data['start']
            end = data['end']
            if end is None:
                end = datetime.now().strftime('%Y-%m-%d')
            if end < start_date:
                continue
            dominant_list.append(code)
    mongo_client.close()
    return dominant_list


class BarMonitor:
    def __init__(self, env_name: str, url: str, log, data_tool: trade_date_tool):
        self.check_env = env_name
        self.log = log
        self.mongo_url = url
        self.data_tool = data_tool
        self.feishu_service = FeiShuService(FEI_SHU_URL)

    def check_volume_bar(self, table_name):
        self.log.info("begin check_day_bar")
        if self.data_tool.is_holiday():
            self.log.info("this is holiday")
            return
        is_night_check = False
        datetime_now = datetime.now()
        if datetime_now.hour < 8 or datetime_now.hour >= 21:
            is_night_check = True
        trade_date = self.data_tool.get_trade_date()
        mongo_client = py.MongoClient(self.mongo_url)
        dominant_list = get_dominant_list(trade_date)
        collection = mongo_client.get_database('share_db').get_collection(table_name)
        ret = collection.find({'trade_date': trade_date, 'window': 1, 'code': {'$in': dominant_list}})
        result = list(ret)
        if is_night_check:
            if len(result) < 3000:
                self.log.warning(
                    f'{self.check_env}环境,{table_name} length:{len(result)} trade_date:{trade_date} '
                    f'dominant_list:{dominant_list} 异常')
                self.feishu_service.fei_shu_text(f'{self.check_env}环境,{table_name} 数据检查异常,请处理',
                                                 '数据异常', NoticeTYPE.WARNING)
                return
        else:
            if len(result) < 8000:
                self.log.warning(
                    f'{self.check_env}环境,volume_bar_split_tick length:{len(result)} trade_date:{trade_date} '
                    f'dominant_list:{dominant_list} 异常')
                self.feishu_service.fei_shu_text(f'{self.check_env}环境,{table_name} 数据检查异常,请处理',
                                                 '数据异常', NoticeTYPE.WARNING)
                return
        df = pd.DataFrame(result)
        df.sort_values(by=['code', 'begin_time', 'end_time'], inplace=True)
        group_info = df.groupby('code').agg(
            {'trade_date': 'count', 'begin_time': 'first', 'end_time': 'last', 'volume': 'sum'})
        group_info = group_info.reset_index()
        for record in group_info.to_dict(orient='records'):
            code = record['code']
            begin_time = record['begin_time']
            end_time = record['end_time']
            begin_str = begin_time.strftime('%H:%M')
            end_str = end_time.strftime('%M:%S')
            end_str_all = end_time.strftime('%Y-%m-%d %H:%M:%S')
            if begin_str != '21:00' and begin_str != '09:00' and begin_str != '09:30' and begin_str != '09:29':
                self.log.warning(f'{self.check_env}环境,{table_name} 数据合约:{code} begin_str:{begin_str} 异常')
                self.feishu_service.fei_shu_text(
                    f'{self.check_env}环境,{table_name} 数据合约:{code} begin_str:{begin_str}'
                    f' 检查异常,请处理', '数据异常', NoticeTYPE.WARNING)
                break
            if end_str != '30:00' and end_str != '00:00' and end_str != '15:00':
                self.log.warning(
                    f'{self.check_env}环境,volume_bar_split_tick 数据合约:{code} end_str:{end_str_all} 异常')
                self.feishu_service.fei_shu_text(
                    f'{self.check_env}环境,{table_name} 数据合约:{code} end_str:{end_str_all}'
                    f' 检查异常,请处理', '数据异常', NoticeTYPE.WARNING)
                break
        self.log.info("end check_day_bar")
        mongo_client.close()

    def check_day_bar(self):
        self.log.info("begin check_day_bar")
        if self.data_tool.is_holiday():
            self.log.info("this is holiday")
            return
        warning_info = str()
        detail_count = 0
        mongo_client = py.MongoClient(self.mongo_url)
        collection = mongo_client.get_database('share_db').get_collection('day_bar')
        rets = collection.aggregate([
            {
                '$group': {
                    '_id': 'null',
                    'trade_date': {'$max': "$trade_date"}
                }
            }
        ])
        max_trade_date = list(rets)[0]['trade_date']
        if self.data_tool.str_is_holiday(max_trade_date):
            warning_info = "数据异常"
            warning_info += f'最新DAY_BAR数据 交易日:{max_trade_date} 为非交易日\n'
            self.feishu_service.fei_shu_text(f'{self.check_env}环境,DAY_BAR 数据检查异常,请处理', warning_info,
                                             NoticeTYPE.WARNING)
            return
        exchange_dict = {
            'CFFEX': '中金所',
            'SHFE': '上期所',
            'CZCE': '郑商所',
            'DCE': '大连商品交易所',
            'INE': '上期能源',
            'GFEX': '广期所'
        }
        all_symbol = {'A', 'CJ', 'IC', 'RM', 'SA', 'J', 'TF', 'EB', 'CS', 'PX', 'SM', 'IM', 'PK', 'CF', 'IF', 'V',
                      'SI', 'BR', 'CY', 'L', 'HC', 'TL', 'LH', 'LU', 'EC', 'SC', 'PP', 'BC', 'AL', 'FG',
                      'P', 'SH', 'OI', 'PF', 'NI', 'PG', 'T', 'SR', 'NR', 'UR', 'FU', 'EG', 'SN', 'AG', 'SS', 'JD',
                      'ZN', 'AP', 'AO', 'CU', 'AU', 'PB', 'SF', 'MA', 'SP', 'RR', 'LC', 'RU', 'JM', 'BU',
                      'C', 'B', 'TA', 'I', 'FB', 'M', 'TS', 'IH', 'Y', 'BB'}
        exchange_set = set()
        symbol_set = set()
        rets = collection.find({"trade_date": max_trade_date})
        for day_bar_detail in rets:
            exchange_set.add(day_bar_detail['exchange'])
            symbol_set.add(day_bar_detail['symbol'])
            detail_count += 1
        exchange_diff = set(exchange_dict.keys()).difference(exchange_set)
        symbol_diff = all_symbol.difference(symbol_set)
        if len(exchange_diff) != 0:
            for exchange_title in exchange_diff:
                warning_info += f'交易所:{exchange_dict[exchange_title]}  数据缺失\n'
        if len(symbol_diff) != 0:
            for symbol in symbol_diff:
                warning_info += f'期货大类:{symbol} 数据缺失\n'
        if len(warning_info) != 0:
            warning_info += "数据异常\n"
            warning_info += f'数据条数:{detail_count}\n'
            warning_info += f'交易日:{max_trade_date}\n'
            self.feishu_service.fei_shu_text(f'{self.check_env} 环境,DAY_BAR 数据检查异常,请处理', warning_info,
                                             NoticeTYPE.WARNING)
        self.log.info("end check_day_bar")
        mongo_client.close()

    def check_min_bar(self):
        self.log.info("begin check_min_bar")
        if self.data_tool.is_holiday():
            self.log.info("this is holiday")
            return
        is_night_check = False
        datetime_now = datetime.now()
        if datetime_now.hour < 8 or datetime_now.hour >= 21:
            is_night_check = True
        trade_date = self.data_tool.get_trade_date()
        mongo_client = py.MongoClient(self.mongo_url)
        dominant_list = get_dominant_list(trade_date)
        collection = mongo_client.get_database('share_db').get_collection('fu_windows_min_bar')
        ret = collection.find({'trade_date': trade_date, 'windows': 1, 'code': {'$in': dominant_list}})
        result = list(ret)
        if is_night_check:
            if len(result) < 5000:
                self.log.warning(f'{self.check_env}环境,VOLUME_BAR length:{len(result)} trade_date:{trade_date} '
                                 f'dominant_list:{dominant_list} 异常')
                self.feishu_service.fei_shu_text(
                    f'{self.check_env}环境,TIME_BAR 数据检查异常,bar_size:{len(result)},请处理',
                    '数据异常', NoticeTYPE.WARNING)
                return
        else:
            if len(result) < 10000:
                self.log.warning(f'{self.check_env}环境,VOLUME_BAR length:{len(result)} trade_date:{trade_date} '
                                 f'dominant_list:{dominant_list} 异常')
                self.feishu_service.fei_shu_text(
                    f'{self.check_env}环境,TIME_BAR 数据检查异常, bar_size:{len(result)},请处理',
                    '数据异常', NoticeTYPE.WARNING)
                return
        df = pd.DataFrame(result)
        df.sort_values(by=['code', 'datetime'], inplace=True)
        df['begin_time'] = df['datetime']
        df['end_time'] = df['datetime']
        group_info = df.groupby('code').agg(
            {'trade_date': 'count', 'begin_time': 'first', 'end_time': 'last', 'volume': 'sum'})
        group_info = group_info.reset_index()
        for record in group_info.to_dict(orient='records'):
            code = record['code']
            begin_time = record['begin_time']
            end_time = record['end_time']
            begin_str = begin_time.strftime('%H:%M')
            end_str = end_time.strftime('%M:%S')
            end_str_all = end_time.strftime('%Y-%m-%d %H:%M:%S')
            if begin_str != '21:00' and begin_str != '09:00' and begin_str != '09:30' and begin_str != '09:29':
                self.log.warning(f'{self.check_env}环境,TIME_BAR 数据合约:{code} begin_str:{begin_str} 异常')
                self.feishu_service.fei_shu_text(
                    f'{self.check_env}环境,TIME_BAR 数据合约:{code} begin_str:{begin_str}'
                    f' 检查异常,请处理', '数据异常', NoticeTYPE.WARNING)
                break
            if end_str != '59:00' and end_str != '29:00' and end_str != '14:00':
                self.log.warning(f'{self.check_env}环境,TIME_BAR 数据合约:{code} end_str:{end_str_all} 异常')
                self.feishu_service.fei_shu_text(
                    f'{self.check_env}环境,TIME_BAR 数据合约:{code} end_str:{end_str_all}'
                    f' 检查异常,请处理', '数据异常', NoticeTYPE.WARNING)
                break
        self.log.info("end check_min_bar")
        mongo_client.close()


def check_range_time_is_exist(code, begin, end, code_tick_count_map):
    result = str()
    begin_time = f'20200101 {begin}'
    end_time = f'20200101 {end}'
    if begin > end:
        begin_time = f'20200101 {begin}'
        end_time = f'20200102 {end}'
    begin_time = datetime.strptime(begin_time, '%Y%m%d %H:%M')
    end_time = datetime.strptime(end_time, '%Y%m%d %H:%M')
    while begin_time < end_time:
        minute_time = begin_time.strftime('%H:%M')
        if minute_time not in code_tick_count_map:
            print(f'{code} {minute_time} 数据缺失')
            result += f'{code} {minute_time} 数据缺失\n'
        else:
            count = code_tick_count_map[minute_time]
            if count < 10:
                print(f'{code} {minute_time} count:{count} 数据缺失')
                result += f'{code} {minute_time} count:{count} 数据缺失\n'
        begin_time += timedelta(minutes=1)
    return result


def tick_check_task(date_tools: trade_date_tool):
    err_msg = str()
    if date_tools.is_holiday():
        return
    mongo_client = py.MongoClient('mongodb://xyd_quant:9hYiAs21@101.132.26.122:27017')
    collection = mongo_client.get_database('share_db').get_collection('basic_info')
    trade_time_dict = dict()
    result = collection.find_one({'table': 'future_info'})
    if result is None:
        return
    all_code_info = result['data']
    for symbol, value in all_code_info.items():
        code = symbol.upper()
        trade_time_dict[code] = value['trading_hour']
    mongo_client.close()
    code_tick_count = dict()
    trade_date = date_tools.get_trade_date()
    dominant_list = get_dominant_list(trade_date)
    trade_date = trade_date.replace('-', '')
    tick_file = os.path.join('/sdb_data/tick_data/tick_csv', trade_date[:4], f'tick_info_{trade_date}.csv')
    if not os.path.exists(tick_file):
        print(f'{tick_file} not exists')
        return
    if os.path.getsize(tick_file) < 100 * 1024 * 1024:
        print(f'{tick_file} size:{os.path.getsize(tick_file)} ')
        return
    df = pd.read_csv(tick_file)
    df = df[['InstrumentID', 'UpdateTime']]
    filtered_df = df[df['InstrumentID'].isin(dominant_list)]
    filtered_df['minute'] = filtered_df['UpdateTime'].str[:5]
    grouped = filtered_df.groupby(['InstrumentID', 'minute']).size()
    for idx, value in grouped.iteritems():
        if idx[0] not in code_tick_count:
            code_tick_count[idx[0]] = dict()
            code_tick_count[idx[0]][idx[1]] = value
        else:
            code_tick_count[idx[0]][idx[1]] = value

    for code in dominant_list:
        symbol = get_brief_code(code).upper()
        if symbol in ['TS', 'T', 'TF', 'TL']:
            continue
        if symbol not in trade_time_dict:
            continue
        trade_time_list = trade_time_dict[symbol]
        for trade_range in trade_time_list:
            begin = trade_range[0]
            end = trade_range[1]
            if code not in code_tick_count:
                print(f'{code} 数据缺失')
                err_msg += f'{code} 数据缺失\n'
            err_msg += check_range_time_is_exist(code, begin, end, code_tick_count[code])
    feishu_service = FeiShuService(FEI_SHU_URL)
    if len(err_msg) > 0:
        feishu_service.fei_shu_text(
            f'每日tick文件检查 交易日:{trade_date}', f' 检查异常 msg:\n{err_msg[0:5000]}', NoticeTYPE.WARNING)
    else:
        feishu_service.fei_shu_text(
            f'每日tick文件检查 交易日:{trade_date}', ' 检查正常', NoticeTYPE.INFO)


# def test():
#     log_tool = LogTool(f'bar_monitor.log')
#     client = py.MongoClient(next(iter(CHECK_ENV.values()))['mongo_url'])
#     date_tool = trade_date_tool()
#     date_tool.init(client)
#     client.close()
#     logger = log_tool()
#     monitor = BarMonitor('test', 'mongodb://admin:BYpg7fEBXXv6V3e8@1.94.67.26:27019', logger, date_tool)
#     monitor.check_volume_bar()
if __name__ == '__main__':
    scheduler = Scheduler()
    log_tool = LogTool(f'bar_monitor.log')
    client = py.MongoClient(next(iter(CHECK_ENV.values()))['mongo_url'])
    date_tool = trade_date_tool()
    date_tool.init(client)
    # tick_check_task(date_tool)
    # exit(0)
    client.close()
    logger = log_tool()
    monitor_list = []
    for name, detail in CHECK_ENV.items():
        monitor_list.append({'obj': BarMonitor(name, detail['mongo_url'], logger, date_tool),
                             'check_list': detail['check_list']})

    scheduler.every('15:20').do(tick_check_task, date_tool)

    for monitor in monitor_list:
        if 'day_bar' in monitor['check_list']:
            scheduler.every('08:10').do(monitor['obj'].check_day_bar)
            scheduler.every('20:10').do(monitor['obj'].check_day_bar)
            scheduler.every('16:10').do(monitor['obj'].check_day_bar)
        if 'volume_bar_split_tick' in monitor['check_list']:
            scheduler.every('15:50').do(monitor['obj'].check_volume_bar, 'volume_bar_split_tick')
            scheduler.every('02:50').do(monitor['obj'].check_volume_bar, 'volume_bar_split_tick')
        if 'volume_bar' in monitor['check_list']:
            scheduler.every('15:50').do(monitor['obj'].check_volume_bar, 'volume_bar')
            scheduler.every('02:50').do(monitor['obj'].check_volume_bar, 'volume_bar')
        if 'fu_windows_min_bar' in monitor['check_list']:
            scheduler.every('15:50').do(monitor['obj'].check_min_bar)
            scheduler.every('02:50').do(monitor['obj'].check_min_bar)
    while True:
        try:
            week_day = datetime.now().isoweekday()
            if week_day != 6 and week_day != 7:
                scheduler.run_pending()
        except Exception as e:
            info = traceback.format_exc()
            logger.info(info)
            logger.info(repr(e))
        time.sleep(1)
