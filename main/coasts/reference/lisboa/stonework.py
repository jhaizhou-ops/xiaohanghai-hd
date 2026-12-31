"""Ribeira waterfront. All projections, soffits and openings use chart units."""
from math import sin,cos,pi,sqrt
import random
sand=(.786,.666,.494); white=(1.03,.951,.798); ash=(.548,.486,.414)
bronze=(.21,.296,.281); lead=(.192,.234,.277); clay=(.599,.242,.123)
oak=(.263,.136,.064); dark=(.066,.062,.055); gilt=(1.1,.657,.196)
def ring(x,z,b,h,r,s,c,k=24,n=12):
    def v(i,y,t):return x+t*cos(2*pi*i/n),y,z+t*sin(2*pi*i/n)
    for i in range(n):
        a=v(i,b,r);u=v(i+1,b,r);p=v(i,b+h,s);q=v(i+1,b+h,s)
        face([a,p,q,u] if s else [a,p,u],c,k)
    if s:face([v(i,b+h,s) for i in reversed(range(n))],c,k)
def cornice(x,z,b,w,d,c=white):
    for e,y,t,col in [(.08,-.26,.19,ash),(.29,-.17,.12,sand),(.42,-.06,.14,c),(.16,.08,.08,stone)]:
        box(x,z,w+e,d+e,b+y,b+y+t,col)
def lantern(x,z,b,w,c=lead):
    for lo,hi,a,r in [(0,.23,.53,.43),(.23,.54,.43,.446),(.54,.61,.447,.489),(.61,.82,.489,.399),(.82,1.04,.399,.19),(1.04,1.2,.19,.09)]:
        ring(x,z,b+w*lo,w*(hi-lo),a*w,r*w,c if lo!=.23 else stone,32 if lo!=.23 else 23,8)
    ring(x,z,b+1.19*w,w*.19,w*.116,w*.109,gilt,24,8)
    ring(x,z,b+1.36*w,.55*w,w*.066,.0,lead,24,8)
def cross(x,z,b,w):
    box(x,z,.096*w,.096*w,b,b+1.35*w,gilt)
    box(x,z,.79*w,.088*w,b+.91*w,b+1.01*w,gilt)
# Local +v points towards the viewer. The same profiles turn both corners.
class Wall:
    def __init__(self,x,z,r=0):
        self.x=x;self.z=z;self.r=r;self.c=cos(r);self.s=sin(r)
    def p(self,u,y,v=0):
        return self.x+u*self.c+v*self.s,y,self.z+u*self.s-v*self.c
    def block(self,u,y,w,h,v,d,col,k=24):
        a,_,b=self.p(u,y,v)
        box(a,b,w,d,y,y+h,col,k,self.r)
    def plane(self,points,v,c,k=24):
        face([self.p(u,y,v) for u,y in points],c,k,[(self.s,0,-self.c)]*len(points))
    def arch(self,x,y,r,t,v,c,n=12,rise=1,shadow=False):
        for j in range(n):
            def spot(i,a):return x+a*cos(i*pi/n),y+(a-r+r*rise)*sin(i*pi/n)
            a,b=spot(j,r),spot(j+1,r)
            self.plane([a,b,spot(j+1,r+t),spot(j,r+t)],v,tint(c,.91+.085*(j%2)))
            if shadow:
                face([self.p(*a,v),self.p(*b,v),self.p(*b,v-.26),self.p(*a,v-.26)],ash)
    def pediment(self,u,b,w,v,arched=False):
        if arched:self.arch(u,b,w*.54,.115,v,white,10,.47)
        else:
            for side in [-1,1]:
                self.plane([(u,b+.31*w),(u+side*.62*w,b),(u+side*.62*w,b+.11),(u,b+.31*w+.14)],v,white)
        self.block(u,b-.116,w*1.21,.122,v-.077,.23,sand)
    def opening(self,u,y,w,h,v=.12,trim=sand,door=False,lit=True):
        self.block(u,y-.05,w+.23,h+.18,v-.115,.106,ash)
        for j in [-1,1]:
            self.block(u+j*(w*.5+.056),y,w*.083+.037,h,v-.04,.18,trim)
        self.block(u,y+h,w+.36,.147,v,.225,trim)
        self.block(u,y-.09,w+.38,.12,v,.33,white)
        self.block(u,y,w,h,v-.075,.05,dark if door else (.13,.176,.197),30 if lit else 24)
        if lit:
            face([self.p(u+a*w,y+b*h,v-.044) for a,b in [(-.5,0),(-.5,1),(.5,1),(.5,0)]],
                 (.153,.194,.213),55,[(a,b,self.r+2*pi*(round((self.x+u)*73+self.z*19+y*107)%101)) for a,b in [(0,0),(0,1),(1,1),(1,0)]])
        self.block(u,y,.042,h,v-.029,.058,oak)
        for a in [.38,.79]:self.block(u,y+h*a,w,.044,v-.028,.05,oak)
    def railing(self,u,y,w,v,h=.49):
        self.block(u,y,w,.085,v,.125,stone)
        self.block(u,y+h,w,.083,v,.14,white)
        n=max(3,round(w/.236))
        for j in range(n+1):
            self.block(u+w*(j/n-.5),y,.078 if j%4 else .133,h,v,.093,stone)
def arcade(x,z,b,count,pitch,h,r=0):
    # Real void below the arch. Wedges and the soffit meet the wall beyond.
    f=Wall(x,z,r)
    radius=pitch*.372
    for j in range(count+1):
        u=(j-count*.5)*pitch
        for y,width,h0,c in [(0,.35,.27,sand),(.26,.245,h-.25,limestone),(h-.19,.34,.21,white)]:
            f.block(u,b+y,width*pitch,h0,0,.74,c,23)
        if j==count:break
        u+=.5*pitch
        for i in range(10):
            a,b0=[(u+radius*cos(k*pi/10),b+h+radius*sin(k*pi/10)) for k in [i,i+1]]
            f.plane([a,b0,(b0[0],b+h+radius+.26),(a[0],b+h+radius+.26)],.35,sand)
            face([f.p(*a,.35),f.p(*b0,.35),f.p(*b0,-.53),f.p(*a,-.53)],ash)
        for side in [-1,1]:f.block(u+side*(pitch*.5+radius)*.5,b+h,.5*pitch-radius,radius+.26,0,.72,sand,23)
        f.arch(u,b+h,radius,.177,.422,white)
        f.block(u,b+h+radius-.065,.237,.291,.419,.115,limestone)
    return b+h+radius+.24
def tower():
    x,z=-28,153
    w=12.4
    platform(x,169,17.3,47,2.04)
    box(x,z,w+.26,w+.26,2.04,4.68,stone,23)
    box(x,z,w,w,4.67,15.34,(.866,.757,.582),23)
    for b in [2.37,4.67,8.26,12.51,15.34]:cornice(x,z,b,w,w)
    for f in [Wall(x,z-w/2),Wall(x+w/2,z,pi/2),Wall(x-w/2,z,-pi/2)]:
        for i in range(6):
            u=(i-2.5)*2.29
            for y,h in [(4.9,3.18),(8.51,3.78),(12.74,2.39)]:
                f.block(u,y,.382,h,.089,.237,limestone,23)
                f.block(u,y,.512,.27,.158,.297,white)
                f.block(u,y+h-.34,.548,.21,.15,.325,sand)
                f.block(u,y+h-.16,.608,.137,.166,.336,white)
        for i in range(5):
            u=(i-2)*2.29
            f.block(u,3.04,.59,.639,.194,.07,dark)
            f.block(u,3.68,.941,.14,.206,.269,sand)
            for y,h in [(5.28,1.97),(8.97,2.21),(13.19,1.29)]:
                f.opening(u,y,1.09,h)
                if y<12:f.pediment(u,y+h+.23,1.39,.302,(i+(1 if y<7 else 0))%2)
            f.block(u,8.79,1.85,.18,.34,.709,limestone)
            f.railing(u,8.96,1.68,.661,.551)
        f.railing(0,15.53,11.54,.12,.77)
    # Broken pitch, slate hips, lanterns and ridge rail.
    for y,dy,a,b in [(15.59,.56,12.21,10.63),(16.15,3.71,10.63,5.05),(19.86,.57,5.05,3.64)]:
        q=rect(x,z,a,a,y);p=rect(x,z,b,b,y+dy)
        for j in range(4):
            face([q[j-1],p[j-1],p[j],q[j]],lead,32)
            for t in [.02,.25,.50,.75,.98]:
                def interp(q,t):return tuple(k+t*(l-k) for k,l in zip(q[j-1],q[j]))
                face([interp(q,t-.006),interp(p,t-.012),interp(p,t+.012),interp(q,t+.006)],bronze,32)
    box(x,z,3.81,3.81,20.41,20.61,bronze)
    lantern(x,z,20.54,1.77)
    for u in [-5.63,5.63]:
        for a in [-5.63,5.63]:
            box(x+u,z+a,1.22,1.22,15.29,16.57,stone,23)
            lantern(x+u,z+a,16.57,1.41)
    pole(x,z,22.51,4.06,.086)
    # Armour the river edge with outboard courses and round corner sentries.
    for u in [-8.36,8.36]:
        ring(x+u,146.22,-1,3.31,1.44,1.11,stone,23)
        ring(x+u,146.22,2.28,.31,1.14,1.14,limestone)
    Wall(x,145.5).railing(0,2.06,16.4,0,.566)
def palace():
    tower()
    # Long river gallery and rear palace range. Set the terrace above the DEM.
    platform(-28,176,11.6,34,2.12)
    box(-28,175,7.84,32,2.14,9.32,ivory,22,0,3)
    arcade(-22.84,175,2.13,12,2.62,1.52,pi/2)
    box(-23.4,175,2,31.92,4.86,9.41,ivory,20,0,2)
    cornice(-27,175,9.37,10.74,32)
    roof(-27,175,32.36,10.73,9.46,2.61,clay,pi/2)
    platform(0,177,44.6,40,2.06,limestone)
    platform(-4,195,56,11,2.122)
    top=arcade(-4,189.99,2.1,21,2.58,1.52)
    # Stop the recessed ground floor exactly at the gallery slab. It used
    # to run through the upper storeys, projecting two window grids at x=23.5.
    box(-4,195,55,6.25,2,top,stone,20,0,1)
    box(-4,194,55,8.61,top,10.56,ivory,20,0,2)
    cornice(-4,194,10.59,55,8.6)
    roof(-4,194,55.4,8.61,10.68,2.57,clay)
    for i in range(-10,11):
        box(-4+i*2.58,189.58, .195,.32,top,10.46,limestone)
    # A gallery cornice, split window-bay rhythm and ceremonial hangings.
    f=Wall(-4,189.51)
    for y in [top+.09,7.78]:f.block(0,y,54.9,.177,.011,.456,limestone)
    for j in range(-8,9,4):
        u=j*2.58
        f.block(u,5.46,1.78,2.78,.287,.051,(.583,.074,.058))
        f.block(u,5.45,1.79,.121,.312,.067,gilt)
        for side in [-1,1]:f.block(u+side*.749,5.55,.061,2.623,.334,.056,gilt)
        f.plane([(u-.431,7.28),(u+.431,7.28),(u+.396,6.613),(u,6.31),(u-.396,6.613)],.372,gilt)
        f.plane([(u-.304,7.14),(u+.304,7.14),(u+.281,6.71),(u,6.471),(u-.281,6.71)],.386,white)
        f.block(u,7.932,2.043,.186,.357,.823,limestone)
        f.railing(u,8.11,2.04,.729)
    for u in [-18.7,14.41]:
        box(u,190,6.46,8,2.1,12.7,ivory,22,0,3)
        cornice(u,190,12.7,6.46,8)
        roof(u,190,8.2,6.8,12.78,2.32,clay,pi/2)
    x,z=-17,201
    box(x,z,5.83,6,2.1,16.44,ivory,20,0,5)
    box(x,z,6.2,6.3,14.22,18.34,sand,23)
    for y in [14.45,18.38]:cornice(x,z,y,6.41,6.5)
    f=Wall(x,z-3.22)
    def pt(t,r):return f.p(r*cos(t),16.33+r*sin(t),.09)
    for i in range(32):
        a=i*pi/16;b=a+pi/16
        face([pt(a,1.29),pt(b,1.29),pt(b,1.53),pt(a,1.53)],gilt,24,[(0,0,-1)]*4)
        face([pt(a,1.29),pt(b,1.29),pt(0,0)],dark,24,[(0,0,-1)]*3)
    for j in range(12):
        a=j*pi/6
        f.plane([(r*cos(t),16.33+r*sin(t)) for r,t in [(1.05,a-.051),(1.26,a-.051),(1.26,a+.051),(1.05,a+.051)]],.139,gilt)
    for a,l in [(.94,1.01),(2.61,.76)]:
        f.plane([(-.095,16.22),(l*cos(a),16.33+l*sin(a)),(.095,16.44)],.175,gilt)
    for sign in [-1,1]:
        f.block(2.772*sign,14.66,.372,3.411,.143,.433,limestone,23)
        f.block(2.772*sign,17.71,.587,.234,.161,.578,white)
    for a in [0,pi/2,-pi/2]:
        archwall=Wall(x+2.34*sin(a),z-2.34*cos(a),a)
        archwall.arch(0,19.561,1.962,.356,.373,limestone,16,.77,True)
    for u in [-2.34,2.34]:
        for v in [-2.34,2.34]:pole(x+u,z+v,18.38,3.17,.61,limestone)
    ring(x,z,19,1.36,.88,.41,gilt)
    roof(x,z,6.43,6.42,21.47,2.71,lead,spire=True)
    lantern(x,z,24.14,.96)
    # Basin and Neptune figure on stepped pedestal.
    for y,h,r,t,col in [(2.13,.2,2.61,2.61,stone),(2.33,.22,2.37,2.37,limestone),(2.55,.41,2.09,2.27,ash),(2.96,.11,2.31,2.31,bronze),(3.06,1.29,.68,.43,stone),(4.34,.23,.76,.75,limestone),(4.57,.98,.17,.32,bronze),(5.55,.31,.19,.13,bronze)]:
        ring(.11,173,y,h,r,t,col,n=16)
    pole(.55,173,4.5,2,.054,bronze)
    # East customs hall, shallow red awnings.
    platform(22.6,175,6.1,28,2.05)
    box(22.6,175,5.93,27.7,2.09,7.46,(.889,.721,.523),22,0,2)
    roof(22.6,175,28.1,6.2,7.51,1.67,clay,pi/2)
def init(env):
    for k in ['box','rect','tint','face','pole','roof','platform','limestone','stone','ivory','timber']:
        globals()[k]=env[k]
def rosette(f,u,y,r):
    for j in range(36):
        a,b=[j*pi/18,(j+1)*pi/18]
        def pt(t,s):return (u+s*r*cos(t),y+s*r*sin(t))
        f.plane([(u,y),pt(a,1),pt(b,1)],.35,(.089,.157,.177))
        f.plane([pt(a,.87),pt(b,.87),pt(b,1.05),pt(a,1.05)],.43,stone if j%2 else sand)
        if j%3==0:f.plane([pt(a-.052,.91),pt(a+.052,.91),pt(a+.132,.19),pt(a-.132,.19)],.41,limestone)
    f.plane([pt(i*pi/8,.19)for i in range(16)],.43,sand)
def archDoor(f,u,b,r,h):
    f.block(u,b,2*r,h,.09,.215,oak)
    f.plane([(u,b+h)]+[(u+r*cos(j*pi/14),b+h+r*sin(j*pi/14)) for j in range(15)],.244,dark)
    for j in range(3):
        f.arch(u,b+h,r+.14*j,.154,.28+.081*j,[ash,sand,limestone][j])
        for sign in [-1,1]:
            f.block(u+sign*(r+.14*j+.07),b,.14,h,.18+.063*j,.29,[ash,sand,limestone][j])
    for j in range(-3,4):f.block(u+r*j/4,b,.039,h,.221,.036,dark)
    for j in [.41,1.53]:f.block(u,b+j,r*1.81,.089,.248,.087,bronze)
def church(x,z,w,b,n):
    # Nave with lower aisles, stepped buttresses and recessed arcades.
    roman=x==61
    monastic=x==155
    color=stone if roman else white
    h=11.8 if roman else (12.6 if monastic else 8.72+.91*sin(x))
    r=w*.755
    front=z-r
    box(x,z,w,2*r,b,b+h*.62,color,23 if roman else 22,0,0 if roman else 2)
    roof(x,z,2*r,w,b+h*.62,1.71,clay,pi/2)
    box(x,z,w*.626,r*2.03,b+.39*h,b+h,color,23)
    roof(x,z,r*2.08,w*.635,b+h,w*.214,clay,pi/2)
    for sign in [-1,1]:
        for k in range(6):
            v=z+r*(k/3-.89)
            for a in range(2):box(x+sign*w*(.51-.022*a),v,w*(.137-.043*a),.739,b,b+h*(.41+.229*a),limestone,23)
        side=Wall(x+sign*w*.315,z,pi/2*sign)
        for k in range(7):side.opening((k-3)*r*.26,b+.82*h,.49,1.22,lit=False)
    f=Wall(x,front-.39)
    f.block(0,b,.68*w,h+.32,.0,1.27,color,23)
    f=Wall(x,front-1.05)
    f.block(0,b+h-.15,w*.756,.37,.16,.485,limestone)
    f.plane([(-.362*w,b+h),(0,b+h+.247*w),(.362*w,b+h)],.11,color)
    f.pediment(0,b+h,w*.612,.31)
    cross(x,front-.68,b+h+.223*w,1.39)
    archDoor(f,0,b,1.26 if roman else 1.,2.57)
    rosette(f,0,b+.658*h,.156*w if roman else 1.24)
    if roman:
        # Concentric voussoirs, radial tracery and shadowed archivolts.
        for radius,colour in [(1.855,limestone),(2.062,sand)]:
            f.arch(0,b+.658*h,radius,.125,.529,colour,32)
            for j in range(32):
                def point(i,r):
                    return (r*cos(i*pi/32),b+.658*h-r*sin(i*pi/32))
                f.plane([point(j,radius),point(j+1,radius),point(j+1,radius+.125),point(j,radius+.125)],.523,tint(colour,.91+.087*(j%2)))
        for s in [-1,1]:
            f.block(2.931*s,b,.456,h-.24,.343,.727,sand,23)
            f.block(2.931*s,b+h-.82,.656,.34,.361,.838,limestone)
            f.block(2.931*s,b,.74,1.018,.437,.873,ash,23)
        f.block(0,b+4.512,w*.56,.157,.391,.582,sand)
        f.block(0,b+4.655,w*.59,.119,.457,.671,limestone)
        for k in range(11):
            f.block((k-5)*.514,b+4.209,.206,.358,.448,.443,stone)
        for i in range(10):f.block((i-4.5)*.69,b+h+.15,.44,.58,.1,.384,sand)
    elif not monastic:
        for i in [-1,1]:f.block(i*w*.27,b,.57,h,.135,.46,white)
    wt=w*(.322 if roman else .238)
    for i in range(n):
        u=x+((2*i-1) if n==2 else (-1 if x<0 else 1))*w*.469
        v=front+.032*w
        he=b+h*(1.107 if roman else 1.19)
        box(u,v,wt,wt,b,he,color,23)
        for t in [.076,.441,.817,1]:cornice(u,v,b+(he-b)*t,wt,wt)
        for k in [0,1,3]:
            a=Wall(u+sin(k*pi/2)*wt/2,v-cos(k*pi/2)*wt/2,k*pi/2)
            for s in [-1,1]:
                a.block(s*wt*.426,b,.325,he-b,.079,.291,sand)
                a.block(s*wt*.189,b+h*.656,.22,1.18,.04,.118,dark)
            for j in range(1,4):
                a.block(0,b+j*h*.113,.132,.53,.058,.18,ash)
        y=he+.12
        for du in [-1,1]:
            for dv in [-1,1]:box(u+du*.421*wt,v+dv*.421*wt,wt*.18,wt*.18,y,y+wt*.857,stone,23)
        for s in [-1,1]:
            for q in [-1,1]:ring(u+s*wt*.19,v+q*.189*wt,y+.272*wt,.323*wt,.138*wt,.074*wt,gilt,n=7)
        for j in range(4):
            a=Wall(u+sin(j*pi/2)*wt*.47,v-cos(j*pi/2)*wt*.47,j*pi/2)
            a.block(0,y,.118*wt,.711*wt,0,.3,sand)
            for s in [-1,1]:a.arch(s*.194*wt,y+.602*wt,.143*wt,.126,.094,limestone,9,1.2,True)
            a.block(0,y+wt*.775,wt,.182*wt,.01,.352,limestone)
        y+=wt*.911
        cornice(u,v,y,wt+.17,wt+.17)
        if roman:
            for j in range(4):
                for q in range(3):
                    t=(q-1)*wt*.306
                    ux,vz=[(t,-wt*.43),(wt*.43,t),(t,wt*.43),(-wt*.43,t)][j]
                    box(u+ux,v+vz,.556,.556,y+.113,y+.954,sand,23)
            roof(u,v,.68*wt,.68*wt,y+.14,1.05,clay,spire=True)
        else:
            lantern(u,v,y+.17,.916*wt,bronze if i or n==1 else lead)
            cross(u,v,y+wt*1.71,.737)
    if x in [-128,16,155]:
        # Octagonal crossing and tiled cap.
        t=b+h+1.58
        ring(x,z+1,t,.247*w,.293*w,.295*w,ivory,23,12)
        for j in range(12):
            a=j*pi/6
            wall=Wall(x+.298*w*sin(a),z+1-.298*w*cos(a),a)
            wall.opening(0,t+.46,.573,.16*w,lit=False)
        y=t+.247*w
        for j in range(6):
            a=j*pi/12;b=(j+1)*pi/12
            ring(x,z+1,y+.278*w*sin(a),.278*w*(sin(b)-sin(a)),.313*w*cos(a),.313*w*cos(b),bronze if x==155 else clay,32,16)
        lantern(x,z+1,y+.254*w,.117*w)
