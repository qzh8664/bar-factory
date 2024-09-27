import pymongo
import datetime
import pandas as pd

source_url = 'mongodb://root:gpxuB5n70QH25iCP@71.131.244.138:27018'
source_db = 'share_db'
collection = 'fu_minbar'

source_client = pymongo.MongoClient(source_url)
code_trade_count_list = list()
results = source_client[source_db][collection].aggregate(
    [{'$match': {'trade_date': {'$gt': '2016-04-01', '$lt': '2016-07-01'}}},
     {'$group': {
         '_id': {'trade_date': "$trade_date", 'code': "$code"},
         'count': {'$sum': 1}}}],
    allowDiskUse=True)
for result in results:
    code_trade_count_list.append({'trade_date': result['_id']['trade_date'], 'code': result['_id']['code'],
                                  'count': result['count']})
count_df = pd.DataFrame(code_trade_count_list)

results = source_client[source_db]['day_bar'].find({'trade_date': {'$gt': '2016-04-01', '$lt': '2018-07-01'}})
day_bar = pd.DataFrame(list(results))
day_bar.set_index(['code', 'trade_date'], inplace=True)
count_df.set_index(['code', 'trade_date'], inplace=True)
ff = count_df.join(day_bar, how='inner')
ff = ff[['count', 'volume']]
ff['avg'] = ff['volume'] // (ff['count'] / 5)

dominate_list = list()
dominate_collection = source_client.get_database('share_db').get_collection('dominate')
symbol_info_list = dominate_collection.find({})
for symbol_info in symbol_info_list:
    symbols = symbol_info['data']
    for detail in symbols:
        code = detail['std_code']
        start = detail['start']
        symbol = symbol_info['symbol']
        end = detail['end']
        if end is None:
            end = datetime.datetime.now().strftime('%Y-%m-%d')
        while start < end:
            dominate_list.append({'trade_date': start, 'code': code, 'symbol': symbol})
            temp = datetime.datetime.strptime(start, '%Y-%m-%d') + datetime.timedelta(days=1)
            start = temp.strftime('%Y-%m-%d')
dominate_df = pd.DataFrame(dominate_list)
dominate_df.set_index(['code', 'trade_date'], inplace=True)
ff = ff.join(dominate_df, how='inner')
ff.reset_index(inplace=True)
ff['year'] = ff['trade_date'].str[0:4]
ff = ff.sort_values(by="trade_date",ascending=True)
print(ff[ff['symbol'] == 'RB'])
ff = ff[['year', 'avg', 'symbol']]
groups = ff.groupby(by=[ff.year, ff.symbol]).mean()
groups.reset_index(inplace=True)
insert_collection = source_client.get_database('ctp_data').get_collection('symbol_volume_avg')
# insert_collection.insert_many(groups.to_dict('records'))

