"""真从标题出海，走着的时候给所有线程采样，抓“等别人放手”那半秒是谁攥着锁：seizewin.py 输出目录 秒数 [环境=值 …]。出 样.txt，拿 prof.py 样.txt 函数名 看"""
import os,re,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];O.mkdir(exist_ok=True);秒=float(sys.argv[2]);os.environ.update(x.split('=',1) for x in sys.argv[3:])
src=H/'src/main/qa/长跑/城里存.py';o=O/f'局{int(time.time())}';os.environ.update(HP_TEST='go;gold 900000;crew 90;keel 3;go',GPU=os.environ.get('GPU','NVIDIA'));sys.argv=[str(src),str(o),'存'];ns={'__file__':str(src),'__name__':'cun'};exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0],str(src),'exec'),ns);d=ns['d'];g=ns['town']();T.Walk(g).until('street',ask='B',t=60);time.sleep(3);g.p.kill();g.p.wait();g.out.close();(d/'log.txt').rename(d/'头一局.txt');os.environ['HP_TEST']='late;staff;'+''.join(f'own {k};' for k in range(97))+'go'
g=ns['titled']();ns['resume'](g);w=T.Walk(g);w.until('street',ask='B',t=60);w.sail('Right','Right','Right','Down');g.wait('TOWN asleep',0,60);end=time.time()+14
while time.time()<end:g.tap('A',.5)
f=d/'remote.txt';q=d/'r.tmp'
def say(*L):
    z=time.time()+20
    while f.exists() and time.time()<z:time.sleep(.05)
    q.write_text('\n'.join(L)+'\n');os.replace(q,f);time.sleep(.8)
say('key 77 .1','wait 2');[say('key 40 .1','wait .3') for _ in range(9)];runwin_.snap(g.p.pid,O/'选.png');say('key 13 .1','wait 2');say('key 86 .1','wait .5');time.sleep(6);runwin_.snap(g.p.pid,O/'走.png');at=len(g.log());样=O/'样.txt';q.write_text(f'prof {样.as_posix()} {秒}\n');os.replace(q,f);z=time.time()+秒+8;醒=0
while time.time()<z:                                         # 有话等人点就点掉，不然船一直停着
    n=g.log().count('[醒着]')
    if n>醒 or g.log()[-400:].count('logbook_say'):醒=n;g.tap('A',.3)
    time.sleep(.7)
runwin_.snap(g.p.pid,O/'末.png');x=g.log()[at:];码=g.p.poll();(O/'后.txt').write_text(x,encoding='utf-8')
等=[(int(a),int(b)) for a,b in re.findall(r'等别人放手 (\d+) 毫秒，自己画 (\d+) 毫秒',x)];print('程序',码,'等锁',len(等),'回',等[:20],'当值',x.count('[当值] 过'),'回','量拍',re.findall(r'\[量拍\] (.*)',x),re.findall(r'\[上屏\] [显照].*',g.log())[:6],'误拍',len(re.findall(r'^FRAME ',x,re.M)),'落盘',re.findall(r'save commit #\d+: (\d+) us',x)[:8],flush=True)
try:g.close()
except Exception:pass
for l in re.findall(r'\[显存\].*|\[启航\] 画质.*|\[占用\].*|\[崩\].*',g.log())[:14]:print('  '+l[:230],flush=True)
print('  全程等锁',[int(m) for m in re.findall(r'等别人放手 (\d+) 毫秒',g.log())][:40],flush=True)
print('  日子',re.findall(r'\[当值\] 过 (\d+) 格，日期 (\d+)',x)[-3:],flush=True)
print('走完',flush=True)
