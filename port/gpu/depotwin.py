"""停过补给站以后出海，海图开收十回：depotwin.py 输出目录 存档夹 站号…。摆法照 main/qa/海图/补给站.py：先读一份海上的存档、存出航程文件，把“上一座停的”换成那处补给站，再开。0.1.4636–4707 一开就闪退（内测 某位玩家）"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();档=H/sys.argv[2];src=H/'src/main/qa/长跑/城里存.py';站们=[int(x) for x in sys.argv[3:]];坏=not 站们;os.environ.update(NAV_LOG='1',CHART_LOG='1')
def 局(名,站=None):
    sys.argv=[str(src),str(O/名),'存'];ns={'__file__':str(src),'__name__':'cun'};exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0],str(src),'exec'),ns);d=ns['d'];shutil.copytree(档,d/'voyage/save')
    if 站:t=(O/'航程').read_text();t=re.sub(r'^station .*\n','',t,flags=re.M);(d/'voyage/voyage').write_text(re.sub(r'^last .*\n',f'last {站}\n' if 站<121 else f'last 7\nstation {站}\n',t,flags=re.M))
    g=ns['titled']();ns['resume'](g);time.sleep(6);return g,d
def key(d,v,t):q=d/'r.tmp';q.write_text(f'key {v} .08\n');os.replace(q,d/'remote.txt');time.sleep(t)
g,d=局('先')
for _ in range(60):
    if (d/'voyage/voyage').exists():break
    time.sleep(.5)
g.p.kill();g.p.wait(200);shutil.copy(d/'voyage/voyage',O/'航程')
for 站 in 站们:
    g,d=局(f'站{站}',站);n=0
    for n in range(1,11):
        key(d,77,1.6)
        if n==1 and g.p.poll() is None:runwin_.snap(g.p.pid,O/f'站{站}.png')
        if g.p.poll() is None:key(d,77,.7)
        if g.p.poll() is not None:break
    x=g.log();t=(d/'voyage/voyage').read_text();was=(re.findall(r'^station (\d+)',t,re.M) or re.findall(r'^last (\d+)',t,re.M))[:1];开=len(re.findall(r'CHARTOPEN|CHARTREAD',x));ok=g.p.poll() is None and was==[str(站)] and 开>0;坏+=not ok;print('过　' if ok else '不对',f'停过 {站} 号补给站，海图开收 {n} 回，程序 {g.p.poll()}，记着停的是 {was}，海图开过 {开}',*re.findall(r'\[崩\].*',x)[:1],flush=True);g.p.poll() is None and g.p.kill();g.p.wait(200)
print('走了',len(站们),'座，不对',int(坏));print('走完',flush=True)
