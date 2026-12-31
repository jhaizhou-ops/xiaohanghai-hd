"""32 • Timbered trading gallery and open steering deck.
The high stern and light rails follow the mixed construction described by
Nagasaki's 1634 Suetsugu votive painting. The two rowing rooms, openings,
gallery arrangement and colours are this game's interpretation.
"""
def sueHouse():
    black=0x30221d; oakDark=0x573421; teak=0x986140; honey=0xc18957
    deckWood=0xb2895c; ivory=0xecd39d; keyaki=0xa66a3c; brassDark=0xb38041
    jade=0x16504b; phthalo=0x113735; turquoise=0x327169; grey=0x213439
    red=0x9d3a23; redDark=0x6e291d; amber=0xc5682e; foil=0xe7b454
    signs=(-1,1)
    def wall(axis,s,d):
        def pt(u,y,r=0):
            return (u,y,s*(d+r)) if axis=='z' else (s*(d+r),y,u)
        def panel(a,b,l,h,c,r=0,m=13):
            q=[pt(a,l,r),pt(b,l,r),pt(b,h,r),pt(a,h,r)]
            quad(q if (axis=='z')==(s>0) else q[::-1],c,m)
        def frame(a,b,l,h,c,r=.035,t=.11,m=0):
            p=pt((a+b)*.5,(l+h)*.5,r-t*.5)
            box(p,(b-a,h-l,t) if axis=='z' else (t,h-l,b-a),c,m)
        def board(a,b,l,h,c,reveal=''):
            # Two structural faces with solid reveals around openings.
            for r in (0.,-.16):panel(a,b,l,h,c,r,1)
            for ch,u in [('a',a),('b',b)]:
                if ch in reveal:quad([pt(u,l),pt(u,h),pt(u,h,-.16),pt(u,l,-.16)],oakDark)
            for ch,y in [('l',l),('h',h)]:
                if ch in reveal:quad([pt(a,y),pt(b,y),pt(b,y,-.16),pt(a,y,-.16)],black)
        def rim(a,b,l,h):
            if far:return
            panel(a-.07,b+.07,l-.069,l,black,.023)
            panel(a-.07,b+.07,h,h+.086,oakDark,.028)
            panel(a-.07,a,l,h,oakDark,.025)
            panel(b,b+.07,l,h,oakDark,.025)
        return pt,panel,frame,board,rim
    start('Castle 01 • Cedar rowing gallery and painted wale')
    for s in signs:
        pt,panel,frame,board,rim=wall('z',s,3.8)
        for i in range(10):
            x=-9+2*i
            a=x-1 if i else -10.5; b=x+1 if i<9 else 10.5
            lift=.225*(x/18)**2
            foot=1.38+lift; l=1.87+lift; h=3.12+lift
            left=x-.48; right=x+.78
            board(a,b,foot,l,teak,'h')
            board(a,left,l,h,tint(honey,1-.07*(i%3)),'b')
            board(right,b,l,h,teak,'a')
            board(a,b,h,4.16,keyaki,'l')
            rim(left,right,l,h)
            panel(a,b,foot+.018,foot+.14,redDark,.01)
            if not far:
                for y in (2.17+lift,2.55+lift,2.90+lift):
                    panel(a,left,y-.018,y+.018,oakDark,.006)
                    panel(right,b,y-.018,y+.018,oakDark,.006)
                # Lifting shutters hinge up above the sweep.
                panel(left,right,h+.11,h+.43,oakDark,.038)
                panel(left+.032,right-.032,h+.14,h+.39,honey,.044)
                for u in (left+.17,right-.17):panel(u-.036,u+.036,h+.12,h+.42,black,.048)
            if i:
                if far:panel(a-.065,a+.065,foot,4.16,oakDark,.061)
                else:frame(a-.065,a+.065,foot,4.16,oakDark,.073,.10)
        for a,b in ((-14.60,-10.50),(10.5,14.5)):
            board(a,b,2.42,4.16,teak,'ab')
            panel(a,b,2.48,2.60,redDark,.03)
            if not far:
                for j in range(3):
                    u=a+.16+j*(b-a-.2)/3
                    panel(u,u+.96,2.81,3.57,black,.017)
                    panel(u+.066,u+.894,2.871,3.51,jade,.021)
                    for k in range(4):
                        y=2.88+.151*k
                        panel(u+.077,u+.883,y,y+.047,brassDark,.028)
            for u in (a+.09,b-.09):frame(u-.08,u+.08,2.42,4.16,oakDark,.077,.105)
        frame(-14.60,14.50,3.71,4.16,jade,.115,.13,13)
        for y,h,c in [(3.665,.096,black),(3.77,.058,foil),(4.045,.042,brassDark),(4.098,.074,redDark)]:
            panel(-14.60,14.50,y,y+h,c,.12)
        if not far:
            for j in range(22):
                x=-14.42+1.35*j
                # Repeating linked lozenges on a dark teal stringer.
                for d in (-1,1):
                    quad([pt(x+.21*d,3.945,.127),pt(x,4.033,.127),pt(x-.21*d,3.945,.127),pt(x,3.857,.127)],brassDark,13)
                    break
                panel(x-.054,x+.054,3.919,3.971,ivory,.131)
    start('Castle 02 • Light guns and reserved end ports')
    for s in signs:
        end=14.5 if s>0 else 14.60
        pt,panel,frame,board,rim=wall('x',s,end)
        ports=[(-2.41,-1.63,2.72,3.58),(-.45,.45,2.72,3.77),
               (1.63,2.41,2.72,3.58)] if s>0 else [(-1.45,-.55,2.72,3.77)]
        last=-3.64
        for a,b,l,h in ports:
            board(last,a,2.42,4.16,teak,'ab')
            board(a,b,2.42,l,teak,'h')
            board(a,b,h,4.16,honey,'l')
            rim(a,b,l,h)
            last=b
        board(last,3.64,2.42,4.16,teak,'ab')
        for z in (-3.55,-2.96,-1.055,1.055,2.96,3.55):
            if s<0 and abs(z)<2:continue
            frame(z-.073,z+.073,2.42,4.16,oakDark,.052,.113)
        frame(-3.80,3.80,3.872,4.16,jade,.086,.116,13)
        panel(-3.8,3.8,3.95,4.02,foil,.093)

    start('Castle 03 • Open trading deck and halyard bitts')
    box((-.90,4.27,0),(30.80,.22,7.60),deckWood,1)
    def rail(axis,s,d,a,b,l,n):
        pt,panel,frame,board,rim=wall(axis,s,d)
        for y,w,c in [(.087,.174,jade),(.427,.063,red),(.785,.088,black),(.848,.044,brassDark)]:
            if far and y in (.427,.848):continue
            frame(a,b,l+y-w/2,l+y+w/2,c,.047,.099,13 if c!=black else 0)
        for i in range(n+1):
            if (not i or i==n) and axis=='x':continue
            if far and i%2:continue
            u=a+(b-a)*i/n; major=i%2==0
            r=.062 if major else .042
            frame(u-r,u+r,l,l+.91,red,.057,.116,13)
            if major and not far:frame(u-.076,u+.076,l+.878,l+.949,foil,.074,.145,13)
    rail('x',1,14.43,-3.71,3.71,4.38,6)
    for s in signs:
        rail('z',s,3.71,-9.05,14.43,4.38,18)
        for x in ((-8.3,-1.1,3.3,13.2) if s>0 else (3.3,13.2)):
            z=s*3.27
            box((x,4.84,z),(.194,.92,.19),oakDark)
            box((x,5.285,z),(.265,.11,.264),brassDark,2)
            if not far:box((x,4.48,z),(.276,.18,.276),black)
    # Carved brackets beneath the cantilevered steering gallery,
    # kept wide of the stern gun and the sliding stock.
    for s in signs:
        for z in (2.25,3.35):
            rod((-14.67,3.07,z*s),(-16.19,4.15,z*s),.149,oakDark,0,4,.123)
            if not far:rod((-14.72,3.22,z*s),(-15.62,4.17,z*s),.088,amber,13,4)
    start('Castle 04 • Raised stern gallery')
    # Main gallery carcase with a recessed rear door and walk-out balconies.
    box((-12.725,5.405,0),(7.15,2.05,6.23),teak,1)
    box((-12.725,6.535,0),(7.15,.21,6.94),deckWood,1)
    for s in signs:
        rail('z',s,3.39,-16.21,-9.21,6.64,8)
        rail('x',1,-9.21,*sorted([1.035*s,3.39*s]),6.64,2)
    rail('x',-1,16.21,-3.39,3.39,6.64,6)
    # Two carved stair cheeks and open tread noses at the centreline.
    for i in range(7):
        x=-7.35-.276*i
        box((x,4.38+(i+1)*2.26/8-.108,0),(.32,.216,1.14),honey)
    for s in signs:
        rod((-7.19,4.38,s*.585),(-9.12,6.51,s*.585),.079,oakDark,0,4)
        rod((-7.19,5.12,s*.585),(-9.18,7.39,s*.585),.056,red,13,4)
        for x,y in ((-7.19,4.38),(-9.18,6.64)):rod((x,y,s*.585),(x,y+.765,s*.585),.06,black,0,4)
    for s in signs:
        x=-16.1;z=s*3.12
        rod((x,6.64,z),(x,7.89,z),.087,black,0,6)
        rod((x,7.79,z),(x,8.33,z),.205,0xffc875,13,8)
        rod((x,7.74,z),(x,7.83,z),.225,brassDark,13,7,cap=True)
        rod((x,8.30,z),(x,8.463,z),.25,jade,13,8,.061,cap=True)
        if not far:
            for i in range(4):
                u=x+.205*cos(pi*i/2);v=z+.205*sin(pi*i/2)
                rod((u,7.8,v),(u,8.31,v),.019,black,0,4)
    start('Castle 05 • Gilded fanlights, projecting arcade and hatchways')
    for axis,s,face,a,b,n in [
        ('z',1,3.115,-16.30,-9.15,7),('z',-1,3.115,-16.30,-9.15,7),
        ('x',-1,16.3,-3.115,3.115,7),('x',1,-9.15,-3.115,3.115,5)]:
        pt,panel,frame,board,rim=wall(axis,s,face)
        frame(a,b,4.42,4.78,phthalo,.107,.137,13)
        frame(a,b,6.13,6.43,jade,.154,.19,13)
        for y,c in [(4.46,brassDark),(4.71,foil),(6.15,foil),(6.31,red)]:
            if far and c!=foil:continue
            panel(a,b,y,y+.056,c,.16 if y>5 else .115)
        for i in range(n):
            u=a+(b-a)*(i+.5)/n
            w=(b-a)*.436/n
            if axis=='x' and s>0 and i==2:continue
            if axis=='x' and s<0 and i==3:
                panel(u-w,u+w,4.78,6.13,red,.048)
                for r,c in [(.375,foil),(.29,phthalo),(.166,brassDark)]:
                    for k in range(12):
                        def tip(j):return pt(u+r*cos(j*pi/6),5.455+r*sin(j*pi/6),.096-r*.09)
                        tri([tip(k),tip(k+1),pt(u,5.455,.096-r*.09)],c,13)
                continue
            panel(u-w,u+w,4.78,6.13,oakDark,.015)
            panel(u-w+.06,u+w-.06,4.851,5.772,grey,.029)
            for j in range(5):
                t0=pi*j/5;t1=pi*(j+1)/5
                def crown(t,k,r):return pt(u+k*cos(t),5.757+k*sin(t),r)
                tri([pt(u,5.757,.047),crown(t0,w-.064,.047),crown(t1,w-.064,.047)],grey,13)
                quad([crown(t0,w-.066,.061),crown(t1,w-.066,.061),
                      crown(t1,w-.009,.061),crown(t0,w-.009,.061)],foil,13)
            panel(u-w,u+w,5.665,5.748,amber,.072)
            panel(u-w,u+w,4.833,4.906,amber,.068)
            for r in ((-.46,0,.46) if not far else (0,)):
                panel(u+w*r-.025,u+w*r+.025,4.89,5.666,brassDark,.058)
            if not far:
                panel(u-w,u+w,5.23,5.29,honey,.07)
                frame(u-w-.066,u-w+.016,4.62,6.31,redDark,.111,.109,13)
                panel(u-w-.069,u-w+.022,5.968,6.088,foil,.124)
                panel(u-w-.069,u-w+.022,4.881,4.974,foil,.124)
        if axis=='x' and s>0:continue
        frame(a,b,4.658,4.751,black,.458,.505)
        frame(a,b,5.175,5.259,red,.468,.102,13)
        for i in range(n+1):
            u=a+(b-a)*i/n
            frame(u-.045,u+.045,4.737,5.31,redDark,.451,.09,13)
            if far:continue
            panel(u-.049,u+.049,5.211,5.31,foil,.46)
            rod(pt(u,4.429,.071),pt(u,4.681,.42),.076,black,0,4)
            if i<n:
                for dx in (.25,.5,.75):
                    x=u+(b-a)*dx/n
                    panel(x-.029,x+.029,4.751,5.19,honey,.419)
    # Decorative arch over the open stern walk. Centre left clear for the ensign.
    for s in signs:
        for k in range(4):
            x=-16.23+k*.92
            h=.57*(1.-k/4)**2
            a,b=x,x+.92
            r=.57*(1.-(k+1)/4)**2
            def edge(x,h,t,z):return (x,7.17+h+t,s*z)
            quad([edge(a,h,0,3.425),edge(b,r,0,3.425),
                  edge(b,r,.156,3.425),edge(a,h,.156,3.425)],jade,13)
            for y,c in ((.168,foil),(-.016,red)):
                rod(edge(a,h,y,3.417),edge(b,r,y,3.417),.043,c,13,4)
            if h>.036:rod(edge(a,h,.12,3.397),edge(a,0,-.035,3.397),.047,red,13,4)
    # Cargo-hatch gratings at real deck level, with high timber coamings.
    for x,w,d in [(0,2.70,2.34),(9.93,1.97,1.57)]:
        box((x,4.474,0),(w,.188,d),oakDark)
        box((x,4.571,0),(w-.19,.042,d-.18),black)
        if not far:
            for i in range(10):box((x+(i-4.5)*(w-.24)/10,4.61,0),(.068,.045,d-.23),honey)
            for i in range(6):box((x,4.603,(i-2.5)*(d-.21)/6),(w-.22,.041,.06),teak)
        for s in signs:
            box((x,4.58,s*(d/2-.05)),(w,.11,.1),keyaki)
            box((x+s*(w/2-.05),4.58,0),(.1,.11,d),keyaki)
    # Fixed provision casks remain when the five cargo holds are empty.
    for s in signs:
        for x in [8.81,9.52,10.23]:
            z=s*2.405
            rod((x,4.38,z),(x,5.11,z),.318,teak,0,9,.293,cap=True)
            for y in (4.51,4.968):
                rod((x,y,z),(x,y+.065,z),.332,black,0,9)
            if not far:rod((x,5.11,z),(x,5.124,z),.253,keyaki,0,9,cap=True)
    for i,x in enumerate((-2.75,2.83)):
        start('Cargo '+str(i+1))
        for s in signs:
            z=s*1.62
            # Sealed bundles, lashings, and low chocks leave a centre passage.
            for j in range(3):
                px=x+(j-1)*.73
                c=(ivory,honey,amber,keyaki)[(j+i+(s>0))%4]
                box((px,4.707,z),(.706,.624,1.345),c,0)
                if not far:
                    for d in (-.211,.211):
                        box((px+d,4.716,z),(.052,.644,1.36),oakDark)
            box((x,5.202,z),(1.89,.365,1.184),jade if i==(s>0) else redDark,13)
            for dx in (-.68,.68):
                path([(x+dx,4.412,z-.82),(x+dx,5.397,z-.577),
                      (x+dx,5.397,z+.577),(x+dx,4.412,z+.82)],.042,hemp,3,4)
            if not far:
                for d in (-1,1):
                    box((x,4.463,z+d*.738),(2.28,.135,.12),black)
                    rod((x-.68*d,5.4,z-.581),(x+.68*d,5.4,z+.581),.034,hemp,3,4)
