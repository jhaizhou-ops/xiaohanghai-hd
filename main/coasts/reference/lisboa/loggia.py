"""Three merchant fronts on the Ribeira. Local depth is positive toward the river.
Stonework is structural; textiles and glass use the same material atlas as the quay."""
from math import pi,cos,sin
from random import Random
import stonework as sw
import eaves,details
sienna=(.585,.251,.129);pine=(.396,.225,.12);cedar=(.248,.143,.083)
umber=(.181,.104,.071);teal=(.103,.284,.269);blue=(.107,.184,.255)
gilt=(.948,.669,.272);wine=(.51,.122,.074);linen=(.931,.842,.661)
def init(env):
    for key in 'box face tint roof ivory limestone stone reserve platform at'.split():globals()[key]=env[key]
def beam(f,a,b,w,c):
    for sign in (-.5,.5):
        u=a[0]+sign*w
        face([f.p(u,a[1],a[2]),f.p(u,b[1],b[2]),f.p(u,b[1]-.114,b[2]),f.p(u,a[1]-.114,a[2])],c,27)
def shutter(f,u,y,span,h,side,turn,col):
    # Board shutters swing away from the reveal. Rails follow the same angle.
    def corner(t,b,offset):
        return f.p(u+t*span*side*cos(turn),b,.183+t*span*sin(turn)+offset)
    for j in range(4):
        a=j/4;d=(j+1)/4
        face([corner(a,y,0),corner(d,y,0),corner(d,y+h,0),corner(a,y+h,0)],tint(col,1.18 if j%2 else .927),27,[(0,.162,-.986)]*4)
    for b in (y+.141,y+h-.18):
        face([corner(0,b,.019),corner(1,b,.019),corner(1,b+.066,.019),corner(0,b+.066,.019)],tint(col,1.28),27,[(0,.15,-.989)]*4)
def rail(f,u,y,w,v,c):
    f.block(u,y,w,.087,v,.174,c,27)
    f.block(u,y+.624,w,.079,v,.126,c,27)
    n=max(2,round(w/.212))
    for i in range(n+1):
        a=u-w/2+i*w/n
        f.block(a,y+.047,.052 if i%4 else .101,.582,v,.076,c,27)
def carpet(f,u,b,w,v,col):
    # Model folds, a turned rim and a scalloped bottom. Local coordinates
    # carry woven pattern and are independent of wall position.
    for j in range(8):
        def p(k,t):
            x=k*.125
            return f.p(u+w*(x-.5),b+1.37*t-.069*(1-t)*sin(x*pi),v+.065*sin(5*pi*x)+.064*(1-t))
        for k in range(3):
            uv=[(j/8,k/3,0),(j/8,(k+1)/3,0),((j+1)/8,(k+1)/3,0),((j+1)/8,k/3,0)]
            face([p(j,k/3),p(j,(k+1)/3),p(j+1,(k+1)/3),p(j+1,k/3)],col,46,uv)
def balcony(f,u,y,w,post,paint,canopy):
    f.block(u,y-.17,w+.24,.176,.419,.97,cedar,27)
    f.block(u,y-.087,w+.26,.083,.938,.112,pine,27)
    for sign in (-1,1):
        a=u+sign*(w*.5-.038)
        beam(f,(a,y-.619,.09),(a,y-.138,.858),.114,pine)
        if canopy:f.block(a,y,.121,1.78,.835,.153,post,27)
    rail(f,u,y,w,.854,post)
    if canopy:
        for j in range(10):
            a=u+w*(j*.1-.5);d=a+.101*w
            face([f.p(a,y+1.752,1.137),f.p(a,y+1.989,.1),f.p(d,y+1.989,.1),f.p(d,y+1.752,1.137)],tint(paint,.842 if j%2 else 1.03),34)
        f.block(u,y+1.681,w+.09,.096,1.12,.087,pine)
def window(f,u,b,w,h,c,style,rng):
    f.opening(u,b,w,h,.126,limestone,False,True)
    for a in [-.259,.259]:
        f.block(u+a*w,b,.032,h,.121,.045,pine,27)
    if style==1:
        for s in [-1,1]:shutter(f,u+s*(.5*w+.11),b,w*.427,h,s,rng.uniform(.42,1.35),c)
    if style==2:f.pediment(u,b+h+.206,w+.257,.268,True)
def shopfront(x,z,n,colour):
    rng=Random(481+x)
    w=2.49*n
    reserve(x,z+3.25,w+.8,8.9)
    b=max(1.87,at(x,z)+.09)
    platform(x,z+3.23,w+.136,7.19,b)
    h=sw.arcade(x,z,b,n,2.49,1.39)
    box(x,z+4.39,w-.34,4.307,b,h,sw.ash,20,0,1)
    # A warehouse, a lower cooperage, and the tall counting house.
    west=n==6;small=n==4
    height=4.74 if west else 2.77 if small else 5.37
    color=(.887,.728,.533) if west else (.734,.77,.667) if small else (.74,.464,.327)
    top=h+height
    box(x,z+3.11,w+.321,6.78,h,top,color,24)
    f=sw.Wall(x,z-.304)
    sw.cornice(x,z+3.11,top,w+.407,6.912)
    for sign in [-1,1]:
        a=sign*(w*.5-.059)
        f.block(a,h,.33,height,.073,.27,limestone,23)
        for j in range(int(height/.396)):
            if j%2:f.block(a-sign*.111,h+.394*j,.548,.339,.212,.192,stone,23)
        side=sw.Wall(x+sign*(w*.5+.176),z+3.11,sign*pi/2)
        for t in [-2.13,0,2.13]:
            window(side,t,h+.376,.77,1.42,pine,0,rng)
            if not small:window(side,t,top-1.83,.768,1.32,teal,0,rng)
    for i in range(n):
        a=(i+.5-n*.5)*2.49
        c=teal if west else cedar if small else blue
        window(f,a,h+.267,1.022,1.536,c,1 if i%3!=1 or small else 0,rng)
        if not small:
            window(f,a,top-1.789,.904,1.254,c,1 if west else 2,rng)
        if i>0:
            t=(i-.5*n)*2.49
            f.block(t,b+.047,.266,h-b-.159,.453,.145,limestone,23)
            f.block(t,h-.611,.414,.358,.47,.237,sw.sand)
            f.block(t,h-.312,.563,.099,.478,.301,ivory)
            f.block(t,h+.042,.148,height-.331,.098,.181,stone if not small else cedar)
        if not small and i%2==0:
            f.block(a,h+.02,2.334,.182,.225,.451,limestone)
    for t in [h,top-.251]+([] if small else [h+2.249]):
        f.block(0,t,w+.472,.16,.183,.348,limestone)
        f.block(0,t+.165,w+.408,.051,.144,.278,stone)
    # Different skyline, scale, and depth of balcony for each street.
    if west:
        for sign in [-1,1]:
            a=sign*4.956
            balcony(f,a,h+.239,4.747,cedar,(.589,.328,.178),True)
            carpet(f,a+sign*.84,h-.413,1.122,1.014,wine if sign==1 else blue)
        centre=sw.Wall(x,z-.627)
        centre.block(0,top-.081,4.24,.542,.071,.611,ivory)
        centre.plane([(-2.16,top+.319),(0,top+1.973),(2.16,top+.319)],.323,sw.sand)
        centre.pediment(0,top+.459,3.616,.41)
        sw.rosette(centre,0,top+.924,.424)
        # Smoke pots and masonry returns break up the ridgeline.
        for sign in [-1,1]:eaves.chimney(x+sign*5.738,z+3.382,top,.0,3.39)
    elif small:
        balcony(f,0,h+.131,w-.266,cedar,teal,True)
        for u in [-3.4,-.7,1.48]:carpet(f,u,h-.564,1.046,1.014,pine if u<0 else teal)
    else:
        for i in [-1,0,1]:
            balcony(f,i*4.59,h+.227,2.96,blue,linen,False)
        carpet(f,0,h-.43,1.61,1.015,wine)
        for i in [-1,1]:
            a=i*4.64
            f.block(a,top-.13,2.56,.433,.183,.37,ivory)
            f.plane([(a-1.357,top+.275),(a,top+1.072),(a+1.357,top+.275)],.387,limestone)
            f.pediment(a,top+.292,2.22,.431)
            sw.rosette(sw.Wall(x,z-.468),a,top+.581,.188)
            eaves.chimney(x+i*4.76,z+2.982,top,.13,2.9)
    details.gallery(x,z,n,b,h,top)
    roof(x,z+3.11,w+.68,6.89,top+.096,1.921 if west else 1.515,(.495,.216,.134))
