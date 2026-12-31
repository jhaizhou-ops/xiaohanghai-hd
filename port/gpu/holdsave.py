"""别的程序（杀毒、同步盘）占着存档文件时自动存：holdsave.py 输出目录。酒馆里花钱惹出自动存，占住正本里那一格三十秒，看报没报、玩家看得到什么；松手以后看下一回真存上没有，正本是不是整份、钱对不对"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();g=T.Game(O,2,STREAM_LOG='1',HP_TEST='gold 900000;go');w=T.Walk(g);坏=0
def ok(n,k,*a):global 坏;坏+=not k;print('过　' if k else '不对',n,*a,flush=True)
def 数(x):return len(re.findall(x,g.log()))
try:
    T.arrive(g,50,0);time.sleep(4);s=O/'voyage/save';格=max((p for p in s.iterdir() if 'slot' in p.name),key=lambda p:p.stat().st_mtime);      # 自动存的那一格：眼下最新的
    前=格.read_bytes();成=数('save commit #');print('占住',格.name,'已提交',成,flush=True)
    f=格.open('rb');t0=time.time()
    for _ in range(3):
        w.crew();time.sleep(2)
    time.sleep(max(0,24-(time.time()-t0)));runwin_.snap(g.p.pid,O/'占着.png');红=re.findall(r'\[RED\][^\n]{0,80}',g.log());ok('占着：没存成，日志报了',数('save commit #')==成 or any('没' in x for x in 红),[x for x in 红 if '欠料' not in x][:4],'提交',数('save commit #'));ok('占着：正本那一格没动',(f.seek(0),f.read())[1]==前 and 格.exists());ok('占着：游戏照走',g.p.poll() is None);f.close();成2=数('save commit #');时=time.time()
    while time.time()-时<45 and 数('save commit #')<=成2:time.sleep(.3)
    ok('松手：没人再动，自己又存上了',数('save commit #')>成2,f'{time.time()-时:.1f} 秒');time.sleep(1);钱=re.findall(r'\[账本\] 存 .* 钱 (\d+)',g.log())[-1:];ok('松手：正本换成新的一份',格.exists() and 格.read_bytes()!=前,'钱',钱,'旁边',sorted(p.name for p in s.parent.iterdir() if p.name.startswith('save')))
except BaseException as e:坏+=1;print('没走完',repr(e)[:300]);g.p.poll() is None and runwin_.snap(g.p.pid,O/'坏.png')
finally:
    print([l[:130] for l in g.log().splitlines() if '没存上' in l or '没换成' in l][:5]);g.p.kill()
print('不对',坏);print('走完')
