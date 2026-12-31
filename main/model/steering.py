"""Inclined sternpost and hung rudder. All stations are in actual hull Y.

The normal build contains the post, wooden blade and paired hinges.
The optional armour group supplies only the extra moving cheek plates.
"""
from math import cos, sin, hypot, tau

PIN = .62       # horizontal offset aft of the stern profile, as in turnRudder
LEAD = .742      # blade leading arris, aft of the hinge bearings


def build_rudder(form, emit, plated=False, far=False):
    heavy = form.key == 'galleon'
    rake = form.stern(1.) - form.stern(0.)
    span = hypot(1., rake)
    bottom = form.heel_y + .19
    head = form.head_y - .22
    height = head - bottom
    if height < 1.5:
        raise ValueError('rudder requires an unobstructed sternpost')
    top = .39 if heavy else .32
    full = 1.43 if heavy else 1.13
    thick = .193 if heavy else .154
    oak, tar, iron, bronze = 0x694329, 0x38251a, 0x383f43, 0xa67e48
    def q(a,b,c,d,col,mat=0,moving=True):
        emit(a,b,c,col,mat,moving)
        emit(a,c,d,col,mat,moving)

    def point(y,d,z):
        return form.stern(y)-d, y, z

    def prism(rings,col,mat,moving):
        # End caps share rim vertices with the longitudinal faces.
        for low,high in zip(rings,rings[1:]):
            for j in range(len(low)):
                q(low[j-1],low[j],high[j],high[j-1],col,mat,moving)
        for ring in (rings[0][::-1], rings[-1]):
            for i in range(2,len(ring)):
                emit(ring[0],ring[i-1],ring[i],col,mat,moving)

    # Height, chord and thickness. The heel is relieved at both corners,
    # and the trailing edge sweeps inwards above the working waterline.
    sections = [(0.,.68,.71),(.035,.89,.91),(.105,.982,.98),
                (.28,1.,1.),(.42,.98,1.),(.53,.89,.98),
                (.61,.74,.955),(.67,.55,.94),(.74,.34,.91),
                (.835,.12,.86),(.975,.05,.82),(1.,0.,.75)]
    if far:
        sections=[sections[i] for i in (0,1,3,5,7,9,11)]
    def skin(row,u,z):
        t,f,h=row
        return point(bottom+t*height, LEAD+u*(top+(full-top)*f), z*thick*h)

    # The edge of each plank has its own bevel. Metal panels sit outside
    # the timber, split into separate port and starboard cheeks.
    if plated:
        strips = [(0.10,.80,0x4a5358)] if far else [
            (.08,.32,0x414c52),(.34,.59,0x505c62),(.61,.85,0x465158)]
        for side in (-1,1):
            def plate(row,u,lip=0.):
                return skin(row,u,side*(1.155-.44*u-lip))
            for lo,hi,col in strips:
                for a,b in zip(sections,sections[1:]):
                    q(plate(a,lo),plate(a,hi),plate(b,hi),plate(b,lo),col,2)
                    if not far:
                        for u in (lo,hi):
                            q(plate(a,u),plate(b,u),plate(b,u,.105),plate(a,u,.105),iron,2)
                if not far:
                    for a in (sections[0],sections[-1]):
                        q(plate(a,lo),plate(a,hi),plate(a,hi,.105),plate(a,lo,.105),iron,2)
        return

    # The inner edge of the timber seats inside the transom. The outer
    # face stands proud of the armour so the pintles have a flat bearing.
    post=[(-.068,-.145),(.29,-.216),(.422,-.142),(.422,.142),
          (.29,.216),(-.068,.145)]
    prism([[point(y,d,z) for d,z in post] for y in (form.heel_y,form.head_y)],oak,1,False)
    plank=[(0.,.48,tar),(.08,1.,oak),(.33,.895,tar),(.352,.855,0x815432),
           (.60,.775,tar),(.622,.735,0x755035),(.88,.64,0x52321f),(1.,.25,tar)]
    if far:
        plank=[plank[k] for k in (0,1,4,7)]
    # The two ends are continuous single rings, as are the bevels.
    coords=[(u,z,c) for u,z,c in plank]+[(u,-z,c) for u,z,c in reversed(plank)]
    rings=[[skin(row,u,z) for u,z,_ in coords] for row in sections]
    for a,b in zip(rings,rings[1:]):
        for i,(_,_,c) in enumerate(coords):
            j=(i+1)%len(a)
            shade=c if i<len(plank) else coords[j][2]
            q(a[i],a[j],b[j],b[i],shade)
    for row,ring in [(sections[0],rings[0][::-1]),(sections[-1],rings[-1])]:
        for i in range(len(ring)):
            emit(skin(row,.5,0.),ring[i-1],ring[i],tar,0,True)

    # Collar coordinates are perpendicular to the tilted stock. That
    # keeps their end faces parallel as the pintles rotate in the sockets.
    def bearing(y,t,r,z):
        return (form.stern(y)-PIN+(rake*t-r)/span, y+(t+r*rake)/span,z)
    n=5 if far else 9
    for t in ((.13,.46,.78) if far else (.10,.295,.48,.655,.87)):
        y=bottom+t*height
        for moving in (False,True):
            lo,hi=(-.143,-.006) if not moving else (.006,.143)
            radius=.129 if not moving else .118
            prism([[bearing(y,h,radius*cos(tau*i/n),radius*sin(tau*i/n))
                    for i in range(n)] for h in (lo,hi)],
                  iron if not moving else bronze,2,moving)
            inner,outer=(.071,.235) if moving else (-.39,-.073)
            prism([[bearing(y,h,r,z) for r,z in [(inner,-.075),(outer,-.075),
                     (outer,.075),(inner,.075)]] for h in (lo+.013,hi-.013)],iron,2,moving)
        # Axial pin fills the narrow axial gap between two barrels.
        if not far:
            prism([[bearing(y,h,.056*cos(tau*i/n),.056*sin(tau*i/n)) for i in range(n)]
                   for h in (-.006,.006)],bronze,2,False)
        # Forged straps run on both cheeks. They are attached to the
        # stock, outside the extra armour allowance in the plated rig.
        for side in (-1,1):
            band=[]
            for h in (.02,.13):
                v=t+h/height
                a,b=next((a,b) for a,b in zip(sections,sections[1:]) if a[0]<=v<=b[0])
                mix=(v-a[0])/(b[0]-a[0])
                row=tuple(x+(y-x)*mix for x,y in zip(a,b))
                band.append([skin(row,u,z*side)
                             for u,z in [(0.,.57),(.071,1.19),(.71,.91),(.90,.795)]])
            for i in range(3):
                q(band[0][i],band[0][i+1],band[1][i+1],band[1][i],iron,2)
