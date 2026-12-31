"""海上的手，Windows 版：handwin.py 航程目录|-。右键拖转视角（和左键同样拖比）、W A S D、X 停泊、海图滚轮放大、设置里“退出游戏”。发的都是真窗口消息，读数看 NAV_LOG；图留在 手/"""
import math,os,re,shutil,sys,time;from pathlib import Path
from runwin_ import townwalk as T,HERE
O=HERE/'手';shutil.rmtree(O,ignore_errors=True);(O/'voyage').mkdir(parents=True);错=[]
if len(sys.argv)>1 and sys.argv[1]!='-':shutil.copytree(sys.argv[1],O/'voyage',dirs_exist_ok=True,ignore=shutil.ignore_patterns('save.lock'))
def tell(l,t=.4):
    f=O/'remote.txt';end=time.time()+12
    while f.exists() and time.time()<end:time.sleep(.02)
    (O/'r.tmp').write_text(l+'\n');os.replace(O/'r.tmp',f);time.sleep(t)
def pic(n):
    from PIL import Image
    q=HERE/f'game/main/coasts/sailing/HD{os.getpid()}';q.unlink(missing_ok=True);tell(f'shot HD{os.getpid()}',1.2)
    if q.exists():b=q.read_bytes();W,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');im=Image.frombytes('RGB',(W,h),b[8:],'raw','BGRX');im.thumbnail((960,540));im.save(O/f'{n}.png');q.unlink()
def nav():                                                  # 船头朝哪、往不往哪儿开、镜头远近、镜头望哪
    time.sleep(.6);v=re.findall(r'^NAV .*朝 (-?[\d.]+) .*速 ([\d.]+) .*',g.log(),re.M);w=re.findall(r'^NAV .*镜 ([\d.]+) .*望 (-?[\d.]+)',g.log(),re.M);return dict(朝=float(v[-1][0]),速=float(v[-1][1]),镜=float(w[-1][0]),望=float(w[-1][1]))
def say(ok,*a):print('过　' if ok else '不对',*a,flush=True);ok or 错.append(a[0])
turn=lambda a,b,k:math.remainder(b[k]-a[k],2*math.pi)
g=T.Game(O,2,ORIGIN='50',TOWN_TEST='',NAV_LOG='1',**(dict(TITLE_FIRST='1',OPENING='0') if sys.argv[1:2]!=['-'] else dict(AT_ANCHOR='0',DEST='47',TITLE_FIRST='0')))      # 给了航程就从标题读：“退出游戏”那一问只有经过标题才有
try:
    end=time.time()+150
    while sys.argv[1:2]!=['-'] and '[存档] 载入' not in g.log() and time.time()<end:g.tap('A',.3)
    while not re.search(r'^NAV .*镜',g.log(),re.M) and time.time()<end:time.sleep(.5)
    time.sleep(8);pic('0海上')
    if not re.search(r'^NAV .*镜',g.log(),re.M):raise RuntimeError('没到海上 '+g.log()[-300:])
    tell('key 67 .06',1)                                    # C：自由视角，不往船后回，才好比
    for 名,路,k in(('左右拖','.5 .55 .65 .55 .5','望'),('上下拖','.55 .6 .55 .5 .5','镜')):
        a=nav();tell('turn '+路,.8);b=nav();tell('drag '+路,.8);c=nav();r=turn(a,b,k) if k=='望' else b[k]-a[k];l=turn(b,c,k) if k=='望' else c[k]-b[k];say(abs(r)>.02 and abs(r-l)<max(.05,.2*abs(l)),名,f'右键 {r:+.3f}，左键同样拖 {l:+.3f}')
    pic('1转了');a=nav();tell('key 65 1.2',1.2);b=nav();tell('key 68 1.2',1.2);c=nav();say(turn(a,b,'朝')*turn(b,c,'朝')<0,'A、D 左右转舵',f'A {turn(a,b,"朝"):+.3f}，D {turn(b,c,"朝"):+.3f}')
    for _ in range(5):tell('key 83 .06',.15)
    time.sleep(5);a=nav();[tell('key 87 .06',.15) for _ in range(5)];time.sleep(6);b=nav();say(b['速']>a['速']+1,'S 收帆、W 升帆',f'收了 {a["速"]:.1f} 节，升了 {b["速"]:.1f} 节')
    talk=lambda:[g.tap('A',.6) for _ in range(4)]          # 有人说话就点掉
    talk();tell('key 88 .06',7);talk();a=nav();pic('2停泊');tell('key 88 .06',7);talk();time.sleep(3);b=nav();say(a['速']<1<b['速'],'X 停泊、再按启航',f'{a["速"]:.1f} → {b["速"]:.1f} 节')
    talk();tell('key 77 .06',2);pic('3海图');[tell('wheel 1 .5 .5',.25) for _ in range(6)];time.sleep(1.5);pic('4海图放大');tell('key 27 .06',1.5)
    talk();tell('key 27 .06',1.6);pic('5设置');tell('key 56 .06',3);pic('6退出');t0=time.time();g.tap('A',.1);码=None
    try:码=g.p.wait(20)
    except Exception:pic('7没退')
    say(码==0,'设置里“退出游戏”',f'{time.time()-t0:.1f} 秒退掉，退出码 {码}','崩过' if '[崩]' in g.log() else '',*re.findall(r'\[退出游戏\].*',g.log()))
    print('错',错 or '没有',flush=True)
except BaseException as e:print('没走完',repr(e)[:300],flush=True)
finally:g.p.poll() is None and (g.p.kill(),g.p.wait())
print('走完',flush=True)
