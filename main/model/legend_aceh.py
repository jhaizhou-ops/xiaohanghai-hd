"""亚齐大桨船（1629，围马六甲的那条“世界的恐怖”）：深红硬木长船身；船头一只张着钩嘴的镀金凶鸟，两翼羽毛顺着船舷往后铺；矮艏楼上三门重炮朝前；船尾三层翘檐金顶楼。
骨架是 23 型（加莱赛）：船身、炮、桅、帆照旧，桨、桨手、桨架是引擎另画的。船舷彩画、两头的平台、艏楼、鸟、船尾楼全是这里新造的。"""
船=dict(底='galleass',雕=[('27',(19.9,0.95,0),5.2,14,0,1.25,0)],
 去=('Caravel 01b','Caravel 03','Caravel 05','Caravel 06','Caravel 07','Armor','Caravel Clad','Ports 2','Caravel Flank','Caravel Arsenal','Caravel Upper 2.6','Caravel Haul 2.6','Caravel Upper 0.6','Caravel Haul 0.6',
  'Caravel 23 • Great lateen','Caravel 23 • Fore lateen','Caravel 23 • Mizzen lateen'),      # 三面大三角帆照原样搬回来，只是顺着红条的边把布裁开（sails）
 色={'Caravel 01 •':[(.16,0x231410),(1.56,0x5e1a16),(20,0xa06a40)],'Caravel 02':[(1.80,0x4a1a14),(20,0xb07c46)],
  'Caravel Course':dict(底=0xeee3cc,条=0x9c1c1e,数=8),'Caravel Upper':dict(底=0xeee3cc,条=0x9c1c1e,数=4),'Caravel Upper 0.3':dict(底=0xeee3cc),'Caravel Upper 1.3':dict(底=0xeee3cc),'Caravel Upper 2.3':dict(底=0xeee3cc)},
 灯=(-19.05,5.42,2.78),
 像座=(19.62,2.60),
)
血,暗血,乌木,瓦,旧金,板,象牙,贝=0x741a18,0x4c1210,0x2a1512,0xc98a2a,0xc8922f,0xa8743f,0xeadfc4,0xcfa850
# —— 小件 ——
def ends(end,f,s,y=2.32):                                            # 两头平台的边：照底船原来那圈，炮和人都对得上
 w=(2.55 if end<0 else 2.82)+.45*sin(pi*f)-(1.68 if end>0 else .41)*f**3;return(end*(10.65+(7.35 if end>0 else 6.35)*f),y,s*w)
def catmull(P,n):
 Q=[P[0]]+list(P)+[P[-1]];o=[]
 for i in range(1,len(Q)-2):
  a,b,d,e=Q[i-1:i+3]
  for j in range(n):t=j/n;o.append(tuple(.5*(2*b[q]+(d[q]-a[q])*t+(2*a[q]-5*b[q]+4*d[q]-e[q])*t*t+(3*b[q]-a[q]-3*d[q]+e[q])*t**3) for q in range(len(b))))
 return o+[tuple(P[-1])]
def horn(P,r0,r1,c,n=7,k=8,mat=13,fn=2):                                  # 顺滑的弯管，从粗到细
 o=catmull(P,fn if far else n);tube(o,[r0+(r1-r0)*i/(len(o)-1) for i in range(len(o))],c,mat,k)
def star(p,u,v,ru,rv,c,c2,o,m=8):                                    # 多瓣花
 P=lambda t,k,q=0.:p(u+ru*k*cos(t),v+rv*k*sin(t),o+q);C=P(0,0,.02)
 for i in range(m):t=2*pi*i/m;a,b,d=P(t,1.),P(t-pi/m,.55),P(t+pi/m,.55);tri([C,b,a],c,13);tri([C,a,d],c2,13)
def scrollwork(p,u,v,ru,rv,c,o,flip=1,r=.03,turn=1.6,fine=True):               # 一枚卷涡
 path([p(u+flip*ru*(1-.86*t/14)*cos(turn*2*pi*t/14),v+rv*(1-.86*t/14)*sin(turn*2*pi*t/14),o) for t in range(0,15,1 if fine else 2)],r,c,13,3)
def carved(p,n,c,d,L,u0=0.,u1=1.,o=.03,地=(血,乌木)):                  # 红地金花的雕板：金框、深地、一朵大花，两旁卷叶。L：这一面实际多长、多高
 for i in range(n):
  a,b=u0+(u1-u0)*i/n,u0+(u1-u0)*(i+1)/n;w=(b-a)*L[0];h=(d-c)*L[1];g=.05/L[0];patch(p,a+g,b-g,c,d,旧金,o)
  e,f=g+.055/L[0],.055/L[1];patch(p,a+e,b-e,c+f,d-f,地[i%2],o+.022);m,q=(a+b)/2,(c+d)/2;r=.36*min(w,h)
  if far:patch(p,m-r/L[0],m+r/L[0],q-r/L[1],q+r/L[1],金,o+.045);continue
  star(p,m,q,r/L[0],r/L[1],金,旧金,o+.044);star(p,m,q,.42*r/L[0],.42*r/L[1],血 if i%2 else 象牙,暗血 if i%2 else 贝,o+.075,6)
  if w>1.6*h:
   for s in(-1,1):scrollwork(p,m+s*(r+.22*(w-2*r))/L[0],q,.15*(w-2*r)/L[0],.30*h/L[1],金,o+.05,s,.022,1.35,False)
def sails(part,n,base,c=(0xeee3cc,0x9c1c1e)):                        # 底船的三角帆，一点一线都不动，只在红白条的边上多裁一刀：原来的布是从帆角散开的扇格，直接染会染成一把锯齿扇子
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
def topsides():
 start('Legend topsides');S=shades(血,(1,.90,1.10,.82))
 def planks(lo,hi,m,j0):
  m=m if not far else 1;n=18 if far else 36
  for j in range(m):
   a,b=lo+(hi-lo)*j/m,lo+(hi-lo)*(j+1)/m
   for s in(-1,1):
    for i in range(n):p,q=-17+35*i/n,-17+35*(i+1)/n;quad([on(p,a,s,.05),on(q,a,s,.05),on(q,b,s,.05),on(p,b,s,.05)],S[((j+j0)*3+i//4)%4],1)
 planks(.12,.68,3,0);planks(1.24,1.58,2,1);strip(-17,18,.68,1.24,乌木,.05,1.)
 for h,r,c in((.12,.10,0x1b100d),(.68,.055,旧金),(1.24,.055,旧金),(1.57,.10,暗血)):bead(-17,18,h,r,c,.08,13,1.,5 if not far else 3)
 if not far:bead(-17,18,1.44,.035,金,.08)
 for p in hullface(-11.0,11.0,.72,1.20):carved(p,15,.02,.98,(22.,.48),o=.035)
 for p in hullface(-16.8,-14.7,.72,1.20):carved(p,2,.02,.98,(2.1,.48),o=.035)
 path([(form.stem(y)+.06,y,0) for y in(-1.6,-1.,-.4,.2,.8,1.4,1.75)],.15,0x3a1712,0,6)
 if not far:                                                          # 甲板的板缝、撑到舷外的肋
  for s in(-1,1):
   for z in(.82,1.2,1.6,2.0,2.4,2.8):path([(x,1.58+.225*(x/18)**2+.012,s*z) for x in(-10.5,-5,0,5,10.5)],.012,0x54331f,1,3)
def plume(s,x,h,l,w,rise,c,c2,d=.09,tilt=.2,rib=.05):               # 船舷上一片长羽：从 x 往后 l 长，中间起棱，梢往外翘，好压住后头那片的根
 P=lambda t,k,q=0.:on(x-l*t,h+rise*t*t+k*w*(sin(pi*min(1.,t*.86+.14))**.6),s,d+q+tilt*t);n=4 if not far else 2
 L=[i/n for i in range(n+1)]
 for a,b in zip(L,L[1:]):
  for k,cc in((1,c),(-1,c2)):quad([P(a,0,rib),P(b,0,rib if b<1 else .01),P(b,k if b<1 else 0),P(a,k)],cc,13)
def wings():                                                         # 凶鸟的两翼：三排长羽从船头往后铺，一片压一片，深色衬边；根上一排短鳞羽
 start('Legend wings')
 for s in(-1,1):
  for r,(h,l,n) in enumerate(((.36,2.3,5),(.76,2.15,4),(1.16,1.75,2))):
   for i in range(n-1,-1,-1):
    if far and i%2:continue
    x=17.35-.12*r-i*.86;d=.085+.006*((i+r)%2)+.004*r;c=((金,旧金),(0xb02a20,0x7c1712))[(i+r)%2];y=h-.015*i
    if not far:
     P=lambda t,k:on(x+.05-(l+.12)*t,y+.10*t*t+k*.235*(sin(pi*min(1.,t*.86+.14))**.6),s,d-.016+.2*t)
     for a in range(5):a,b=a/5,(a+1)/5;quad([P(a,-1),P(b,-1 if b<1 else 0),P(b,1 if b<1 else 0),P(a,1)],0x240c0a,13)
    plume(s,x,y,l,.185,.10,*c,d)
  if far:continue
  for r in range(4):
   for i in range(2):plume(s,17.72-.30*i-.04*r,.32+.31*r-.02*i,.62,.14,.03,(0xa3231c,金)[(i+r)%2],(0x6e1512,深)[(i+r)%2],.15+.012*i+.007*r,.10,.04)
def flats():                                                         # 两头的平台
 start('Legend platforms')
 for e in(1,-1):
  n=6 if far else 18
  for s in(-1,1):
   def p(u,v,o=0.):b=ends(e,u,s);a=on(b[0],form.deck,s,0.);q=lerp(a,b,v);return(q[0],q[1],q[2]+s*(.02+o))
   planked(p,n//2,3,血);path([p(i/n,1.,.03) for i in range(n+1)],.085,乌木,13,4);path([p(i/n,.80,.05) for i in range(n+1)],.042,旧金,13,4)
  for i in range(n):quad([ends(e,i/n,-1),ends(e,(i+1)/n,-1),ends(e,(i+1)/n,1),ends(e,i/n,1)],tint(板,(1,.92,1.06)[i%3]),1)
  B=on(e*10.65,form.deck,1,0);w=ends(e,0,1)[2];p=lambda u,v,o=0.:(e*(10.65-o),B[1]+(2.32-B[1])*v,(2*u-1)*(B[2]+(w-B[2])*v))
  planked(p,4,3,血);carved(p,2,.14,.84,(5.6,.70),.03,.37);carved(p,2,.14,.84,(5.6,.70),.63,.97);edge(p,1.,.075,旧金)
  for i in range(2):box((e*(9.96+.36*i),1.80+.19*(i+.5),0),(.36,.19*(i+1),.86),板,1)
# —— 艏楼 ——
楼=3.66
def fo(t,s,y,o=0.):                                                  # 艏楼的边：t 0 在后、1 在正前中央
 u=min(1.,t/.72);x=12.9+4.25*u;f=(x-10.65)/7.35;w=ends(1,f,1)[2]+.06
 if t>.72:k=(t-.72)/.28;a=k*pi/2;x=17.15+.62*sin(a);w=w*cos(a)**.75
 return(x+o*.4*u,y,s*(w+o*(1-.6*max(0.,(t-.72)/.28))))
def castle():
 start('Legend forecastle');n=10 if far else 28;T=[i/n for i in range(n+1)]
 for a,b in zip(T,T[1:]):                                             # 甲板、板沿、板底
  quad([fo(a,-1,楼,.10),fo(b,-1,楼,.10),fo(b,1,楼,.10),fo(a,1,楼,.10)],tint(板,(1,.92,1.06)[int(a*n)%3]),1);quad([fo(a,-1,楼-.16,.04),fo(b,-1,楼-.16,.04),fo(b,1,楼-.16,.04),fo(a,1,楼-.16,.04)],乌木,1)
  for s in(-1,1):quad([fo(a,s,楼-.16,.04),fo(b,s,楼-.16,.04),fo(b,s,楼,.10),fo(a,s,楼,.10)],血,13)
 for s in(-1,1):
  path([fo(t,s,楼,.11) for t in T],.075,旧金,13,5);None if far else path([fo(t,s,楼-.17,.05) for t in T],.05,旧金,13,4)
  w=lambda u,v,o=0.:fo(.30*u,s,2.32+(楼-.16-2.32)*v,o-.02)               # 后半截两侧实墙，前半截敞着，底下五门艏炮从柱间打出去
  planked(w,3,4,血);carved(w,2,.12,.86,(1.77,1.18),.02,.98,o=.03)
  h=lambda u,v,o=0.:fo(u,s,楼+.56*v*(1-.12*sin(pi*u)),.04+.10*v+o);m=14 if not far else 7          # 上头的矮挡墙
  surf(h,m*2,1,血,13);surf(lambda u,v,o=0.:h(1-u,v,-.07),m*2,1,暗血,13);carved(h,8,.12,.90,(6.9,.56),.0,.90,o=.035);carved(h,1,.12,.90,(12.,.56),.925,.985,o=.035);edge(h,1.,.075,旧金,.0,m*2)
  for t in(.0,.13,.27,.41,.53,.63,.74):
   q=h(t,1.);rod(h(t,0.),add(q,(0,.10,0)),.085,暗血,13,6);b=add(q,(0,.08,0));rod(b,add(b,(0,.12,0)),.13,金,13,7,.09);rod(add(b,(0,.12,0)),add(b,(0,.42,0)),.09,金,13,6,.012)
  for t in(.0,.155,.30,.405,.62,.80,.93):                             # 柱：躲开底下五门炮的射向
   a,b=fo(t,s,2.32,-.10),fo(t,s,楼-.14,-.10);rod(a,b,.10,暗血,13,8 if not far else 4);rod(a,add(a,(0,.18,0)),.16,旧金,13,8,.12);rod(add(b,(0,-.24,0)),b,.11,旧金,13,8,.19)
 boss((17.90,楼+.24,0),(1,0,0),.34)                                    # 正前中央一枚狮头
 p=lambda u,v,o=0.:(12.86-o,2.34+(楼-.16-2.34)*v,(2*u-1)*3.05)          # 后墙：中间留门
 for a,b in((0,.40),(.60,1)):
  q=lambda u,v,o=0.,a=a,b=b:p(a+(b-a)*u,v,o);planked(q,3,4,血);carved(q,2,.14,.84,(2.44,1.16),.04,.96)
 for z in(-.62,.62):rod((12.84,2.32,z),(12.84,楼-.1,z),.10,旧金,13,7)
 p2=lambda u,v,o=0.:(12.86-.04-o,楼+.52*v,(2*u-1)*3.05)
 for a,b in((0,.36),(.64,1)):rail(lambda u,v,o=0.,a=a,b=b:p2(a+(b-a)*u,0.,o),8,.50,旧金,金,0.,'瓶',0.)
 stairs((11.75,2.36,0),(12.95,楼+.02,0),1.05,6,板)
def cannon(c,yaw,L,R):                                               # 重炮：铜身、三道箍、喇叭口、龙耳、木车
 d=(cos(yaw),0.,sin(yaw));z=(-sin(yaw),0.,cos(yaw));P=lambda t,y=0.,w=0.:add(add(add(c,mul(d,L*t)),(0,y,0)),mul(z,w));铜=0x86602a
 K=[(-.10,.02),(-.085,.42),(-.05,.50),(-.03,.40),(0,.98),(.03,1.06),(.06,1.06),(.07,1.),(.30,.94),(.31,1.05),(.345,1.05),(.355,.90),(.60,.80),(.61,.90),(.64,.90),(.65,.78),(.88,.68),(.90,.80),(.95,.98),(.985,1.02),(1.,.90)]
 if far:K=[(0,.9),(.3,1.),(.62,.82),(.88,.70),(.95,1.0),(1.,.95)]
 tube([P(t) for t,_ in K],[R*r for _,r in K],lambda i:铜 if far or K[i][1]<=K[i-1][1]-.03 or K[i+1 if i+1<len(K) else i][0]-K[i][0]>.1 else 0xc79440,2,14 if not far else 7);rod(P(1.),P(1.004),R*.56,0x0b0908,13,12,cap=True)
 for w in(-1,1):
  beam([P(-.02,-.42,w*R*1.0),P(.22,-.30,w*R*1.0),P(.46,-.34,w*R*1.0),P(.62,-.52,w*R*1.0)],.10,[.12,.24,.22,.10],暗血,0,血)
  for t in(.06,.50):rod(P(t,-.60,w*R*1.30),P(t,-.60,w*R*1.62),.24,乌木,13,10,cap=True);rod(P(t,-.60,w*R*1.60),P(t,-.60,w*R*1.76),.09,旧金,13,6,cap=True)
  rod(P(.36,0,w*R*.8),P(.36,0,w*R*1.45),.10,铜,2,8,cap=True)
  if not far:horn([P(.40,R*.80,w*R*.45),P(.44,R*1.35,w*R*.45),P(.50,R*1.35,w*R*.45),P(.54,R*.72,w*R*.45)],.05,.05,旧金,4,5)
 for t in(.06,.50):rod(P(t,-.60,-R*1.35),P(t,-.60,R*1.35),.07,乌木,0,5)
 box(P(.24,-.52),(L*.5,.10,R*1.9),乌木,0)
 if not far:star(lambda u,v,o:add(P(.18+u,0),(0,R*(1.+o)*1.02,v)),0,0,.055,.15,金,旧金,.0)
def battery():                                                       # 三门重炮
 start('Legend great guns');cannon((13.85,楼+.84,0),0.,4.65,.44)
 for s in(-1,1):cannon((13.75,楼+.80,s*1.42),s*.045,3.95,.36)
# —— 船头 ——
def stem():                                                          # 艏柱：实木，往前往上翘，卷头收顶；没有鸟的时候它就是船头，船首像的托座咬这儿。名字带 legs：清隐藏面时不动它，不然被鸟裹着的那半截会被清掉
 start('Legend stem legs');C=0x5a2016
 L=catmull([(16.35,-.62,0,.16),(17.0,.12,0,.26),(17.75,.86,0,.40),(18.55,1.50,0,.42),(19.2,2.12,0,.34),(19.52,2.58,0,.28)],2 if far else 4);K=[q[3] for q in L];L=[q[:3] for q in L];n=len(L)-1;beam(L,[.34-.04*i/n for i in range(n+1)],K,C,0,0x7a3020)
 for s in(-1,1):
  for a,r in(((16.2,1.62,.62),.10),((16.6,.86,.34),.08)):
   x,y,k=a;P=[on(x-1.2,y-.05,s,.10) if y>1 else on(x-.6,y-.1,s,.12),on(x+.4,min(1.58,y+.05),s,.14),(18.2,y+.10 if y>1 else 1.02,s*.52),(19.0,y+.55 if y>1 else 1.62,s*.38),(19.42,y+.78 if y>1 else 2.05,s*.33)];horn(P,r,r*.75,旧金,5,6);ball(P[0],r*1.7,旧金,7,.9);None if far else horn([add(q,(0,-.12,0)) for q in P],.04,.035,暗血,5,4)
  if not far:
   for k in range(3):t=k/3;c=lerp((18.35,1.42,0),(19.28,2.22,0),t);scrollwork(lambda u,v,o,c=c:(c[0]+u,c[1]+v,s*(.37-.03*t+o)),0,0,.20,.20,金,.0,1 if k%2 else -1,.03,1.4)
  quad([(16.8,2.30,0),(18.0,2.32,0),(18.35,1.72,s*.36),(17.1,1.70,s*1.15)],血,13);quad([(18.0,2.32,0),(18.72,1.98,0),(18.72,1.62,s*.34),(18.35,1.72,s*.36)],血,13)
 for t in(.62,.80,.97):                                               # 三道金箍
  i=min(n-1,int(t*n));c=lerp(L[i],L[i+1],t*n-i);d=norm(sub(L[i+1],L[i]));up=cross((0,0,1),d);w,h=.35,K[i]+.04;q=[add(c,add(mul(up,h*b),(0,0,w*a))) for a,b in((-1,-1),(1,-1),(1,1),(-1,1))];[rod(q[k-1],q[k],.055,旧金,13,4) for k in range(4)]
def loft(S,m,c,mat=13):                                              # 沿中线一节节的椭圆截面：每节 (x,y,半宽,半高)；c(i,k) 给颜色。左右对称
 m=m if not far else 8;R=[]
 for i,(x,y,w,h) in enumerate(S):
  A,B=S[max(0,i-1)],S[min(len(S)-1,i+1)];d=norm((B[0]-A[0],B[1]-A[1],0));u=(-d[1],d[0]);R.append([(x+u[0]*h*sin(2*pi*k/m),y+u[1]*h*sin(2*pi*k/m),w*cos(2*pi*k/m)) for k in range(m)])
 for i,(a,b) in enumerate(zip(R,R[1:])):
  for k in range(m):quad([a[k-1],a[k],b[k],b[k-1]],c(i,k) if callable(c) else c,mat)
 for q,s in((R[0],S[0]),(R[-1],S[-1])):
  for k in range(m):tri([(s[0],s[1],0),q[k-1],q[k]],c(0,k) if callable(c) else c,mat)
def quill(a,d,l,w,c,c2,n,bend=(0,0,0)):                              # 立着的一片羽：a 根、d 朝哪儿、l 长、w 半宽、n 面朝哪儿
 d=norm(d);z=norm(cross(n,d));P=lambda t,k,q=0.:add(add(add(a,mul(d,l*t)),mul(z,k*w*(sin(pi*min(1.,t*.8+.2))**.7))),add(mul(n,q),mul(bend,t*t)))
 L=(0,.35,.7,1.) if not far else (0,.5,1.)
 for t,e in zip(L,L[1:]):
  for k,cc in((1,c),(-1,c2)):quad([P(t,0,.06),P(e,0,.06 if e<1 else 0),P(e,k if e<1 else 0),P(t,k)],cc,13)
def bird():                                                          # 凶鸟头：暂用代码雕，之后换雕件；整件能卸，头在 x 19 到 23
 start('Legend bird')
 S=catmull([(18.60,1.36,.44,.66),(19.25,1.92,.56,.84),(19.95,2.42,.64,.84),(20.65,2.84,.66,.74),(21.25,3.08,.62,.62),(21.75,3.14,.50,.48),(22.05,3.08,.36,.36)],3 if not far else 1);N=len(S)-1
 loft(S,16,lambda i,k:tint(0xb57c26,(1,.92)[(i+k)%2]) if not far else (0x8f1f18 if (i*2+k)%5==0 else tint(旧金,(1,.90)[(i+k)%2])))
 def on_(t,a):                                                        # 颈上一点：t 从根到头，a 绕一圈（0 右、pi/2 顶）。返回点、外法线、往前的方向
  t*=N;i=min(N-1,int(t));A,B=S[i],S[i+1];q=[x+(y-x)*(t-i) for x,y in zip(A,B)];d=norm((B[0]-A[0],B[1]-A[1],0));u=(-d[1],d[0],0);n=norm(add(mul(u,sin(a)/q[3]),(0,0,cos(a)/q[2])));return add((q[0],q[1],0),add(mul(u,q[3]*sin(a)),(0,0,q[2]*cos(a)))),n,d
 rows=7 if not far else 3                                             # 鬃羽：一圈压一圈往后披，顶上的长、立得高，底下的短
 for i in range(rows):
  m=11 if not far else 5
  for k in range(m):
   a=-pi/2+2*pi*(k+.5*(i%2))/m;T=.10+.60*i/(rows-1);p,n,d=on_(T,a);up=max(0.,sin(a));l=(.62+.62*up**2)*(1-.12*(i==rows-1));q=mul(d,-1.);e=norm(add(mul(q,1.),mul(n,.34+.22*up)));c=((金,旧金),(0xa8241d,0x74140f),(旧金,深))[i%3]
   quill(add(p,mul(n,-.03)),e,l,.21 if not far else .34,c[0],c[1],norm(sub(n,mul(e,sum(x*y for x,y in zip(n,e))))),mul(n,.05))
 loft(catmull([(21.50,3.30,.44,.36),(22.05,3.38,.34,.32),(22.55,3.26,.23,.26),(22.88,2.94,.13,.18),(23.0,2.55,.06,.11),(22.93,2.24,.012,.02)],3 if not far else 1),12,0xffd070)      # 上喙，尖上带钩
 loft(catmull([(21.40,2.72,.38,.22),(21.88,2.44,.28,.18),(22.30,2.30,.17,.13),(22.58,2.33,.04,.05)],3 if not far else 1),10,金)                                   # 下喙
 loft([(21.55,2.94,.32,.16),(22.05,2.80,.20,.11),(22.45,2.72,.10,.06),(22.64,2.82,.02,.02)],8,0xa81e1a)      # 口里的红舌
 for s in(-1,1):
  horn([(22.50,3.0,s*.21),(22.50,2.66,s*.18),(22.43,2.46,s*.15)],.07,.012,象牙,4,6);horn([(22.12,3.0,s*.28),(22.10,2.80,s*.27),(22.05,2.66,s*.25)],.05,.012,象牙,3,6);horn([(21.98,2.52,s*.26),(22.02,2.78,s*.26),(21.96,2.94,s*.24)],.055,.012,象牙,4,6)      # 獠牙
  e=(21.66,3.34,s*.40);z=norm((.42,.06,s));ball(e,.25,0x3a0d0b,10);g=add(e,mul(z,.05));rod(g,add(g,mul(z,.215)),.175,象牙,13,12,.15,cap=True);rod(add(g,mul(z,.20)),add(g,mul(z,.235)),.115,0xc4161a,13,12,cap=True);rod(add(g,mul(z,.23)),add(g,mul(z,.25)),.055,0x0c0908,13,8,cap=True)      # 怒眼
  horn([(20.95,3.86,s*.66),(21.36,3.74,s*.70),(21.80,3.53,s*.60),(22.20,3.20,s*.36)],.05,.11,0xffd070,6,8)      # 压下来的眉
  for k in range(2 if far else 4):quill((21.30-.16*k,3.52-.30*k,s*(.50+.05*k)),(-1,.40-.24*k,s*.55),1.25-.12*k,.19,(金,0xa8241d)[k%2],(深,0x74140f)[k%2],norm((.45,.1,s)),(-.05,.16,s*.05))      # 耳后张开的长翎
  rod((22.30,3.40,s*.25),(22.31,3.41,s*.31),.055,0x0c0908,13,6,cap=True)
 for i in range(7 if not far else 4):                                 # 头顶的火焰冠：往后倒，压在重炮的炮口线底下
  t=i/(6 if not far else 3);quill((21.95-1.05*t,3.62-.02*t,(i%2-.5)*.16),(-1,.46-.10*t,0),.62+.25*t,.17,(金,0xc02a20)[i%2],(旧金,0x8f1b17)[i%2],(0,0,1),(-.10,.03,0))
# —— 船尾楼 ——
CX,炮台,檐1=-16.38,4.16,5.92
def poop():                                                          # 下层：平台上到炮台面，两舷金窗雕板，尾上两层窗
 start('Legend stern castle')
 S=[(-17.45,2.30,炮台,2.16,2.62),(-16.0,2.30,炮台,2.62,2.86),(-14.2,2.30,炮台,2.90,3.02),(-12.62,2.30,炮台,2.96,3.02)];R=house(S,血,rows=6,roof=True,floor=板)
 for k in('右','左'):
  p=R[k];carved(p,6,.05,.27,(4.9,1.9),.01,.99);windows(p,8,.34,.78,金,.02,.98,gap=.36,kind='尖',rise=.42,o=.03);vine(p,9,.895,.06,金,.05,.026)
  for v,r,c in((.0,.08,乌木),(.30,.05,旧金),(.82,.05,旧金),(.985,.10,旧金)):edge(p,v,r,c,.04)
  for i in range(9):post(p,.02+.96*i/8,.055,旧金,.05,.30,.82)
 p=R['尾'];carved(p,4,.05,.27,(4.6,1.9),.02,.98);windows(p,5,.34,.78,金,.04,.96,gap=.30,kind='尖',rise=.42,o=.03);vine(p,5,.895,.06,金,.05,.026)
 for v,r,c in((.0,.08,乌木),(.30,.05,旧金),(.82,.05,旧金)):edge(p,v,r,c,.04)
 for i in range(6):post(p,.04+.92*i/5,.06,旧金,.05,.30,.82)
 p=R['头'];carved(p,2,.08,.84,(6.,1.86),.03,.37);carved(p,2,.08,.84,(6.,1.86),.63,.97);window(p,.42,.58,.02,.80,金,glass=0x1a0d0b,kind='尖',rise=.4,o=.03,mullion=False);edge(p,.99,.08,旧金)
 y0=on(-17,1.56,1,0)[1];T=lambda u,v,o=0.:(-17.02-.36*v-o,y0+(2.32-y0)*v,(2*u-1)*(on(-17,1.56,1,0)[2]+.05+(2.14-on(-17,1.56,1,0)[2]-.05)*v))      # 尾封板
 planked(T,4,2,血);edge(T,0.,.07,旧金)
 for s in(-1,1):b=T((s+1)/2,0);rod(b,add(T((s+1)/2,1.),(0,.05,0)),.10,旧金,13,6);ball(b,.14,旧金,7)
 if far:return
 for z in(-1.34,-.45,.45,1.34):horn([(-17.30,2.02,z*.93),(-17.62,2.20,z*.96),(-17.88,3.0,z*1.02),(-18.25,炮台-.08,z*1.08)],.10,.07,旧金,6,7)      # 托炮台的卷撑，落在两扇窗中间
def gallery():                                                       # 上层：挑出去的炮台面，栏杆、朱柱，中间一间小殿，尾炮从栏杆的缺口探出去
 start('Legend stern gallery');E=[(-18.42,2.72),(-17.4,2.98),(-15.6,3.16),(-13.2,3.16),(-12.55,3.06)]
 for (x,w),(X,W) in zip(E,E[1:]):
  quad([(x,炮台+.02,-w),(X,炮台+.02,-W),(X,炮台+.02,W),(x,炮台+.02,w)],板,1);quad([(x,炮台-.14,-w+.06),(X,炮台-.14,-W+.06),(X,炮台-.14,W-.06),(x,炮台-.14,w-.06)],乌木,1)
  for s in(-1,1):quad([(x,炮台-.14,s*(w-.06)),(X,炮台-.14,s*(W-.06)),(X,炮台+.02,s*W),(x,炮台+.02,s*w)],血,13);rod((x,炮台+.02,s*w),(X,炮台+.02,s*W),.07,旧金,13,5)
 x,w=E[0];quad([(x+.06,炮台-.14,-w),(x+.06,炮台-.14,w),(x,炮台+.02,w),(x,炮台+.02,-w)],血,13);rod((x,炮台+.02,-w),(x,炮台+.02,w),.07,旧金,13,5)
 def bank(p,n,L,u0=0.,u1=1.):                                         # 栏板：雕花实板，上头一道金扶手
  surf(p,n,1,血,13,0.,u0,u1);surf(lambda u,v,o=0.:p(u0+u1-u,v,-.06),n,1,暗血,13,0.,u0,u1);carved(p,n,.12,.88,(L,.55),u0,u1,o=.025);edge(p,1.,.06,旧金,.0,n,13,u0,u1)
  for i in range(n+1):
   if i%2==0:q=p(u0+(u1-u0)*i/n,1.);rod(add(q,(0,-.55,0)),add(q,(0,.08,0)),.07,暗血,13,5);ball(add(q,(0,.15,0)),.10,金,6)
 for s in(-1,1):
  def p(u,v,o=0.):
   t=u*(len(E)-1);k=min(len(E)-2,int(t));f=t-k;return(E[k][0]+(E[k+1][0]-E[k][0])*f,炮台+.02+.55*v,s*(E[k][1]+(E[k+1][1]-E[k][1])*f-.06+.06*v+o))
  bank(p,8,5.9)
 a=lambda u,v,o=0.:(-18.38-.06*v-o,炮台+.02+.55*v,(2*u-1)*2.68)
 for u0,u1,n in((0.,.245,2),(.42,.58,1),(.755,1.,2)):bank(a,n,5.36,u0,u1)
 # 柱
 P=[(-18.15,s*z) for s in(-1,1) for z in(2.48,1.42)]+[(x,s*z) for s in(-1,1) for x,z in((-16.5,2.80),(-14.9,2.90),(-13.55,2.90))]
 for x,z in P:
  rod((x,炮台,z),(x,檐1+.03,z),.105,0x8f1b17,13,8 if not far else 4);rod((x,炮台,z),(x,炮台+.22,z),.18,旧金,13,8,.13);rod((x,檐1-.30,z),(x,檐1-.05,z),.12,旧金,13,8,.22)
  if not far:
   for y in(4.95,5.05):rod((x,y,z),(x,y+.05,z),.135,旧金,13,8,cap=True)
 # 檐下的雕花挂落
 def lace(A,B,n):
  for i in range(n):
   a,b=lerp(A,B,i/n),lerp(A,B,(i+1)/n);m=lerp(a,b,.5);quad([a,b,add(b,(0,.30,0)),add(a,(0,.30,0))],血,13);tri([a,m,add(m,(0,-.24,0))],金,13);tri([add(a,(0,0,0)),add(m,(0,-.24,0)),m],旧金,13);tri([m,b,add(lerp(m,b,.5),(0,-.14,0))],旧金,13)
  rod(A,B,.045,旧金,13,4);rod(add(A,(0,.28,0)),add(B,(0,.28,0)),.06,旧金,13,4)
 y=檐1-.22;k=1 if not far else 2
 for s in(-1,1):
  for (x,z),(X,Z) in (((-18.15,2.48),(-16.5,2.80)),((-16.5,2.80),(-14.9,2.90)),((-14.9,2.90),(-13.55,2.90))):lace((x,y,s*z),(X,y,s*Z),5//k)
 lace((-18.15,y,-2.48),(-18.15,y,2.48),14//k);lace((-13.55,y,-2.90),(-13.55,y,2.90),16//k)
 # 小殿
 H=house([(-15.25,炮台,檐1-.02,1.95,1.95),(-13.85,炮台,檐1-.02,1.95,1.95)],血,rows=5,roof=False)
 for k_ in('右','左'):windows(H[k_],2,.16,.74,金,.06,.94,gap=.3,kind='尖',rise=.4)
 for k_ in('尾','头'):windows(H[k_],2,.16,.74,金,.04,.34,gap=.3,kind='尖',rise=.4);windows(H[k_],2,.16,.74,金,.66,.96,gap=.3,kind='尖',rise=.4);window(H[k_],.40,.60,.02,.78,金,glass=0x1a0d0b,kind='尖',rise=.4,o=.03,mullion=False)
 for f in H.values():
  if callable(f):edge(f,.03,.06,旧金);edge(f,.80,.05,旧金)
def horns(cx,y,hx,hz,up,l,r):                                         # 檐角一根往上卷的金角
 for a in(-1,1):
  for b in(-1,1):c=(cx+a*hx*1.05,y+up,b*hz*1.05);d=norm((a,0,b*.8));horn([add(c,mul(d,-.30)),add(add(c,mul(d,.18*l)),(0,.10*l,0)),add(add(c,mul(d,.42*l)),(0,.46*l,0)),add(add(c,mul(d,.30*l)),(0,.86*l,0))],r,r*.18,金,5,6,13,1)
def roofs():                                                         # 三层翘檐金顶，一层比一层小
 start('Legend golden roofs')
 def box_(y0,y1,a,b):
  H=house([(CX-a,y0,y1,b,b),(CX+a,y0,y1,b,b)],血,rows=2,roof=False)
  for f in H.values():
   if callable(f):windows(f,4 if a>1 else 2,.40,.82,金,.06,.94,gap=.30,kind='尖',rise=.45,o=.03);edge(f,.93,.05,旧金)
 hiproof(CX,檐1,0,2.72,3.02,1.36,瓦,旧金,up=.46,m=5,cut=.40);horns(CX,檐1,2.72,3.02,.46,.95,.10)
 box_(6.30,7.12,1.42,1.58);hiproof(CX,6.98,0,1.92,2.08,1.02,瓦,旧金,up=.38,m=4,cut=.40);horns(CX,6.98,1.92,2.08,.38,.78,.085)
 box_(7.30,8.02,.86,.94);hiproof(CX,7.90,0,1.24,1.32,1.10,瓦,旧金,up=.32,m=4,cut=.36);horns(CX,7.90,1.24,1.32,.32,.64,.07)
 for y,r,q in((8.98,.22,.30),(9.02,.14,.05)):rod((CX,y,0),(CX,y+.12,0),r,金,13,8,q)
 # 每层正中的山花：一朵大金花，朝左右和尾
 for y,hx,hz,k in((檐1,2.72,3.02,.42),(6.98,1.92,2.08,.32),(7.90,1.24,1.32,.24)):
  for s in(-1,1):p=lambda u,v,o:(CX+u,y+.02+v,s*(hz+.03+o));star(p,0,.16,k*1.3,k,金,旧金,.0,10 if not far else 5);star(p,0,.16,k*.5,k*.4,血,暗血,.03,8 if not far else 4)
  p=lambda u,v,o:(CX-hx-.03-o,y+.02+v,u);star(p,0,.16,k*1.3,k,金,旧金,.0,10 if not far else 5);star(p,0,.16,k*.5,k*.4,血,暗血,.03,8 if not far else 4)
def lamps():                                                         # 船尾两盏灯：挂在底层檐角下
 start('Legend stern lanterns')
 for s in(-1,1):k=.92;p=(-19.05,5.42-.95*k,s*2.78);lantern(p,k);ball(add(p,(0,-.05,0)),.11,金,6);rod(add(p,(0,1.55*k,0)),(-19.05,檐1+.42,s*2.80),.03,金,13,4);tri([add(p,(-.05,-.10,0)),add(p,(.05,-.10,0)),add(p,(0,-.42,0))],0xa3231c,13);tri([add(p,(0,-.10,-.05)),add(p,(0,-.10,.05)),add(p,(0,-.42,0))],0xa3231c,13)
def spears():                                                        # 楼前两排长矛，矛头朝天，红缨
 start('Legend spears')
 for s in(-1,1):
  rod((-12.35,3.35,s*1.15),(-12.35,3.35,s*2.75),.05,旧金,13,4)
  for i in range(7 if not far else 3):z=s*(1.25+(.24 if not far else .7)*i);a=(-12.30,2.33,z);b=(-12.42,5.05+.10*(i%2),z);rod(a,b,.032,乌木,0,4);rod(b,add(b,(0,.14,0)),.075,0xa3231c,13,6,.03);rod(add(b,(0,.12,0)),add(b,(0,.55,0)),.07,0xc9cdd0,2,4,.008)
def build():
 for p,n in(('23 • Great lateen',7),('23 • Fore lateen',5),('23 • Mizzen lateen',5)):sails(p,n,'galleass')
 topsides();wings();flats();castle();battery();stem();poop();gallery();roofs();lamps();spears()
