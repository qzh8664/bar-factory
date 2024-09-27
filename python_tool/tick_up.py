import os
import re

import pandas as pd
import psutil
import pymongo as py
import mysql.connector

source_url = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018'
# target_url = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.44:27019'
target_url = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018'
url = 'http://101.132.26.122:8501/aio-database/security_ctp.json'

mysql_client_config = ({
    'host': "192.168.1.43",
    'port': 3307,
    'user': "root",
    'password': "root123",
    'database': "quantum_trade2"})


def get_brief_code(code):
    model = re.compile('[0-9]+')
    pos = model.search(code).span()
    return code[0:pos[0]], int(code[pos[0]:])


def get_nex_code(code: str, cc: int):
    brief_code, num = get_brief_code(code)
    if cc < 0:
        cc += 12
    num += cc
    if num % 100 > 12:
        num -= 12
        num += 100
    return f'{brief_code}{num:03d}'


def mysql_delete_date(sql_client, delete_sql: str):
    cursor = sql_client.cursor()
    cursor.execute(delete_sql)
    sql_client.commit()


def insert_data_frame(sql_client, df, table_name):
    keys = df.keys()
    values = df.values.tolist()
    if len(values) == 0:
        return
    key_sql = ','.join(keys)
    value_sql = ','.join(['%s'] * df.shape[1])
    insert_sql = 'insert into %s (%s) values (%s)' % (table_name, key_sql, value_sql)
    try:
        cursor = sql_client.cursor()
        cursor.executemany(insert_sql, values)
        sql_client.commit()
    except Exception as e:
        print(f'on_db_insert error{repr(e)}')


def spreed_domain_update():
    spreed_code_list = list()
    client = py.MongoClient(source_url)
    rets = client.get_database('share_db').get_collection("dominate").find({'symbol': {'$nin': ['LR', 'JR']}})
    for detail in list(rets):
        last_code = None
        datas = detail["data"]
        symbol = detail['symbol']
        if symbol in ['TC', 'WT', 'PR']:
            continue
        last_loop_map = dict()
        for data in datas:
            code = data['std_code']
            if last_code is None:
                last_code = code
                continue
            last_loop_map[int(last_code[-2:])] = int(code[-2:])
            spreed_code_list.append(
                {'spreed_symbol': f'spd_{symbol}', 'spreed_code': f'{last_code}--{code}', 'first_leg': last_code,
                 'second_leg': code})
            last_code = code
        if int(datas[-1]['std_code'][-2:]) in last_loop_map.keys():
            cc = last_loop_map[int(datas[-1]['std_code'][-2:])] - int(datas[-1]['std_code'][-2:])
        else:
            cc = int(datas[-1]['std_code'][-2:]) - int(datas[-2]['std_code'][-2:])
        next_code = get_nex_code(datas[-1]['std_code'], cc)
        spreed_code_list.append(
            {'spreed_symbol': f'spd_{symbol}', 'spreed_code': f'{last_code}--{next_code}', 'first_leg': last_code,
             'second_leg': next_code})
    spreed_detail_df = pd.DataFrame(spreed_code_list)
    day_bar_df = pd.DataFrame(
        list(client.get_database('share_db').get_collection("day_bar").find({'trade_date': {'$gt': '2023-01-01'}})))
    day_bar_df.rename(columns={'code': 'first_leg'}, inplace=True)
    spreed_detail_df = spreed_detail_df.merge(day_bar_df, on='first_leg', how='inner')
    spreed_detail_df = spreed_detail_df[
        ['spreed_symbol', 'spreed_code', 'first_leg', 'second_leg', 'openint', 'trade_date']]
    spreed_detail_df.rename(columns={'openint': 'first_openint'}, inplace=True)
    day_bar_df.rename(columns={'first_leg': 'second_leg'}, inplace=True)
    spreed_detail_df = spreed_detail_df.merge(day_bar_df, on=['second_leg', 'trade_date'], how='inner')
    spreed_detail_df.rename(columns={'openint': 'second_openint'}, inplace=True)
    spreed_detail_df['openint'] = spreed_detail_df.loc[:, ['first_openint', 'second_openint']].min(axis=1)
    spreed_detail_df = spreed_detail_df[
        ['spreed_symbol', 'spreed_code', 'first_leg', 'second_leg', 'openint', 'trade_date']]
    spreed_detail_df.sort_values(by=['spreed_symbol', 'trade_date', 'openint'], inplace=True)
    spreed_detail_df['rank'] = spreed_detail_df.groupby(['spreed_symbol', 'trade_date'])['openint'].rank(method='first',
                                                                                                        ascending=False)
    spreed_detail_df['is_domain'] = spreed_detail_df['rank'] == 1
    spreed_detail_df.drop(['rank'], axis=1, inplace=True)
    # spreed_detail_df = spreed_detail_df[spreed_detail_df.volume > 10]
    print(spreed_detail_df)
    target_client = py.MongoClient(target_url)
    target_client.get_database('share_db').get_collection("spreed_code").delete_many({})
    target_client.get_database('share_db').get_collection("spreed_code").insert_many(
        spreed_detail_df.to_dict(orient='records'))


def update_spreed_config():
    client = py.MongoClient(target_url)
    config_collection = client.get_database('share_db').get_collection('sp_symbol_config')
    collection = client.get_database('share_db').get_collection('spreed_code')
    results = collection.aggregate([
        {'$group': {"_id": '', 'trade_date': {"$max": '$trade_date'}}}])
    max_trade_date = '2023-07-20'
    for result in results:
        max_trade_date = result['trade_date']
    results = collection.find({'trade_date': max_trade_date}, {'_id': 0})
    insert_date_list = list()
    for result in results:
        insert_date_list.append({
            "Categroy": "TBar",
            "Code": result['spreed_code'],
            "Exchange": "XYD",
            "HangRatio": 0.1,
            "Multi": 10,
            "Name": result['spreed_symbol'],
            "PTick": 1,
            "SymbolA": result['first_leg'],
            "SymbolA_Direction": 1,
            "SymbolA_Multi": 1,
            "SymbolB": result['second_leg'],
            "SymbolB_Direction": 2,
            "SymbolB_Multi": 1,
            "VolumeRatio": 0.3,
            "formula": "SymbolA-SymbolB"
        })
    if len(insert_date_list) > 80:
        config_collection.delete_many({})
        config_collection.insert_many(insert_date_list)


def update_aio_butterfly_product():
    mysql_client = mysql.connector.connect(**mysql_client_config)
    client = py.MongoClient(target_url)
    collection = client.get_database('share_db').get_collection('spreed_code')
    results = collection.aggregate([
        {'$group': {"_id": '', 'trade_date': {"$max": '$trade_date'}}}])
    max_trade_date = '2023-07-20'
    for result in results:
        max_trade_date = result['trade_date']
    results = collection.find({'trade_date': max_trade_date}, {'_id': 0})
    insert_date_list = list()
    prod_id_list = []
    prod_seq = 0
    for result in results:
        insert_date_list.append({
            'prod_id': prod_seq, 'prod_type': 'private', 'symbol': result['spreed_code'],
            'first_symbol': result['first_leg'], 'second_symbol': result['second_leg'],
            'first_ratio': 1, 'second_ratio': 1, 'status': 'enable'
        })
        prod_id_list.append(prod_seq)
        prod_seq += 1
    mysql_delete_date(mysql_client, 'delete from t_butterfly_product')
    insert_data_frame(mysql_client, pd.DataFrame(insert_date_list), 't_butterfly_product')
    mysql_delete_date(mysql_client, 'delete from t_butterfly_product_user_ref')
    prod_ref_data_list = list()
    for prod_id in prod_id_list:
        prod_ref_data_list.append({
            'user_name': 'yangtao', 'prod_name': '测试', 'prod_id': prod_id, 'status': 'enable'
        })
    insert_data_frame(mysql_client, pd.DataFrame(prod_ref_data_list), 't_butterfly_product_user_ref')


if __name__ == '__main__':
    spreed_domain_update()
    update_spreed_config()
    update_aio_butterfly_product()
