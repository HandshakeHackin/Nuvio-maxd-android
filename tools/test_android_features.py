#!/usr/bin/env python3
"""Exercise the actual Android dispatcher with isolated guest configuration."""
import base64,json,pathlib,subprocess,tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
def main():
 with tempfile.TemporaryDirectory() as temp:
  process=subprocess.Popen([str(ROOT/'build/host-core/nuvio_core_cli')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True)
  count=0
  def call(command,arguments=None,ok=True):
   nonlocal count
   count+=1;process.stdin.write(json.dumps({'command':command,'arguments':arguments or {}})+'\n');process.stdin.flush();response=json.loads(process.stdout.readline());assert response['ok']==ok,(command,response);return response.get('result')
  try:
   call('init',{'dataDir':temp,'assetsDir':str(ROOT/'app/src/main/assets/core'),'caBundle':'/etc/ssl/certs/ca-certificates.crt'})
   call('settings.save',{'settings':{'gain':125,'menuLanguage':'de'}})
   call('resume.put',{'id':'owned','state':{'position':123}})
   call('watched.set',{'videoId':'tt11','watched':True})
   call('live.preferences.save',{'preferences':{'free_tv_enabled':True}},False)
   call('live.preferences.save',{'preferences':{'free_tv_enabled':True,'free_tv_disclaimer_version':1,'free_tv_countries':['us','uk'],'playlist_refresh_hours':3}})
   sources=call('live.sources');assert sources[0]['id']=='builtin-all-tv' and any(v['id']=='builtin-free-tv' for v in sources)
   call('live.preferences.save',{'preferences':{'playlist_refresh_hours':2}},False)
   call('live.preferences.save',{'preferences':{'free_tv_enabled':False}})
   imported=call('live.import',{'playlist':'#EXTM3U\n#EXTINF:-1 group-title="News",Owned channel\nhttps://owned.invalid/live.m3u8\n','name':'Private import'})
   rows=call('live.channels',{'source':imported['id']})['channels'];assert len(rows)==1
   call('live.channel.edit',{'source':imported['id'],'editKey':rows[0]['editKey'],'name':'My news','hidden':True})
   assert call('live.channels',{'source':imported['id']})['channels']==[]
   assert call('live.channels',{'source':imported['id'],'showHidden':True})['channels'][0]['name']=='My news'
   call('live.channel.edit',{'source':imported['id'],'editKey':rows[0]['editKey'],'hidden':False})
   combined=call('live.channels',{'source':'builtin-all-tv'})['channels'];assert len(combined)==1 and combined[0]['source']==imported['id']
   call('live.favorite',{'source':imported['id'],'id':rows[0]['id']})
   assert call('live.channels',{'source':'builtin-all-tv','group':'Favorites'})['total']==1
   call('live.channels',{'source':imported['id'],'group':'News'})
   assert call('live.channels',{'source':imported['id']})['group']=='News'
   call('playback.active',{'active':True});assert call('live.refresh')['deferred']
   call('playback.active',{'active':False})
   meta={'id':'tt200','type':'series','name':'Fixture','videos':[{'id':'tt200:1:1','season':1,'episode':1,'released':'2020-01-01'},{'id':'tt200:1:2','season':1,'episode':2,'released':'2199-01-01'}]}
   args={'meta':meta,'season':1,'watched':True}
   preview=call('title.batch.preview',args);assert preview['count']==1
   call('title.batch.apply',{**args,**preview,'count':2},False)
   call('title.batch.apply',{**args,**preview});assert call('watched')['tt200:1:1'] is True
   call('title.membership',{'item':{'_id':'tt200','type':'series','name':'Fixture'},'add':True})
   assert any(v['_id']=='tt200' and not v['removed'] for v in call('library',{'sync':False}))
   backup=call('backup.export',{'passphrase':'fixture-secret-passphrase'})['data'];assert len(base64.b64decode(backup))>52
   call('backup.export',{'passphrase':'short'},False)
   call('settings.save',{'settings':{'gain':50}})
   call('resume.put',{'id':'owned','state':{'position':789}})
   call('watched.set',{'videoId':'tt200:1:1','watched':False})
   call('backup.import',{'passphrase':'wrong-passphrase','data':backup},False);assert call('settings')['gain']==50
   call('backup.import',{'passphrase':'fixture-secret-passphrase','data':backup})
   assert call('settings')['gain']==125
   assert call('resume.get',{'id':'owned'})['position']==789
   assert call('watched')['tt200:1:1'] is False
   assert call('live.channels',{'source':imported['id'],'showHidden':True})['channels'][0]['name']=='My news'
   assert call('sports.events')['enabled'] is False
   assert len(call('sports.leagues'))>10
   call('live.add',{'source':{'name':'Invalid portal','type':'stalker','url':'https://portal.invalid','mac':'invalid'}},False)
   print(f'PASS Android 1.0.1.4 features: {count} dispatcher calls; consent, origin routing, favorites, channel edits, remembered groups, refresh deferral, bulk history, membership, encrypted private playlist backup and non-destructive restore')
  finally:
   process.stdin.close();process.wait(timeout=20)
if __name__=='__main__':main()
