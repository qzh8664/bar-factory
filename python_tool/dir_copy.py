import os
import paramiko


def copy_directory(remote_host, remote_user, remote_password, remote_dir, local_dir):
    # 创建SSH客户端
    ssh = paramiko.SSHClient()
    ssh.set_missing_host_key_policy(paramiko.AutoAddPolicy())

    try:
        # 连接到远程主机
        ssh.connect(remote_host, username=remote_user, password=remote_password)

        # 创建SFTP客户端
        sftp = ssh.open_sftp()

        # 复制目录
        def _copy_directory(remote_path, local_path):
            # 获取远程目录下的文件和子目录
            entries = sftp.listdir(remote_path)

            # 遍历目录下的每个条目
            for entry in entries:
                remote_entry_path = os.path.join(remote_path, entry)
                local_entry_path = os.path.join(local_path, entry)

                # 检查远程条目是否为目录
                if sftp.stat(remote_entry_path).st_mode & 0o170000 == 0o040000:
                    # 如果是目录，递归复制
                    os.makedirs(local_entry_path, exist_ok=True)
                    _copy_directory(remote_entry_path, local_entry_path)
                else:
                    # 如果是文件，下载到本地
                    sftp.get(remote_entry_path, local_entry_path)

        # 确保本地目录存在
        os.makedirs(local_dir, exist_ok=True)

        # 开始复制目录
        _copy_directory(remote_dir, local_dir)

    finally:
        # 关闭SFTP和SSH连接
        if sftp:
            sftp.close()
        if ssh:
            ssh.close()


# 调用函数
host = '192.168.1.43'
user = 'ubuntu'
password = 'root123.'
remote_d = '/sdb_data/tick_data/'
local_d = '/data/tick_data/'

copy_directory(host, user, password, remote_d, local_d)
