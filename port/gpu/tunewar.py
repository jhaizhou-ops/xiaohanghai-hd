"""关着“平时的曲子”打一仗再回海上，每首曲子报是谁叫的、算哪种、那一刻有没有声：tunewar.py 输出目录 几秒。37 号城外一读进来城先开炮，自己的船往外脱离，出了战场回航行"""
import os,re,shutil,sys,time;from pathlib import Path;import numpy as np
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True)
def 走(关):
    d=O/f'关{关}';(d/'voyage').mkdir(parents=True);shutil.copytree(H/'prep/围37旧/save',d/'voyage/save',ignore=shutil.ignore_patterns('save.lock'));f=d/'录音.pcm'
    g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='14.5',STREAM_LOG='1',NAV_LOG='1',VIEW_FREE='99999',RATE='1',AIR_OFF=关,TUNE_LOG='1',DM_AUDIO_DUMP=f.as_posix());L=g.log;t=time.time();见=0;战=False;回=0
    def say(w,s=.3):
        z=time.time()+12
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
        (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    def 响(k=3):x=np.fromfile(f,'<i2').astype(float)[-int(k*96000):] if f.exists() else np.zeros(0);return float(np.sqrt((x**2).mean())) if len(x)>9600 else -1
    while time.time()-t<float(sys.argv[2]) and g.p.poll() is None:
        '[存档] 载入' in L() and say('key 13 .08',.2);g.tap('A',.4);time.sleep(.5);x=L()
        if not 战 and 'SIEGE port' in x:战=time.time();print('开打',flush=True)
        c=re.findall(r'\[曲子\] .*|\[海上\] (?:曲|场合|静音).*',x)
        for l in c[见:]:time.sleep(3.2);print(f'  {time.time()-t:5.0f} 秒　{l}　近三秒响度 {响():.0f}',flush=True)
        见=len(c)
        if 战 and '场合' in ' '.join(c) and re.search(r'场合 \d→0',c[-1]+' '.join(c[-4:])):
            回=回 or time.time()
            if time.time()-回>25:break
    print('关着平时的' if 关=='1' else '都放','程序',g.p.poll(),'最后响度',f'{响():.0f}',[l[:120] for l in L().splitlines() if '[崩]' in l]);g.p.kill();g.p.wait()
for 关 in('1','0'):走(关)
print('走完')
