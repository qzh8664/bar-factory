import datetime
import os
import requests
import json
import pymongo
import pandas as pd

MONGODB_URL = 'mongodb://admin:zkagGYrmY7DL@101.132.26.122:27017/?authMechanism=DEFAULT'


def get_cur_domain_code() -> dict:
    r = requests.get("https://files.shinnytech.com/continuous_table.json")
    r = json.loads(r.text)
    result_list = dict()
    for key, value in r.items():
        symbol = key.split('.')[1].upper()
        code = value[-1][1].split('.')[1]
        result_list[symbol] = code
    return result_list


class AioProdCalc:
    def __init__(self):
        self.client = pymongo.MongoClient(MONGODB_URL)
        self.db = self.client['aio_prod']
        self.prod_collection = self.db['prod']
        self.prod_template_collection = self.db['prod_template']

    def get_all_prod_template(self) -> list:
        collection = self.client.get_database('share_db').get_collection('butterfly_product_template')
        rets = collection.find({}, {'_id': -1})
        return list(rets)

    def close(self):
        self.client.close()

    def calc_prod(self, prod_template_list: list, domain_code_map: dict):
        is_change = False
        prod_cache = dict()
        collection = self.client.get_database('share_db').get_collection('butterfly_product')
        results = collection.find({'_id': -1})
        for item in results:
            prod_cache[item['Code']] = item
        for prod_template in prod_template_list:
            first_symbol = prod_template['first_symbol']
            second_symbol = prod_template['second_symbol']
            first_ratio = prod_template['first_ratio']
            second_ratio = prod_template['second_ratio']
            first_code = domain_code_map.get(first_symbol, None)
            second_code = domain_code_map.get(second_symbol, None)
            if first_code is None or second_code is None:
                continue
            spreed_prod_detail = {
                "Categroy": "TBar",
                "Code": f"{first_symbol}--{second_symbol}",
                "Exchange": "XYD",
                "HangRatio": 0.1,
                "Multi": 10,
                "Name": "热卷-螺纹#TBar",
                "PTick": 1,
                "SymbolA": first_code,
                "SymbolA_Direction": 1,
                "SymbolA_Multi": first_ratio,
                "SymbolB": second_code,
                "SymbolB_Direction": 2,
                "SymbolB_Multi": second_ratio,
                "VolumeRatio": 0.3,
                "formula": "SymbolA-SymbolB"
            }
            if spreed_prod_detail['Code'] not in prod_cache:
                is_change = True
            else:
                if prod_cache[spreed_prod_detail['Code']] != spreed_prod_detail:
                    is_change = True
            if is_change:
                collection.replace_one({'Code': spreed_prod_detail['Code']}, spreed_prod_detail, True)
            return is_change


def get_all_product() -> (dict, set):
    global MAX_PROD_ID
    product_map = dict()
    prod_set = set()
    query_str = 'select prod_id,prod_type,symbol,first_symbol,second_symbol,first_ratio,'
    'second_ratio,status from t_butterfly_product'
    ret_list = sql_client.query(query_str)
    # 获取所有可用合约
    for template_item in ret_list:
        prod_set.add((template_item[2], template_item[5], template_item[6]))
        product_map[(template_item[2], template_item[5], template_item[6])] \
            = {'prod_id': template_item[0],
               'prod_type': template_item[1],
               'symbol': template_item[2],
               'first_symbol': template_item[3],
               'second_symbol': template_item[4],
               'first_ratio': template_item[5],
               'second_ratio': template_item[6],
               'status': template_item[7]
               }
        MAX_PROD_ID = max(MAX_PROD_ID, template_item[0])
    MAX_PROD_ID += 1
    return product_map, prod_set


def get_all_product_templet_list() -> (list, set):
    templet_list = list()
    query_str = 'select first_symbol,second_symbol,first_ratio,'
    'second_ratio from t_butterfly_product_template'
    ret_list = sql_client.query(query_str)
    for template_item in ret_list:
        templet_list.append({'first_symbol': template_item[0],
                             'second_symbol': template_item[1],
                             'first_ratio': template_item[2],
                             'second_ratio': template_item[3]
                             })
    return templet_list


def init_domain_product(templet_list, domain_code_map: dict, product_map: dict):
    global MAX_PROD_ID
    update_list = list()
    # 初始化dominate表
    for templet_item in templet_list:
        first_symbol = domain_code_map.get(templet_item['first_symbol'], None)
        second_symbol = domain_code_map.get(templet_item['second_symbol'], None)
        if first_symbol == second_symbol:
            # 如果两个合约一致，就是主次月，下面做主次转换
            next_map_1 = {'01': '05', '05': '09', '09': '01'}
            next_map_2 = {'01': '05', '05': '10', '10': '01'}
            if templet_item['first_symbol'] in ['rb', 'hc']:
                second_symbol = second_symbol[:-2] + next_map_2[second_symbol[-2:]]
            else:
                second_symbol = second_symbol[:-2] + next_map_1[second_symbol[-2:]]
        first_radio = templet_item['first_radio']
        second_radio = templet_item['second_radio']
        if first_symbol is None or second_symbol is None:
            continue
        symbol = f'{first_symbol}--{second_symbol}'
        if (symbol, first_radio, second_radio) in product_map:
            cur_product_info = product_map[(symbol, first_radio, second_radio)]
            if cur_product_info['prod_type'] == 'public':
                if cur_product_info['status'] == 'enable':
                    continue
                else:
                    cur_product_info['status'] = 'enable'
                    update_list.append(cur_product_info)

        else:
            MAX_PROD_ID += 1
            update_list.append({
                'prod_id': MAX_PROD_ID,
                'prod_type': 'public',
                'symbol': symbol,
                'first_symbol': first_symbol,
                'second_symbol': second_symbol,
                'first_ratio': first_radio,
                'second_ratio': second_radio,
                'status': 'enable'
            })
        sql_client.insert_data_frame(df=pd.DataFrame(update_list), table_name="t_butterfly_product")


def disable_public_product():
    pass


def disable_private_product():
    sql_buf = "update t_butterfly_product t set t.status = 'disable'" \
              " where not exists(select 1 from t_butterfly_product_user_ref ref " \
              " where ref.prod_id = t.prod_id and ref.status = 'enable') "
    sql_client.execute_sql(sql_buf, None)


def batch():
    # 使用天晴数据源更新主力合约列表，dominate表
    domain_code_dict = get_cur_domain_code()
    activate_code_set = get_activate_code_set()
    if len(domain_code_dict) < 50 or len(activate_code_set) < 400:
        return
    product_list = get_all_product()

    templet_lis = get_all_product_templet_list()
    init_domain_product(templet_lis, domain_code_dict, product_list)
    disable_private_product()
    disable_public_product()


if __name__ == '__main__':
    batch()
