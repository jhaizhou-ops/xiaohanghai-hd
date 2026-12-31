"""给每个船型造一张起手图纸：玩家一上捏船台，先看见的就是自己那条船。
造.py 出图夹 [型_壳…]   一条一个 型_壳.ship；不带名字就全造，并写成 ../starts.inc（编进游戏的那份）
尺寸从 量.json 来（量.py 量的），模样是照着原船一条条收的，写在 模样.py。"""
import sys,importlib.util as u;sys.dont_write_bytecode=True
from pathlib import Path
import numpy as np
H=Path(__file__).resolve().parent
def _(n):q=u.spec_from_file_location(n,H/f'{n}.py');m=u.module_from_spec(q);q.loader.exec_module(m);return m
OAK,PINE,TEAK,EBONY,WHITE,RED,GREEN,NAVY,IRON,COPPER,GOLD,STEEL,SILVER,JADE,ICE,BONE,GLASSY,LAVA,GHOST,PITCH,PAINT=range(21)
横,三角,竹=0,1,2
class 船:
    def __init__(s,f,名,长=None):
        s.名=名;s.L=长 or f['L'];s.h=[float(x) for x in f['h']];s.t=[float(x) for x in f['tp']];s.深=max(1.2,abs(f['dep']) if abs(f['dep'])<s.L*.14 else s.L*.09);s.伸=(s.L*.19,s.L*.05);s.肚=(.62,.18);s.首=.012
        s.桅=[];s.楼=[];s.炮=[];s.泥=[];s.印=[];s.徽帆=None;s.斜=(0,24,0);s.桨=(0,14,.2,.78);s.帆=0xece0c8;s.条=(0xa8301f,0);s.旗=0xa8301f;s.金=.5;s.甲=0;s.深舷=1
        s.料=dict(hull=OAK,wale=EBONY,band=OAK,rail=OAK,deck=PINE,spar=PINE,bottom=EBONY,gun=IRON,lamp=GOLD,oar=PINE)
        s.色=dict(hull=0x7d4c2e,wale=0x3a2c24,bottom=0x2e2622,band=0x1f3654,rail=0xd0a050,deck=0xb08150,spar=0xb08150,gun=0x505a60,lamp=0xd0a050,oar=0xb98a58)
    def 穿(s,**k):
        for a,b in k.items():
            if b>=32:s.料[a]=PAINT;s.色[a]=b
            else:s.料[a]=b
    def 宽(s,t):return float(np.interp(t*6,range(7),s.half()))
    def 顶(s,t):return float(np.interp(t*6,range(7),s.t))
    def half(s):h=list(s.h);h[6]=max(.12,s.L*s.首);return h
    def 位(s,t,v,出=.05):                                            # 舷上一点：t 沿船长，v 在水线到舷顶之间
        w=s.宽(t);tuck=1-(.10+.16*max(0,(t-.72)/.28))*(1-v)*(1 if t>.6 else .5);return ((t-.5)*s.L,s.顶(t)*v,w*tuck+出)
    def 描(s,v,粗=.15,a=.10,b=.88,料=GOLD,花=0,起=.3):                # 沿舷一条描线
        T=np.linspace(a,b,7);s.泥.append((花,起,料,1,.4,[(*s.位(t,v),粗) for t in T]))
    def 首饰(s,料=GOLD,大=1,像=1):                                    # 船首撑架两道，中间一尊像
        k=s.L/51.5*大;X=lambda p:(s.L/2+(p[0]-25.7)*k,s.t[6]+(p[1]-9.2)*k,p[2]*k,p[3]*k)
        s.泥+=[(3,.6,料,1,.6,[X(p) for p in((22.5,6.2,2.6,.24),(25.5,5.6,1.6,.30),(28.5,6.6,.6,.30),(30.4,8.4,.1,.22))]),(3,.6,料,1,.6,[X(p) for p in((22.5,3.6,2.2,.22),(25.5,3.4,1.3,.28),(28.3,5.0,.5,.26),(30.2,8.0,.1,.18))])]
        if 像:s.泥.append((1,.7,料,1,.6,[X(p) for p in((29.6,7.8,0,.5),(31,9.2,0,.62),(32,10.6,0,.5),(32.4,11.6,0,.3))]))
    def 排炮(s,v,n,a=.2,b=.84,大=1):s.炮+=[(0,a+(b-a)*i/max(1,n-1),v,大) for i in range(n)]
    def 盖印(s,字,色=0xa8301f,大=.55,x=.5,y=.5):s.印.append((2,色,大,[(x,y)],字))
    def 写字(s,字,色=0x201a18,大=.5,x=.5,y=.5):s.印.append((3,色,大,[(x,y)],字))
    def 笔(s,点,色=0x201a18,粗=.05):s.印.append((0,色,粗,点,''))
    def 圈(s,r=.33,色=0x201a18,粗=.04,x=.5,y=.5):s.笔([(x+r*np.cos(a),y+r*np.sin(a)) for a in np.linspace(0,2*np.pi,33)],色,粗)
    def 十字(s,大=1,色=0xa8301f,底=None,x=.5,y=.5):                       # 原帆那种平头十字：四端一横，芯子露帆布
        q=lambda a,b:(x+a*大,y+b*大)
        for w,c in((.115,色),(.032,底 or s.帆)):
            s.笔([q(0,-.30),q(0,.32)],c,w*大);s.笔([q(-.24,-.03),q(.24,-.03)],c,w*大)
        for a,b in(((-.09,-.32),(.09,-.32)),((-.09,.34),(.09,.34)),((-.27,-.12),(-.27,.06)),((.27,-.12),(.27,.06))):s.笔([q(*a),q(*b)],色,.06*大)
    def 环印(s,字,色=0x2c3a48,大=.34,x=.5,y=.5):s.圈(.27,色,.028,x,y);s.盖印(字,色,大,x,y)
    def 舱(s,a,b,高,层=1,宽=1,收=-.04,伸=0,顶=0,窗=1,料=OAK,边=GOLD):
        c=[料,边];ink=[0x7f6a52,0xd0b070]
        for i in(0,1):
            if c[i]>=32:ink[i]=c[i];c[i]=PAINT
        s.楼.append((a,b,高,宽,收,伸,层,顶,窗,*c,*ink))
    def 文(s):
        # 徽只画在主帆上，和原船一样：最高那根桅最低一层；徽帆 写着的（第几根桅）是原船别的帆上也有的
        s.桅.sort(key=lambda q:q[0]);主=max(range(len(s.桅)),key=lambda i:s.桅[i][1]);有=set(s.徽帆 if s.徽帆 is not None else [主])
        f=lambda v:f'{float(v):.3f}'.rstrip('0').rstrip('.');J=lambda q:' '.join(f(x) if isinstance(x,(float,np.floating)) else str(int(x)) for x in q);m,c=s.料,s.色
        o=['ship 1',f'name {s.名}',f'length {f(s.L)}','half '+J(map(float,s.half())),'top '+J(s.t),'form '+J((float(s.深),*s.伸,*s.肚)),'sprit '+J((*s.斜,7)),'oars '+J(s.桨),'sails 1',
           'look '+J((m['hull'],m['wale'],m['band'],m['rail'],m['deck'],m['spar'],s.帆,*s.条,s.旗,float(s.金),s.甲)),'more '+J((m['bottom'],m['gun'],m['lamp'],m['oar'],*(c[k] for k in('hull','wale','bottom','band','rail','deck','spar','gun','lamp','oar')),s.帆,s.旗))]
        o+=['mast '+J((*map(float,q[:4]),*q[4:6],float(q[6]) if len(q)>6 else .76,14 if i in 有 else 15)) for i,q in enumerate(s.桅)]+['cabin '+J((*map(float,q[:6]),*q[6:])) for q in s.楼]+['port '+J((q[0],float(q[1]),float(q[2]),q[3])) for q in s.炮]
        for q in s.泥:o.append('clay '+J((q[0],float(q[1]),q[2],q[3],float(q[4]),len(q[5])))+' '+' '.join(J(map(float,p)) for p in q[5])+f' {q[6] if len(q)>6 else 0xb06a3a}')
        if s.印:o.append('art 0 1')
        h=lambda v:f'{min(4095,max(0,round((v+.1)/1.2*4095))):03x}'
        o+=[f'mark {k} {c} {f(z)} '+''.join(h(a)+h(b) for a,b in p)+f' {w}'.rstrip() for k,c,z,p,w in s.印];return '\n'.join(o)+'\n'
if __name__=='__main__':
    import json;量=json.loads((H/'量.json').read_text());样=_('模样');out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True);N=sys.argv[2:] or list(样.船型)
    all_=[]
    for n in N:名,做=样.船型[n];s=船(量[n],名);做(s);t=s.文();(out/f'{n}.ship').write_text(t);all_.append('{%s,%s,R"(%s)"},\n'%(*n.split('_'),t))
    if not sys.argv[2:]:(H.parent/'starts.inc').write_text(''.join(all_));print(len(N),'张，',sum(map(len,all_)),'字')
