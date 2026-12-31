"""海上五条最费的捏船，走真存档：craftsea.py 输出目录 [秒]。备档.py 造两份同样的档（五条盖伦不捏、五条都是“最费”），从标题读进来，1080P 窗口白天在外海量帧数、显存、占用"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T,M
H=Path(__file__).resolve().parent;O=H/sys.argv[1];秒=int(sys.argv[2]) if len(sys.argv)>2 else 25;shutil.rmtree(O,ignore_errors=True);O.mkdir()
f=M/'qa/捏船/备档.py';旧=sys.argv;sys.argv=[str(f),str(O/'档')];t0=f.read_text(encoding='utf-8').replace('time.time()+120','time.time()+300').replace('f.read_text()',"f.read_text(encoding='utf-8')");R=Path.read_text;Path.write_text_=Path.write_text
try:exec(compile(t0,str(f),'exec'),{'__name__':'__main__','__file__':str(f)})
except BaseException as e:print('备档没成',repr(e)[:300],flush=True)
sys.argv=旧
src=(H/'craftfps.py').read_text(encoding='utf-8');i=src.index('def 显存');ns={'sp':runwin_.run_ and __import__('subprocess'),'re':re};exec(src[i:src.index('for 仗')],ns);显存=ns['显存']
for 名 in ('捏旧','捏新'):
    d=O/名;d.mkdir();shutil.copytree(O/'档'/名,d/'voyage',ignore=shutil.ignore_patterns('save.lock'));(d/'ctl.txt').write_text('')
    g=T.Game.__new__(T.Game);g.dir=d;g.voyage=d/'voyage';g.out=(d/'log.txt').open('w');env={k:v for k,v in os.environ.items() if k not in('TOWN_TEST','HP_TEST')}|dict(SILENT='1',DM_AUDIO_MUTE='1',SEA_VOYAGE=str(d/'voyage'),DM_CTL=str(d/'ctl.txt'),TITLE_FIRST='1',OPENING='0',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='11',SHOT='3',SEA='1',ORIGIN='18',STREAM_LOG='1',RATE='1',NAV_LOG='1')
    g.p=runwin_.sp.Popen(['bin/world'],cwd=T.here,env=env,stdout=g.out,stderr=g.out);t=time.time()
    def say(w,s=.5):
        z=time.time()+12
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
        (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<240 and g.p.poll() is None:'[存档] 载入' in g.log() or g.tap('A',.6);time.sleep(.4)
    船={int(x[0]):int(x[12])>>16 for x in (s.split() for s in re.findall(r'\[账\] 起来 ship ([\d -]+)',g.log())) if len(x)>12};time.sleep(6);[g.tap('A',.7) for _ in range(4)]
    say('size 1920 1080',3);say('many 38 8 .1',3);say('key 13 .08',40 if 名=='捏新' else 10);n=lambda:g.log().count('GPU_BUDGET tick=');a,t,m=n(),time.time(),len(g.log());峰=(0,0,('?','?'))
    while time.time()-t<秒 and g.p.poll() is None:峰=max(峰,显存(g.p.pid))
    b=n();s=time.time()-t;x=g.log()[m:];q=sorted(float(v) for v in re.findall(r'gpu_ms=([\d.]+)',x));say('stat',1.5);g.p.poll() is None and runwin_.snap(g.p.pid,O/f'{名}.png');y=g.log();码=g.p.poll();g.p.kill();g.p.wait()
    print('过　' if 码 is None else '不对',名,'带样子的船',船,f'每秒 {(b-a)/s:.0f} 张，显卡中位 {q[len(q)//2] if q else 0:.1f}、九成五 {q[int(len(q)*.95)] if q else 0:.1f} 毫秒，显存 {峰[0]}、借内存 {峰[1]}、私有内存 {峰[2][0]}、峰 {峰[2][1]} MB',*re.findall(r'\[占用\].*',y)[-1:],*re.findall(r'\[先译\] 捏船.*|\[崩\].*|.*\[RED\].*|要不到.*',y)[:3],sep='｜',flush=True)
print('走完',flush=True)
