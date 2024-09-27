from __future__ import print_function
import mysql.connector
import psutil  # 进程运行情况
import platform  # 包含系统信息查询函数
import os
import psutil
import csv
import logging
import pandas as pd
import numpy as np

mysql_config = {
    'host': "172.10.19.26",
    'port': 3307,
    'user': "root",
    'password': "92rU4QGqMus6eEoZ",
    'database': "ctp"}


#
# # 硬件信息
class server_info:
    mem_free = 0
    mem_used = 0
    mem_per = 0
    cpu_count = 0
    cpu_percent = 0
    mem_total = 0
    disk_info_dict = dict()
    host_name = platform.node()

    def __init__(self):
        self.db_client = mysql.connector.connect(**mysql_config)
        svmem = psutil.virtual_memory()
        self.mem_total = round(svmem.total / (1024 ** 3), 2)  # 系统内存总数
        self.cpu_count = psutil.cpu_count()  # cpu核数
        self.host_name = platform.node()  # 电脑名称

    def calc_cpu_info(self):
        svmem = psutil.virtual_memory()
        self.mem_used = max(round(svmem.used / (1024 ** 3), 2), self.mem_used)  # 内存已使用
        self.mem_free = max(round(self.mem_total - self.mem_used, 2), self.mem_free)  # 内存空闲大小
        self.mem_per = max(svmem.percent, self.mem_per)  # 内存使用率

        self.cpu_percent = psutil.cpu_percent()
        partitions = psutil.disk_partitions()
        for partition in partitions:
            stinfo = os.statvfs(partition.mountpoint)
            st_info = round(stinfo.f_bsize * stinfo.f_blocks / 1024 / 1024 / 1024, 2)  # 获取磁盘大小
            st_free_info = round(stinfo.f_bavail * stinfo.f_frsize / 1024 / 1024 / 1024, 2)  # 磁盘剩余大小
            if st_info > 100:
                self.disk_info_dict[partition.mountpoint] = {'percent': psutil.disk_usage(partition.mountpoint).percent,
                                                             'free': st_free_info,
                                                             'total': st_info}

    def dump_to_db(self):
        pass

    def insert_dict(self, insert_list: list, table_name):
        if len(insert_list) == 0:
            return
        keys = insert_list[0].keys()
        key_sql = ','.join(keys)
        value_sql = ','.join(['%s'] * len(keys))
        values = [list(item.values()) for item in insert_list ]
        insert_sql = 'insert into %s (%s) values (%s) on duplicate key update' % (table_name, key_sql, value_sql)
        update_str = ','.join([" {key} = values({key})".format(key=key) for key in keys])
        insert_sql += update_str
        # 提交数据库操作
        try:
            cursor = self.db_client.cursor()
            cursor.executemany(insert_sql, values)
            self.db_client.commit()
        except Exception as e:
            print(f'on_db_insert error{repr(e)}')

    def insert_data_frame(self, df, table_name):
        keys = df.keys()
        values = df.values.tolist()
        if len(values) == 0:
            return

        key_sql = ','.join(keys)
        value_sql = ','.join(['%s'] * df.shape[1])

        # !important构建Sql语句，若主键数据存在，则_替换_要替换的。
        insert_sql = 'insert into %s (%s) values (%s) on duplicate key update' % (table_name, key_sql, value_sql)
        update_str = ','.join([" {key} = values({key})".format(key=key) for key in keys])
        insert_sql += update_str
        print(insert_sql)
        print(values)
        # 提交数据库操作
        try:
            pass
            # cursor = self.db_client.cursor()
            # cursor.executemany(insert_sql, values)
            # self.db_client.commit()
        except Exception as e:
            print(f'on_db_insert error{repr(e)}')


def process_list():
    pids = []
    for subdir in os.listdir('/proc'):
        if subdir.isdigit():
            pids.append(subdir)
    return pids


def processInfo():
    """
    获取全部进程信息
    :return: list
    """
    filename = open('./进程信息' + '.csv', 'a', newline='', encoding='utf-8')
    csv_write = csv.writer(filename, dialect='excel')
    heard = ['进程编号', '进程名称', '执行路径', '当前路径', '启动命令', '父进程ID', '父进程', '状态', '进程用户名', '进程创建时间', '终端', '执行时间', '内存信息',
             '打开的文件', '相关网络连接', '线程数', '线程', '环境变量', ]
    csv_write.writerow(heard)

    # 定义一个获取进程属性的方法
    def getProperty(process, pro: str):
        try:
            ret = eval('process.' + pro)()
        except Exception as e:
            return ''
        return ret

    pids = psutil.pids()

    output = {}
    for pid in pids:
        print(pid)
        usar = []
        try:
            process = psutil.Process(pid)
            parent = getProperty(process, 'parent')
            if parent is str or parent is None:
                parentName = ''
            else:
                parentName = parent.name()
            output[pid] = {
                '进程编号': pid,
                '进程名称': process.name(),
                '执行路径': getProperty(process, 'exe'),
                '当前路径': getProperty(process, 'cwd'),
                '启动命令': getProperty(process, 'cmdline'),
                '父进程ID': process.ppid(),
                '父进程': parentName,
                '状态': process.status(),
                '进程用户名': getProperty(process, 'username'),
                '进程创建时间': process.create_time(),
                '终端': getProperty(process, 'terminal'),
                '执行时间': process.cpu_times(),
                '内存信息': process.memory_info(),
                '打开的文件': getProperty(process, 'open_files'),
                '相关网络连接': process.connections(),
                '线程数': process.num_threads(),
            }

        except Exception as result:
            print(result)

    return output


def disk_info():
    # partitions = psutil.disk_partitions()
    # for partition in partitions:
    io_counters = psutil.disk_io_counters(perdisk=False)
    print(f"Partition: [partition.device]")
    print(f"Read count: {io_counters.read_count}")
    print(f"write count: {io_counters.write_count}")
    print(f"Read bytes: {io_counters.read_bytes}")
    print(f"Write bytes: {round(io_counters.write_bytes)}")


if __name__ == '__main__':
    df10 = pd.DataFrame({'A': ['foo', 'bar', 'foo', 'bar',
                               'foo', 'bar', 'foo', 'foo'],
                         'B': ['one', 'one', 'two', 'three',
                               'two', 'two', 'one', 'three'],
                         'C': np.random.randn(8),
                         'D': np.random.randn(8)})
    info = server_info()
    info.insert_data_frame(df10, 'ddd')
    info.insert_dict(df10.to_dict('records'), 'ddd')
