"""出包前几样：chk.py 删 航程 ｜ 教 航程 ｜ 海 航程 名字。图和日志在 验/"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T,HERE
what,src=sys.argv[1],Path(sys.argv[2]).resolve();名=sys.argv[3] if len(sys.argv)>3 else what;O=HERE/'验'/名;shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);V=O/'voyage';shutil.copytree(src,V,ignore=shutil.ignore_patterns('save.lock')) if (src/'save').is_dir() else (V.mkdir(),shutil.copytree(src,V/'save',ignore=shutil.ignore_patterns('save.lock')))
def tell(l,t=.4):
    f=O/'remote.txt';end=time.time()+12
    while f.exists() and time.time()<end:time.sleep(.02)
    (O/'r.tmp').write_text(l+'\n');os.replace(O/'r.tmp',f);time.sleep(t)
def pic(n):
    from PIL import Image
    q=HERE/f'game/main/coasts/sailing/CK{os.getpid()}';q.unlink(missing_ok=True);tell(f'shot CK{os.getpid()}',1.2)
    if q.exists():b=q.read_bytes();W,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');im=Image.frombytes('RGB',(W,h),b[8:],'raw','BGRX');im.thumbnail((960,540));im.save(O/f'{n}.png');q.unlink()
def until(rx,t,do=None,every=.3,m=0):
    end=time.time()+t
    while not re.search(rx,g.log()[m:]):
        if g.p.poll() is not None:raise RuntimeError(f'停了 {g.p.poll()}')
        if time.time()>end:raise TimeoutError(rx)
        do and do();time.sleep(every)
红=lambda:[l[:130] for l in g.log().splitlines() if ('[RED]' in l and '欠料' not in l) or '[崩]' in l or '没编成' in l][:3]
def fps(sec=8):
    n=len(g.log());time.sleep(sec);m=[(int(a),float(b)) for a,b in re.findall(r'GPU_BUDGET tick=(\d+) .*?end=([\d.]+)',g.log()[n:])];ms=sorted(float(x) for x in re.findall(r'GPU_BUDGET tick=\d+ gpu_ms=([\d.]+)',g.log()[n:]));return f'{(m[-1][0]-m[0][0])/max(.01,m[-1][1]-m[0][1]):.0f} 张/秒，显卡每张中位 {ms[len(ms)//2]:.1f} 毫秒' if len(m)>9 else '没读数'
g=T.Game(O,2,TOWN_TEST='',TITLE_FIRST='1',OPENING='0',ORIGIN='50',NAV_LOG='1',NPC_LOG='1',STREAM_LOG='1')
try:
    if what=='删':
        until(r'\[标题\]|上岸 .*露面',90,lambda:g.tap('A',.2));time.sleep(2);格=lambda:sorted(f.name for f in (V/'save').glob('[st]c_slot*'));was=格();pic('1存档页');g.tap('Down',.6);pic('2挑了');g.tap('Y',1);pic('3问');g.tap('Down',.6);g.tap('A',2);pic('4删了');now=格();print('过　' if len(now)==len(was)-1 and not 红() else '不对',f'删一格：盘上 {len(was)} 份 → {len(now)} 份，少了 {sorted(set(was)-set(now))}',*红(),flush=True)
    else:
        until(r'\[存档\] 载入',120,lambda:g.tap('A',.3))
        if what=='教':
            until(r'\[街\] 摆上来|\[street\] sign',90,lambda:g.tap('A',.4));time.sleep(3);[g.tap('B',.6) for _ in range(3)];pic('0街上');W=['Right','Down','Left','Down','Right','Right','Up','Right','Down','Left','Left','Down'];i=k=0;m=len(g.log())
            while '[出海] 离开' not in g.log()[m:] and i<160:
                n=len(g.log());g.tap(W[i%12],.45);i+=1;s=(re.findall(r'\[street\] sign (\d+)',g.log()[n:]) or [''])[-1]
                if s=='4':
                    for _ in range(10):
                        g.tap('A',.8)
                        if '[出海] 离开' in g.log()[m:]:break
                    else:[g.tap('B',.5) for _ in range(3)]
            t=time.time();m2=len(g.log())
            for j in range(14):time.sleep(1.2);pic(f'海{j:02}');j>1 and g.tap('A',.3)
            print('看图','离开了' if '[出海] 离开' in g.log() else '没离开',*[l[:120] for l in g.log()[m:].splitlines() if '剧' in l or '出海]' in l][:8],*红(),flush=True)
        else:
            until(r'^NAV .*镜|\nNAV ',90,lambda:g.tap('A',.2) if '[账本] 起来' not in g.log() else None);time.sleep(6);pic('进来');[g.tap('A',.5) for _ in range(3)];a=re.findall(r'^NAV ([\d.]+) ([\d.]+)',g.log(),re.M)[-1];f1=fps(10);time.sleep(25);pic('半分钟后');N=[tuple(map(float,x)) for x in re.findall(r'^NAV ([\d.]+) ([\d.]+) 朝 \S+ 速 \S+ 帆 \S+ 离岸 (-?[\d.]+)',g.log(),re.M)];走=abs(N[-1][0]-N[0][0])+abs(N[-1][1]-N[0][1]);队=len(set(re.findall(r'NEAR104 \S+ (\d+)',g.log())))
            print('过　' if g.p.poll() is None and not 红() and min(n[2] for n in N)>0 else '不对',名,f'读进来在 {re.search(r"起来.*位 (.*?) ",g.log())[1]}，挪了 {走:.0f}，离岸最少 {min(n[2] for n in N):.0f}，露过面的船队 {队} 支，{f1}；后台先备船模 {g.log().count("BREW120 ")} 回，进来以后画面这边换船模 {" ".join(re.findall(r"KEEP120 换船模 ([0-9.]+)",g.log()[g.log().rfind("[账本] 起来"):])[:12])} 毫秒',*红(),flush=True)
except BaseException as e:print('没走完',名,repr(e)[:200],红(),flush=True);g.p.poll() is None and pic('没走完')
finally:
    if g.p.poll() is None:g.p.kill();g.p.wait()
print('走完',flush=True)
