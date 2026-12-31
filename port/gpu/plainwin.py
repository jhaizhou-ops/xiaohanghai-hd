"""广场用替身画出来什么样：plainwin.py 输出目录。盘上先摆好记录，不造崩溃：新 是这一版自己记的“整族”；旧 是 0.1.4307 一份一份记下的：都该用等价的那份，人都在。深 是两份都记了：用替身，没有人，点店照样进得去。都该一条不撞。原 是什么记录都没有，拿来对画面；591 是装作英伟达 591 驱动，一上来就用改过的写法"""
import os,re,shutil,sys,threading,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];O.mkdir(exist_ok=True);OWN='../../towns/assets/shaders/plaza.vk/own/'
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
def ready(g,t=240):                                           # 新目录头一回开，着色器全得现编，拍不出图：等到拍得出来为止
    end=time.time()+t
    while 1:
        try:return g.shot()
        except TimeoutError:
            if time.time()>end:raise
def shut(g):
    try:g.close()
    except Exception:pass                                    # 停得慢，不算它的账
def one(名,lines,**more):
    d=O/(名+str(int(time.time())));d.mkdir();home=d/'家';home.mkdir();(home/'pipes-nv.no').write_text('\n'.join([str(0x9a4c0000),*lines])+'\n',encoding='utf-8',newline='\n');s=''
    g=T.Game(d,2,ORIGIN='50',STREAM_LOG='1',GAME_HOME=home.as_posix(),GPU='NVIDIA',**more);at=lambda x,y:f'T{x/1920:.4f}x{y/1080:.4f}'
    try:
        ready(g);T.arrive(g,50,0);time.sleep(2);end=time.time()+50
        while '[square] P' not in g.log() and time.time()<end:g.tap(at(900,90),3)
        time.sleep(4);g.shot(O/f'PW_{名}.png');s='进了广场' if '[square] P' in g.log() else '没进广场'
        w=T.Walk(g);里=[]
        for k,x in enumerate((365,930)):                          # 两家店挨个进：点柜台，等进了店，说两句，按返回出来
            g.tap(at(x,690),4);g.shot(O/f'PW_{名}_店{k}.png');甲=w.look();g.tap('A',1);g.tap('B',2.5)
            if w.look()==甲 and 甲 in('inn','seal'):g.tap('B',2.5)
            乙=w.look();g.shot(O/f'PW_{名}_出{k}.png');里.append(f'{甲}→{乙}')
        g.tap(at(137,1017),4);g.shot(O/f'PW_{名}_街.png');s+=' 店 '+' '.join(里)+' 离开后 '+w.look()
    except BaseException as ex:s='没走完 '+repr(ex)[:80]
    码=g.p.poll();x=g.log();shut(g);整='整族都不再试' in x or 'own/*:praca 1' in '\n'.join(lines);print('过　' if '进了' in s and 码 is None and '自己崩了' not in x and (整 or 名=='原' or '直接用改过的写法' in x) and '*:pracaSafe，整族' not in x else '不对',名,s,'程序',码,'记录还在' if (home/'pipes-nv.no').stat().st_size>20 else '记录没了',*re.findall(r'\[显卡\] (?:上回有|驱动编不了|英伟达 591).*',x)[:3],flush=True)
J=[('原',[]),('591',[],dict(NV_591='1')),('新',['plaza.vk/own/*:praca 1']),('深',['plaza.vk/own/*:praca 1','plaza.vk/own/*:pracaSafe 1']),('旧',[f'{OWN}4_{k}_0_2_1:praca 0123456789abcdef' for k in range(10,20)])]
W=[threading.Thread(target=one,args=j[:2],kwargs=j[2] if len(j)>2 else {}) for j in J];[w.start() for w in W];[w.join() for w in W];print('走完',flush=True)
