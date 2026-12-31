"""真游戏存到一半强关：killwin.py 航程目录（放哪个盘上就验哪个盘） 几回 [起头的航程]。进城以后一口气存几十格，随机时刻强关；再从标题开，要读得出最近一格、正本里每个文件大小都对、旁边不剩半截的。末了 DM_TEST_FS_KILLAT 把提交的六步各断一回"""
import os,random,re,shutil,sys,time;from pathlib import Path
from runwin_ import townwalk as T,HERE
V=Path(sys.argv[1]).resolve();N=int(sys.argv[2]);R=random.Random(3);O=HERE/'强关';shutil.rmtree(O,ignore_errors=True);O.mkdir();错=0;毫=[]
shutil.rmtree(V,ignore_errors=True);V.mkdir(parents=True);len(sys.argv)>3 and shutil.copytree(sys.argv[3],V,dirs_exist_ok=True,ignore=shutil.ignore_patterns('save.lock'))
def game(n,**e):
    d=O/n;d.mkdir(exist_ok=True);(d/'voyage').mkdir(exist_ok=True);return T.Game(d,2,SEA_VOYAGE=V.as_posix(),TOWN_TEST='',TITLE_FIRST='1',OPENING='0',ORIGIN='50',**e)
def load(g,t=120):
    end=time.time()+t
    while time.time()<end and g.p.poll() is None:
        q=g.log()
        if '[存档] 载入' in q and re.search(r'\[账本\] (起来|上街)',q):return True
        '[存档] 载入' in q or g.tap('A',.2);time.sleep(.2)
    return False
新=os.environ.get('DM_SAVE_TIELESS')=='1'          # 留着上一夹那条路：save.new 常在，也没有 drop 这一步
def sound():                                                 # 正本：每份档都是整的，旁边只有副本和锁
    s=V/'save';bad=[f.name for f in s.iterdir() if (re.match(r'(sc|tc)_slot',f.name) and f.stat().st_size!=107520) or not f.stat().st_size and not re.match(r'\w+_\d\d$',f.name)] if s.is_dir() else ['正本没了'];left=[x.name for x in V.iterdir() if x.name.startswith('save') and x.name not in('save','save.work','save.lock','save.homeport',*(['save.new'] if 新 else []))];return bad,left
many=';'.join(f'save {3+k%30}' for k in range(120))
for k in range(N):
    g=game('存',HP_TEST=many+';go');end=time.time()+90;ok=False;want=R.randint(1,60)      # 一进城就一口气存，存到第几回上动手也随机
    while time.time()<end and g.p.poll() is None:
        q=g.log()
        if '[存档] 载入' not in q:g.tap('A',.2);continue
        if q.count('save commit #')>=want:ok=True;break
        time.sleep(.005)
    time.sleep(R.random()*.12);g.p.kill();g.p.wait();q=g.log();毫+=[int(x)/1000 for x in re.findall(r'save commit #\d+: (\d+) us',q)];断=[x.name for x in V.iterdir() if x.name in('save.new','save.swap')]
    h=game('再开',HP_TEST='report;go');ok2=load(h);time.sleep(2);h.p.kill();h.p.wait();bad,left=sound();红=[l[:120] for l in h.log().splitlines() if 'RED' in l and '欠料' not in l][:2]
    if not(ok and ok2) or bad or left:错+=1
    print('过　' if ok and ok2 and not bad and not left else '不对',f'第 {k+1} 回：断的时候旁边有 {断}，再开{"读得出" if ok2 else "读不出"}',bad[:4],left,红,flush=True)
for at in('wipe','clone','flush','swap','above',*(()if 新 else('drop',))):
    g=game('断'+at,HP_TEST=many+';go',DM_TEST_FS_KILLAT=at);end=time.time()+60
    while '[存档] 载入' not in g.log() and time.time()<end and g.p.poll() is None:g.tap('A',.2)
    try:码=g.p.wait(40)
    except Exception:码='没断';g.p.kill();g.p.wait()
    h=game('再开',HP_TEST='report;go');ok2=load(h);time.sleep(2);h.p.kill();h.p.wait();bad,left=sound();错+=not ok2 or bool(bad) or bool(left);print('过　' if ok2 and not bad and not left else '不对',f'断在 {at}（退出码 {码}），再开{"读得出" if ok2 else "读不出"}',bad[:4],left,flush=True)
毫.sort();print(f'强关错 {错}；提交 {len(毫)} 回，中位 {毫[len(毫)//2]:.0f} 毫秒，九成以内 {毫[len(毫)*9//10]:.0f}，最慢 {毫[-1]:.0f}；{len(list((V/"save").iterdir()))} 个文件' if 毫 else f'强关错 {错}');print('走完',flush=True)
