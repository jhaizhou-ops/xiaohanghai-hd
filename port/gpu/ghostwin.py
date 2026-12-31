"""拿一份玩家存档（副本）从标题读进去，等碰上船，一直打到见分晓，再从头读一回：ghostwin.py 输出目录 存档.hlsave [环境=值 …]"""
import os,re,sys,time,zipfile;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];O.mkdir(exist_ok=True);[p.unlink() for p in O.glob('*.png')];包=H/sys.argv[2];os.environ.update(x.split('=',1) for x in sys.argv[3:]);格=int(os.environ.get('SLOT_AT','0'))
src=H/'src/main/qa/长跑/城里存.py';o=O/f'局{int(time.time())}';口令=os.environ.pop('HP_TEST','').replace('~',' ');sys.argv=[str(src),str(o),'存'];ns={'__file__':str(src),'__name__':'cun'};exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0],str(src),'exec'),ns);d=ns['d'];os.environ['HP_TEST']=口令 or 'go'
with zipfile.ZipFile(包) as z:
    for n in z.namelist():
        p=(d/'voyage'/n).resolve();assert str(p).startswith(str(d.resolve()))
        if n!='save.tsv':p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(z.read(n))
f=d/'remote.txt';q=d/'r.tmp'
def say(*L):
    z=time.time()+20
    while f.exists() and time.time()<z:time.sleep(.05)
    q.write_text('\n'.join(L)+'\n',encoding='utf-8');os.replace(q,f);time.sleep(.4)
def 一回(名,打):
    g=ns['titled']()
    if 格 and 打:                                            # 载入页：自动存档在最上头，往下数到那一格
        z=time.time()+60
        while not re.search(r'\[标题\] \d+ 项',g.log()) and time.time()<z:time.sleep(.3)
        time.sleep(2);g.tap('A',1.5);[g.tap('Down',.45) for _ in range(格+1)];runwin_.snap(g.p.pid,O/'挑.png');g.tap('A',1.5)
    ns['resume'](g)
    if 格 and 打:
        time.sleep(3);say('stat');w=T.Walk(g)
        for path in (('Right','Down','Left','Down','Right','Right','Up','Right','Down','Left','Left','Down'),('Left',),('Right','Down')):
            try:w.sail(*path);break
            except Exception as e:print('出港',type(e).__name__,e,flush=True)
        runwin_.snap(g.p.pid,O/'出港.png')
    print(名,'读上了',*re.findall(r'\[账本\] 起来.*',g.log())[:1],flush=True);z=time.time()+(150 if 打 else 40);k=醒=0;果=''
    while time.time()<z:
        if g.p.poll() is not None:break
        x=g.log();m=re.findall(r'^(?:END|RETURN_MAIN|TALE result).*',x,re.M)
        if m and 打:果=m[-1];time.sleep(8);[g.tap('A',.5) for _ in range(6)];break
        k+=1;战='TOLD' in x or 'BATTLE_MS' in x or 'RAISE' in x
        if len(re.findall(r'^\[醒着\]',x,re.M))>醒:醒=len(re.findall(r'^\[醒着\]',x,re.M));g.tap('A',.4)      # 有话等人点
        if 'SAILS' in x and k%8==0:say('key 75 .1','wait .6','key 13 .1')                                  # 迎敌
        if 战 and k%5==0:say('click .5 .42','wait .2')
        time.sleep(.8)
        if k in(4,14,30,60):runwin_.snap(g.p.pid,O/f'{名}{k:03}.png')
    x=g.log();码=g.p.poll();print(名,'过　' if 码 is None and '[崩]' not in x else '不对','程序',码,*re.findall(r'\[新船\] 船队 62.*',x)[:1],*re.findall(r'SAILS .*',x)[:2],*re.findall(r'\[验\].*',x)[:4],*re.findall(r'\[崩\].*',x)[:1],'结局',果,flush=True)
    if 码 is None:runwin_.snap(g.p.pid,O/f'{名}末.png')
    try:g.close()
    except Exception:pass
    (d/'log.txt').replace(d/f'{名}.txt');return 码 is None
if 一回('头一回',1):一回('再读',0)
print('走完',flush=True)
