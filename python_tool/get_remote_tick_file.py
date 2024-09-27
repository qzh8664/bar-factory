import paramiko

# paramiko 在python中直接使用ssh协议对远程服务器执行操作,而无须通过ssh命令.
# 包含两个核心组件：SSHClient和SFTPClient
# SSHClient的作用类似于Linux的ssh命令，是对SSH会话的封装，该类封装了传输(Transport)，通道(Channel)及SFTPClient建立的方法(open_sftp)，通常用于执行远程命令。
# SFTPClient的作用类似与Linux的sftp命令，是对SFTP客户端的封装，用以实现远程文件操作，如文件上传、下载、修改文件权限等操作
# ftplib是封装了FTP方法和类的库

# -*- coding:utf-8 -*-
import paramiko as pm
import datetime as dt
import os
import stat
import sys

# 定义下载文件的日期范围
# 前一天零点, yyyymmdd
yesterday = (dt.datetime.now() - dt.timedelta(days=1000)).strftime('%Y%m%d')

# 今天零点, yyyymmdd
# today = dt.datetime.now().strftime('%Y%m%d')
# 测试 +1天
today = (dt.datetime.now() + dt.timedelta(days=100)).strftime('%Y%m%d')
# today = dt.datetime.now().strftime('%Y%m%d')
print(111133)
# 获取transport传输实例, sftp服务器 ip + 端口号
tran = pm.Transport(('192.168.1.26', 22))
print(111133333)
# 连接ssh服务器, user + password
tran.connect(username='lyl', password='lylsh')
# 获取sftp实例
print(1111)
sftp = pm.SFTPClient.from_transport(tran)
print(22)

def getRemoteFiles(remoteDir):
    # 加载sftp服务器文件对象(根目录)
    filesAttr = sftp.listdir_attr(remoteDir)
    try:
        # foreach遍历
        for fileAttr in filesAttr:
            # 文件最后修改时间, 精确到天yyyymmdd
            file_dt = dt.datetime.fromtimestamp(
                fileAttr.st_mtime).strftime('%Y%m%d')
            # 判断该文件是否在下载时间范围内, 昨天零点=< dt < 今天零点
            if file_dt >= yesterday and file_dt < today:
                # 判断是否为目录
                if stat.S_ISDIR(fileAttr.st_mode):
                    # 1.当是文件夹时
                    # 计算子文件夹在ftp服务器上的路径
                    son_remoteDir = remoteDir + '/' + fileAttr.filename
                    # 生成器, 迭代调用函数自身
                    yield from getRemoteFiles(son_remoteDir)
                else:
                    # 2.当是文件时
                    # 生成器, 添加"路径+文件名"到迭代器"
                    yield remoteDir + '/' + fileAttr.filename
    except Exception as e:
        print('getAllFilePath exception:', e)


# 远程目录remoteDir文件下载保存到本地目录localDir
def download_file(localDir, remoteDir):
    # 记录下载开始时间
    dt_start = dt.datetime.now()
    print('................. {} 开始下载!..................\n'.format(dt_start))

    # 判断输入的本地目录是否存在
    if not os.path.exists(localDir):
        # 若本地目录不存在,则创建该目录
        os.makedirs(localDir)

    # 实例化生成器, 获取sftp指定目录下的所有文件路径
    files = getRemoteFiles(remoteDir)

    # foreach遍历
    for file in files:
        # 要下载的远程文件, 本地时路径+文件名
        remoteFileName = file
        # 定义下载保存到本地时的路径+文件名
        localFileName = os.path.join(localDir, file.split('/')[-1])

        try:
            # 下载文件, 本地已有同名文件则覆盖
            sftp.get(remoteFileName, localFileName)
            print('sftp服务器文件 {} 下载成功!\n该文件保存本地位置是 {} !\n'.format(
                remoteFileName, localFileName))
        except Exception as e:
            print('%s下载出错!:\n' % (remoteFileName), e)
            # 下载失败, 关闭连接
            sftp.close()

    # 下载成功, 关闭连接
    sftp.close()

    # 记录下载结束时间
    dt_end = dt.datetime.now()
    print('..................... {} 下载完成!..................'.format(dt_end))
    # 记录下载时长
    dt_long = dt_end - dt_start
    print('................ 本次下载共用时间 {} !...............\n'.format(dt_long))


# 1. 手动测试下载
# remoteDir = hanwu@webank.com
# 记录下载开始时间
print('begin download_file')
download_file('/sdb_data/tick_data/tick_csv/2023/', '/data/tick_csv/2023/')

# 2.封装程序入口
# if __name__ == '__main__' :
#     if ( len(sys.argv) != 3 ):  # sys.argv[0]是程序名, 所以 参数个数+1
#         print( '参数错误! 程序{}应该输入2个参数, 您输入了{}个!'.format(sys.argv[0], len(sys.argv)) )
#         # 参数个数错误, 退出程序
#         sys.exit(0)
#     else:
#         # sys.argv[0] 程序文件名, 参数从[1]开始
#         localDir = sys.argv[1]
#         remoteDir = sys.argv[2]

# 执行下载程序
#         download_file(localDir,remoteDir)
