from datetime import datetime

import pandas as pd
import os

FILE_NAME = '/sdb_data/tick_data/2022.ftr'
# BASE_DIR = '/data1/fundadb/'
# BASE_DIR = '/home/lyl/fundadb/'
# STEP = 1000
# list_dirs = os.listdir(BASE_DIR)
df = pd.read_feather(FILE_NAME)
# df_err = df[df.money > 184467440737094636]
# print(df_err)
# print(df_err.shape)
df_err = df[df.money > 1844674407370946]
print(df_err)
print(df_err.shape)

