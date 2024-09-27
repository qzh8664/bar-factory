import pandas as pd
import os
import shutil

base_path = '/data1/tick_data'
dir_list = os.listdir(os.path.join(base_path, 'tick_csv'))
for dir_file in dir_list:
    if dir_file < '2019':
        continue
    for file in os.listdir(os.path.join(base_path, 'tick_csv', dir_file)):
        if file.endswith('.csv'):
            if not os.path.exists(os.path.join(base_path, 'sorted_tick_csv', dir_file)):
                os.makedirs(os.path.join(base_path, 'sorted_tick_csv', dir_file), exist_ok=True)
            if os.path.exists(os.path.join(base_path, 'sorted_tick_csv', dir_file, file)):
                continue
            print(f'process file:{file}')
            if not (file.startswith('tick_feather_') or file.startswith('tq_tick_info_')):
                src = os.path.join(base_path, 'tick_csv', dir_file, file)
                dest = os.path.join(base_path, 'sorted_tick_csv', dir_file, file)
                shutil.copy(src, dest)
                continue
            if file.startswith('tick_feather_'):
                new_column_names = ['code', 'datetime', 'last_price', 'open', 'volume', 'open_interest',
                                    'money', 'ask_price', 'bid_price', 'ask_volume', 'bid_volume']
                df = pd.read_csv(os.path.join(base_path, 'tick_csv', dir_file, file),
                                 names=new_column_names)
            else:
                df = pd.read_csv(os.path.join(base_path, 'tick_csv', dir_file, file))
            df.sort_values(by=['datetime', 'code'], inplace=True)
            df.to_csv(os.path.join(base_path, 'sorted_tick_csv', dir_file, file), index=False)

# os.path.join(base_path, 'tq_tick_info_20240328.csv')
# df = pd.read_csv(os.path.join(base_path, 'tq_tick_info_20240328.csv'))
# df.sort_values(by=['datetime', 'code'], inplace=True)
# df.to_csv(os.path.join(base_path, 'tq_tick_info_20240328.csv_1'), index=False)
