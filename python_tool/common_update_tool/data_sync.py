import datetime
import traceback

import pymongo
from ..common.feishu import FeiShuService, NoticeTYPE


def volume_bar_sync(logger):
    def divide_list_equally(input_list, n):
        # 计算每个子列表的长度，向上取整
        k, m = divmod(len(input_list), n)
        return [input_list[i * k + min(i, m):(i + 1) * k + min(i + 1, m)] for i in range(n)]

    feishu_service = FeiShuService('https://open.feishu.cn/open-apis/bot/v2/hook/3aa0e99a-c311-414a-b806-37f2f99c915c')
    try:
        logger.info('sync volume_bar')
        cur = datetime.datetime.now() + datetime.timedelta(days=-15)
        source_url = 'mongodb://xyd_quant:9hYiAs21@172.29.220.149:27017/admin'
        target_url_list = ['mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27019',
                           'mongodb://admin:zkagGYrmY7DL@113.44.68.125:9090']
        source_client = pymongo.MongoClient(source_url)
        source_collection = source_client.get_database('share_db').get_collection('fu_windows_min_bar')
        ret = source_collection.aggregate([
            {
                '$match': {'trade_date': {'$gte': cur.strftime('%Y-%m-%d')}}
            },
            {
                '$group': {'_id': "max", 'max_trade_date': {'$max': "$trade_date"}}
            }
        ])
        max_trade_date = list(ret)[0]['max_trade_date']
        # bar_list = list(source_collection.find({'trade_date': max_trade_date}))
        # if len(bar_list) < 40000:
        #     logger.info('volume_bar从生产取数据异常')
        #     return
        # sub_bar_lists = divide_list_equally(bar_list, int(len(bar_list) / 5000))
        # for target_url in target_url_list:
        #     target_client = pymongo.MongoClient(target_url)
        #     target_collection = target_client.get_database('share_db').get_collection('volume_bar')
        #     target_collection.delete_many({'trade_date': max_trade_date})
        #     for sub_bar_list in sub_bar_lists:
        #         target_collection.insert_many(sub_bar_list)
        #     target_client.close()
        logger.info('sync fu_windows_min_bar')
        target_url_list = ['mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27019',
                           'mongodb://admin:zkagGYrmY7DL@113.44.68.125:9090']
        tbar_collection = source_client.get_database('share_db').get_collection('fu_windows_min_bar')
        bar_list = list(tbar_collection.find({'trade_date': max_trade_date}))
        if len(bar_list) < 40000:
            feishu_service.fei_shu_text(f'fu_windows_min_bar从生产取数据异常',
                                        'fu_windows_min_bar从生产取数据异常', NoticeTYPE.WARNING)
            logger.info('fu_windows_min_bar从生产取数据异常')
            return
        sub_bar_lists = divide_list_equally(bar_list, int(len(bar_list) / 5000))
        for target_url in target_url_list:
            target_client = pymongo.MongoClient(target_url)
            target_collection = target_client.get_database('share_db').get_collection('fu_windows_min_bar')
            target_collection.delete_many({'trade_date': max_trade_date})
            for sub_bar_list in sub_bar_lists:
                target_collection.insert_many(sub_bar_list)
            target_client.close()
        logger.info('sync volume_bar_split_tick')
        target_url_list = ['mongodb://root:gpxuB5n70QH25iCP@127.0.0.1:27019',
                           'mongodb://admin:zkagGYrmY7DL@113.44.68.125:9090']
        tbar_collection = source_client.get_database('share_db').get_collection('volume_bar_split_tick')
        bar_list = list(tbar_collection.find({'trade_date': max_trade_date}))
        if len(bar_list) < 40000:
            return
        sub_bar_lists = divide_list_equally(bar_list, int(len(bar_list) / 5000))
        for target_url in target_url_list:
            target_client = pymongo.MongoClient(target_url)
            target_collection = target_client.get_database('share_db').get_collection('volume_bar_split_tick')
            target_collection.delete_many({'trade_date': max_trade_date})
            for sub_bar_list in sub_bar_lists:
                target_collection.insert_many(sub_bar_list)
            target_client.close()
        source_client.close()
    except:
        logger.info(traceback.format_exc())
        feishu_service.fei_shu_text(f'vbar同步异常',
                                    traceback.format_exc(), NoticeTYPE.WARNING)
        logger.info('同步异常')
