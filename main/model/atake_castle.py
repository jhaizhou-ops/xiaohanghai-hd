"""Atake-bune. Shared dimensions with the concealed ro gallery and fore guns.
The vermilion galleries and two-tier yagura are an interpretation, not a scale replica.
"""
def atakeCastle():
    ink=0x202125; sumi=0x303337; indigo=0x38414a; slate=0x48545e
    shadow=0x171719; timber=0x50352b; cedar=0x946046; keyaki=0xb08359
    beni=0xa03624; vermilion=0xca4829; ivory=0xe4d9bb; leaf=0xe7b658; bronze=0xb27e3c
    signs=(-1,1)
    def wall(axis,s,d):
        # Coordinates on the outer face, in the thickness direction and along the wall.
        def pt(u,y,r=0):
            return (u,y,s*(d+r)) if axis=='z' else (s*(d+r),y,u)
        def panel(a,b,l,h,c,r=0,m=13):
            q=[pt(a,l,r),pt(b,l,r),pt(b,h,r),pt(a,h,r)]
            quad(q if (axis=='z')==(s>0) else q[::-1],c,m)
        def solid(a,b,l,h,c,r=0,t=.16,m=0):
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
                solid(a-.046,b+.046,l-.072,l,cedar,.038,.05)
                solid(a-.06,b+.06,h,h+.067,timber,.043,.056)
        return pt,panel,solid,rim

    start('Castle 01 • Shield walls')
    for s in signs:
        pt,panel,solid,rim=wall('z',s,3.59)
        # Each ro pivots aft of the centre of its opening. Sills follow the hull sheer.
        for i in range(10):
            x=2*i-9; lift=.225*(x/18)**2; l=1.94+lift; h=3.04+lift
            a=x-1 if i else -10.5
            b=x+1 if i<9 else 10.5
            left=x-.48; right=x+.78
            solid(a,b,1.30+lift,l,indigo)
            solid(a,left,l,h,sumi)
            solid(right,b,l,h,sumi)
            solid(a,b,h,3.36,indigo)
            solid(a,x-.025,3.36,3.78,slate)
            solid(x+.325,b,3.36,3.78,slate)
            solid(a,b,3.78,4.06,sumi)
            rim(left,right,l,h)
            if not far:
                rim(x-.025,x+.325,3.36,3.78)
                panel(a,b,1.44+lift,1.49+lift,bronze,.009)
                panel(a,b,1.53+lift,1.57+lift,ink,.008)
        for edge in signs:
            a,b=((-14.60,-10.5) if edge<0 else (10.5,14.50))
            solid(a,b,2.30,4.06,indigo)
            solid(a,b,2.30,2.47,ink,.065,.11)
            panel(a,b,2.39,2.43,bronze,.068)
            for x in (a+1,b-1):
                # Closed shutters beyond the ten working oar bays.
                panel(x-.33,x+.33,2.82,3.60,ink,.007)
                panel(x-.27,x+.27,2.91,3.54,timber,.011)
                if not far:
                    for y in (3.04,3.41):panel(x-.27,x+.27,y,y+.068,bronze,.016)
        for i in range(-7,8):
            x=i*2; foot=1.30+.225*(x/18)**2 if abs(i)<=5 else 2.30
            solid(x-.085,x+.085,foot,4.062,ink,.069,.115)
            if not far:
                panel(x-.05,x+.05,3.84,4.02,bronze,.072)
                panel(x-.045,x+.045,foot+.22,foot+.32,bronze,.072)
        solid(-14.60,14.50,3.88,4.08,timber,.081,.106)
        panel(-14.60,14.50,3.93,3.982,bronze,.085)

    start('Castle 02 • Gun ports')
    for s in signs:
        end=14.50 if s>0 else 14.60
        pt,panel,solid,rim=wall('x',s,end)
        # z extents and clear heights are shared with the optional chase guns.
        ports=[(-2.345,-1.655,2.59,3.43),(-.415,.415,2.61,3.51),
               (1.655,2.345,2.59,3.43)] if s>0 else [(-1.34,-.50,2.61,3.51)]
        last=-3.43
        for a,b,l,h in ports:
            solid(last,a,2.30,4.06,indigo)
            solid(a,b,2.30,l,sumi)
            solid(a,b,h,4.06,sumi)
            rim(a,b,l,h)
            last=b
        solid(last,3.43,2.30,4.06,indigo)
        for z in (-3.45,-1.49,1.49,3.45):
            solid(z-.083,z+.083,2.30,4.06,ink,.073,.095)
        for y in (2.34,3.88):
            solid(-3.59,3.59,y,y+.16,timber,.078,.124)
            panel(-3.59,3.59,y+.05,y+.11,bronze,.081)

    start('Castle 03 • Upper deck')
    box((-.05,4.17,0),(29.10,.22,7.18),keyaki,1)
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
    gallery(-.05,14.405,3.455,4.28,.88,28,8)
    for s in signs:
        for x in (-3.4,9.3):
            z=s*3.05
            box((x,4.76,z),(.205,.96,.20),timber)
            box((x,5.18,z),(.29,.10,.28),bronze,2)
            box((x,4.38,z),(.35,.20,.31),ink)
        # Paired stern lanterns. Keep their centres fixed for night lighting.
        x=-14.38; z=2.60*s
        rod((x,5.10,z),(x,5.49,z),.066,ink,0,5)
        rod((x,5.48,z),(x,6.0,z),.193,0xffc875,13,8)
        rod((x,5.43,z),(x,5.51,z),.215,bronze,13,8,cap=True)
        rod((x,5.977,z),(x,6.14,z),.263,indigo,13,8,.059,cap=True)
        if not far:
            for i in range(4):
                u=x+.194*cos(pi*i/2); v=z+.194*sin(pi*i/2)
                rod((u,5.49,v),(u,6.0,v),.019,ink,0,4)

    start('Castle 04 • Watchtower')
    cx=-9.75
    def room(y,h,dx,dz,n,k):
        box((cx,y+h/2,0),(dx*2,h,dz*2),ivory,13)
        for side in signs:
            for axis,d,span,bays in [('z',dz,dx,n),('x',dx,dz,k)]:
                u=cx if axis=='z' else 0
                pt,panel,solid,rim=wall(axis,side,d+(cx*side if axis=='x' else 0))
                solid(u-span,u+span,y,y+.50,ink,.051,.092)
                solid(u-span,u+span,y+.48,y+.59,beni,.069,.088,13)
                solid(u-span,u+span,y+h-.19,y+h,timber,.057,.116)
                step=2*span/bays
                for i in range(bays+1):
                    p=u-span+i*step
                    solid(p-.054,p+.054,y,y+h,sumi,.073,.125)
                    if i==bays:continue
                    door=(axis=='x' and i==bays//2 and y<5)
                    a=p+.18; b=p+step-.18
                    l=y+.11 if door else y+.78
                    r=y+h-.35
                    # Paper screens use the same warm window channel as stern cabins.
                    screen=not door and (axis=='x' or i in (1,2))
                    panel(a,b,l,r,0x263236 if screen else shadow,.082)
                    if not far:
                        for j in range(1,6):
                            xp=a+(b-a)*j/6
                            panel(xp-.023,xp+.023,l,r,cedar,.093)
                        panel(a,b,r-.165,r-.12,bronze,.097)
                        solid(a-.06,b+.06,r,r+.065,timber,.119,.13)
                        if door:panel(a,b,y+.13,y+.7,timber,.098)
                        # Brackets carry the overhanging eave.
                        rod(pt(p,y+h-.45,.05),pt(p,y+h-.16,.41),.086,timber,0,4)
    room(4.28,2.24,3.61,2.42,6,3)
    box((cx,7.095,0),(5.65,.15,4.41),timber)
    room(7.17,1.91,2.23,1.54,4,3)
    gallery(cx,2.674,2.065,7.17,.61,8,6)

    start('Castle 05 • Roofs')
    def roof(dx,dz,ix,iz,y,top,rise):
        # Corner sweep fades toward the ridge. Each tile batten follows the very
        # same surface as the fascia and is omitted in the fleet LOD.
        for s in signs:
            for longitudinal in (True,False):
                def surf(u,t):
                    a=dx+(ix-dx)*t; b=dz+(iz-dz)*t
                    H=y+(top-y)*(.38*t+.62*t*t)+rise*(1-t)**2*abs(u)**4
                    return (cx+a*u,H,s*b) if longitudinal else (cx+s*a,H,u*b)
                n=(4 if far else 12) if longitudinal else (4 if far else 8)
                m=2 if far else 3
                for i in range(n):
                    a,b=2*i/n-1,2*(i+1)/n-1
                    A,B=surf(a,0),surf(b,0)
                    # Fascia, gold edge and a dark underside descending to the wall.
                    for l,h,c in ((-.17,-.048,ink),(-.048,0,leaf)):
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
                            for k in (0,.5):
                                if not k and not i:continue
                                p,r=[lerp(surf(a,t),surf(b,t),k) for t in (l,h)]
                                u=(.033,0,0) if longitudinal else (0,0,.033)
                                v=(0,.039,0)
                                quad((sub(p,u),sub(r,u),add(r,v),add(p,v)),slate,13)
                                quad((add(p,v),add(r,v),add(r,u),add(p,u)),tint(slate,.81),13)
                if longitudinal:
                    for corner in signs:
                        path([surf(corner,j/m) for j in range(m+1)],.056,bronze,13,4)
    roof(4.31,3.08,2.77,2.15,6.45,7.09,.235)
    roof(3.01,2.38,2.28,1.28,8.98,9.46,.22)
    # Irimoya upper roof with recessed triangular gables at the ends.
    for s in signs:
        for i in range(2 if far else 4):
            def crown(t,u):
                return cx+u*(2.28+.16*t),9.46+.666*(.62*t+.38*t*t)+.076*t*u**4,s*1.28*(1-t)
            n=2 if far else 4
            a,b=i/n,(i+1)/n
            for j in range(n):
                u=2*j/n-1; v=2*(j+1)/n-1
                quad((crown(a,u),crown(a,v),crown(b,v),crown(b,u)),indigo,13)
            for end in signs:
                rod(crown(a,end),crown(b,end),.063,leaf,13,5)
                def gable(t):
                    x,h,z=crown(t,end)
                    return cx+end*2.28,h,z
                tri((gable(a),gable(b),(cx+end*2.28,9.46,0)),ivory,13)
                if i:quad((gable(a),gable(b),crown(b,end),crown(a,end)),timber)
                else:tri((gable(a),gable(b),crown(b,end)),timber)
        x=cx+s*2.28
        box((x,9.52,0),(.117,.128,2.64),beni,13)
        box((x,9.77,0),(.127,.585,.108),sumi)
        # Compact gilt end ornaments with paired upturned tails.
        p=(cx+s*2.39,10.19,0); q=(cx+s*2.54,10.375,0)
        rod(p,q,.123,leaf,13,6,.052,cap=True)
        rod(q,(cx+s*2.68,10.406,0),.058,leaf,13,5,.027,cap=True)
    path([(cx+i*1.22,10.157+.076*(i/2)**4,0) for i in range(-2,3)],.097,leaf,13,6)
