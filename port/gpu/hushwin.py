"""关了“音效”真没声，读数：hushwin.py 输出目录 海上存档夹。HUSH=1 照样混、送出去全是零，TAPE 把混好的录下来。背景音乐一律关掉，录到的就只有音效。
得宝一幕、海上真碰上船队打单挑，各开着、关着录一局，比最响的一下。单挑那两局，开关是在功能页上真点的"""
import array,os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T,M
sys.path.insert(0,str(M/'play/homeport/qa'));
H=Path(__file__).resolve().parent;O=H/sys.argv[1];档=H/sys.argv[2];shutil.rmtree(O,ignore_errors=True);O.mkdir();坏=0;P=runwin_.sp.Popen;带=None
def ok(w,g,got=''):global 坏;坏+=not g;print('过　' if g else '不对',w,'→',str(got)[:260],flush=True)
def 起(a,**k):
    if 带:e=k['env'];e.pop('SILENT',0);e.pop('DM_AUDIO_MUTE',0);e.update(HUSH='1',TAPE=str(带))
    return P(a,**k)
T.sp.Popen=起;runwin_.sp.Popen=起
def 响(at,秒):b=带.read_bytes()[at//4*4:];a=array.array('h');a.frombytes(b[:len(b)//4*4]);return max(map(abs,a),default=-1)/32767,round(len(a)/2/48000,1)
def 得宝(开):
    global 带
    d=O/f'得宝{"开" if 开 else "关"}';d.mkdir();带=d/'带.pcm';g=T.Game(d,2,HP_TEST=f'volume 0 0 7;volume 1 {开} 7;gain 117');z=time.time()+150
    while time.time()<z and g.p.poll() is None and '[验] 音量 1' not in g.log():'[出海] 到港' in g.log() or g.tap('A',.3);time.sleep(.3)
    到='[验] 音量 1' in g.log();at=带.stat().st_size;time.sleep(12);g.p.poll() is None and runwin_.snap(g.p.pid,O/f'得宝{开}.png');g.p.kill();g.p.wait(200);r=响(at,12);带.unlink();return 到,*r
def 单挑(开):
    global 带
    d=O/f'单挑{开}';(d/'voyage').mkdir(parents=True);shutil.copytree(档,d/'voyage/save',ignore=shutil.ignore_patterns('save.lock'))
    for x in('ctl.txt','sea.txt'):(d/x).write_text('')
    带=d/'带.pcm';g=T.Game.__new__(T.Game);g.dir=d;g.voyage=d/'voyage';g.out=(d/'log.txt').open('w');g.p=起(['bin/world'],cwd=T.here,env=dict({k:v for k,v in os.environ.items() if k not in('TOWN_TEST','HP_TEST')},SEA_VOYAGE=str(g.voyage),DM_CTL=str(d/'ctl.txt'),TITLE_FIRST='1',OPENING='0',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='18',STREAM_LOG='1',NAV_LOG='1',DUEL_TRACE='1',NAVAL_SKIP='solo',SOLO_RAM='1',DUEL_DEMO='1',RATE='1'),stdout=g.out,stderr=g.out)
    def 键(v):
        q=d/'r.tmp';q.write_text(f'key {v} .08\n')
        try:os.replace(q,d/'remote.txt')
        except OSError:pass
    z=time.time()+90
    while time.time()<z and not re.search(r'\[账本\] (起来|上街)',g.log()):'[存档] 载入' in g.log() or g.tap('A',.3);time.sleep(.6)
    def 点(x,y,t=1.6):
        z=time.time()+8
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
        q=d/'r.tmp';q.write_text(f'click {x} {y}\n');os.replace(q,d/'remote.txt');time.sleep(t)
    time.sleep(6);点(.935,.055);点(.5,.594,2.5);点(.13,.333);键(13);time.sleep(1.2)
    if not 开:点(.13,.396);键(13);time.sleep(1.2)
    runwin_.snap(g.p.pid,O/f'功能页{开}.png');键(27);time.sleep(1.5);runwin_.snap(g.p.pid,O/f'合上{开}.png')      # 像玩家那样：设置 → 功能，点“背景音乐”那行、回车关掉；要关的那局“音效”那行也这样
    z=time.time()+170
    while time.time()<z and g.p.poll() is None and 'SOLO105 ready' not in g.log():
        n=re.findall(r'^NAV .* 敌 (\d+) 追 (\d)',g.log(),re.M);n and n[-1][0]!='0' and n[-1][1]=='0' and 'MEET ' not in g.log() and 键(74);g.tap('A',.3);time.sleep(.8);' 页 2 ' in g.log()[-900:] and 键(13)
    到='SOLO105 ready' in g.log();time.sleep(3);at=带.stat().st_size;time.sleep(16);runwin_.snap(g.p.pid,O/f'单挑{开}.png');g.p.kill();g.p.wait(200);r=响(at,16);带.unlink();return 到,*r
for 名,f,秒 in(('得到宝物那一幕',得宝,1.2),('单挑',单挑,16)):      # 得宝那幕走查里只露面一秒来钟
    开=f(1);关=f(0);print('    ',名,'开着',开,'关着',关,flush=True);ok(f'{名}：开着有声',开[0] and 开[1]>.01 and 开[2]>秒/2,round(开[1],4));ok(f'{名}：关了音效，没声',关[0] and 0<=关[1]<.0005 and 关[2]>秒/2,round(关[1],5))
print('不对',坏);print('走完',flush=True)
