"""33 • A conjectural late Sengoku armoured fighting gallery.

The iron fastenings, shutters and laps belong to the shield walls. Both
waterline armour options are separate, and live in the vessel's fittings.
"""
def tekkoCastle():
    ink=0x201e20; sumi=0x343435; indigo=0x313c46; slate=0x4d565c
    shadow=0x14161a; timber=0x50352b; cedar=0x975337; keyaki=0x9a744d
    beni=0x8c2c20; vermilion=0xa63a23; ivory=0xd8c59c; leaf=0xe2ae4f; bronze=0xaa7643
    plates=(0x3b4650,0x38434b,0x47515a,0x424a50,0x424e58)
    edge=0x1d272c; rivet=0xb29266
    signs=(-1,1)
    def wall(axis,s,d):
        # Coordinates on the outer face, in the thickness direction and along the wall.
        def pt(u,y,r=0):
            return (u,y,s*(d+r)) if axis=='z' else (s*(d+r),y,u)
        def panel(a,b,l,h,c,r=0,m=13):
            q=[pt(a,l,r),pt(b,l,r),pt(b,h,r),pt(a,h,r)]
            quad(q if (axis=='z')==(s>0) else q[::-1],c,m)
        def solid(a,b,l,h,c,r=0,t=.16,m=0,exposed=None):
            if exposed is not None:
                # Omit interfaces buried between full sheets. Keep both
                # outer faces and all visible aperture reveals at either LOD.
                panel(a,b,l,h,c,r,m)
                panel(a,b,l,h,c,r-t,m)
                for char,u in [('a',a),('b',b)]:
                    if char in exposed:
                        quad([pt(u,l,r),pt(u,h,r),pt(u,h,r-t),pt(u,l,r-t)],ink,m)
                for char,y in [('l',l),('h',h)]:
                    if char in exposed:
                        quad([pt(a,y,r),pt(b,y,r),pt(b,y,r-t),pt(a,y,r-t)],timber,m)
                return
            if far and r>0:
                panel(a,b,l,h,c,r,m)
                return
            p=pt((a+b)/2,(l+h)/2,r-t/2)
            box(p,(b-a,h-l,t) if axis=='z' else (t,h-l,b-a),c,m)
        def rim(a,b,l,h):
            if far:return
            for y in (l-.035,h+.035):
                panel(a-.055,b+.055,y-.035,y+.035,ink,.008)
            for u in (a-.036,b+.036):
                panel(u-.036,u+.036,l,h,ink,.009)
            if not far:
                panel(a-.046,b+.046,l-.072,l,cedar,.038)
                panel(a-.06,b+.06,h,h+.067,timber,.043)
        return pt,panel,solid,rim


    def riveted(panel,a,b,y,r=.083):
        if far:return
        for x in (a+.086,b-.086):
            panel(x-.035,x+.035,y-.036,y+.036,rivet,r,13)
    def laps(panel,a,b,l,h,n,offset=False):
        # Stagger short iron-faced planks across the shield piers.
        if far:return
        gap=.016; w=(b-a)/n
        for i in range(n+int(offset)):
            u=a+(i-.5*offset)*w; v=u+w
            u=max(u,a)+gap; v=min(v,b)-gap
            if u>=v:continue
            panel(u,v,l+.016,h-.016,plates[(i+int(l*6))%5],.016,2)
            if v-u>.42:riveted(panel,u,v,l+.108,.022)
    start('Castle 01 • Shield walls')
    for s in signs:
        pt,panel,solid,rim=wall('z',s,3.90)
        for i in range(12):
            x=(i-5.5)*1.70; lift=.225*(x/18)**2
            l=1.85+lift; h=3.04+lift; foot=1.32+lift
            a=x-.85 if i else -10.5
            b=x+.85 if i<11 else 10.5
            left=x-.404; right=x+.684
            solid(a,b,foot,l,indigo,exposed='h')
            solid(a,left,l,h,sumi,exposed='b')
            solid(right,b,l,h,sumi,exposed='a')
            solid(a,b,h,3.42,indigo,exposed='lh')
            solid(a,x-.125,3.42,3.84,slate,exposed='b')
            solid(x+.205,b,3.42,3.84,slate,exposed='a')
            solid(a,b,3.84,4.20,sumi,exposed='l')
            rim(left,right,l,h)
            if not far:
                rim(x-.125,x+.205,3.42,3.84)
                panel(a+.01,b-.01,foot+.08,l-.09,plates[i%5],.012,2)
                riveted(panel,a,b,foot+.17,.018)
                panel(a+.02,left-.025,l+.033,h-.046,plates[(i+2)%5],.014,2)
                panel(a+.015,b-.015,h+.091,3.397,plates[(i+3)%5],.015,2)
                panel(a+.02,x-.20,3.44,3.82,plates[i%5],.014,2)
                panel(x+.28,b-.02,3.44,3.82,plates[(i+1)%5],.014,2)
                panel(a,b,foot+.008,foot+.055,cedar,.027)
            # Horizontal cap and square-headed hinge dogs.
            panel(a,b,h+.092,h+.153,bronze,.024)
            if i:
                solid(a-.061,a+.061,foot,4.20,edge,.062,.084,2)
                if not far:
                    for y in (1.62,2.23,2.77,3.64):
                        panel(a-.039,a+.039,y-.04,y+.04,rivet,.068)
        for a,b in ((-14.60,-10.5),(10.5,14.50)):
            solid(a,b,2.36,4.20,indigo,exposed='ab')
            for i in range(4):
                laps(panel,a,b,2.38+.43*i,2.81+.43*i,4,i%2==1)
            solid(a,b,2.36,2.51,ink,.068,.11)
            panel(a,b,2.415,2.455,bronze,.072)
            for x in (a+1,b-1):
                # Hinged cheek shutters over the ends of the fighting gallery.
                panel(x-.39,x+.39,2.72,3.71,edge,.04)
                panel(x-.33,x+.33,2.80,3.63,timber,.05)
                for y in (2.90,3.45):
                    panel(x-.33,x+.33,y,y+.078,bronze,.064)
                    riveted(panel,x-.33,x+.33,y+.039,.073)
            for x in (a+.078,(a+b)/2,b-.078):
                solid(x-.07,x+.07,2.36,4.19,edge,.083,.10,2)
        solid(-14.60,14.50,3.965,4.19,timber,.092,.104)
        panel(-14.60,14.50,4.055,4.12,bronze,.101)

    start('Castle 02 • Gun ports')
    for s in signs:
        end=14.50 if s>0 else 14.60
        pt,panel,solid,rim=wall('x',s,end)
        ports=[(-2.48,-1.72,2.64,3.54),(-.42,.42,2.68,3.59),
               (1.72,2.48,2.64,3.54)] if s>0 else [(-1.42,-.58,2.68,3.59)]
        last=-3.74
        for a,b,l,h in ports:
            solid(last,a,2.36,4.2,indigo)
            solid(a,b,2.36,l,sumi,exposed='h')
            solid(a,b,h,4.20,sumi,exposed='l')
            rim(a,b,l,h)
            laps(panel,last+.09,a-.09,2.58,3.89,max(1,int(a-last)))
            last=b
        solid(last,3.74,2.36,4.20,indigo)
        laps(panel,last+.09,3.63,2.58,3.89,max(1,int(3.74-last)))
        for z in (-3.54,-2.96,-1.055,1.055,2.96,3.54):
            if s<0 and abs(z)<2:continue
            solid(z-.083,z+.083,2.36,4.20,ink,.073,.095)
            if not far:
                for y in (2.76,3.47):panel(z-.061,z+.061,y,y+.083,rivet,.083)
        for y in (2.37,3.966):
            solid(-3.90,3.90,y,y+.16,timber,.078,.124)
            panel(-3.90,3.90,y+.05,y+.11,bronze,.081)

    start('Castle 03 • Upper deck')
    box((-.05,4.31,0),(29.10,.22,7.80),keyaki,1)
    def gallery(cx,dx,dz,y,h,n,end_n):
        # Open the after rail at the flagstaff.
        upper=y>6; w=.063 if upper else .101
        for s in signs:
            for axis,d,span,posts in [('z',dz,dx,n),('x',dx,dz,end_n)]:
                def piece(u,v,H,length,width,height,col):
                    if axis=='z':
                        box((cx+u,y+H,s*v),(length,height,width),col,13)
                    else:
                        box((cx+s*v,y+H,u),(width,height,length),col,13)
                gap=.18 if not upper and axis=='x' and s<0 else 0
                ranges=((-span,-gap),(gap,span)) if gap else ((-span,span),)
                for a,b in ranges:
                    for H,k,col in ((.08,1.8,ink),(.50*h,.68,beni),(h,1.1,vermilion)):
                        if far and k<1:continue
                        piece((a+b)/2,d,H,b-a,1.21*w,k*w,col)
                for i in range(posts+1):
                    if axis=='x' and i in (0,posts):continue
                    u=span*(2*i/posts-1)
                    if abs(u)<gap:continue
                    major=not i%2
                    if far and not major:continue
                    size=w*(1.4 if major else .87)
                    piece(u,d,h*.55,size,size,1.1*h,beni)
                    if major and not far:
                        piece(u,d,h*1.10,size*1.12,size*1.12,w*.82,leaf)

    def highwall(axis,s,d,u0,u1,n,y):
        # Alternating covered and open firing positions. Recess the
        # continuous handrail so the silhouette survives the fleet LOD.
        pt,panel,solid,rim=wall(axis,s,d)
        solid(u0,u1,y,y+.395,sumi,exposed='abh')
        solid(u0,u1,y+.38,y+.452,timber,.048,.214)
        solid(u0,u1,y+.802,y+.884,beni,-.052,.117,13)
        for i in range(n):
            w=(u1-u0)/n; u=u0+(i+.5)*w
            a=u-.333*w; b=u+.333*w
            solid(a,b,y+.443,y+.907,indigo,exposed='abh')
            panel(a,b,y+.446,y+.902,plates[(i+1)%5],.013,2)
            solid(a-.036,b+.036,y+.888,y+.964,ink,.046,.238)
            if not far:
                riveted(panel,a,b,y+.64,.032)
                panel(a-.035,b+.035,y+.906,y+.939,bronze,.053)
                panel(u-.043,u+.043,y+.03,y+.405,iron,.026,2)
                panel(u-.036,u+.036,y+.126,y+.210,bronze,.035)

    for s in signs:
        highwall('z',s,3.89,-14.59,14.48,18,4.42)
        for a,b in ((-3.73,-.21),(.21,3.73)):
            highwall('x',s,14.48 if s>0 else 14.58,a,b,2,4.42)
        for x in (-3.4,9.3):
            z=s*3.36
            box((x,4.88,z),(.205,.92,.20),timber)
            box((x,5.311,z),(.29,.10,.28),bronze,2)
            box((x,4.52,z),(.35,.20,.31),ink)
        x=-14.37; z=2.92*s
        rod((x,5.23,z),(x,5.846,z),.071,ink,0,5)
        rod((x,5.846,z),(x,6.334,z),.18,0xffc875,13,8)
        rod((x,5.774,z),(x,5.87,z),.21,bronze,13,8,cap=True)
        rod((x,6.302,z),(x,6.48,z),.263,indigo,13,8,.059,cap=True)
        if not far:
            for i in range(4):
                u=x+.182*cos(pi*i/2); v=z+.182*sin(pi*i/2)
                rod((u,5.856,v),(u,6.317,v),.019,ink,0,4)

    start('Castle 04 • Armoured bridge, gunnery lookout and upper lodges')
    def lodge(cx,y,h,dx,dz,n,k,style):
        body=(indigo,ivory,sumi,ivory)[style]
        box((cx,y+h/2,0),(dx*2,h,dz*2),body,13)
        for side in signs:
            for axis,d,span,bays in [('z',dz,dx,n),('x',dx,dz,k)]:
                u=cx if axis=='z' else 0
                pt,panel,solid,rim=wall(axis,side,d+(cx*side if axis=='x' else 0))
                solid(u-span,u+span,y,y+.42,ink,.051,.092)
                solid(u-span,u+span,y+.412,y+.514,beni,.069,.088,13)
                solid(u-span,u+span,y+h-.153,y+h,timber,.057,.116)
                step=2*span/bays
                for i in range(bays+1):
                    p=u-span+i*step
                    panel(p-.054,p+.054,y,y+h,sumi if style else timber,.073)
                    if i==bays:continue
                    door=(axis=='x' and i==bays//2 and not style)
                    a=p+.17; b=p+step-.17
                    l=y+.11 if door else y+.66
                    r=y+h-.276
                    if not style and not door:
                        l+=.176; r-=.152
                    screen=style and (axis=='x' or i in (1,2))
                    panel(a,b,l,r,0x263236 if screen else shadow,.082)
                    if not far:
                        if style or door:
                            for j in range(1,5):
                                xp=a+(b-a)*j/5
                                panel(xp-.023,xp+.023,l,r,cedar,.093)
                        else:
                            panel(a-.14,b+.14,y+.044,y+.36,plates[i%5],.061,2)
                            riveted(panel,a-.14,b+.14,y+.22,.07)
                        panel(a,b,r-.10,r-.056,bronze,.097)
                        panel(a-.06,b+.06,r,r+.065,timber,.119)
                        if door:panel(a,b,y+.13,y+.7,timber,.098)
                        if not i%2:rod(pt(p,y+h-.38,.05),pt(p,y+h-.11,.38),.078,timber,0,4)
    def eave_core(x,y,top,half,breadth):
        # Conceal the space between swept eaves and floor beams, including
        # the dark portions seen from the opposite bulwark at a low angle.
        box((x,(y+top)/2,0),(2*half,top-y,2*breadth),timber)
    # A low armoured redoubt supports the two forward lookouts.
    lodge(12.44,4.42,1.68,1.48,2.44,3,5,0)
    eave_core(12.44,6.04,6.31,1.47,2.42)
    box((12.44,6.378,0),(3.74,.224,6.18),keyaki,1)
    for s in signs:
        for axis,d,hspan,inner in [('z',3.11,1.87,1.48),('x',1.87,3.11,2.44)]:
            def apron(t,r):
                w=(hspan if not r else inner)*t
                p=(d if not r else (2.44 if axis=='z' else 1.48))*s
                h=(5.88+.24*t**4 if not r else 6.34)
                return (12.44+w,h,p) if axis=='z' else (12.44+p,h,w)
            for i in range(6):
                a,b=i/3-1,(i+1)/3-1
                A,B=apron(a,0),apron(b,0)
                quad([A,B,apron(b,1),apron(a,1)],indigo if i%2 else slate,13)
                quad([A,B,add(B,(0,-.109,0)),add(A,(0,-.109,0))],ink,13)
                if not far:rod(A,B,.037,bronze,13,4)
        for z in (-2.44,2.44):
            rod((12.44+s*1.48,5.99,z),(12.44+s*1.87,6.12,3.11*(1 if z>0 else -1)),.067,bronze,13,5)
    gallery(12.44,1.784,2.98,6.49,.65,6,8)
    # Three offset tiers, with a protected gallery between the two principal roofs.
    cx=-9.65
    lodge(cx,4.42,1.83,3.55,2.67,6,5,0)
    eave_core(cx,6.20,6.74,3.23,2.49)
    box((cx,6.77,0),(6.64,.182,5.22),ink)
    lodge(cx,6.861,1.69,2.74,2.09,5,3,1)
    gallery(cx,3.22,2.52,6.861,.55,8,6)
    eave_core(cx,8.53,9.06,2.14,1.73)
    box((cx,9.106,0),(4.40,.156,3.64),ink)
    lodge(cx,9.184,1.219,1.99,1.42,4,3,3)

    start('Castle 05 • Three hip roofs and broken gables')
    def roof(dx,dz,ix,iz,y,top,rise):
        # Corner sweep fades toward the ridge. Each tile batten follows the very
        # same surface as the fascia and is omitted in the fleet LOD.
        for s in signs:
            for longitudinal in (True,False):
                def surf(u,t):
                    a=dx+(ix-dx)*t; b=dz+(iz-dz)*t
                    H=y+(top-y)*(.38*t+.62*t*t)+rise*(1-t)**2*abs(u)**4
                    return (cx+a*u,H,s*b) if longitudinal else (cx+s*a,H,u*b)
                n=(4 if far else 10) if longitudinal else (4 if far else 8)
                m=2
                for i in range(n):
                    a,b=2*i/n-1,2*(i+1)/n-1
                    A,B=surf(a,0),surf(b,0)
                    # Fascia, gold edge and a dark underside descending to the wall.
                    for l,h,c in ((-.17,-.048,ink),(-.048,0,bronze)):
                        quad((add(A,(0,l,0)),add(B,(0,l,0)),add(B,(0,h,0)),add(A,(0,h,0))),c,13)
                    def soffit(v):
                        x,H,z=surf(v,0)
                        return cx+(x-cx)*.63,y-.17,.58*z
                    quad((add(A,(0,-.17,0)),add(B,(0,-.17,0)),soffit(b),soffit(a)),timber)
                    for j in range(m):
                        l,h=j/m,(j+1)/m
                        q=(surf(a,l),surf(b,l),surf(b,h),surf(a,h))
                        c=indigo if not i%2 else tint(indigo,1.07)
                        quad(q,c,13)
                        if not far:
                            # Narrow raised arrises instead of cylinders with buried faces.
                            for k in (.5,):
                                if not k and not i:continue
                                p,r=[lerp(surf(a,t),surf(b,t),k) for t in (l,h)]
                                u=(.033,0,0) if longitudinal else (0,0,.033)
                                v=(0,.039,0)
                                quad((sub(p,u),sub(r,u),add(r,v),add(p,v)),slate,13)
                                quad((add(p,v),add(r,v),add(r,u),add(p,u)),tint(slate,.81),13)
                if longitudinal:
                    for corner in signs:
                        path([surf(corner,j/m) for j in range(m+1)],.056,bronze,13,4)

    roof(4.25,3.36,3.22,2.48,6.15,6.808,.263)
    roof(3.68,2.89,2.14,1.73,8.43,9.084,.247)
    roof(2.73,2.06,2.07,1.19,10.31,10.78,.221)
    eave_core(cx,10.39,10.775,1.98,1.18)
    # Paired low triangular gables project through the middle eaves.
    for sign in signs:
        for k in signs:
            a=(cx,9.469,sign*2.82)
            b=(cx+k*1.535,8.49,sign*2.82)
            c=(cx+k*1.535,8.49,sign*2.14)
            d=(cx,9.469,sign*1.16)
            quad((a,b,c,d),sumi,13)
            tri((a,b,(cx,8.49,sign*2.82)),ivory,13)
            rod(a,b,.078,bronze,13,5)
            if not far:
                for j in range(5):
                    x=cx+k*(.143+.241*j)
                    box((x,8.5+.36-.07*j,sign*2.83),(.075,.72-.14*j,.044),ink)
        rod((cx,9.47,sign*2.928),(cx,9.47,sign*1.15),.067,bronze,13,5)
        box((cx,8.51,sign*2.827),(3.08,.099,.139),beni)
    # Irimoya upper roof with recessed triangular gables at the ends.
    for s in signs:
        for i in range(2 if far else 4):
            def crown(t,u):
                return cx+u*(2.07+.16*t),10.78+.666*(.62*t+.38*t*t)+.076*t*u**4,s*1.19*(1-t)
            n=2 if far else 4
            a,b=i/n,(i+1)/n
            for j in range(n):
                u=2*j/n-1; v=2*(j+1)/n-1
                quad((crown(a,u),crown(a,v),crown(b,v),crown(b,u)),indigo,13)
            for end in signs:
                rod(crown(a,end),crown(b,end),.063,leaf,13,5)
                def gable(t):
                    x,h,z=crown(t,end)
                    return cx+end*2.07,h,z
                tri((gable(a),gable(b),(cx+end*2.07,10.78,0)),ivory,13)
                if i:quad((gable(a),gable(b),crown(b,end),crown(a,end)),timber)
                else:tri((gable(a),gable(b),crown(b,end)),timber)
        x=cx+s*2.07
        box((x,10.84,0),(.117,.128,2.46),beni,13)
        box((x,11.09,0),(.127,.585,.108),sumi)
        # Compact gilt end ornaments with paired upturned tails.
        p=(cx+s*2.17,11.51,0); q=(cx+s*2.32,11.695,0)
        rod(p,q,.123,leaf,13,6,.052,cap=True)
        rod(q,(cx+s*2.44,11.726,0),.058,leaf,13,5,.027,cap=True)
    path([(cx+i*1.115,11.477+.076*(i/2)**4,0) for i in range(-2,3)],.097,leaf,13,6)
