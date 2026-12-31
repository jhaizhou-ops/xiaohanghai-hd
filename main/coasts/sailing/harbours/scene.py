"""Western Mediterranean trials: Ceuta's bastioned seawall and the river Arenal."""
from math import sin,cos,pi,atan2
import numpy as np
from base import link,REF

def assemble(s):
    fortified=s.cfg['id']=='P12'
    link(s.base/'bays.rgba',REF/'lisboa/bays.rgba')
    s.quay()
    box=s.box;ring=s.stonework.ring;wall=s.stonework.Wall
    sand=(.673,.532,.376);pale=(.904,.786,.567);loam=(.404,.309,.216);iron=(.143,.184,.167)
    red=(.507,.196,.103);cream=(.945,.87,.708);ochre=(.893,.581,.319)
    def tower(x,z,b,w,h,col):
        box(x,z,w,w,b-.65,b+h,col,23)
        for k in (.124,.78,.97):box(x,z,w+.37,w+.371,b+k*h,b+k*h+.301,pale)
        f=wall(x,z-.51*w)
        for j in [-1,0,1]:
            f.block(j*w*.257,b+h*.626,.255,h*.17,.081,.136,iron)
    def parapet(x,z,w,y):
        box(x,z,w,.695,y-.234,y+.14,pale,23)
        for j in range(int(w/1.63)):
            box(x-w*.5+.86+j*1.63,z,.814,.628,y+.126,y+.93,sand,23)
    if fortified:
        # Deeply battered curtain interrupted by angular bastions and watch boxes.
        for a,b in [(-155,-66),(-51,-18),(0,43),(60,163)]:
            for x in np.linspace(a,b,1+round((b-a)/7))[:-1]:
                w=(b-a)/round((b-a)/7);z=s.bank(x)+3.2
                h=7.43+.536*cos(x*.048)
                box(x+w/2,z,w-.013,4.3,0.,h,sand,23)
                parapet(x+w/2,z-1.92,w,h)
                s.face([(x,1.61,z-3.1),(x,h,z-2.16),(x+w,h,z-2.16),(x+w,1.61,z-3.1)],s.tint(sand,s.U(.78,1.09)),23)
        for x in [-133,-75,-42,16,68,114]:
            z=s.bank(x)+3
            pts=[(x-9,z+6),(x-9,z-3),(x-3,z-7.38),(x+7,z-5.19),(x+9,z+4)]
            for j,(u,v) in enumerate(pts):
                a,b=pts[j-1];l=np.hypot(u-a,v-b);r=atan2(v-b,u-a)
                s.face([(a,-2,b),(a,8.62,b),(u,8.62,v),(u,-2,v)],(.594,.486,.339),23)
                box((u+a)*.5,(v+b)*.5,l+.096,.61,8.59,9.13,pale,23,r)
                for k in range(round(l/1.53)):
                    t=(k+.5)/round(l/1.53)
                    box(a+(u-a)*t,b+(v-b)*t,.826,.761,9.126,9.766,sand,23,r)
            s.face([(a,8.62,b) for a,b in pts[::-1]],loam)
            u,v=pts[2]
            ring(u,v,8.97,2.539,1.13,.84,cream,23,8)
            ring(u,v,11.48,1.376,1.08,.042,red,21,8)
            s.hard_edge(x,z-2,16.89,8.79)
        # Coping and gun openings belong to the curtain, not a repeated
        # gate module. Keep them inside the old collision line.
        for lo,hi in [(-153,-145),(-118,-87),(-26,-20),(26,41),(79,103),(128,154)]:
            for x in np.linspace(lo,hi,max(2,round((hi-lo)/7.4))):
                z=s.bank(x)+.68
                f=wall(x,z)
                h=7.43+.536*cos(x*.048)
                f.block(0,h-1.71,1.06,.78,.06,.25,iron)
                f.block(0,h-1.86,1.33,.16,.12,.36,pale)
        for x in [-59,-9,51]:
            z=s.bank(x)+7.6
            gateHeight={-59:8.46,-9:11.81,51:9.31}[x]
            base=1.8+gateHeight
            tower(x,z,1.8,9.72,gateHeight,ochre if x==-9 else sand)
            f=wall(x,z-4.87)
            f.opening(0,1.83,3.117,3.21,.21,sand,True,False);f.arch(0,5.,1.52,.37,.367,pale,12,.68)
            parapet(x,z-4.56,9.91,base)
            for side in (-1,1):
                f.block(side*2.33,1.74,.62,5.43,.18,.47,pale)
                f.block(side*2.33,6.98,.98,.43,.21,.72,cream)
            f.block(0,7.39,6.46,.38,.21,.76,pale)
            if x==-9:
                box(x,z,7.34,7.51,base-.1,base+1.41,cream,23)
                s.roof(x,z,7.83,7.93,base+1.37,2.43,red)
                f.pediment(0,7.94,4.13,.27)
                f.block(0,8.17,1.41,1.49,.3,.21,sand)
            elif x==51:
                ring(x,z,base,2.91,2.05,1.94,cream,23,8)
                ring(x,z,base+2.89,1.89,2.18,.08,red,21,8)
        # The long inland roof is visible above the small garrison houses.
        x,z=-38,215
        b=s.at(x,z)
        box(x,z,14,27,b-2.72,b+9.91,cream,23)
        s.roof(x,z,14.81,27.26,b+9.82,3.5,red,0)
        tower(x-6,z-9,b,4.77,12.88,sand)
        s.stonework.lantern(x-6,z-9,b+12.94,3.4)
        f=wall(x,z-13.51)
        for j in (-1,0,1):
            f.opening(j*3.14,b+5.29,1.21,2.28,.16,pale,False,False)
            f.arch(j*3.14,b+7.57,.61,.21,.15,ochre)

    else:
        # Dodecagonal river tower, recessed arsenal arches and a distant bell tower.
        x=37;z=s.bank(x)+4.7
        for y,h,r,r1,c in [(-1,2.83,8.18,7.47,loam),(1.83,11.41,7.47,6.55,sand),(13.24,.51,6.81,6.77,cream),(13.75,5.4,4.33,4.11,ochre),(19.15,.46,4.36,4.36,pale)]:
            ring(x,z,y,h,r,r1,c,23,12)
        s.hard_edge(x,z,12,14)
        for j in range(24):
            a=j*pi/12
            box(x+6.32*cos(a),z+6.32*sin(a),.92,.76,13.72,14.698,pale,23,a)
            if j%2==1:
                f=wall(x+4.08*cos(a),z+4.08*sin(a),a+pi/2)
                f.opening(0,15.3,.828,1.82,.192,cream)
                f.arch(0,17.124,.412,.15,.297,cream)
        for x,count,pitch,storeys in [(-61,7,3.37,2),(4,9,3.524,1),(86,8,3.63,2)]:
            z=s.bank(x)+12.47
            width=count*pitch
            box(x,z,width-.51,9.02,1.5,6.77,ochre,23)
            top=s.stonework.arcade(x,z-5.79,1.81,count,pitch,2.14)
            eave=8.44+1.33*(storeys-1)
            box(x,z-.913,width+.43,10.91,top,eave,cream if x!=86 else pale,20,0,storeys)
            s.roof(x,z-.931,width+.82,11.27,eave+.05,2.41+.14*(x==4),red)
            if x==-61:
                box(x-8,z,4.6,6.72,9.42,12.61,pale,20,0,1)
                s.roof(x-8,z,4.84,6.99,12.61,1.88,red)
        x,z=46,237
        b=s.at(x,z);tower(x,z,b,7.74,20.714,ochre)
        # Tie the belfry to its shaft. The previous first two stages
        # left a gap above the cornice.
        for h,w in [(20.71,6.42),(24.04,4.871),(27.36,3.07)]:
            box(x,z,w,w,b+h,b+h+3.16,sand,23)
            f=wall(x,z-w/2)
            for i in [-1,0,1]:f.opening(i*w*.274,b+h+.36,w*.142,2.04,.19,pale,False,False)
            box(x,z,w+.86,w+.86,b+h+3.04,b+h+3.39,cream)
        s.stonework.lantern(x,z,b+30.74,2.548)
        for angle in (0,pi/2,-pi/2):
            f=wall(x+3.883*sin(angle),z-3.883*cos(angle),angle)
            for side in (-1,1):
                for h in (6.51,11.24,15.96):
                    f.block(side*2.58,b+h,1.63,3.74,.067,.14,sand,23)
                    for n in range(3):
                        f.arch(side*2.58+.46*(n-1),b+h+2.46,.211,.11,.19,pale,6)
            for h in (7.41,12.1,16.69):
                f.opening(0,b+h,1.02,1.82,.19,pale,False,False)
                f.arch(0,b+h+1.82,.51,.15,.19,cream)

        box(27,234,28,32,b-1,b+12.6,sand,23)
        for j in range(5):s.roof(16+5.45*j,234,32,5.46,b+12.61,2.675,loam,pi/2)
        # The five nave bays read as stone piers separated by tall windows.
        f=wall(27,217.93)
        for j in range(6):
            u=(j-2.5)*5.45
            f.block(u,b-1,.96,12.99,.51,1.69,sand,23)
            f.block(u,b+11.71,1.18,1.61,.26,1.22,pale)
            ring(27+u,217.59,b+13.31,2.46,.58,.03,pale,23,4)
            if j==5:continue
            x0=u+2.725
            f.opening(x0,b+5.41,1.84,4.27,.18,pale,False,False)
            f.arch(x0,b+9.68,.92,.29,.24,cream,10,1.39)
            f.block(x0,b+5.56,.13,4.24,.26,.17,sand)
        f.block(0,b+12.07,28.36,.46,.27,.71,pale)

    # Street blocks and roof rhythm, independent from the Lisbon palace.
    for j in range(19):
        x=-252+s.U(.5,6.79)
        while x<254:
            w=s.U(4.2,8.47);d=s.U(4.5,6.74);u=x+w*.5;x+=w+s.U(.42,1.52)
            z=s.bank(u)+20.5+j*7.68+s.U(-.42,.56)
            if not fortified and 8<u<56 and 211<z<255:continue
            if fortified and -50<u<-26 and 197<z<233:continue
            if abs(u+11)<4 or s.U(0,1)<(.394 if fortified else .222):
                if s.U(0,1)<.72:s.tree(u,z,s.U(4.24,8.21),s.U(0,1)<.57)
                continue
            y=s.at(u,z)+.11
            n=s.pick([1,1,2,2,2]) if fortified else s.pick([1,2,2,3,3])
            r=s.U(-.128,.128);top=y+n*s.U(1.34,1.75)
            col=s.pick([pale,cream,ochre,(.78,.581,.441)]) if not fortified else s.pick([cream,cream,pale,(.778,.683,.526)])
            box(u,z,w,d,y-2.64,y,sand,23,r)
            box(u,z,w,d,y,top,s.tint(col,s.U(.81,1.055)),20,r,n)
            if fortified and s.U(0,1)<.56:box(u,z,w+.25,d+.25,top-.084,top+.211,pale,24,r)
            else:s.roof(u,z,w,d,top,s.U(.874,1.77),s.tint(red,s.U(.691,1.24)),r)
            s.stats['houses']+=1
    for j in range(899):
        x=s.U(-390,390);z=s.U(320,490)
        if z>s.bank(x)+16:s.tree(x,z,s.U(4.7,10.5),s.U(0,1)<.32)
    for i,x in enumerate(range(-179,182,9)):
        z=s.bank(x)
        if fortified and min(abs(x-t) for t in [-133,-75,-42,16,68,114])<11:continue
        if not fortified and abs(x-37)<12:continue
        if not fortified and i%2:s.wharf.stall(x,z+4.99,1.81,3.97,s.pick([ochre,sand,cream]))
        s.wharf.lantern(x,z+1.99,1.81)
        for k in range(3):
            if not fortified:s.wharf.crate(x+.69*k,z+2.63,1.81,.76)
            s.person(x+s.U(-2.4,2.4),z+s.U(1.25,1.72),heading=s.U(-pi,pi))
        if not fortified:s.person(x,z+1.17,walk=True,load=i%4==0)
    for j,(x,d,l,r) in enumerate(s.cfg['berths']):
        s.wharf.hulk(x,s.bank(x)-d,l,r,j%3==0)
