import os
import pandas as pd
import pymongo as py

csv_path = 'D:/python_project/TqSDK_Data'
file_list = os.listdir(csv_path)

model_url = 'mongodb://root:gpxuB5n70QH25iCP@192.168.1.126:27018'
client = py.MongoClient(model_url)


def dump_to_mongo(file_name):
    df = pd.read_csv(os.path.join(csv_path, file_name),parse_dates=True)
    col_name_list = []
    exchange = df.columns[3].split('.')[0]
    code = df.columns[3].split('.')[1]
    for col in df.columns:
        name_sec = col.split('.')
        col_name_list.append(name_sec[-1])
    df.columns = col_name_list
    df['exchange'] = exchange
    df['code'] = code
    df['open_int'] = df['close_oi'] - df['open_oi']
    df['datetime'] = pd.to_datetime(df['datetime'])
    df.drop(columns=['datetime_nano', 'open_oi', 'close_oi'], inplace=True)
    os.remove(os.path.join(csv_path, file_name))
    return df.to_dict(orient='records')


if __name__ == '__main__':
    for file in file_list:
        try:
            if file.endswith('.csv'):
                df = dump_to_mongo(file)
                if len(df) > 0:
                    client.get_database('share_db').get_collection('tq_min_bar').insert_many(df)
        except Exception as e:
            print(e)
