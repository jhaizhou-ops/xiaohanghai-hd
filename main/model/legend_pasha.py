"""奥斯曼帕夏旗舰（1600 年代）：细长的深红描金桨船，水线一道绿；船尾一座镶贝母的圆顶亭子，亭后三盏特大金灯；船头长长的镀金撞角。
骨架是 22 型（帝王桨船）：船身、炮、桅、帆照旧，桨、桨手、桨架是引擎另画的。船舷彩画、两头的炮台、撞角、船尾楼和亭子全是这里新造的。"""
船=dict(底='real',
 去=('Caravel 01b','Caravel 03','Caravel 05','Caravel 06','Armor','Caravel Clad','Ports 2','Caravel Flank','Caravel Arsenal','Caravel Upper 2.6','Caravel Haul 2.6','Caravel Upper 0.6','Caravel Haul 0.6',
  'Caravel Main • cut','Caravel Mizzen • cut'),      # 两面大三角帆照原样搬回来，只是顺着红条的边把布裁开（sails）
 色={'Caravel 01 •':[(.12,0x2a1a15),(.89,0x741a1c),(20,0xa5774c)],'Caravel 02':[(1.11,0x6a1d1a),(20,0xb98a50)],
  'Caravel Course':dict(底=0xf0e7d2,条=0xa3201f,数=8),'Caravel Upper':dict(底=0xf0e7d2,条=0xa3201f,数=4),'Caravel Upper 0.3':dict(底=0xf0e7d2),'Caravel Upper 1.3':dict(底=0xf0e7d2)},
 灯=(-19.65,5.65,1.95),
 像座=(19.32,1.98),
)
深红,暗红,绿,檀,贝,贝青,贝粉,板=0x7c1a1d,0x561014,0x1d5a43,0x271513,0xf1ead8,0xcfe4dc,0xefd3cc,0xb8864e
# —— 亭子的平面：椭圆，中心 (CX,0) ——
CX,RX,RZ,地,柱高=-16.75,2.65,2.35,3.12,1.95
def U(a,y,k=1.,o=0.):                                                # 椭圆上一点：a=0 朝船头，k 放大，o 沿法线往外
 n=norm((cos(a)/RX,0,sin(a)/RZ));return(CX+RX*k*cos(a)+n[0]*o,y,RZ*k*sin(a)+n[2]*o)
def drum(a0,a1,y0,y1,k0=1.,k1=1.):return lambda u,v,o=0.:U(a0+(a1-a0)*u,y0+(y1-y0)*v,k0+(k1-k0)*v,o)      # 椭圆筒上的一片面
def ends(end,f,s):                                                   # 两头炮台的边：照底船原来那圈，炮和人都对得上
 w=2.285-1.981*f**3.27 if end>0 else 2.32-.413*f**1.84;return((11.35+(6.65 if end>0 else 5.65)*f)*end,1.85,w*s)
# —— 小件 ——
def star(p,u,v,ru,rv,c,c2,o):                                        # 八角星：两色间着，中间一粒金
 P=lambda t,k,q=0.:p(u+ru*k*cos(t),v+rv*k*sin(t),o+q);C=P(0,0)
 for i in range(8):
  t=pi*i/4;a,b,d=P(t,1.),P(t-pi/8,.52),P(t+pi/8,.52);tri([C,b,a],c,13);tri([C,a,d],c2,13)
 for i in range(4):t=pi*i/2;tri([P(0,0,.012),P(t,.24,.012),P(t+pi/2,.24,.012)],金,13)
def inlay(p,n,c,d,L,u0=0.,u1=1.,o=.03,hue=(贝,贝青,贝粉),rim=金):       # 贝母镶嵌栏板：金框、紫檀地、一颗八角星，四角各一片。L：这一面实际多长、多高
 H=L[1]*(d-c)
 for i in range(n):
  a,b=u0+(u1-u0)*i/n,u0+(u1-u0)*(i+1)/n;w=(b-a)*L[0];g=.035/L[0];patch(p,a+g,b-g,c,d,rim,o)
  e,f=.055/L[0]+g,.055/L[1];patch(p,a+e,b-e,c+f,d-f,檀,o+.022)
  if far:m=(a+b)/2;r=.30*min(w,H);patch(p,m-r/L[0],m+r/L[0],(c+d)/2-r/L[1],(c+d)/2+r/L[1],hue[i%3],o+.045);continue
  r=.40*min(w,H);m,q=(a+b)/2,(c+d)/2;star(p,m,q,r/L[0],r/L[1],hue[0],hue[1+i%2],o+.044)
  h=.13*min(w,H)
  for x,y in((-1,-1),(1,-1),(1,1),(-1,1)):A=(m+x*((b-a)/2-e-.03/L[0]),q+y*((d-c)/2-f-.03/L[1]));tri([p(*A,o+.044),p(A[0]-x*2*h/L[0],A[1],o+.044),p(A[0],A[1]-y*2*h/L[1],o+.044)],hue[1+(i+(x*y>0))%2],13)
def crest(p,n,h,c,v=1.,u0=0.,u1=1.,o=0.):                             # 上沿一排尖叶
 if far:n=max(2,n//3)
 for i in range(n):
  a,b=u0+(u1-u0)*(i+.06)/n,u0+(u1-u0)*(i+.94)/n;m=(a+b)/2;Q=lambda u,y,q=0.:add(p(u,v,o+q),(0,y,0))
  L=[Q(a,0),Q(a+(b-a)*.02,h*.45),Q(m,h),Q(b-(b-a)*.02,h*.45),Q(b,0)]
  if far:tri([L[0],L[2],L[4]],c,13);continue
  C=Q(m,h*.42,.05);[tri([C,L[k],L[k+1]],c if k%2 else tint(c,.86),13) for k in range(4)];D=Q(m,h*.42,-.03);[tri([D,L[k+1],L[k]],tint(c,.75),13) for k in range(4)]
def finial(p,k):                                                     # 金顶：球、颈、尖
 for a,b,r,q in((0,.10,.16,.16),(.10,.34,.06,.20),(.34,.56,.20,.05),(.56,.70,.05,.10),(.70,.98,.10,.015)):rod(add(p,(0,a*k,0)),add(p,(0,b*k,0)),r*k,金,13,7,q*k)
def scrollwork(p,u,v,ru,rv,c,o,flip=1,r=.03,turn=1.6):               # 一枚卷涡
 path([p(u+flip*ru*(1-.86*t/14)*cos(turn*2*pi*t/14),v+rv*(1-.86*t/14)*sin(turn*2*pi*t/14),o) for t in range(15)],r,c,13,3)
def horn(P,r0,r1,c,n=8,k=8):                                        # 顺滑的弯管：过各点，从粗到细；比一节节的 arc 圆
 n=max(3,n//2) if far else n;Q=[P[0]]+list(P)+[P[-1]];o=[]
 for i in range(1,len(Q)-2):
  a,b,d,e=Q[i-1:i+3]
  for j in range(n):t=j/n;o.append(tuple(.5*(2*b[q]+(d[q]-a[q])*t+(2*a[q]-5*b[q]+4*d[q]-e[q])*t*t+(3*b[q]-a[q]-3*d[q]+e[q])*t**3) for q in range(3)))
 o.append(tuple(P[-1]));tube(o,[r0+(r1-r0)*i/(len(o)-1) for i in range(len(o))],c,13,k)
# —— 帆 ——
def sails(part,n,base='real',c=(0xf0e7d2,0xa3201f)):                 # 底船的三角帆，一点一线都不动，只在红白条的边上多裁一刀：原来的布是从帆角散开的扇格，直接染会染成一把锯齿扇子
 import numpy as np
 f=f"{root}/{base}{'_far' if far else ''}Open";v=np.fromfile(f+'.vtx',np.dtype([('p','3f4'),('s','u4'),('uv','2f4')]));i=np.fromfile(f+'.idx','<u4')
 r=next(r for r in json.load(open(f+'.json')) if r[0].startswith('Caravel '+part));start(r[0][8:]);T=v[i[r[2]:r[2]+r[3]]].reshape(-1,3);布=T['s'][:,0]>>24&15==5
 X=T['p'][布][:,:,0];a,b=float(X.min())-1e-3,float(X.max())+1e-3;w=(b-a)/n
 def cut(P,k,s):                                                      # 留下 s*(x-k)>=0 那半
  o=[]
  for A,B in zip(P,P[1:]+P[:1]):
   p,q=s*(A[0]-k),s*(B[0]-k)
   if p>=0:o.append(A)
   if p*q<0:o.append(tuple(x+(y-x)*p/(p-q) for x,y in zip(A,B)))
  return o
 for t,y in zip(T,布):
  s=int(t['s'][0]);m,j,g=s>>24&15,s>>28,s&0xffffff;P=[(*map(float,q['p']),*map(float,q['uv'])) for q in t]
  if not y:
   for q in P:put(q[:3],g,m,j,q[3:])
   continue
  k0,k1=int((min(q[0] for q in P)-a)/w),int((max(q[0] for q in P)-a)/w)
  for k in range(k0,k1+1):
   Q=P if k0==k1 else cut(cut(P,a+k*w,1),a+(k+1)*w,-1)
   for x in range(1,len(Q)-1):
    for q in(Q[0],Q[x],Q[x+1]):put(q[:3],c[(n-1-k)%2],m,j,q[3:])
# —— 船舷 ——
def crimson(a,b,lo,hi,j):
 S=shades(深红);n=18 if far else 36
 for s in(-1,1):
  for i in range(n):p,q=a+(b-a)*i/n,a+(b-a)*(i+1)/n;quad([on(p,lo,s,.045),on(q,lo,s,.045),on(q,hi,s,.045),on(p,hi,s,.045)],S[(j*3+i//4)%4],1)
def topsides():
 start('Legend topsides');strip(-17,18,-.02,.24,绿,.045,1.);m=1 if far else 3
 for j in range(m):crimson(-17,18,.24+.62*j/m,.24+.62*(j+1)/m,j)
 for h,r,c in((-.02,.035,深),(.24,.05,金),(.90,.085,暗红)):bead(-17,18,h,r,c,.06)
 bead(-17,18,.83,.036,金,.075)
 if not far:
  for a,b,n in((-11.,11.,21),(-16.9,-15.1,2),(15.,17.4,3)):
   for p in hullface(a,b,.30,.80):vine(p,n,.5,.30,金,.055,.024)
 path([(form.stem(y)+.05,y,0) for y in(-.9,-.4,0,.4,.8,1.1)],.10,深,13,5)
 if not far:                                                          # 甲板的板缝
  for s in(-1,1):
   for z in(.78,1.12,1.46,1.80,2.12):path([(x,.9+.225*(x/18)**2+.012,s*z) for x in(-11.2,-6,0,6,11.2)],.012,0x5a3a22,1,3)
def flank(end,s,lo=0.,hi=1.):                                        # 炮台侧面：从船舷上沿到炮台边
 def p(u,v,o=0.):
  f=lo+(hi-lo)*u;a,b=on(ends(end,f,s)[0],form.deck,s,.0),ends(end,f,s);q=lerp(a,b,v);return(q[0],q[1],q[2]+s*(.02+o))
 return p
def platforms():
 start('Legend platforms')
 for e in(1,-1):
  n=6 if far else 18
  for s in(-1,1):
   p=flank(e,s);planked(p,n//2,3,深红);path([p(i/n,1.,.03) for i in range(n+1)],.075,暗红,13,4);path([p(i/n,.86,.04) for i in range(n+1)],.034,金,13,4)
  for i in range(n):
   a,b,c,d=ends(e,i/n,-1),ends(e,(i+1)/n,-1),ends(e,(i+1)/n,1),ends(e,i/n,1);quad([a,b,c,d],tint(板,(1,.93,1.05)[i%3]),1)
  B=on(e*11.35,form.deck,1,0);w=2.285 if e>0 else 2.32;p=lambda u,v,o=0.:(e*(11.35-o),B[1]+(1.85-B[1])*v,(2*u-1)*(B[2]+(w-B[2])*v))
  planked(p,4,3,深红);panels(p,2,.16,.80,(绿,),金,.04,.36,gap=.12,flower=金);panels(p,2,.16,.80,(绿,),金,.64,.96,gap=.12,flower=金);edge(p,1.,.07,金)
  for i in range(3):box(((10.47+i*.353)*e,1.20+i*.216,0),(.352,.229,.80),板,1)
def bow():                                                           # 船头炮台的挡墙：镶贝母，上沿一排金叶
 start('Legend bow bulwark')
 for s in(-1,1):
  def p(u,v,o=0.):q=ends(1,.70*u,s);t=.62*(1-.45*u**2.4);return(q[0],q[1]+t*v,q[2]+s*(.02+.12*v+o))
  surf(p,10,1,深红,13);surf(lambda u,v,o=0.:p(1-u,v,-.05),10,1,暗红,13);inlay(p,9,.12,.90,(4.65,.58),o=.02)
  for v,r in((.03,.045),(1.,.06)):edge(p,v,r,金,.0,10)
  crest(p,26,.24,金)
  for u in(0.,1.):q=p(u,0);rod(q,add(p(u,1.),(0,.10,0)),.085,深红,13,6);finial(add(p(u,1.),(0,.08,0)),.50)
def prow():                                                          # 撞角：一根金梁，先平后翘，侧面三道飞栏托着，前半截背上一排金焰，梢上一枚郁金香。x 19.3 到 21.4 上头空着，留给船首像
 start('Legend spur');N=9 if far else 22
 B=lambda t:(16.5+8.9*t,1.25+.30*t+2.3*t**3.2,0);W=lambda t:.56*(1-t)**.72+.085;H=lambda t:.40*(1-t)**.62+.085
 L=[B(i/N) for i in range(N+1)];beam(L,[W(i/N) for i in range(N+1)],[H(i/N) for i in range(N+1)],深,13,金)
 fr=lambda t:(lambda d:(d,cross((0,0,1),d)))(norm(sub(B(min(1,t+.02)),B(max(0,t-.02)))))
 def face(s):
  def p(u,v,o=0.):t=.02+.93*u;d,up=fr(t);return add(add(B(t),mul(up,H(t)*(2*v-1)*.99)),(0,0,s*(W(t)+.005+o)))
  return p
 for s in(-1,1):
  p=face(s);n=5 if far else 14
  for i in range(n):
   patch(p,i/n+.004,(i+1)/n-.004,.20,.80,深红 if i<n*.62 else 0xd29a3e,.012)
  if not far:
   for i in range(8,11):scrollwork(p,(i+.5)/17.5,.5,.024,.26,金,.03,1 if i%2 else -1,.026,1.25)
  for v in(.04,.96):path([p(i/N,v,.02) for i in range(N+1)],.05,金,13,4)
 if far:fw=lambda t,z:add(add(B(t),mul(fr(t)[1],H(t)+.02)),(0,0,z*W(t)));[quad([fw(a,-.66),fw(a+.10,-.66),fw(a+.10,.66),fw(a,.66)],深红,13) for a in(.30,.40,.50)]
 if not far:                                                          # 梁背：红漆一条，两边金线，中间一串金钉
  Tp=lambda t,z,o=0.:add(add(B(t),mul(fr(t)[1],H(t)+.004+o)),(0,0,z*W(t)))
  for i in range(10):a,b=.30+.029*i,.30+.029*(i+1);quad([Tp(a,-.72,.012),Tp(b,-.72,.012),Tp(b,.72,.012),Tp(a,.72,.012)],深红,13);c=Tp((a+b)/2,0,.015);q=.085;[tri([add(c,(0,.03,0)),add(c,(q*x,0,0)),add(c,(0,0,q*y))],金,13) for x in(-1,1) for y in(-1,1)]
 for t in(.62,.68,.74,.80,.86,.91,.955):                              # 前半截一道道箍
  if far and t not in(.68,.80,.91):continue
  d,up=fr(t);c=B(t);w,h=W(t)+.05,H(t)+.05;q=[add(c,add(mul(up,h*b),(0,0,w*a))) for a,b in((-1,-1),(1,-1),(1,1),(-1,1))];[rod(q[k-1],q[k],.055,金,13,4) for k in range(4)]
 n=5 if far else 10                                                   # 背上的金焰
 for i in range(n):
  t=.60+.33*i/(n-1);d,up=fr(t);c=add(B(t),mul(up,H(t)));h=.75*(1-t)**.5+.10;w=.30*(1-t)+.12;a,b=add(c,mul(d,-w)),add(c,mul(d,w));k=add(add(c,mul(up,h*.40)),mul(d,-.05));e=add(add(c,mul(up,h*.62)),mul(d,-.10*h-w*.55));f=add(add(c,mul(up,h*.62)),mul(d,-.10*h+w*.35));m=add(add(c,mul(up,h*1.25)),mul(d,-.75*h))      # 一片往后卷的火舌
  for z in(-1,1):
   o=(0,0,z*.085);K=add(k,o);tri([a,K,e],tint(金,.92),13);tri([e,K,m],金,13);tri([m,K,f],tint(金,.86),13);tri([f,K,b],金,13);tri([a,b,K],深,13)
 T=B(1.);d,up=fr(.99);P=[add(T,mul(d,x)) for x in(-.10,.05,.22,.42,.62)];tube(P,[.12,.19,.21,.12,.015],金,13,8)      # 梢上的郁金香
 for k in range(6):a=2*pi*k/6;v=add(mul(up,cos(a)),(0,0,sin(a)));tri([add(P[0],mul(v,.13)),add(add(P[2],mul(v,.36)),mul(d,.16)),add(P[1],mul(v,.17))],金,13)
 for s in(-1,1):                                                      # 两边三道飞栏，从船舷扫到梁上
  R=[([on(13.2,.80,s,.10),on(15.2,.84,s,.13),(17.2,1.50,s*1.22),(19.3,1.60,s*.66),(21.6,1.95,s*.36)],.085),([on(14.0,.46,s,.10),on(15.8,.50,s,.16),(17.4,1.08,s*.86),(19.2,1.28,s*.60),(20.8,1.55,s*.42)],.07),([on(14.9,.12,s,.08),on(16.3,.14,s,.14),(17.7,.66,s*.42),(18.9,.96,s*.42),(20.0,1.22,s*.42)],.06)]
  for P,r in R:horn(P,r*1.15,r*.8,金,7,7);arc([add(q,(0,-.10,.01*s)) for q in P],.035,暗红,8,3)
  if not far:                                                         # 栏间卷草
   S=lambda P,t:lerp(P[int(t)],P[int(t)+1],t-int(t))
   for a,b in((0,1),(1,2)):                                            # 只在飞栏离开船舷以后有，贴着船舷的会陷进去只剩碎段
    for k in range(3):t=1.95+k*.52;A,Z=S(R[a][0],t),S(R[b][0],t);scrollwork(lambda u,v,o,A=A,Z=Z:add(lerp(A,Z,v),(u,0,s*(.03+o))),0,.5,.20,.46,金,0.,1 if k%2 else -1,.032,1.2)
  ball(on(13.2,.80,s,.12),.13,金,8);ball(on(14.0,.46,s,.12),.11,金,8);ball(on(14.9,.12,s,.10),.10,金,8)
  quad([(16.3,1.80,0),(18.05,1.86,0),(18.05,1.80,s*.31),(16.3,1.72,s*1.4)],暗红,13)      # 梁根盖板，接住炮台前沿
 start('Legend stem head')                                            # 艏柱顶：实木，从撞角根上顶出来，船首像的托座咬这儿
 beam([(17.4,.95,0),(18.2,1.38,0),(18.8,1.72,0),(19.34,1.84,0)],[.34,.32,.30,.28],[.34,.32,.28,.22],0x5a2a1c,0,0x74402a)
 for s in(-1,1):
  scrollwork(lambda u,v,o:(19.02+u,1.80+v,s*(.30+o)),0,0,.15,.15,金,.0,1,.026,1.3)
  if not far:path([(18.0,1.62,s*.33),(18.7,1.97,s*.31),(19.3,2.05,s*.29)],.03,金,13,4)
# —— 船尾 ——
def quarter():                                                       # 亭前的小甲板：两舷挡墙从低到高扫上去，接住亭子
 start('Legend quarterdeck')
 for s in(-1,1):
  top=lambda u:.62+.66*max(0.,(u-.30)/.70)**1.7
  def p(u,v,o=0.):q=ends(-1,.60*u,s);return(q[0],q[1]+top(u)*v,q[2]+s*(.02+.10*v+o))
  h=lambda u,y,o=0.:p(u,y/top(u),o)                                    # 同一面墙，按离地多高量
  surf(p,9,1,深红,13);surf(lambda u,v,o=0.:p(1-u,v,-.05),9,1,暗红,13)
  r=lambda u,v,o=0.:h(u,.58*v,o);inlay(r,7,.12,.92,(3.4,.58),0.,.94,o=.02);edge(r,.03,.045,金,.0,9)
  if not far:
   for i in range(4):scrollwork(h,.55+.115*i,.76+.09*i,.04,.08+.045*i,金,.03,1,.024,1.3)
  edge(p,1.,.065,金,.0,14);crest(p,20,.22,金);rod(p(0,0),add(p(0,1.),(0,.1,0)),.085,深红,13,6);finial(add(p(0,1.),(0,.08,0)),.50)
 stairs((-12.75,1.9,0),(-14.35,地+.02,0),1.15,6,板)
 for s in(-1,1):a,b=(-12.7,2.45,s*.62),(-14.3,地+.62,s*.62);rod(a,b,.05,金,13,5);rod((a[0],1.85,a[2]),add(a,(0,.05,0)),.06,深红,13,5);finial(add(a,(0,.03,0)),.35)
def cabin():                                                         # 亭子底下的舱：花窗、尾炮眼
 start('Legend stern cabin')
 S=[(-17.22,1.80,2.96,1.90,2.16),(-15.9,1.80,2.96,2.05,2.24),(-14.45,1.80,2.96,2.18,2.28)];R=house(S,深红,rows=4,roof=False)
 for k in('右','左'):windows(R[k],4,.16,.86,金,.03,.97,gap=.42,kind='尖',rise=.45,o=.03)
 p=R['尾']
 for a,b in((.41,.59),(.03,.16),(.84,.97)):windows(p,1,.16,.86,金,a,b,gap=.1,kind='尖',rise=.45,o=.03)
 for s in(-1,1):gunhole(p,.5+s*.196,.53,.27,金,o=.04,gun=s>0,l=.62,g=.13)
 for f in R.values():
  if callable(f):edge(f,.05,.06,金,.03);edge(f,.97,.07,金,.03)
 y0=on(-17,.9,1,0)[1];T=lambda u,v,o=0.:(-17.0-.22*v-o,y0+(1.85-y0)*v,(2*u-1)*(1.03+.88*v))      # 尾封板
 planked(T,4,3,深红)
 for s in(-1,1):b=on(-17,.86,s,.0);rod((-17.02,b[1],b[2]),(-17.02,1.90,s*1.93),.10,暗红,13,6);rod((-17.10,b[1],b[2]),(-17.14,1.88,s*1.93),.05,金,13,5);ball((-17.1,b[1],b[2]),.12,金,7)
 panels(T,3,.18,.84,(绿,),金,gap=.16,flower=金);edge(T,0.,.06,暗红)
 if far:return
 for z in(0,-1.62,1.62):                                               # 托起挑台的大卷撑
  horn([(-17.25,1.62,z*.62),(-17.75,1.70,z*.75),(-18.15,2.25,z*.92),(-18.95,2.92,z*.80)],.15,.09,金,7,8);ball((-17.32,1.62,z*.63),.17,金,8)
def kiosk():                                                         # 圆顶亭子
 start('Legend pavilion');n=12;m=2 if far else 6;A=[2*pi*i/n+pi/n for i in range(n)]
 K=n*m;ring=lambda y,k,o:[U(2*pi*i/K,y,k,o) for i in range(K+1)]
 for i in range(K):                                                   # 台：台面、台沿、台底
  a,b=2*pi*i/K,2*pi*(i+1)/K;tri([(CX,地,0),U(a,地,1.,.18),U(b,地,1.,.18)],(板,tint(板,.92))[i//m%2],1);quad([U(a,地-.20,1.,.12),U(b,地-.20,1.,.12),U(b,地,1.,.18),U(a,地,1.,.18)],深红,13);tri([(CX,地-.19,0),U(a,地-.20,1.,.12),U(b,地-.20,1.,.12)],暗红,13)
 path(ring(地,1.,.17),.075,金,13,5);path(ring(地-.20,1.,.12),.05,金,13,4)
 顶=地+柱高
 for i,a in enumerate(A):                                             # 柱：金柱身、金柱头柱础
  q,t=U(a,地,1.),U(a,顶,1.);rod(q,add(q,(0,.16,0)),.17,金,13,8,.12);rod(add(q,(0,.14,0)),add(t,(0,-.30,0)),.085,0xf4d690,13,8 if not far else 4);rod(add(t,(0,-.34,0)),t,.09,金,13,8,.19)
  if not far:
   for y in(.86,1.02,1.18):rod(add(q,(0,y,0)),add(q,(0,y+.05,0)),.115,金,13,8,cap=True)
  b=a+2*pi/n;L=sqrt(sum((x-y)**2 for x,y in zip(U(a,0),U(b,0))))
  if i!=n-1:                                                          # 栏板：两块一档镶贝母，朝船头那一档空着上楼梯
   g=drum(a,b,地,地+.80);surf(g,m,1,深红,13);surf(lambda u,v,o=0.:g(1-u,v,-.05),m,1,暗红,13)
   inlay(g,2,.12,.90,(L,.80),.07,.93,o=.045);edge(g,1.,.06,金,.0,m);edge(g,.05,.045,金,.0,m)
  if far:quad([U(a,顶-.36),U(b,顶-.36),U(b,顶),U(a,顶)],0xe9dcc0,13);continue
  k=10;Y=lambda u:顶-.16-.62*(1-arch('花',(2*u-1)*.995));u0=.075        # 花瓣拱：金边、贝母拱肩
  p=lambda w,y,o=0.:U(a+(b-a)*w,y,1.,o)
  for j in range(k):
   w0,w1=j/k,(j+1)/k;u,v=u0+(1-2*u0)*w0,u0+(1-2*u0)*w1
   quad([p(u,Y(w0)),p(v,Y(w1)),p(v,顶),p(u,顶)],0xe9dcc0,13);quad([p(v,Y(w1),-.06),p(u,Y(w0),-.06),p(u,顶,-.06),p(v,顶,-.06)],0xc9b48e,13);quad([p(u,Y(w0),-.06),p(v,Y(w1),-.06),p(v,Y(w1)),p(u,Y(w0))],深红,13)
  path([p(u0+(1-2*u0)*j/k,Y(j/k),.02) for j in range(k+1)],.042,金,13,4)
  h=drum(a,b,顶-.75,顶)
  for x in(.17,.83):star(h,x,.72,.10/L,.14,深红,绿,.012)
 # 亭里：红毯、靠后栏一圈矮榻、靠枕
 for d,k,c in((1,.80,金),(2,.76,0x8f2326),(3,.50,金),(4,.47,绿)):
  h=地+.022*d;[tri([(CX,h,0),U(2*pi*i/16,h,k),U(2*pi*(i+1)/16,h,k)],c,13) for i in range(16)]
 a0,a1=pi*.56,pi*1.44;f=drum(a0,a1,地,地+.34,.78,.78);w=8
 surf(lambda u,v,o=0.:f(1-u,v,-.03),w,1,深红,13);surf(lambda u,v,o=0.:U(a0+(a1-a0)*u,地+.34,.78+.19*v),w,1,0x9a2a2c,13)
 if not far:
  edge(lambda u,v,o:f(u,v,-.03),1.,.035,金,0.,w)
  for k in range(7):a=a0+(a1-a0)*(k+.5)/7;ball(U(a,地+.48,.90),.17,(贝,金,绿)[k%3],6,.75)
 # 檐：镶贝母的一圈，上下金线，挑出来的垂檐
 e=drum(0,2*pi,顶,顶+.34);surf(e,K,1,深红,13);inlay(e,36 if not far else 12,.14,.88,(15.7,.34),o=.035)
 path(ring(顶,1.,.03),.07,金,13,5);Z=顶+.34
 for i in range(K):
  a,b=2*pi*i/K,2*pi*(i+1)/K;c=深红 if (i*2//m)%2 else 0x8f2326
  quad([U(a,Z-.04,1.,.42),U(b,Z-.04,1.,.42),U(b,Z+.20,.93),U(a,Z+.20,.93)],c,13);quad([U(b,Z-.05,1.,.41),U(a,Z-.05,1.,.41),U(a,Z,1.,0.),U(b,Z,1.,0.)],绿,13)
 path(ring(Z-.04,1.,.42),.055,金,13,5)
 if not far:                                                          # 垂穗
  q=2*pi/60
  for i in range(60):a=i*q;tri([U(a+.08*q,Z-.07,1.,.42),U(a+.92*q,Z-.07,1.,.42),U(a+.5*q,Z-.30,1.,.41)],金 if i%2 else 深红,13)
 dome(Z+.17)
def dome(y0):
 pr=[(.93,0),(.965,.07),(.975,.16),(.95,.30),(.875,.46),(.75,.61),(.57,.75),(.35,.88),(.15,.96),(.03,1.)];h=1.80;N=24 if not far else 12
 if far:pr=pr[::3]
 P=lambda a,i,o=0.:U(a,y0+h*pr[i][1],pr[i][0],o)
 for i in range(len(pr)-1):
  for j in range(N):a,b=2*pi*j/N,2*pi*(j+1)/N;quad([P(a,i),P(b,i),P(b,i+1),P(a,i+1)],深红 if (j//(N//12))%2 else 0x93242a,13)
 path([P(2*pi*j/N,0,.02) for j in range(N+1)],.09,金,13,5)
 for k in range(12 if not far else 6):path([P(2*pi*k/(12 if not far else 6),i,.01) for i in range(len(pr))],.045,金,13,4)
 def g(a):                                                            # 瓜瓣上画花
  def p(u,v,o=0.):
   t=min(len(pr)-1.001,max(0.,v*(len(pr)-1)));i=int(t);f=t-i;r=pr[i][0]*(1-f)+pr[i+1][0]*f;y=pr[i][1]*(1-f)+pr[i+1][1]*f;return U(a+(u-.5)*2*pi/12,y0+h*y+o*y*.9,r,o*(1-y*.7))
  return p
 if far:
  for k in range(12):p=g(2*pi*(k+.5)/12);quad([p(.5,.22,.05),p(.78,.36,.05),p(.5,.50,.05),p(.22,.36,.05)],贝,13)
 if not far:
  for k in range(12):
   p=g(2*pi*(k+.5)/12);star(p,.5,.36,.30,.095,贝,贝青 if k%2 else 贝粉,.03)
   for s in(-1,1):tri([p(.5,.50,.03),p(.5+s*.17,.58,.03),p(.5,.70,.03)],金,13)
   tri([p(.36,.20,.03),p(.64,.20,.03),p(.5,.26,.03)],金,13)
 t=y0+h*.99;ball((-16.9,t+.03,0),.24,金,8);rod((-16.9,t+.05,0),(-16.9,t+.30,0),.20,金,13,8,.13)
def lamps():                                                         # 三盏特大金灯：卷撑从挑台后沿探出去
 start('Legend stern lanterns')
 for (x,y,z),k,a in(((-20.65,3.42,0),2.35,pi),((-19.65,3.94,1.95),1.8,pi-.62),((-19.65,3.94,-1.95),1.8,pi+.62)):
  q=U(a,地-.05,1.,.05);j=lerp(q,(x,y,z),.55);horn([q,(j[0],y-.62,j[2]),(x,y-.42,z),(x,y+.04,z)],.10,.13,金,8,8)
  t=U(a,地+.80,1.,.0);horn([t,add(lerp(t,(x,y+.45,z),.5),(0,.22,0)),(x,y+.42,z)],.07,.06,金,7,6)
  rod((x,y-.30,z),(x,y+.05,z),.10*k,金,13,8,.20*k,cap=True);lantern((x,y,z),k);cage((x,y,z),k)
def cage(p,k):                                                       # 灯上加的：灯肚子一道箍、一圈金叶、顶上叠塔、一弯新月
 c=add(p,(0,.55*k,0));t=add(c,(0,.93*k,0));rod(t,add(t,(0,.14*k,0)),.13*k,金,13,8,.17*k);rod(add(t,(0,.13*k,0)),add(t,(0,.26*k,0)),.17*k,金,13,8,.03*k)
 if far:return
 path([add(c,(.30*k*cos(2*pi*i/6),.40*k,.30*k*sin(2*pi*i/6))) for i in range(7)],.022*k,金,13,4)
 for i in range(12):a=2*pi*(i+.5)/12;q=add(c,(.33*k*cos(a),.72*k,.33*k*sin(a)));tri([add(q,(.07*k*sin(a),0,-.07*k*cos(a))),add(q,(-.07*k*sin(a),0,.07*k*cos(a))),add(q,(.05*k*cos(a),.17*k,.05*k*sin(a)))],金,13)
 m=add(t,(0,.40*k,0));path([add(m,(0,.10*k*sin(a),.10*k*cos(a))) for a in [-.5*pi+2.35*(i/5-1) for i in range(11)]],.022*k,金,13,4);rod(add(t,(0,.24*k,0)),add(t,(0,.31*k,0)),.03*k,金,13,5)
def tug():                                                           # 帕夏的马尾旄：金球、三道马尾
 start('Legend horsetails')
 for s in(-1,1):
  q=(-13.95,1.86,s*1.72);t=(q[0],6.05,q[2]);rod(q,t,.055,深红,13,6);finial(add(t,(0,-.04,0)),.72)
  for y in(2.9,4.6):rod((q[0],y,q[2]),(q[0],y+.10,q[2]),.085,金,13,6,cap=True)
  p=add(t,(0,-.10,0));M=5 if far else 14;rod(add(p,(0,-.06,0)),add(p,(0,.12,0)),.11,金,13,8,cap=True)      # 一把长毛，朱白相间，梢上散开，往船尾飘
  for k in range(M):
   a=2*pi*k/M;c=(深红,贝,暗红,贝粉)[k%4];l=1.55+.25*((k*5)%7)/7;Q=lambda y,w,e:add(p,(cos(a+e)*w-.20*(y/1.6)**2,-y,sin(a+e)*w));e=.30
   for (y,w,b),(y1,w1,b1) in zip([(.0,.06,e),(.35,.13,e),(.95,.15,e*.8)],[(.35,.13,e),(.95,.15,e*.8),(l,.10,.0)]):quad([Q(y,w,-b),Q(y,w,b),Q(y1,w1,b1),Q(y1,w1,-b1)],c,13)
def deck():                                                          # 接舷时人站哪儿：照底船，只是船尾换成站在亭子里（台面 地 + 毯子），楼梯口那一站空着
 return [(318,130,392)]*4+[(0,0,0),(187,206,262),(187,219,247),(164,31,164),(0,0,0)]+[(110,44,110)]*5+[(113,44,113)]+[(110,44,110)]*6+[(110,31,118),(114,44,114),(111,44,111)]+[(110,44,110)]*5+[(164,31,420),(187,219,246),(187,219,244),(187,206,247),(186,131,233),(185,131,197),(185,106,223),(0,0,0)]
def build():sails('Main • cut',9);sails('Mizzen • cut',7);topsides();platforms();bow();prow();quarter();cabin();kiosk();lamps();tug()
