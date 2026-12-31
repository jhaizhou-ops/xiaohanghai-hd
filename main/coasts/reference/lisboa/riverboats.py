"""Small estuary craft. Lengths are fractional, Y up, bow at negative X.
All parts receive the same displacement as the ambient hull and its reflection."""
from math import sin,cos,pi,hypot
from random import Random
from collections import Counter
import wharf as q
types=Counter()
models=('lighter','lateen','ferry','fishing','tender','lug','lateen','lighter',
        'fishing','ferry','lug','tender','lighter','lateen','ferry','fishing',
        'tender','lug','fishing','lighter','ferry','lateen','lug','tender')
# beam at midships, freeboard, forward / aft sheer, stern fullness
forms={'lighter':(.177,.117,.042,.024,.652),'ferry':(.143,.085,.067,.044,.316),
       'fishing':(.129,.092,.081,.037,.116),'tender':(.112,.072,.061,.059,.035),
       'lateen':(.147,.104,.078,.05,.225),'lug':(.139,.096,.059,.064,.377)}
tar=(.069,.052,.037);oak=(.281,.149,.081);pine=(.593,.345,.171)
bone=(.857,.739,.535);rope=(.478,.334,.182)
marks=[(.145,.243,.232),(.394,.162,.081),(.129,.171,.208),(.462,.282,.089),(.23,.279,.151)]
cloth=[(.802,.693,.508),(.503,.257,.139),(.666,.559,.41),(.477,.227,.115),(.787,.743,.594)]
def craft(i,x,z,l,r):
    name=models[i];types[name]+=1
    B,F,bow,stern,T=forms[name]
    g=Random(240+i*317);U=g.uniform
    tone=marks[(i*7+i//3)%5]
    skin=q.tint(oak,U(.65,1.34))
    canvas=cloth[(i+i//3)%5]
    ca,sa=cos(r),sin(r)
    def p(t,h,s=0):return x+l*(t*ca-s*sa),l*h,z+l*(t*sa+s*ca)
    def line(a,b,w,c,solid=False):q.beam(p(*a),p(*b),w*l,c,28,solid)
    def plane(pts,c,k=28):q.face([p(*a) for a in pts],c,k)
    def half(t):
        u=abs(t)*2
        return B*(max(.0,1-u**(3.3 if name=='lighter' else 2.23))**.71+(T if t>0 else .022)*u**6)
    def top(t):return F+(bow if t<0 else stern)*(2*t)**4
    def rail(t,y,s):
        return (t,y*top(t),s*half(t)*(.65+.35*min(1,max(0,(y+.37)/1.19))))
    stations=[-.5,-.46,-.37,-.24,-.077,.116,.268,.409,.47,.5]
    # Planks converge at a raked stem, the stern closes with a transom.
    for sign in [-1,1]:
        for a,b in zip(stations,stations[1:]):
            for lo,hi,c in [(-1.61,.093,tar),(.093,.618,skin),(.618,.895,tone),(.895,1.,bone)]:
                pts=[rail(a,lo,sign),rail(a,hi,sign),rail(b,hi,sign),rail(b,lo,sign)]
                plane(pts if sign<0 else pts[::-1],q.tint(c,U(.91,1.055)))
            pts=[rail(a,1,sign),(a,.046,0),(b,.046,0),rail(b,1,sign)]
            plane(pts if sign<0 else pts[::-1],q.tint(pine,.52))
    for e in [-.5,.5]:
        pts=[rail(e,-1.61,-1),rail(e,1,-1),rail(e,1,1),rail(e,-1.61,1)]
        plane(pts if e>0 else pts[::-1],skin)
    line((-.473,.061),(-.518,top(-.5)+.047),.022,oak,True)
    line((.482,.06),(.504,top(.5)+.035),.019,tar,True)
    def plank(t,width,h,reach,c):
        plane([(t-width,h,-reach),(t-width,h,reach),(t+width,h,reach),(t+width,h,-reach)],c)
    for t in (-.32,-.16,.085,.28):plank(t,.025,F*.936,half(t)*.9,pine)
    def bundle(t,length,w,y,h,c):
        def ring(k):
            return [(t+u*length*(1-.17*k),y+k*h,v*w*(1-.24*k)) for u,v in [(-1,-1),(1,-1),(1,1),(-1,1)]]
        a,b=ring(0),ring(1)
        for j in (0,1,3):plane([a[j-1],b[j-1],b[j],a[j]],q.tint(c,.737))
        plane(b[::-1],c)
        for s in [-.56,.56]:
            a=t+length*s
            line((a,y,-w-.003),(a,y+h+.003,-.77*w),.008,tar)
            line((a,y+h+.003,-.77*w),(a,y+h+.003,.76*w),.009,rope)
    def canopy(t,length,w,h,c):
        for a in [t-length,t+length]:
            for s in [-1,1]:line((a,F,w*s),(a,h,w*s),.012,oak,True)
        for j in range(5):
            def corner(k,s):
                return (t-length+k*length*.4,h+.065*(1-abs(s))-.036*sin(pi*k/5),s*w*1.08)
            for s in [-1,1]:
                pts=[corner(j,s),corner(j,0),corner(j+1,0),corner(j+1,s)]
                plane(pts if s<0 else pts[::-1],q.tint(c,U(.735,.956)),35)
            a=corner(j,-1);b=corner(j+1,-1)
            plane([a,b,(b[0],b[1]-.038,b[2]),(a[0],a[1]-.038,a[2])],q.tint(c,.668),35)
    if name=='lighter':
        for t,h,c in [(-.249,.123,rope),(-.008,.164,tone),(.232,.109,canvas)]:
            bundle(t,.112,.135,F*.94,h,c)
        line((.33,F),(.351,.414),.018,oak,True)
        line((.351,.414),(-.41,.136),.005,tar)
        line((.351,.414),(.48,.139),.005,tar)
    elif name=='ferry':
        canopy(.159,.202,.111,.293,canvas)
        for s in [-1,1]:
            line((-.351,.173,.011*s),(-.066,.057,.235*s),.009,pine,True)
            line((-.115,.077,.191*s),(-.044,.041,.248*s),.029,oak)
        bundle(-.242,.07,.078,F,.078,rope)
    elif name=='fishing':
        # Hanging net, cork floats, striped furled sail and cross-thwarts.
        line((-.091,F),(-.119,.647),.015,oak,True)
        a=(-.381,.235,-.026);b=(.315,.487,-.026)
        line(a,b,.015,oak,True)
        def furled(t,v):return (a[0]+.696*t,.232+.252*t-.028*sin(pi*t)-v*(.032+.011*sin(15*t)),-.032-v*.023)
        for j in range(7):
            t=j/7;u=(j+1)/7
            plane([furled(t,0),furled(u,0),furled(u,1),furled(t,1)],canvas,35)
            x0,h0,z0=furled(u,0);x1,h1,z1=furled(u,1)
            line((x0,h0+.005,z0-.022),(x1,h1-.006,z1-.011),.010,tar,True)
        for s in [-1,1]:line((-.119,.635),(s*.47,top(s*.47)),.004,tar)
        bundle(.179,.126,.113,F,.067,(.237,.253,.163))
        for j in range(5):
            t=.064+j*.058
            line((t,.161,-.089),(t+.03,.157,-.098),.021,bone)
    elif name=='tender':
        for j in [-1,1]:
            line((-.316,.123,j*.027),(.362,.108,j*.082),.013,pine,True)
            line((.274,.11,j*.075),(.383,.107,j*.086),.029,rope)
        bundle(-.23,.07,.075,F,.049,tone)
    else:
        # Lug and lateen have different yards, tack positions and belly.
        lug=name=='lug'
        high=U(.806,.928) if lug else U(.816,1.01)
        A=(-.363,.174 if not lug else high*.739)
        C=(.244 if lug else .311,high)
        D=(-.285,.183) if lug else A
        E=(.336,.176) if lug else (.244,.177)
        mast=-.097 if lug else .013
        line((mast,F),(mast+.023,high*.99),.015,oak,True)
        for s in [-1,1]:line((mast+.023,high*.936),(s*.466,.157),.0038,tar)
        line((A[0],A[1],-.027),(C[0],C[1],-.027),.013,oak,True)
        def sail(u,v):
            fore=(1-v)*A[0]+v*D[0];aft=(1-v)*C[0]+v*E[0]
            up=(1-u)*A[1]+u*C[1];down=(1-u)*D[1]+u*E[1]
            return ((1-u)*fore+u*aft,(1-v)*up+v*down-.033*sin(pi*u)*v,
                    -.034-.107*sin(pi*v)*sin(pi*u*.87)-.017*sin(pi*u*4.0)*v)
        for j in range(6):
            t=j/6;u=(j+1)/6
            for k in range(4):
                a=k/4;b=(k+1)/4
                pts=[sail(t,a),sail(u,a),sail(u,b),sail(t,b)]
                col=q.tint(canvas,(.952+.046*sin(j*4.))*(.63 if k==3 and lug else 1.))
                plane(pts if j or lug else pts[:3],col,35)
            line(sail(t,1),sail(u,1),.007,rope)
            if j in (2,4):line(sail(t,0),sail(t,1),.004,rope)
        line(sail(1,1),(.475,.145),.006,oak)
        if lug:line(sail(0,1),(-.462,.148),.006,oak)
    return B
