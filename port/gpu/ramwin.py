"""守宝的海怪撞上船队，仗开不开得起来（内测 某位玩家 的另一半）：ramwin.py 输出目录 几局 [几个核]。摆法照 main/qa/长跑/先造错.py，LAG97=4,1 装作机器慢，旧程序这样必卡"""
import ctypes,os,re,shutil,sys,time;from pathlib import Path;from collections import Counter
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];N=int(sys.argv[2]);K=int(sys.argv[3]) if len(sys.argv)>3 else 0;shutil.rmtree(O,ignore_errors=True);O.mkdir();base=O/'怪';base.mkdir()
g=T.Game(base,2,HP_TEST='go;gold 90000;crew 100;oldmap 1 1;go');z=time.time()+120
while '[验] 交还' not in g.log() and time.time()<z:time.sleep(.5)
while '凑齐' not in g.log() and time.time()<z:g.tap('A',.8)
time.sleep(4);g.tap('Left',.9);T.Walk(g).sail('Right','Right','Right','Down');g.wait('TOWN asleep',max(0,g.log().rfind('[出海] 离开')),60);time.sleep(1);g.close();print('摆好了',flush=True);C=Counter()
for k in range(N):
    for 遍 in range(3):
        d=O/str(k);shutil.rmtree(d,ignore_errors=True);shutil.copytree(base,d);[(d/x).unlink(missing_ok=True) for x in('log.txt','ctl.txt','remote.txt')];g=T.Game(d,3,DUEL_DEMO='1',STREAM_LOG='1',CROWD104='1,60,285,1',**{'LAG97':os.environ.get('LAG97','4,1')});n=0;v='没碰上';z=time.time()+110
        if K:h=ctypes.windll.kernel32.OpenProcess(0x600,0,g.p.pid);ctypes.windll.kernel32.SetProcessAffinityMask(ctypes.c_void_p(h),ctypes.c_void_p((1<<K)-1))
        while time.time()<z and g.p.poll() is None:
            t=g.log()
            if 'BATTLE97 opened' in t:v='开打了';break
            if '接战了还没造好' in t:v='卡死'
            if re.search(r'^FLEET97 .*foes=[1-9]',t,re.M) and '接战了' not in t and n<8:
                n+=1;(d/'r.tmp').write_text('key 74 .08\n');os.replace(d/'r.tmp',d/'remote.txt');time.sleep(1.2)
            else:g.tap('A',.7)
        c=g.p.poll()
        if v=='开打了':time.sleep(4);runwin_.snap(g.p.pid,O/f'{k}.png')
        t=g.log();g.close()
        if v!='没碰上':break
    C[v]+=1;print(k,v,'程序',c,*[l[:90] for l in t.splitlines() if re.search(r'fort=\d|SAILS|BATTLE97|接战了|\[备战\]|\[崩\]',l)][:9],sep=' ｜ ',flush=True)
print(dict(C));print('走完',flush=True)
