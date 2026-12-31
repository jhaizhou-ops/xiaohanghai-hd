"""换帆：给每型船补上船厂里换得出来、船模上又没有的帆——横帆和三角帆互换、上帆、斜帆、船首帆、船尾帆。接在成品船模后面，原有的顶点和部件一个不动。
sails34.py   → model/<船>Open 和 _farOpen、naval34/<船>Open 的 .vtx .idx .json；model/sails34.h（每张帆什么装配下露面）；model/atlas_spars.inc（着色器用的尺寸）。之后跑 pack/mesh.py
可以重跑：先把上回接的那段裁掉再接，记在 sails34.json。船厂脚本重出了船模也照样再跑一遍就行。14、15、5、6 四型自己就备齐了，不归这里管（yardRig.h）。"""
import json,re,sys
from math import cos,sin,pi,sqrt
from pathlib import Path
import numpy as np
H=Path(__file__).resolve().parent;sys.path.insert(0,str(H))
from atlas_stations import RIGS,station,sheets
from roll import roll_faces
import loft
原={}
for l in (H/'stockrig.h').read_text().splitlines():
    m=re.match(r'\s*\{(\d+),\{(\d+),(\d+),(\d+)\},(\d+),(\d+)\}',l)
    if m and int(m[1]) not in 原:g=list(map(int,m.groups()));原[g[0]]=(g[1:4],g[4])
号=json.loads((H/'sockets34.json').read_text());号={next(iter(r['renderGroups'])).removesuffix('Open'):r['code'] for r in 号}
常,横,角,上,斜,首,尾=range(7)                                        # 一直在；挂横帆时；挂三角帆时；有上帆；有斜帆；船首帆；船尾帆
# 老船（槽号 18 以下）没有尺寸表，桅位从船模上量的。每根桅：行（关节号减一）、原版第几根桅、x、桅顶、原来那张帆的种类（Q 横帆 L 三角帆 B 竹骨硬帆）、帆脚、帆顶、宽，和船模里属于它的部件（逗号后面的是上帆）
老={
'latina':(2,1,[(0,0,4.42,31.5,'L',7.2,27.5,13.,['04 • Main lateen']),(1,1,-11.42,24.,'L',8.6,20.4,8.8,['05 • Mizzen lateen'])]),
'redonda':(3,2,[(0,0,4.42,28.,'Q',6.12,23.04,19.4,['04 • foresail']),(1,1,-11.42,25.,'L',8.4,20.6,8.6,['05 • Mizzen lateen'])]),
'nao':(4,3,[(0,0,4.42,34.5,'Q',7.52,22.45,21.2,['04 • foresail'],['06 • topsail']),(1,1,-11.42,27.,'L',10.4,22.8,8.8,['05 • Mizzen lateen'])]),
'carrack':(6,4,[(0,0,10.,25.4,'Q',8.2,21.6,14.,['rig 0 • course']),(1,2,-11.42,27.2,'L',12.4,23.4,8.2,['05 • Mizzen lateen']),(2,1,-1.,36.4,'Q',8.2,24.2,18.4,['rig 2 • course'],['rig 3 • upper'])]),
'galiot':(11,20,[(0,1,1.88,20.6,'L',5.2,18.2,12.,['Main • parrel','Main • cut lateen','Main • tack'])]),
'galley':(10,21,[(0,1,2.45,22.4,'L',5.2,19.6,12.6,['21b •','21c •','21d •'])]),
'real':(12,22,[(0,0,6.9,20.6,'L',5.4,17.8,10.4,['Main • parrel','Main • cut lateen','Main • tack']),(1,1,-7.3,13.6,'L',5.4,12.2,7.8,['Mizzen • parrel','Mizzen • cut lateen','Mizzen • tack'])]),
'galleass':(13,23,[(0,1,.9,20.,'L',6.2,18.,10.6,['23 • Great parrel','23 • Great lateen','23 • Great running']),(1,0,9.55,18.2,'L',6.4,16.2,8.,['23 • Fore parrel','23 • Fore lateen','23 • Fore running']),(2,2,-9.58,13.8,'L',6.3,12.6,6.8,['23 • Mizzen parrel','23 • Mizzen lateen','23 • Mizzen running'])]),
'coaster':(8,27,[(0,1,2.8,31.,'B',7.6,24.,15.4,['Bamboo 0','Battened canvas 0','Sheet spans 0'])]),
'junk':(7,28,[(0,1,-2.2,35.4,'B',10.2,27.6,15.6,['Bamboo 0','Battened canvas 0','Sheet spans 0']),(1,0,10.3,25.2,'B',8.6,20.4,10.4,['Bamboo 1','Battened canvas 1','Sheet spans 1'])]),
'trader':(9,29,[(0,1,0.,38.,'B',10.4,29.6,14.8,['Bamboo 0','Battened canvas 0','Sheet spans 0']),(1,0,11.5,31.8,'B',10.8,24.8,11.,['Bamboo 1','Battened canvas 1','Sheet spans 1']),(2,2,-11.5,28.4,'B',15.2,24.4,8.6,['Bamboo 2','Battened canvas 2','Sheet spans 2'])]),
'seki':(14,30,[(0,1,1.7,22.,'Q',7.,20.2,14.6,['30b •','30c •','30d •'])]),
'atake':(15,31,[(0,1,1.75,24.2,'Q',9.4,22.4,16.6,['31b •','31c •','31d •'])]),
'sue':(17,32,[(0,0,7.4,21.6,'Q',8.4,19.8,13.8,['32b •','32c •','32d •']),(1,1,-4.9,28.4,'B',10.6,22.8,12.6,['Bamboo 1','Battened canvas 1','Sheet spans 1'])]),
'tekko':(16,33,[(0,1,1.75,23.8,'Q',9.4,22.,17.6,['33b •','33c •','33d •'])])}
号|={n:v[1] for n,v in 老.items()}
def 三角(x,top,脚,宽,后距):                                          # 横帆换下来以后挂的三角帆：帆桁斜着穿过桅，前低后高；不碰后面那根桅，不高过桅顶
    长=min(max(宽*.95,(top-脚)*.55),后距*.95,16.);尖=min(top-1.5,脚+长*1.2);return [(x+长*.34,脚+.5,.86),(x-长*.66,尖,.86),(x+长*.34-.03,脚,.86),(x-长*.66+.12,脚+1.2,.86)]
def 尾帆(y,出,后=0):                                              # 挂在船尾最后头。后桅那张顺船的帆伸到船尾外面的，再往后让，免得撑杆从帆里戳出来
    后=min([后]+[min(p[0] for p in q[0]) for (j,k),q in 出.items() if q[0] and q[1]==角 and min(p[1] for p in q[0])<y+5]);d=min(0.,后-.5+17.2);w=4.4 if d==0 else 3.4
    return [(-17.2+d,y+4.6,.42,-17.+d),(-17.2-w+d,y+1.9,.42,y-3.2),(-17.24+d,y-.6,.42,0.),(-17.1-w+d,y-.4,.42,1.)]
def 老帆(名):
    _,c,桅=老[名];装,_f=原[c];f=loft.Form(名);出={};甲=lambda x:f.sheer(x)+f.deck
    for j,m,x,top,型,脚,主顶,宽,件,*上件 in 桅:
        W=(x,甲(x),0.)
        def 板(kind,a,b,c_,d):return [(*a,W[0]),(*b,W[1]),(*c_,W[2]),(*d,kind)]
        后=[x-q[2] for q in 桅 if q[2]<x-3.];横着=bool(装[m]&2);出[j,0]=(None,横 if 横着 else 角,m,None);u=lambda y,z:(x+.9,y,z)
        if 横着 or 型=='Q':p=板(1,*三角(x,top,脚,宽,min(后,default=99)))
        else:p=板(0,u(主顶-.3,-宽*.45),u(主顶-.3,宽*.45),u(脚,-宽*.5),u(脚,宽*.5))
        出[j,4]=(p,角 if 横着 else 横,m,None)
        if 上件:出[j,1]=(None,上,m,None)
        else:
            底=max(top-1.2,主顶+1.);顶=底+min(5.4,max(2.6,(主顶-脚)*.34));a=宽*.35;出[j,1]=(板(0,u(顶,-a*.76),u(顶,a*.76),u(底,-a),u(底,a)),上,m,顶+2.3)
        前=[q[2] for q in 桅 if q[2]>x+3.]
        if 前:g=min(前)-x;t=top-1.4;n=min(8.2,(t-脚)*.52);p=板(3,(x+g*.36,t,0.),(x+g*.74,t-n,0.),(x+g*.37,t-n+.5,0.),(x+g*.37+.09,t-n+.5,0.))
        else:头=max(17.6,x+7.);t=主顶-.2;b=max(甲(17.)+2.2,脚+1.6);p=板(3,(x+(头-x)*.30,t,0.),(头,b,0.),(x+(头-x)*.36,b+.9,0.),(x+(头-x)*.36+.09,b+.9,0.))
        出[j,3]=(p,斜,m,None)
    前桅=min(桅,key=lambda q:-q[2]);后桅=min(桅,key=lambda q:q[2]);z=甲(18);出[0,6]=([(20.6,z+2.,-2.5,20.1),(20.6,z+2.,2.5,z+2.),(20.6,z-.8,-2.75,0.),(20.6,z-.8,2.75,0.)],首,前桅[1],None)
    y=甲(-16.5)+3.2;出[2 if len(桅)>1 else 1,6]=(尾帆(y,出,-20. if 名 in('latina','redonda','nao','carrack') else 0),尾,后桅[1],None)
    站={'x':{j:x for j,m,x,*_ in 桅},'top':{j:t for j,m,x,t,*_ in 桅}};return 出,站,[]
def 帆(名):                                                          # {(行 j,列 k):(尺寸, 要什么, 原版第几根桅, 绕哪根桅转, 旗杆要加到多高)}，头两项含船模自带的
    if 名 in 老:return 老帆(名)
    s=station(名);g=sheets(名);装,_=原[号[名]];桅=[i for i in range(3) if 装[i]&1];assert len(桅)==len(g),(名,装,len(g));出={};末=len(g)-1
    for j,q in enumerate(g):
        m=桅[j];型=s['mode'][j];x,top,rake=s['x'][j],s['top'][j],s['rake'][j];有={k for k,p in enumerate(q) if p};deck=q[0][1][3]
        for k in 有:出[j,k]=(q[k],横 if k==0 and 型=='Q' else 角 if k in(0,4,5) and not(k==5 and 名!='brigantine') else 上 if k in(1,2) else 常,m,None)
        if 名=='brigantine' and j==0:出[0,5]=(q[5],角,m,None)
        W=(x,deck,rake)
        def 板(kind,a,b,c,d):return [(*a,W[0]),(*b,W[1]),(*c,W[2]),(*d,kind)]
        axis=lambda y:x+(y-deck)*rake
        高=top-3.79;脚=min(p[1] for p in q[0][2:4]) if 型=='Q' else max(deck+2.6,q[0][2][1]-.4);主顶=q[0][0][1] if 型=='Q' else 高
        宽=s['width'][j] if 型=='Q' else min(13.5,max(6.,(高-脚)*.92))
        if 4 not in 有:                                              # 横帆换三角帆，三角帆换横帆
            if 型=='Q':
                p=板(1,*三角(x,top,脚,宽,x-s['x'][j+1] if j<末 else 99))
            else:
                t=高-(1.2 if j==末 and len(g)>1 else .4);u=lambda y,z:(axis(y)+.9,y,z);p=板(0,u(t,-宽*.45),u(t,宽*.45),u(脚,-宽*.5),u(脚,宽*.5))
            出[j,4]=(p,角 if 型=='Q' else 横,m,None)
        if not 有&{1,2}:                                             # 原来没有上帆的桅，杆子接高一截再挂
            底=高+.75;顶=底+min(5.6,max(2.6,(高-脚)*.34));u=lambda y,z:(axis(y)+.9,y,z);a=宽*(.36 if 型=='Q' else .33);出[j,1]=(板(0,u(顶,-a*.76),u(顶,a*.76),u(底,-a),u(底,a)),上,m,顶+2.3)
        # 斜帆：前桅的拉到船头去，后面的拉向前一根桅
        J,K=(j,3) if 3 not in 有 else (j,5) if 5 not in 有 else (1,5)
        if j:
            间=s['x'][j-1]-x;顶=min(top-1.6,高+1.2);长=min(8.2,(顶-脚)*.52);p=板(3,(x+间*.36,顶,0.),(x+间*.74,顶-长,0.),(x+间*.37,顶-长+.5,0.),(x+间*.37+.09,顶-长+.5,0.))
        else:
            头=min(23.2,max(19.6,x+9.));顶=高-.4;底=脚+3.2;p=板(3,(axis(顶)+(头-x)*.34,顶,0.),(头,底,0.),(axis(底)+(头-x)*.40,底+.9,0.),(axis(底)+(头-x)*.40+.09,底+.9,0.))
        出[J,K]=(p,斜,m,None)
    f=loft.Form(名);z=f.sheer(18)+f.deck
    出[0,6]=([(21.4,z+2.0,-2.7,20.9),(21.4,z+2.0,2.7,z+2.0),(21.4,z-.9,-2.95,0.),(21.4,z-.9,2.95,0.)],首,桅[0],None)
    y=f.sheer(-16.5)+f.deck+3.2;出[末 if (末,6)not in 出 else 末+1,6]=(尾帆(y,出),尾,桅[-1],None)
    return 出,s,g
def 表(名):
    出,_,_=帆(名);return [[出[j,k][0] if (j,k) in 出 else None for k in range(7)] for j in range(3)]
def 旗(名):                                                          # 每行：那根桅上的旗原来挂在哪（x）、旗多长、桅接高以后往哪挪（x、y）。量的是船模
    路=H/f'{名}Open.vtx';v=np.fromfile(路 if 路.exists() else H/f'{名}.vtx',顶点);q=v[v['s']>>28==8];料=(q['s']>>24)&15;行=[(0,0,0,0)]*3;出=帆(名)[0]
    for (j,k),(板,_,_,杆高) in 出.items():
        if k!=1 or not 杆高:continue
        x,底,斜=板[0][3],板[1][3],板[2][3];轴=lambda y:x+(y-底)*斜
        for m in(7,8):
            a=q[料==m];钉=sorted({(float(p[0]),float(p[1])) for p in a['p'][(a['t'][:,0]==0)&(a['t'][:,1]==0)]});尖=sorted({float(p[0]) for p in a['p'][a['t'][:,0]==1]})
            for (px,py),e in zip(钉,尖):
                if abs(px-轴(py))<1.2 and py<杆高:行[j]=(px,px-e,轴(杆高)-轴(py),杆高-.1-py)
    return 行
顶点=np.dtype([('p','<3f4'),('s','<u4'),('t','<2f4')])
# ---------- 网格 ----------
麻,深,榆,黑=0xb69058,0x3e2b24,0x90603d,0x33291f
加=lambda a,b:tuple(x+y for x,y in zip(a,b));减=lambda a,b:tuple(x-y for x,y in zip(a,b));乘=lambda a,n:tuple(x*n for x in a);间=lambda a,b,t:加(a,乘(减(b,a),t))
叉=lambda a,b:(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]);单=lambda a:乘(a,1/max(1e-9,sqrt(sum(x*x for x in a))))
class 手:
    def __init__(s,远):s.远=远;s.件=[];s.点=None
    def 起(s,名):s.点=[];s.件.append(('Caravel '+名,s.点))
    def 角(s,p,c,m,j,t):s.点.append((*p,j<<28|m<<24|c,*t))
    def 面(s,q,c,m=0,j=0,uv=((0,0),(1,0),(1,1),(0,1))):
        for k in(0,1,2,2,3,0):s.角(q[k],c,m,j,uv[k])
    def 杆(s,a,b,r,c,m=0,n=6,R=None,j=0,uv=None):
        R=r if R is None else R;n=min(n,4) if s.远 else n;w=单(减(b,a));d=单(叉(w,(0,0,1) if abs(w[2])<.85 else (1,0,0)));e=叉(w,d);p=v=None
        for k in range(n+1):
            z=加(乘(d,cos(2*pi*k/n)),乘(e,sin(2*pi*k/n)));q,t=加(a,乘(z,r)),加(b,乘(z,R))
            if k:s.面([p,q,t,v],c,m,j,(uv[0],uv[0],uv[1],uv[1]) if uv else ((0,0),(1,0),(1,1),(0,1)))
            p,v=q,t
    def 绳(s,a,b,r,n,j,pin):
        for k in range(n):s.杆(间(a,b,k/n),间(a,b,(k+1)/n),r,0x9d7d4f,3,3,j=j,uv=((k/n,pin),((k+1)/n,pin)))
def 做(名,远):
    出,s,g=帆(名);h=手(远);f=loft.Form(名);甲=lambda x:f.sheer(x)+f.deck;半=lambda x:f.side(x,f.deck,1)[2];布=0xe9cb90 if 名 in('dhow','sambuk') else 0xd4b576 if 名=='cog' else 0xf2e1bc
    旧={(j,k) for j,q in enumerate(g) for k,p in enumerate(q) if p}|{x for x,q in 出.items() if q[0] is None};底=64 if 名 in 老 else 0;根=lambda j:j if 名 not in 老 else j if j in s['x'] else 0;调=lambda c,n:sum(min(255,int(((c>>i)&255)*n))<<i for i in(0,8,16))
    for (j,k),(板,要,_,杆高) in sorted(出.items()):
        if (j,k) in 旧:continue
        a,b,c,d=(p[:3] for p in 板);式=板[3][3];码=8*k+底;主=k in(0,4);节=j+1;h.起(('Course ' if 主 else 'Upper ')+f'{j}.{k}');列=(10 if 远 else 24) if 主 else (7 if 远 else 16);行=(9 if 远 else 20) if 主 else (6 if 远 else 12)
        处=lambda u,v:间(间(a,b,u),间(c,d,u),v);染=lambda t:[(u,v+码) for u,v in t];色=调(布,1. if 主 else 1.03)
        for i in range(列):
            for n in range(行):uv=[((i+p)/列,(n+q)/行) for p,q in((0,0),(1,0),(1,1),(0,1))];h.面([处(*t) for t in uv],色,5,节,染(uv))
        for q,uv in roll_faces(lambda u,v:处(u,0.),列,False,远):h.面(q,色,5,节,染(uv))
        for u in(0.,1.):
            for n in range(行):uv=[(u,(n+i)/行) for i in(0,1)];h.杆(处(*uv[0]),处(*uv[1]),.03 if 主 else .024,麻,14,3,j=节,uv=染(uv))
        def 桁(p,q,r,y,c0=榆):
            def 段(l,t,w,c):h.杆(间(p,q,l),间(p,q,t),w,c,0,7,w*.91,j=节,uv=((l,y+码),(t,y+码)))
            段(-.026,1.026,r,c0)
            if not 远:
                for t in(0.,.226,.446,.667,.866,1.):段(t-.009,t+.009,r*1.1,深)
        if 式<2:桁(a,b,.142 if 主 else .10,0.)
        if 式==1 and k==6:桁(c,d,.065,1.)
        if 式==3:桁(a,b,.039,0.,0x684030)
        x=s['x'][根(j) if 名 in 老 else min(j,len(s['x'])-1)];桅顶=s['top'][根(j) if 名 in 老 else min(j,len(s['x'])-1)];轴=lambda y:(x+(y-板[1][3])*板[2][3],y,0.)
        if 杆高:h.杆(轴(桅顶-1.7),轴(杆高),.13,榆,0,7,.06);h.杆(轴(杆高),轴(杆高+.2),.10,麻,13,6,.05)
        if k==6 and 要==首:h.杆((18.4,甲(18)+.5,0),(21.4,a[1],0),.13,榆,0,6,.09)
        if k==6 and 要==尾:座=(-15.4,甲(-15.4)+.3,0) if a[0]>-17.3 else (a[0],c[1]-.3,0);h.杆(座,(a[0]+.2,a[1]+.3,0),.11,榆,0,6,.06);h.杆((-15.6,甲(-15.6)+.7,0),(b[0]-.1,c[1]-.2,0),.09,榆,0,6,.05)
        h.起(f'Haul {j}.{k}');绳=lambda n,去:h.绳((a,b,c,d)[n],去,.038 if 主 else .028,2 if 远 else 6,节+3,码+n)
        if k==6:绳(2,(17.6,甲(17.6)+.4,-.5) if 要==首 else (-16.2,甲(-16.2)+.6,-.3));绳(3,(17.6,甲(17.6)+.4,.5) if 要==首 else (-16.2,甲(-16.2)+.6,.3));continue
        if 式==3:绳(0,轴(min(桅顶,a[1]+1.4)));绳(2,(c[0]-.8,甲(c[0])+.6,-.6));continue
        if 主 and 式==0:
            for n,z in((2,-1),(3,1)):绳(n,(x,甲(x)+.9,z*(半(x)-.16)))
        elif 主:绳(0,(x+.04,甲(x)+.9,-半(x)+.16));绳(3,(x-.12,甲(x)+.9,半(x)-.16))
        else:绳(2,加(轴(c[1]-.45),(-.15,0,-.19)));绳(3,加(轴(d[1]-.45),(-.15,0,.19)))
    return h.件
def 接(路,件,册):
    v=np.fromfile(路.with_suffix('.vtx'),顶点);i=np.fromfile(路.with_suffix('.idx'),'<u4');a=json.loads(路.with_suffix('.json').read_text());键=str(路.relative_to(H));b=册.get(键)
    if b and len(a)==b[3] and len(v)==b[4]:v,i,a=v[:b[0]],i[:b[1]],a[:b[2]]      # 上回接过的裁掉
    册[键]=[len(v),len(i),len(a)]
    for 名,点 in 件:
        q=np.array([tuple([p[:3],p[3],p[4:]]) for p in 点],顶点);u,back=np.unique(q.view('V24'),return_inverse=True);a.append([名,31,len(i),len(back),-1]);i=np.concatenate([i,back.reshape(-1).astype('<u4')+len(v)]);v=np.concatenate([v,u.view(顶点)])
    册[键]+=[len(a),len(v)];v.tofile(路.with_suffix('.vtx'));i.tofile(路.with_suffix('.idx'));路.with_suffix('.json').write_text(json.dumps(a,ensure_ascii=False))
名单=[*(n for n in RIGS if n not in('line','frigate')),*老]
def 高(名,码,册):                                                      # 船连旗杆最高到哪（前后位置、高），后面三个是各行加了上帆接高的桅；船台按它给船留地方
    路=H/f'{名}Open.vtx';路=路 if 路.exists() else H/f'{名}.vtx';v=np.fromfile(路,顶点)['p'];n=册.get(str(路.relative_to(H).with_suffix('')));v=v[:n[0]] if n else v;v=v[(v[:,1]<60)&(v[:,1]>5)];i=np.argmax((v[:,1]-6)/(62-np.hypot(v[:,0],v[:,2])));行=[(v[i,0],v[i,1])]+[(0,0)]*3
    if 名 in 名单:
        for (j,k),(板,_,_,杆) in 帆(名)[0].items():
            if k==1 and 杆:行[1+j]=(板[0][3]+(杆-板[1][3])*板[2][3],杆+.2)
    return '{'+','.join('{%.2ff,%.2ff}'%tuple(map(float,q)) for q in 行)+'}, // '+名
def 头(册):
    行=[]
    for 名 in 名单:
        出,_,_=帆(名);t=[(0,0)]*24
        for (j,k),(_,要,m,_) in 出.items():t[j*8+k]=(要,m)
        行.append((号[名],'{'+','.join('{%d,%d}'%x for x in t)+'}, // '+名))
    加=['0']*34
    for 名 in 名单:加[号[名]]=str(sum(1<<j for (j,k),q in 帆(名)[0].items() if k==1 and q[3]))
    件=[(老[n][1],t,q[0]*8+u) for n in 老 for q in 老[n][2] for u,g in enumerate(q[8:]) for t in g]
    全=dict(行);return ('// model/sails34.py 写的，别手改。按原版船型、再按帆件的号（桅行×8＋列）：这张帆要什么装配才露面（0 一直在 1 挂横帆 2 挂三角帆 3 上帆 4 斜帆 5 船首帆 6 船尾帆）、看原版第几根桅\n#pragma once\nstruct SailRule {unsigned char need,mast;};\nconstexpr bool sailSet[34]={'+','.join('1' if c in 全 else '0' for c in range(34))+'};\nconstexpr SailRule sailRules[34][24]={\n'+'\n'.join(全.get(c,'{},') for c in range(34))+'\n};\n// 老船原有的帆是哪几件：船型、部件名开头（Caravel 之后）、帆件的号\nconstexpr struct {int code;const char *tag;int group;} sailTags[]={\n'+',\n'.join('{%d,"%s",%d}'%x for x in 件)+'};\n// 哪几行的上帆是接高了桅杆新加的，挂上时旗也升到新杆顶\nconstexpr unsigned char topAdded[34]={'+','.join(加)+'};\n// 船连旗杆最高到哪：前后、高；头一个是原来的，后三个是第几行桅接高以后\nstruct RigTop {float x,y;};\nconstexpr RigTop rigTops[34][4]={\n'+'\n'.join(高(n,c,册) for n,c in sorted([*((n,号[n]) for n in 名单),('light',5),('hull',6),('frigate',14),('line',15)],key=lambda q:q[1]))+'\n};\n')
if __name__=='__main__':
    p=H/'sails34.json';册=json.loads(p.read_text()) if p.exists() else {}
    for 名 in 名单:
        近=做(名,False);远=做(名,True)
        for 路,件 in((H/f'{名}Open',近),(H/f'{名}_farOpen',远),(H/f'naval34/{名}Open',近)) if 名 not in('seki','atake','sue','tekko') else ((H/名,近),(H/f'{名}_far',远),(H/f'naval34/{名}',近)):
            if 路.with_suffix('.vtx').exists():接(路,件,册)
            else:print('没有',路)
        print(名,号[名],len(近)//2,'张',sum(len(q) for _,q in 近)//3,'个三角',flush=True)
    p.write_text(json.dumps(册));(H/'sails34.h').write_text(头(册))
    import atlas_stations;atlas_stations.export()
