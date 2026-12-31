"""赫德拉姆长崎“铁皮船”那一仗（到港 58，对手 37）：靠港 → 剧情 → 船留在海上 → 开打。nagawin.py 输出目录 几局 [几个核，0 不限]
存档 长崎/save：停在 58 号港外，港归来岛家，所以剧情一翻脸，港和船队同时成了敌人"""
import ctypes,os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_
sys.path[:0]=[str(Path(__file__).resolve().parent)]
H=Path(__file__).resolve().parent;O=H/sys.argv[1];N=int(sys.argv[2]);C=int(sys.argv[3]) if len(sys.argv)>3 else 0;shutil.rmtree(O,ignore_errors=True);O.mkdir();R=[]
for k in range(N):
    d=O/str(k);(d/'voyage').mkdir(parents=True);shutil.copytree(H/'长崎/save',d/'voyage/save',ignore=shutil.ignore_patterns('save.lock'));[(d/x).write_text('') for x in('ctl.txt',)];f=d/'log.txt';rem=d/'remote.txt'
    e=dict({a:b for a,b in os.environ.items() if a not in('TOWN_TEST','HP_TEST')},GAME_HOME=(H/'home').as_posix(),REMOTE=str(rem),SILENT='1',DM_AUDIO_MUTE='1',SEA_VOYAGE=(d/'voyage').as_posix(),DM_CTL=(d/'ctl.txt').as_posix(),TITLE_FIRST='1',OPENING='0',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='18',STREAM_LOG='1',NAV_LOG='1',DUEL_DEMO='1',RATE='1',LAZY='0')
    p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);L=lambda:f.read_text(encoding='utf-8',errors='replace')
    if C:h=ctypes.windll.kernel32.OpenProcess(0x200|0x400,0,p.pid);ctypes.windll.kernel32.SetProcessAffinityMask(ctypes.c_void_p(h),ctypes.c_void_p((1<<C)-1))      # 只给几个核：机器慢的样子
    def say(w):
        q=d/'r.tmp';q.write_text(w+'\n')
        for _ in range(100):
            if not rem.exists():
                try:os.replace(q,rem);return
                except OSError:pass
            time.sleep(.02)
    def tap(b='A'):
        with (d/'ctl.txt').open('a') as o:o.write(b+'\n')
    def until(rx,t,act=None,every=.6):
        z=time.time()+t
        while time.time()<z:
            if re.search(rx,L(),re.M):return True
            if p.poll() is not None:return False
            act and act();time.sleep(every)
        return False
    t0=time.time();v='没起来'
    if until(r'\[账本\] (起来|上街)',150,lambda:'[存档] 载入' in L() or tap(),.4):
        v='没到剧情'
        def dock():tap();say('key 13 .08');time.sleep(.3);say('key 80 .08')
        if until('把船留在海上，对手 37',170,dock,.5):
            z=time.time();v='没碰上'
            if until(r'BATTLE97 opened|接战了还没造好',90,None,.1):
                v='开打了' if until('BATTLE97 opened',75,None,.2) else '卡死'
                if v=='开打了':time.sleep(5);say('shot NG_%d'%k);time.sleep(2)
    t=L();a=t[t.rfind('把船留在海上'):] if '把船留在海上' in t else '';R.append(v);print(k,v,f'{time.time()-t0:.0f} 秒',p.poll(),*[l[:110] for l in a.splitlines() if re.search(r'fort=|SAILS|BATTLE97|接战了|\[备战\]|\[RED\] \[备战|\[崩\]',l)],sep=' ｜ ',flush=True)
    p.kill()
    try:p.wait(60)
    except Exception:pass
print({x:R.count(x) for x in set(R)});print('走完',flush=True)
