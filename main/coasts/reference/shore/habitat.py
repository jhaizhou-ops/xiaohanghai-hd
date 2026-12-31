"""Coastal pine colonies, exposed scrub and angular talus."""
from math import cos,sin
import numpy as np
import random
U=random.uniform

def populate(at,face,ring,verts,faces,D,H,beach,ap,an):
    random.seed(7764)
    timber=[.246,.158,.081]
    # Foliage clumps are fixed in world space. Independent lean, depth and
    # shading preserve parallax. The three normal slots carry UV and light.
    def crown(x,y,z,r,h,colour,lean,angle,shade,spire=False):
        k=random.randrange(12,16) if spire else random.randrange(12)
        b=len(verts)
        for u,v in [(0,0),(1,0),(1,1),(0,1)]:
            offset=(u-.5)*r*2
            verts.append((x+offset*cos(angle)+lean*v,y+v*h,z+offset*sin(angle)+v*.18*r,
                         (k%4+.012+.976*u)/4,(k//4+.012+.976*(1-v))/4,shade,*colour,9))
        faces.extend([(b,b+1,b+2),(b,b+2,b+3)])
    def tree(x,z,y,scale,spire=False,bush=False):
        c=np.array(random.choice([[.229,.337,.119],[.202,.29,.096],[.128,.263,.138],[.286,.366,.113],[.132,.238,.118]]))*U(.81,1.17)
        a=U(-.73,.71)
        if bush:
            crown(x,y-.24*scale,z,scale*1.34,scale*1.57,c,.28,a,.97)
        elif spire:
            # Each stand has conifers of mixed ages and intermediate growth.
            ring(x,y-.62,z,.108*scale,2.25*scale,.061*scale,timber,4)
            crown(x,y+.19*scale,z,1.48*scale,5.55*scale,c*.78,.33*scale,a,.97,True)
            crown(x,y+.24*scale,z-.13,1.41*scale,4.12*scale,c*.78,.31*scale,a+.74,.83,True)
        else:
            # Lean away from salt wind. Fork before the crown so branch
            # silhouettes cross the sky instead of a single straight trunk.
            w=U(1.46,2.49)*scale
            drift=U(-.92,-.19)*scale
            x1=x+drift
            for l in (0,.5):
                w0=(.135-.07*l)*scale
                x0=x+drift*l;x2=x+drift*(l+.5)
                y0=y+w*l-(.76 if l==0 else .12)
                y2=y+w*(l+.53)
                face([(x0-w0,y0,z),(x2-.68*w0,y2,z),(x2+.68*w0,y2,z),(x0+w0,y0,z)],timber)
            for t in (a,a+1.87,a+3.61,a+4.83):
                q=scale*U(.91,1.72)
                X=x1+cos(t)*q;Z=z+sin(t)*q
                Y=y+w+scale*U(-.44,.59)
                face([(x1-.53*drift-.114,y+.42*w,z),(X,Y+.41*scale,Z),(x1-.21*drift+.113,y+.84*w,z)],timber)
                crown(X,Y-.36*scale,Z,U(1.25,2.29)*scale,scale*U(1.54,2.16),c*U(.73,1.13),-.41*scale,U(-.81,.81),.83)
            crown(x1,y+w+.27*scale,z,1.91*scale,1.76*scale,c,-.39*scale,a,1.09)
    # Tree clusters with open grassy patches. Low cover under the exposed pine stands.
    trees=0
    for k in range(2520):
        x,z=U(-405,67),U(128,360)
        if not (-330<x<-40) and k%3:continue
        density=sin(x*.099+z*.091)+sin(z*.147-x*.032)
        if density<-.92:continue
        tall=U(0,1)<.25
        for j in range(1+(k%4)):
            xx=x+U(-6.,6.);zz=z+U(-4.6,4.6)
            row,col=int(zz*2),int((512+xx)*2)
            y=at(xx,zz)
            if y<2.48+beach[row,col]*2.61 or D[row,col]>-3.:continue
            if abs(y-at(xx+1,zz))>.83 or abs(y-at(xx,zz+1))>.89:continue
            if j==0 or (j<=2 and density>.23):
                tree(xx,zz,y,U(.61,1.56),tall);trees+=1
            else:tree(xx,zz,y,U(.53,1.62),bush=True)
    # A separate scale of broken scrub fills the gaps far inland.
    for k in range(7100):
        x,z=U(-396,16),U(149,357)
        y=at(x,z)
        if 4.8<y<40 and sin(.11*x+.08*z)+sin(.178*z)>.1:
            tree(x,z,y,U(.56,1.24),bush=True)
    # Salt-tolerant dune plants in clusters along the high strand.
    for k in range(1280):
        x,z=U(-277,-157),U(179,255)
        y=at(x,z)
        if 2.1<y<5.27 and sin(x*.31+z*.45)+sin(z*.25)>.03:
            tree(x,z,y,U(.41,1.12),bush=True)
    # Grow low scrub along the broken lip. Avoid projecting trunks over water.
    for k in range(1720):
        x,z=U(-149,-19),U(123,212)
        y=at(x,z)
        if 4<y<23 and .34<y-at(x,z-.8)<1.5:
            tree(x,z,y,U(.37,1.17),bush=True)
    # Plant scraggy wind-stunted thickets on stable outcrops. Sample the
    # upper surface of the 3D bridge, never the projected water below it.
    random.seed(44103)
    sites=ap[(an[:,1]>.62)&(ap[:,1]>16)&(ap[:,0]<-116)]
    for i in range(360):
        x,y,z=random.choice(sites)
        if sin(x*.69+z*.24)+sin(z*.831)>.18:
            tree(x,z,y,U(.34,.91),bush=True)
    for i in range(17):
        x,y,z=random.choice(sites)
        if x<-148 or abs(x+129)<2.7:
            tree(x,z,y,U(.52,1.03),spire=False)
    # Gnarled coastal pines. Tapered, jointed limbs remain visible
    # between layered crowns, with branch azimuth varying in depth.
    def limb(a,b,r,R):
        line=b-a;line/=np.linalg.norm(line)
        u=np.cross(line,[0.,0.,1.]);u/=np.linalg.norm(u)
        v=np.cross(line,u)
        t=np.arange(5)*1.256637
        normals=np.cos(t[:,None])*u+np.sin(t[:,None])*v
        base=len(verts)
        for center,radius in [(a,r),(b,R)]:
            for direction in normals:
                verts.append((*(center+direction*radius),*direction,.284,.196,.133,4))
        for j in range(5):
            m=base+j;n=base+(j+1)%5
            faces.extend([(m,n,n+5),(n+5,m+5,m)])
    def pine(x,y,z,size):
        drift=U(.49,.91)
        a=np.array([x,y-.44,z]);c=np.array([x,y,z])
        for j,d in enumerate([[-.22,1.06,.1],[-drift,1.28,-.24],[.14,.86,.24],[-.76,1.04,.06]]):
            b=c+np.array(d)*size
            limb(a,b,(.283-.052*j)*size,(.221-.052*j)*size)
            for k in range(2+j%2):
                theta=U(-.56,.56)+k*2.79+j*.395
                width=U(1.29,2.47)*(1.24-.13*j)
                mid=b+np.array([cos(theta)*width*.72,.34+U(-.21,.17),sin(theta)*width*.72])*size
                tip=b+np.array([cos(theta)*width-.47,U(.73,1.43),sin(theta)*width])*size
                limb(b,mid,size*.092,size*.059);limb(mid,tip,size*.063,size*.022)
                for t in range(4):
                    pt=tip+np.array([U(-.86,.76),U(-.52,.063),U(-.71,.71)])*size
                    color=np.array([.163,.298,.112])*U(.83,1.25)
                    crown(*pt,U(.84,1.51)*size,U(.77,1.59)*size,color,-.38*size,U(-.94,.94),.78+.106*j)
            a=c=b
    state=random.getstate()
    random.seed(1736)
    for xx,zz,sz in [(-151.,137.,1.59),(-148.,139.,.99),(-134.,143.,.81),(-119.,149.,1.31),(-125.,144.,1.43)]:
        x,y,z=sites[np.argmin((sites[:,0]-xx)**2+(sites[:,2]-zz)**2)]
        pine(x,y,z,sz)
    for j in range(91):
        x,z=U(-323,-56),U(154,260)
        y=at(x,z)
        if 4.2<y<32 and abs(y-at(x+1,z))<.48 and abs(y-at(x,z+1))<.58:
            pine(x,y,z,U(.61,1.28))
    random.setstate(state)
    print('tree stands',trees)
    from talus import Fragments
    stones=Fragments(verts,faces)
    ledge=stones.add
    # Add thin broken toes where the little pinnacles meet the surge.
    state=random.getstate()
    for k in range(170):
        x,z=U(-15,51),U(157,196)
        y=at(x,z)
        if -.5<y<2.6:
            r=U(.46,2.13)
            ledge(x,z,-.74,r*1.18,.81+r*U(.49,1.97))
        elif 3<y<18 and y-at(x,z-.84)>.83:
            r=U(.61,1.74)
            ledge(x,z,y-2.09*r,r,r*2.96)
    random.setstate(state)
    # Scree at the foot of the western buttress, with channels between slabs.
    for k in range(52):
        t=U(-2.1,.48)
        r=U(.42,2.08)
        x=-160+9.5*sin(t)+U(-1.9,1.9);z=138-8.4*cos(t)+U(-1.65,1.65)
        ledge(x,z,-1.31,r*1.23,1.47+r*U(.41,1.75))
    for k in range(994):
        x,z=U(-324,142),U(103,230)
        if beach[int(z*2),int((x+512)*2)]>.52:continue
        y=at(x,z)
        if abs(y)<2.6:
            r=U(.29,2.3);ledge(x,z,-1.36,r*1.2,1.61+r*U(.48,1.31))
        if 2.<y<20.5 and y-at(x,z-1)>.96:
            r=U(.69,1.42);ledge(x,z+.58*r,y-1.45*r,r,r*U(1.57,2.01))

    # Pebbles and splintered shelves at the wet/dry transition.
    for k in range(751):
        x,z=U(-332.,102.),U(113.,225.)
        d=D[int(z*2),int((x+512)*2)]
        if d<-.8 or d>5.5:continue
        if beach[int(z*2),int((x+512)*2)]>.62:continue
        for j in range(1+k%4):
            q=U(.24,1.04)
            ledge(x+U(-1.3,1.3),z+U(-.72,.72),-.64,q,.56+q*.91)
    # Driftlines cluster above the high water mark. Material is sparse
    # towards the estuary, denser around the ends of the strand.
    for k in range(48):
        x,z=U(-282,-147),U(179,223)
        y=at(x,z)
        if not .16<y<4.22:continue
        for q in range(8):
            X=x+U(-3.6,3.6);Z=z+U(-1.15,1.15)
            Y=at(X,Z)
            r=U(.114,.44)
            ledge(X,Z,Y-r*.5,r,r*U(.68,1.27))
            if Y>1.46:tree(X,Z,Y,U(.28,.71),bush=True)

    # Sea-bent thickets stop short of the crumbling rim.
    random.seed(7162)
    for i in range(1280):
        x,z=U(129,475),U(143,317)
        y=at(x,z)
        if y<3.9 or D[int(z*2),int((512+x)*2)]>-9:continue
        if abs(y-at(x,z-1))>1.1 or abs(y-at(x+1,z))>.9:continue
        if 260<x<315 and z<186:
            tree(x,z,y,U(.31,.92),bush=True)
        elif sin(.114*x+.06*z)+cos(.081*z)>.13:
            tree(x,z,y,U(.64,1.43),U(0,1)<.13)
    for i in range(2400):
        x,z=U(135,477),U(112,221)
        row,col=int(z*2),int(2*(512+x))
        if -1.<D[row,col]<5. and beach[row,col]<.58:
            r=U(.47,1.96)
            ledge(x,z,-1.33,r*1.41,1.35+r*U(.61,1.87))

    # Scattered salt-sculpted silhouettes along the brink. Long stretches
    # of the grass cap stay open to keep the dip of the cliff readable.
    random.seed(3176)
    for x in (148.,156.,241.,251.,262.,279.,281.,305.,322.,334.,422.,428.,466.):
        for z in np.arange(134.,244.,1.5):
            h=at(x,z)
            if h>10 and D[round(2*z),round(2*x+1024)]<-11.6 and abs(h-at(x,z+2))<1.3:
                pine(x,z,h,U(.72,1.26))
                if random.random()<.63:
                    tree(x+2.3,z+2.,at(x+2.3,z+2.),U(.71,1.24),bush=True)
                break
    # Fans of collapse rubble below the brows. Finer fragments reach
    # further out from the toe. Never use a uniform necklace of stones.
    for u,v,span in [(151,189,6),(243,171,8),(259,161,6),(278,142,8),(298,136,6),(316,144,7),(341,173,6),(440,165,6),(-158,133,5),(-121,131,5),(-86,141,9)]:
        for _ in range(62):
            x,z=u+U(-span,span),v+U(-12,9)
            distance=D[round(2*z),round(2*(512+x))]
            if distance<-.42 or distance>8.2:continue
            r=U(.16,2.08)*max(.21,1.-distance*.106)
            ledge(x,z,-.34*r-.23,r,1.31*r+.19)
    return stones
