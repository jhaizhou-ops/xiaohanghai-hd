"""海陆对账。起一个真的航行程序，城里由这里按键走，海上由程序自己走（source/town.inc 的 testTown），全程是正常玩法。
townwalk.py [趟数]     雅加达和马六甲之间来回，每次交班两边的账逐项相等，并记下占用。头一趟在酒馆招人、在海上翻一次日志。默认 2 趟。
townwalk.py --tour     巡港：十一座不同的港各进一次，看占用涨不涨。约 2 分半
townwalk.py --station 121  开到一处补给站，看它出来接待、菜单办了什么。121 是海南（我们加的），115 是北海道（原版的）
townwalk.py --afloat   海上续航，拿来就能跑：先在雅加达酒馆喝到听说一件宝物，出海，关掉程序；再开，不进港直接登岸去挖，再进城、出港。约 3 分钟。"""
import atexit,os,re,subprocess as sp,sys,tempfile,time
from pathlib import Path
from PIL import Image
here=Path(__file__).resolve().parent
class Game:
    """按键走 DM_CTL，日志是程序的标准错误，截图是内核合成好的整张画。"""
    def __init__(self,work,test,**more):
        self.dir=work;self.voyage=work/'voyage';self.voyage.mkdir(exist_ok=True);(work/'ctl.txt').touch();self.out=(work/'log.txt').open('w')
        env=dict(os.environ,SILENT='1',DM_AUDIO_MUTE='1',SEA_VOYAGE=str(self.voyage),TOWN_TEST=str(test),DM_CTL=str(work/'ctl.txt'),SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='50',RATE='1',AT_ANCHOR='1',QA_MONITOR='1');env.update(more)      # 浮在最上面才有帧，但看不见、不挡鼠标；要看着跑给 QA_SEE=1
        self.p=sp.Popen(['bin/world'],cwd=here,env=env,stdout=self.out,stderr=self.out)
        atexit.register(lambda p=self.p:p.poll() is None and p.kill())      # 脚本半路抛错也要带走它：漏下的会一直连着声卡
        (work/'pid').write_text(str(self.p.pid))                 # 从外头量占用、拍窗口的，只认这一个
    def log(self):return (self.dir/'log.txt').read_text(errors='replace')
    def tap(self,k,pause=.37):
        assert self.p.poll() is None,'程序停了'
        with (self.dir/'ctl.txt').open('a') as f:f.write(k+'\n')
        time.sleep(pause)
    def shot(self,name=None):
        to=self.dir/'live.png';was=to.stat().st_mtime_ns if to.exists() else -1;self.tap(f'shot {to}',.09)
        for i in range(140):
            if to.exists() and to.stat().st_mtime_ns>was:
                try:
                    with Image.open(to) as f:
                        im=f.convert('RGB')
                        if name:im.save(name)
                        return im
                except OSError:pass
            time.sleep(.06)
        raise TimeoutError('截图')
    def wait(self,text,mark=0,t=30):
        end=time.monotonic()+t
        while time.monotonic()<end:
            if text in self.log()[mark:]:return
            assert self.p.poll() is None,next((l for l in self.log().splitlines() if '缺图纸' in l),'程序停了')
            time.sleep(.1)
        raise TimeoutError(text)
    def weigh(self):                                            # 占用和峰值，MB
        q=sp.run(['footprint','-p',str(self.p.pid)],capture_output=True,text=True).stdout;m=re.search(r'phys_footprint: (\d+) (MB|GB|KB)',q);return m and m[0].split(': ')[1]
    def close(self):self.p.terminate();self.p.wait(20);self.out.close()

def mean(im,x,y,w,h):
    c=im.crop((x,y,x+w,y+h)).resize((1,1),4).getpixel((0,0));return c
def state(im):
    if im.width>1920 and im.width*9==im.height*16:im=im.resize((1920,1080))      # 高画质那一档图大一倍，下面的位置按 1920×1080 写的
    dark=lambda c:c[0]<90 and c[0]>c[2]+8 and c[1]<62
    if dark(mean(im,760,340,180,40)) and dark(mean(im,425,440,8,200)):return 'menu'
    if dark(mean(im,812,480,8,100)) and dark(mean(im,1112,480,8,100)):return 'ask'
    a,b=mean(im,1200,930,300,45),mean(im,100,1055,300,15)
    if a[0]>225 and a[0]>a[2]+40 and b[0]<60:                                          # 酒馆：右边一张大纸，柜台底下是暗的；纸上有火漆：在等一句准话，或者光标正停在要花钱的那一行
        c=mean(im,1745,895,30,30);return 'seal' if c[0]>c[1]+70 else 'inn'
    a,b=mean(im,60,750,400,14),mean(im,900,90,300,60)
    if 80<a[0]<190 and a[0]>a[2]+45 and b[2]>b[0]+12:return 'crew'                     # 码头长桌配蓝天
    c=mean(im,700,950,300,25)
    return 'talk' if c[0]>190 and c[2]<190 and c[0]>c[2]+30 else 'street'

QUAY,INN=4,5                                                 # 码头、酒馆的名牌
class Walk:
    def __init__(self,game):self.g=game
    def tap(self,*keys,t=.45):
        for k in keys:self.g.tap(k,t)
    def look(self):return state(self.g.shot())
    def until(self,want,ask='A',t=30):
        end=time.monotonic()+t
        while time.monotonic()<end:
            q=self.look()
            if q==want or want=='desk' and q in('inn','seal'):return      # desk：站在酒馆柜台前，光标停在哪一行都算
            if q=='seal':self.tap('B' if want=='street' else 'A',t=1)
            if q=='inn' and want=='street':self.tap('B',t=1)     # 刚收起分配页，头一下可能没收到
            if q in('talk','ask','crew'):self.tap(ask if q=='ask' else 'A',t=.3)
        raise TimeoutError(f'等 {want}，停在 {q}')
    def to(self,sign,*path):                                    # 街上按着 path 走，名牌（日志里的编号）到了才停。机器一卡，按一下会连走两格，所以走一步看一步
        for k in path*4:
            seen=re.findall(r'\[street\] sign (\d+)',self.g.log())
            if seen and int(seen[-1])==sign:return
            self.tap(k,t=.9)
        raise TimeoutError(f'走不到 {sign} 号牌，停在 {seen[-1:]}')
    def crew(self):                                             # 酒馆第四行：募集一次水手，自动分配。人手够开船时光标停在头一行
        time.sleep(2);self.to(INN,'Left');self.tap('A',t=1.1);self.until('desk',ask='B')
        self.tap('Down','Down','Down','A',t=1);self.until('seal');self.tap('Down','A',t=1);self.until('crew',ask='B',t=30);self.tap('Y','A',t=1);self.until('desk');self.tap('B')
        self.until('street',ask='B')
    def sail(self,*path):                                       # 从街上走到码头，头一项就是出港
        left=lambda:self.g.log().count('[出海] 离开')>mark
        mark=self.g.log().count('[出海] 离开');self.to(QUAY,*path);end=time.monotonic()+75;again=time.monotonic()+15
        while time.monotonic()<end:
            if left():return
            if time.monotonic()>again and self.look()=='street':    # 机器忙时那一下连走两格，牌子亮过、人已经走过头了：挪开再走回来，等牌子重新亮
                at=len(self.g.log());print('走过了码头，回头',flush=True)
                for k in path*4:
                    if left() or re.findall(r'\[street\] sign (\d+)',self.g.log()[at:])[-1:]==[str(QUAY)]:break
                    self.tap(k,t=.9)
                again=time.monotonic()+15
            self.tap('A',t=.4)
        raise TimeoutError('出港')

def books(text):                                                # 一份账：钱、疲劳、每条船
    ship=[tuple(map(int,x.split())) for x in re.findall(r'^ship (.+)$',text,re.M)]
    return dict(gold=int(re.findall(r'^gold (\d+)',text,re.M)[-1]),fatigue=int(re.findall(r'^fatigue (\d+)',text,re.M)[-1]),ship=ship)
def ashore(log,when):                                           # 城里最近一次「进港」或「出海」时的账
    rows=re.findall(r'\[账\] '+when+r' (.+)',log);first=max(i for i,x in enumerate(rows) if x.startswith('date'));return books('\n'.join(rows[first:]))
def handed(log):                                                # 海面交班那一刻内核手里的账：最近一次「进港」的前一份。海面一交班就放掉，路上那几天是内核随后才过的
    rows=re.findall(r'\[账\] (?!存)(\S+) (.+)',log);at=[i for i,x in enumerate(rows) if x[1].startswith('date')];last=max(k for k,i in enumerate(at) if rows[i][0]=='进港');return books('\n'.join(x[1] for x in rows[at[last-1]:at[last]]))
def same(sea,town,what,first=False):
    a,b=[{**x,'ship':[y[1:] for y in x['ship']]} for x in (sea,town)]   # 船号由城里编，头一次是新的
    if first:                                                   # 海上带来的新船（船号 -1）还没有船装，城里照标准图纸造，造好才写回海上
        for k,y in enumerate(sea['ship']):
            if y[0]==-1:a['ship'][k],b['ship'][k]=a['ship'][k][:9],b['ship'][k][:9]
    print(what,'\n  海',a,'\n  城',b,flush=True);assert a==b,what

def arrive(g,port,mark):                                         # 等进了这座港、街上能操作；到港有剧情就一句句点过去
    for left in range(12):                                      # 有的剧情抢在“到港”那行之前就开口（57 号港碰到过），不点它就一直等着
        try:g.wait(f'[出海] 到港 {port}：',mark,5);break
        except TimeoutError:
            if left==11:raise
            if (q:=Walk(g).look())!='street':print('没到港先开口',port,q,flush=True);g.tap('A',.3)      # 海上来信那张纸底下是暗的，会认成酒馆：不挑，只要不是空街就点
    at=g.log().rfind(f'[出海] 到港 {port}：')
    try:g.wait('[street] sign',at,8)
    except TimeoutError:print('到港有剧情',port,flush=True);Walk(g).until('street',t=120);g.wait('[street] sign',at,8)
    time.sleep(.8)
def trips(g,n):
    sea=lambda:books((g.voyage/'voyage').read_text());w=Walk(g);last=None
    for k in range(2*n):                                        # 单数趟在雅加达，双数趟在马六甲
        port=(50,47)[k%2];arrive(g,port,max(0,g.log().rfind('LINK')));back=ashore(g.log(),'进港');same(sea(),handed(g.log()),f'第 {k+1} 次进城，{port} 号港',first=not k)
        if last:
            was,now=map(int,re.findall(r'\[出海\] 到港 \d+：换场 1，日期 (\d+)→(\d+)',g.log())[-1]);assert now-last['date']==240,('海上过了五天，城里日期要跟上',last['date'],was,now)
            assert back['ship'][1][2]<last['ship'][1][2] or last['ship'][1][2]<2,'船伤要带回来'
        if not k:w.crew()
        w.sail(*(('Right','Right','Right','Down') if port==50 else ('Right','Down')));g.wait('TOWN asleep',max(0,g.log().rfind('[出海] 离开')),60);time.sleep(.6)
        left=ashore(g.log(),'出海');left['date']=int(re.findall(r'\[账\] 出海 date (\d+)',g.log())[-1]);same(sea(),{x:left[x] for x in('gold','fatigue','ship')},f'第 {k+1} 次出海')
        if not k:assert left['gold']<back['gold'] and sum(x[4] for x in left['ship'])>sum(x[4] for x in back['ship']),'酒馆花的钱、招的人要带出海'
        last=left;print('占用',g.weigh(),flush=True)
    print(f'PASS 来回 {n} 趟，{4*n} 次交班逐项相等',flush=True)
def tour(g):                                                    # 每座港的街上牌子摆法不同，不照固定的路走：没到码头就换个方向再按
    w=Walk(g);way=('Right','Down','Left','Down','Right','Right','Up','Right','Down','Left','Left','Down')
    for port in (50,47,18,1,11,24,33,42,57,65,80):
        arrive(g,port,max(0,g.log().rfind('LINK')));town=g.weigh();w.sail(*way);g.wait('LINK at sea',max(0,g.log().rfind('[出海] 离开')),12);print(f'{port} 号港：城里 {town}',flush=True)
    print('PASS 巡了 11 座港',flush=True)
def hearsay(g):                                                 # 请女招待喝酒听传闻：第二行，喝完一杯接着点下一杯。头一行只和掌柜喝，喝完就完，听不到宝物（play/tavern/door.h 的 loveAway，2026-12-27 起）
    w=Walk(g);arrive(g,50,0);time.sleep(1.5);w.to(INN,'Left');w.tap('A',t=1.1);w.until('desk',ask='B');w.tap('Down',t=.6);heard=set()
    for i in range(120):
        w.tap('A',t=.45);heard=set(re.findall(r'\[传闻\] (\d+) 号',g.log()))
        if heard:break
    acts=re.findall(r'\[酒馆\] 动作 (\d)',g.log());assert '1' in acts,('没点到请她喝酒那一行',acts[:5]);assert heard,f'请了 {acts.count("1")} 杯，没听说什么宝物';mark=len(g.log())
    for i in range(12):                                         # 侍女在跟前时画面认不准，看日志：街景重新摆上才算出了门
        w.tap('B',t=1)
        if '[port] plate 1' in g.log()[mark:]:break
    time.sleep(1)
    w.sail('Right','Right','Right','Down');g.wait('TOWN asleep',max(0,g.log().rfind('[出海] 离开')),60);time.sleep(1)
    found=int(re.findall(r'^HUNT (\d+)',g.log(),re.M)[-1]);assert found,'听说的那件没有埋在哪儿的消息';print('听说',*heard,'号宝物',flush=True)
def afloat(g):
    sea=lambda:books((g.voyage/'voyage').read_text());w=Walk(g);g.wait('HAIL ',t=120);began=time.monotonic()
    while '[寻宝] 登岸' not in g.log():                          # 头一回望见旁边的港，水手先喊一声：话点掉，才轮到登岸。话说着的时候点过的登岸不许丢
        assert time.monotonic()<began+90,'点了登岸，没登上去';g.tap('A',.8)
    if 'LAND asked while' in g.log():print('水手说着话时点的登岸，说完自己接着登了',flush=True)
    began=time.monotonic()
    while '[账] 登岸 date' not in g.log():
        assert time.monotonic()<began+60,'登岸一分钟还没收场：先看日志里有没有“缺图”';g.tap('A',.5)
    print(f'登岸 {time.monotonic()-began:.0f} 秒',flush=True);time.sleep(.6);assert re.search(r'\[寻宝\] 登岸 \d+：[1-9]',g.log()),'要真的挖到';same(sea(),ashore(g.log(),'登岸'),'登岸回来')
    arrive(g,47,0);assert '[出海] 离开 47' not in g.log()[g.log().rfind('[出海] 到港 47'):],'没人点出港，船自己走了';same(sea(),handed(g.log()),'登岸后进城');w.sail('Right','Down');time.sleep(.6)
    same(sea(),ashore(g.log(),'出海'),'再出海');print('PASS 海上续航：登岸、进城、出海',flush=True)
def station(g,at):                                              # 补给站：开过去它自己问一回，办完；锚地里按停靠直接进村，这回什么都不办就走。水粮、疲劳、船体照菜单变
    def account(after=None):                                    # 最近一份账；给了 after 就取它后头的头一份，免得读到又过了一天的
        rows=re.findall(r'\[账\] 当值 (.+)',g.log()[after or 0:]);at=[i for i,x in enumerate(rows) if x.startswith('date')]+[None];k=-2 if after is None else 0;return books('\n'.join(rows[at[k]:at[k+1]]))
    def page(name):                                             # 话说完，内核收了画面就没得拍
        try:g.shot(g.dir/f'{at}-{name}.png')
        except TimeoutError:pass
    g.wait('STATION sails for',t=120);g.wait('STATION up',0,90);was=account();time.sleep(1.2)
    def clear():                                                # 路上弹出来的话，点掉
        if g.log().count('STATION up')>g.log().count('STATION down'):g.tap('A',.8)
        time.sleep(.2)
    while not (ask:=re.search(rf'WATCH \d+ \d+ \d+ 5 1 {at} ',g.log())):clear()      # 头一回先报“发现了”；话说完，开近了才问停不停
    mark=ask.start();g.wait('STATION up',mark,20);mark=g.log().find('STATION up',mark);was=account();time.sleep(1.2)      # 从这一问露面算起：前一句话的 down 会记在 WATCH 后头
    page('1问停不停');g.tap('A',1.2);page('2菜单')
    for k in range(40):                                         # 菜单光标自己停在下一项；话没说完再按一下。走完四项就散
        if 'STATION down' in g.log()[mark+9:]:break
        g.tap('A',1.2)
        if 'STATION down' not in g.log()[mark+9:]:page(f'{3+k}')
    g.wait('STATION down',mark+9,10);time.sleep(1.);now=account(mark)
    print('停靠前',was,'\n停靠后',now,flush=True)
    for a,b in zip(was['ship'],now['ship']):                    # 一条船：号 船型 耐久 耐久上限 人 最少 最多 水 粮 储备舱……
        assert b[7]==b[8]==50*b[9],'水粮各补到半舱';print('耐久',a[2],'→',b[2],'／',b[3])
        assert b[2]==(b[3] if (at-97)%3==0 else a[2]),'村号是三的倍数的才修船，修就修满'
    assert (now['fatigue']==0)==(at%2==1) and 0<was['gold']-now['gold']<=5      # 住宿只在原版双数号的村庄有，它们排在 97 往后
    end=time.monotonic()+150
    while 'STATION at the road' not in g.log():assert time.monotonic()<end,'没开到锚地';clear()
    mark=g.log().rfind('STATION at the road');g.wait('STATION up',mark,20);time.sleep(1.2);page('7再问');g.tap('B',.8);page('8不停了')
    for _ in range(6):                                          # 走之前它还有一句，点掉
        if 'STATION down' in g.log()[mark:]:break
        g.tap('A',1)
    g.wait('STATION down',mark,10);time.sleep(1.)
    assert 0<=now['gold']-account()['gold']<=5,'什么都没办就走，最多谢五枚金币';known=(g.dir/'voyage/voyage').read_text();found=re.search(r'found (\d+)',known)[1];assert found[at]=='1' and found[97:].count('1')==1,('发现过的',found[97:])
    print('PASS 补给站',at,'自己问一回、按停靠再进一回',flush=True)
if __name__=='__main__':
    stop='--station' in sys.argv;far='--afloat' in sys.argv;round_='--tour' in sys.argv;n=next((int(x) for x in sys.argv[1:] if x.isdigit()),2)
    with tempfile.TemporaryDirectory(prefix='townwalk-') as d:
        work=Path(os.environ.get('WALK_DIR') or d);work.mkdir(exist_ok=True);g=Game(work,5,TOWN_AT=str(n)) if stop else Game(work,4 if round_ else 2)
        try:
            if far:hearsay(g);g.close();(work/'log.txt').replace(work/'log-酒馆.txt');(work/'ctl.txt').unlink();g=Game(work,3);afloat(g)
            elif round_:tour(g)
            elif stop:station(g,n)
            else:trips(g,n)
        except BaseException:
            print('最后几行：\n'+'\n'.join(g.log().splitlines()[-12:]),file=sys.stderr);raise
        finally:g.close()
        bad=[l[:300] for l in g.log().splitlines() if 'render error' in l];assert not bad,bad[:3]      # InnocentVictim 是旁边别的程序把显卡弄出错，重跑就好
