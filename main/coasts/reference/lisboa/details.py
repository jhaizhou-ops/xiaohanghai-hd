"""River-front fixtures. Small repeated pieces are indexed rings, not separate draws."""
from math import sin,cos,pi,sqrt
from random import Random
import stonework as sw
import wharf as q
def init(env):
    for k in ['box','face','verts','idx','at','bank','tint','timber','limestone','ivory','pole']:
        globals()[k]=env[k]
    q.face=env["face"];q.box=env["box"];q.tint=env["tint"]
brass=(.811,.527,.189);iron=(.142,.121,.091)
pine=(.369,.177,.083);blue=(.086,.234,.304)
umber=(.261,.123,.046);ruby=(.51,.123,.059);leaf=(.189,.282,.083)
def profile(x,z,b,s,rows,c,tag,n):
    # Radius, vertical position and tint; explicit UV for the wicker shader.
    start=len(verts)
    for j,(r,h,t) in enumerate(rows):
        for i in range(n+1):
            a=i*2*pi/n
            v=(x+r*s*cos(a),b+h*s,z+r*s*sin(a))
            normal=(i/n,h,r) if tag in (57,59) else (cos(a),.27,sin(a))
            verts.append((*v,*normal,*tint(c,t),tag))
        if j:
            for i in range(n):
                k=start+(j-1)*(n+1)+i
                idx.extend([(k,k+n+1,k+n+2),(k,k+n+2,k+1)])
def wicker(x,z,b,s):
    straw=(.534,.322,.143)
    profile(x,z,b,s,[(.191,0,.71),(.296,.281,1.13),(.0,.235,.43)],straw,57,6)
def sprig(x,y,z,size,c,seed):
    # Tiny clusters only on the lower balcony rail.
    g=Random(seed)
    for j in range(7):
        t=j*2.399+.16*g.random();s=size*g.uniform(.23,.967)
        dx,dz=s*cos(t),s*sin(t);h=s*g.uniform(.15,.84)
        sag=.31*sin(t*4.1)+.154*j/32.
        a=(x+dx*.55,y+h*.683,z+dz*.55)
        q.beam((x,y,z),a,.021,tint(leaf,.66),58)
        for side in [-1,1]:
            b1=(a[0]+side*.109*dz,a[1]+.087*s,a[2]-side*.109*dx)
            b2=(a[0]+.3*dx+side*.142*dz,a[1]+.161*s,a[2]+.3*dz-side*.142*dx)
            face([a,b1,b2,(x+dx,y+h*(.5+sag),z+dz)],tint(leaf,g.uniform(.621,1.233)),58,[(sin(t),.61,-.66)]*4)
        if j%2==0:
            for m in range(1):
                u=x+.68*dx+g.uniform(-.034,.034);v=z+.68*dz+g.uniform(-.034,.034)
                top=y+h+g.uniform(.011,.087);r=g.uniform(.018,.047)
                face([(u-r,top,v),(u,top+r,v),(u+r,top,v),(u,top-r,v)],tint(c,g.uniform(.764,1.08)),58,[(0,.35,-.92)]*4)
def pots(f,u,y,w,v):
    for j in range(3):
        a=u+(j-1)*w*.284
        x,_,z=f.p(a,y,v)
        profile(x,z,y,1,[(.146,0,.76),(.214,.207,1),(.22,.256,.882),(.242,.292,1.02),(.182,.298,.61)],sw.clay,24,9)
        sprig(x,y+.26,z,.48,[ruby,(.935,.61,.131),(.91,.354,.29)][j],round(100*x))
def sign(f,u,y,v,style):
    x,_,z=f.p(u,y,v)
    f.block(u,y-.151,.187,.568,.174,.321,iron)
    f.block(u,y+.206,.116,.113,.5*v+.122,v+.42,iron)
    q.beam(f.p(u,y-.082,.191),f.p(u,y+.236,v*.768),.062,iron,27,True)
    for t in [-.239,.239]:
        q.beam(f.p(u+t,y-.021,v),f.p(u,y+.24,v),.039,brass)
    # Painted crest on a shaped wood shield. Wood surrounds relief, the
    # narrow gilt rim remains readable when the ornament reaches its mip.
    r=.514
    for k in range(16):
        def p(j,h,d):return f.p(u+h*cos(j*pi/8),y-.521+h*sin(j*pi/8),v+d)
        face([p(k,r,0),p(k+1,r,0),p(k+1,r-.046,0),p(k,r-.046,0)],brass,24,[(0,.03,-1.)]*4)
        face([p(k,r,-.096),p(k+1,r,-.096),p(k+1,r,0),p(k,r,0)],pine,27)
        face([p(k,r-.045,-.021),p(k+1,r-.045,-.021),p(0,0,-.021)],blue if style else (.486,.149,.076),24,[(0,0,-1.)]*3)
    if style:
        for s in [-1,1]:
            f.plane([(u-.224,y-.513),(u+.041,y-.529+.132*s),(u+.275,y-.513)],v+.022,ivory)
            f.plane([(u-.14,y-.513),(u-.285,y-.526+.121*s),(u-.251,y-.51)],v+.022,brass)
    else:
        f.plane([(u-.297,y-.59),(u+.272,y-.59),(u+.179,y-.723),(u-.172,y-.723)],v+.04,brass)
        f.plane([(u-.041,y-.541),(u-.283,y-.541),(u-.041,y-.257)],v+.04,ivory)
        f.plane([(u+.013,y-.543),(u+.22,y-.543),(u+.013,y-.312)],v+.04,ivory)
def gallery(x,z,n,b,h,top):
    f=sw.Wall(x,z-.304);w=n*2.49
    for signum in [-1,1]:
        u=signum*(w*.5-.254)
        sign(f,u,h+.141,1.127,signum>0)
        for i in range(5):
            f.block(u,h+.361+i*.394,.472,.169,.198,.319,limestone,23)
    if n==6:
        for side in (-1,1):pots(f,side*4.956,h+.935,3.71,.856)
    else:pots(f,0,h+.837 if n==4 else h+.94,3.19,.853)
    for k in range(n):
        a=(k+.5-.5*n)*2.49
        # Store openings under each arcade, with plank doors slid apart.
        f.block(a,b+.06,1.691,1.917,-1.467,.171,(.183,.117,.063),27)
        for j in range(6):
            u=a+(j-2.5)*.247
            col=tint(pine,.913+.269*sin(x+j*1.57))
            f.block(u,b+.077,.228,1.74,-1.316,.087,col,27)
        for y in [.244,1.178,1.756]:f.block(a,b+y,1.52,.071,-1.239,.11,iron,27)
        if k%2==1:
            for i in range(3):
                X,_,Z=f.p(a+.441*(i-1),b,-.537)
                q.crate(X,Z,b+.022,.45)
        # Lamp cages: amber glass within four fine dark uprights.
        if k<n-1:
            u=a+1.245
            f.block(u,h-.482,.085,.092,.377,.66,iron)
            f.block(u,h-1.08,.22,.328,.676,.222,(.874,.538,.159),37)
            for t in [-.109,.109]:f.block(u+t,h-1.104,.027,.416,.791,.027,iron)
            for d in [-1.147,-.751]:f.block(u,h+d,.323,.072,.668,.332,iron)
            f.block(u,h-.719,.04,.216,.666,.04,iron)
    # The central shop sign is a glazed tile band, not painted into the shutters.
    f.block(0,top-.564,w+.081,.194,.035,.084,ivory,33)
def suspended(x,z,b,w,sea):
    # Fish for salting or garlands of pepper, with twine, a split tail and light belly.
    # Only the cluster colour and the hanging outline read at ship distance.
    for k in range(3):
        u=x+w*(-.36+.059*k);v=z-.516;h=b+1.08+.073*sin(k+x)
        face([(u-.057,h,v),(u-.045,h+.296,v),(u+.047,h+.266,v),(u+.041,h-.086,v)],(.438,.531,.536) if sea else ruby,58,[(0,.2,-.98)]*4)
def quayside():
    # Cast-iron lamp frames read as metal silhouettes rather than glowing boxes.
    for x,z in q.lamps:
        b=at(x,z)
        if -21<x<19 and z>=157.5:b=2.12
        if -21<x<-20:b=2.21

        sw.ring(x,z,b+2.887,.315,.062,.031,brass,27,6)
        sw.ring(x,z,b,.346,.138,.079,iron,27,7)
    # Ropes, eye bolts and timber fenders between the landings.
    for a,z in [(24,161),(-58,145),(-96,141),(83,172),(39.75,164)]:
        for j in range(4):
            x=a+1.312*j;d=bank(x)-.48
            sw.ring(x,d,.014,1.715,.154,.131,timber,27,8)
            sw.ring(x,d,1.65,.14,.148,.134,iron,27,8)
            for i in range(3):sw.ring(x,d,1.284+i*.077,.054,.157,.16,q.hemp,27,8)
            if j<3:
                for k in range(6):
                    def t(m):
                        u=x+1.312*m/6
                        return u,1.368-.264*sin(m*pi/6),bank(u)-.633
                    q.beam(t(k),t(k+1),.038,q.hemp)
