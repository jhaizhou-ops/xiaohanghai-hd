"""野地里的农庄怎么摆：每种民居样式三个版本，构件、着色和城里是同一套（buildkit.py、streets.py、elevations.py）。
build.py 把 table() 写进 tables.h，farms.inc 读。坐标：正面朝 -z（朝着路），原点是院子当中，地面在 0；坡由着色器按那块地补。"""
from math import pi
from pathlib import Path
from random import Random
import buildkit,elevations as art
from streets import recipes,storey,HOUSE
STYLES=26;KINDS=3;MOST=9                                   # 每个版本最多几件
HOUSES,BARNS,YARD=range(3)                                 # 远看只剩房和仓房；院墙、草垛、棚子近了才画
rgb=lambda c,k:sum(min(255,max(0,round(q*k)))<<j for q,j in zip(bytes.fromhex(c),(16,8,0)))
def stead(style,kind):
    r=Random(style*97+kind*31);rec=recipes[style];out=[];walls,roofs=art.walls[style].split(),art.roofs[style].split();forms=rec['forms']
    earthy=style in(9,10,13,20);east=style in(15,16,17,25);flat=forms[0][0]=='flat'
    wc=walls[kind%min(3,len(walls))];rc=roofs[kind%len(roofs)]
    def put(rank,name,v,x,z,w,d,H,rise,a,floors=1,wall=None,roof=None,rs=None,ws=None):
        out.append((rank,x,z,w,d,H,rise,a,wall if wall is not None else rgb(wc,r.uniform(.94,1.05)),roof if roof is not None else rgb(rc,r.uniform(.92,1.08)),
            buildkit.module(name,w,floors,v)<<22|(art.roofskin[style] if rs is None else rs)<<18|(art.wallskin[style] if ws is None else ws)<<14|r.getrandbits(14),HOUSE|style<<8|floors<<4))
    def form(k):
        name,vs,_=forms[k%len(forms)];v=vs[(kind+k)%len(vs)]
        return ('eave',v%4) if name=='gable' else ('machiya',v%3) if name=='machiya' else (name,v)      # 山墙朝街的窄楼是城里的，乡下长边朝着路
    # 正房
    name,v=form(0);w=r.uniform(6.6,8.2)-(1.2 if style==20 else 0);d=r.uniform(4.9,5.8);floors=2 if kind==1 and name in('eave','hip','flat','veranda','machiya') and style not in(9,10,11) else 1
    H=storey[style]*(1.+.9*(floors-1))*r.uniform(.94,1.02)+(1.5 if name=='malay' else 0);pitch=min(rec['pitch'],1.05);tall=lambda d:max(.2,d/2*pitch)
    put(HOUSES,name,v&1 if name in('hip','hut') else v,0,1.4,w,d,H,tall(d),0,floors)
    # 仓房或偏房：矮一截，横过来，和正房围成院子
    s=-1 if kind%2 else 1;name,v=form(kind);bw,bd=r.uniform(4.6,5.6),r.uniform(3.5,4.1)
    if name=='malay':name,v='hut',0
    put(BARNS,name,v&1 if name in('hip','hut') else v,s*(w/2+bd/2+.75),-1.3,bw,bd,storey[style]*.80,tall(bd),-s*pi/2,1,roof=rgb(roofs[(kind+1)%len(roofs)],.96))
    # 草棚，靠在另一头
    if kind!=1:put(YARD,'hut',0,-s*(w/2+1.7),2.3,2.7,2.3,1.55,.75 if not flat else .3,0,wall=rgb('8a7355' if not earthy else wc,.95),roof=rgb('9a8660' if not flat else rc,1),rs=art.THATCH if not flat else art.EARTH,ws=art.PLANK if not earthy else art.EARTH)
    # 草垛
    for k in range(1 if kind==0 else 2 if kind==1 else 0):
        if not flat:put(YARD,'hut',0,-s*(w/2+1.9+.2*k),-.2-2.5*k,1.9-.3*k,1.9-.3*k,.62,1.5-.2*k,.4+k,wall=rgb('b59c5e',1),roof=rgb('b7a067',1),rs=art.THATCH,ws=art.THATCH)
    # 院墙：朝路一面留门，两边收进去
    v={15:1,17:1,18:1,25:1,13:2,11:2,20:2,16:2,3:2,1:2}.get(style,3 if style in(8,9,10) else 0);h=1.02 if v==2 else 1.15 if v!=1 else 1.45;L=-(w/2+2.9);R_=w/2+bd+.9
    if s<0:L,R_=-R_,-L
    front=-4.7;gate=r.uniform(-1.2,1.2)
    for a,b in ((L,gate-1.1),(gate+1.1,R_)):
        if b-a>.8:put(YARD,'wall',v,(a+b)/2,front,b-a,.32,h,0,0)
    for x in(L,R_):put(YARD,'wall',v,x,(front+2.6)/2,2.6-front,.32,h,0,pi/2)
    assert len(out)<=MOST;return out
def table():
    rows=[];heads=[]
    for style in range(STYLES):
        for kind in range(KINDS):
            got=stead(style,kind) if style in recipes else [];heads.append((len(rows),len(got)));rows+=got
    main=[int(l.split('\t')[2]) for l in (Path(__file__).parent/'ports1700.tsv').read_text().splitlines()[1:98]];assert all(k in recipes for k in main)
    return ['static constexpr int farmKinds=%d;'%KINDS,'static constexpr int farmStyles[97]={'+','.join(map(str,main))+'};','static constexpr int farmHeads[%d][2]='%len(heads)+'{'+','.join('{%d,%d}'%h for h in heads)+'};',
        'static constexpr struct{int rank;float x,z,w,d,H,rise,turn;unsigned wall,roof,look,style;} farmRows[]={'+','.join('{%d,%s}'%(q[0],','.join('%.3ff'%v for v in q[1:8])+','+','.join('%du'%v for v in q[8:]))for q in rows)+'};']
