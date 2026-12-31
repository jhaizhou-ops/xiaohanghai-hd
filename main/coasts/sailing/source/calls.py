"""Offline pilot clearance, occupied quays and synchronized ship/tender timetables.
A track is uniformly sampled in time. Its tangent stores (1 + world speed)
so a stopped ship keeps a well-defined heading even when the port streams out."""
from math import sin,cos,pi,hypot
import numpy as np
from scipy.ndimage import distance_transform_edt
from scipy.spatial import cKDTree
from PIL import Image,ImageDraw

COUNT=512
def basis(a):
    return np.array([[cos(a),sin(a)],[sin(a),-cos(a)]])
def leg(u,length,r,hand=1,angle=0.):
    # Join the turning circle at the wharf to the one at the waiting point
    # by their two external tangents. Each direction has its own arc length.
    near=r*(pi/2-hand*angle)
    straight=length-2*r
    d=u*(near+straight+r*pi/2)
    a=np.minimum(d,near)/r
    b=np.maximum(d-near-straight,0.)/r
    x=hand*r*np.sin(a)
    z=r*(1.-np.cos(a))
    run=np.clip(d-near,0.,straight)+r*np.sin(b)
    side=hand*r*(np.cos(b)-1.)
    x+=run*sin(angle)+side*cos(angle)
    z+=run*cos(angle)-side*sin(angle)
    phase=a+b
    return np.stack((x,z),-1),np.stack((hand*np.cos(phase),np.sin(phase)),-1)

def sample(t,start,run,dwell,length,r,hand,origin,axes,angle=0.):
    back=t>=start+run+dwell
    u=np.clip((t-start-back*(run+dwell))/run,0,1)
    ramp=.24 if r<5 else .18
    v=np.minimum(1,np.minimum(u,1-u)/ramp)
    w=np.minimum(u,1-u)
    s=np.where(w<ramp,w*w/(2*ramp),w-ramp/2)/(1-ramp)
    progress=np.where(u<.5,s,1-s)
    sign=np.where(back,-hand,hand)
    xy,heading=leg(np.where(back,1-progress,progress),length,r,sign,angle)
    heading[back]*=-1
    velocity=(length+(pi-2-sign*angle)*r)*v/((1-ramp)*run)
    return np.c_[origin+xy@axes,(heading@axes)*(1+velocity[:,None])].astype('<f4')

def outer_reach(origin,a,apron,run,radius,margin,water):
    axes=basis(a)
    anchor=origin+apron*axes[1]
    # Fan outward from the established turning basin. Prefer a distant
    # waiting place clear of the ship view. Never shorten the pilot margin.
    options=[]
    for length in (116,94,75,61,48,38,31):
        if length<=run+4:continue
        for turn in (0.,.24,-.24,.49,-.49,.74,-.74,1.,-1.,1.23,-1.23):
            far=anchor+radius*axes[1]+(length-radius)*basis(a+turn)[1]
            score=length-.16*abs(far[0])-.25*far[1]-abs(turn)*5
            options.append((score,length,turn))
    for _,length,turn in sorted(options,reverse=True):
        u=np.linspace(0,1,int(length*1.5)+30)
        xy=np.vstack([leg(u,length,radius,h,turn)[0] for h in (1,-1)])
        xy=anchor+xy@axes
        iv=np.rint(xy).astype(int)
        if water[np.clip(iv[:,1]+176,0,287),np.clip(iv[:,0]+192,0,383)].min()>margin+1.:
            return length,turn,xy
    return run,0.,None

def timetable(i,slot,origin,a,apron,run,radius,turn,tenderRadius,types,scales,sizes,paths):
    axes=basis(a)
    gap=(sizes[types[0]][1]*scales[0]+sizes[types[1]][1]*scales[1])*.5+2.17
    reach=apron-gap
    bend=i%2*2-1
    travel=max(5.8,(reach+(pi-2)*tenderRadius)/2.75)
    pause=3.45+.39*(i%5)
    start=1.74;cast=start+travel*2+pause+2.2
    transit=(run+(pi-2)*radius)/(4.06+.22*(i%4))
    wait=3.45+1.27*(i%4)+slot*2.31
    period=cast+transit*2+wait
    t=np.arange(COUNT)*period/COUNT
    anchor=origin+apron*axes[1]
    ship=sample(t,cast,transit,wait,run,radius,bend,anchor,axes,turn)
    boat=sample(t,start,travel,pause,reach,tenderRadius,-bend,origin,axes)
    phase=((period-7.25) if not slot else cast-1.4) if i in (18,22,54) else ((i*.381966+slot*.47)%1)*period
    points=[]
    for kind,scale,curve in zip(types,scales,[ship,boat]):
        paths.append(curve)
        u,z=(curve[:,:2].min(0)+curve[:,:2].max(0))*.5
        L,B,_=sizes[kind]
        bound=np.linalg.norm(curve[:,:2]-(u,z),axis=1).max()+.61*L*scale+1
        # Large moving craft keep their reach all the way to the outer road.
        points.append((u,z,a,scale,phase/period,len(paths),1/period,.61*B*scale,-1.02,i,kind,bound))
    return points,dict(id=int(i),slot=slot,ship=len(paths)-1,tender=len(paths),period=period,
        depart=cast,outside=cast+transit,enter=cast+transit+wait,
        launch=start,alongside=start+travel,returning=start+travel+pause,home=cast-2.2,
        offset=phase,gap=gap,reach=run,bearing=turn,anchor=anchor.tolist(),landing=origin.tolist())

def pool(i,quays,lanes,wet):
    """Signed clearance in local harbour space, including moored lighters."""
    img=Image.fromarray(wet.astype('uint8'))
    draw=ImageDraw.Draw(img)
    for q in quays:
        x,z,w,d=q[:4]
        depth=d/2 if d>5.8 else max(d/2,5.15)
        rect=np.array([[-1,-1],[1,-1],[1,1],[-1,1]])*[.5*w+.28,depth]
        # Local +Z of basis points offshore, so enlarge towards the water.
        outline=rect@basis(q[7])+[x+192,z+176]
        draw.polygon([tuple(x) for x in outline],fill=0)
    mask=np.asarray(img).copy()
    lane=np.ones_like(mask)
    u,v=np.rint(np.vstack(([0,0],lanes))).astype(int).T
    ok=(abs(u)<192)&(v>=-176)&(v<112)
    lane[v[ok]+176,u[ok]+192]=0
    mask[distance_transform_edt(lane)<21]=0
    mask[[0,-1]]=0;mask[:,[0,-1]]=0
    return distance_transform_edt(mask)

def arrange(i,idx,blocks,lanes,wet,sizes,static,paths,report,major):
    start,n=map(int,idx[8:10]);lots=blocks[start:start+n]
    quays=lots[lots[:,11].copy().view('<u4')%16==4]
    water=pool(i,quays,lanes,wet)
    east=i in (46,47,48,49,50,51,52,53,54,56,57,58,59,60,80,81,82,83,84,85,89,93,94,95)
    south=14<=i<=28 or i in (37,38,39,40,41,42,44,45,75,76,77,87,91,92)
    ferry=6 if east else 2 if i==18 else 3
    rig=11 if east else 12 if south and i!=18 else 10
    scores=[]
    for q in quays:
        x,z,w,d=q[:4]
        tip=q[:2]+basis(q[7])[1]*(.5*d if d>5.8 else 5.15)
        scores.append((abs(abs(x)-49)+max(0,abs(x)-83)*2-(34 if d>5.8 else 0),tip,q))
    scores.sort(key=lambda item:item[0])
    result=[]
    for slot in range(2 if major else 1):
        best=None
        for size,apron,run in [(1.,24,92),(.92,20,66),(.83,18,36),(.78,17,26),(.68,14,29),(.54,11,21)]:
            kind=(rig if not slot else (5 if east else 4 if south else 0)) if size>.7 else 9 if east else 1 if i==18 else 8
            scales=(size,min(.88,size*.89))
            types=(kind,ferry)
            r=sizes[kind][0]*size*.68
            tr=sizes[ferry][0]*scales[1]*.62
            gap=(sizes[kind][1]*size+sizes[ferry][1]*scales[1])*.5+2.17
            reach=apron-gap
            assert reach>2*tr
            run=max(run,2*r+1)
            h=.55*sizes[kind][0]*size
            k=.55*sizes[ferry][0]*scales[1]
            def hull(length,radius,offset):
                p,_=leg(np.linspace(0,1,int(length)+20),length,radius)
                return np.vstack((p,p*[-1,1]))+[0,offset]
            ship=hull(run,r,apron)
            boat=hull(reach,tr,0)
            template=np.vstack((ship,boat))
            penalty=(1.-size)*(280 if slot==0 else 122)
            if best and scores[0][0]+penalty>=best[0]:break
            for score,tip,q in scores:
                if best and score+penalty>=best[0]:break
                angles=np.array([0,.22,-.22,.43,-.43,.64,-.64,.85,-.85,1.07,-1.07,1.27,-1.27])+q[7]*.48
                if size<=.83:angles=np.r_[angles,[1.37,-1.37,1.45,-1.45,1.51,-1.51,1.57,-1.57,1.65,-1.65,1.74,-1.74]]
                if slot and abs(tip[0]-report[-1]['landing'][0])<43:continue
                origin=tip+(k+(2.3 if size<=.68 else 1.37))*basis(q[7])[1]
                axes=np.array([basis(a) for a in angles])
                uv=template@axes+origin
                p=np.rint(uv).astype(int)
                free=water[np.clip(p[:,:,1]+176,0,287),np.clip(p[:,:,0]+192,0,383)]
                ok=(free[:,:len(ship)].min(1)>h+.95)&(free[:,len(ship):].min(1)>k+.73)
                for j in np.flatnonzero(ok):
                    a=angles[j]
                    X,Z=origin+apron*axes[j,1]
                    cost=score+penalty+abs(a)*10+.19*abs(abs(X)-44)+max(0.,abs(X)-.58*(Z+65))*1.5
                    if best and best[0]<=cost:continue
                    best=(cost,origin,a,uv[j],q,apron,run,r,tr,types,scales,h)
        if not best:break
        _,origin,a,uv,q,apron,run,r,tr,types,scales,h=best
        run,turn,reach=outer_reach(origin,a,apron,run,r,h,water)
        if reach is not None:uv=np.vstack((uv,reach))
        # Keep the entire swept lanes clear across independent clocks.
        p=np.rint(uv).astype(int)
        mask=np.ones_like(water)
        mask[p[:,1]+176,p[:,0]+192]=0
        clearance=distance_transform_edt(mask)
        water=np.minimum(water,clearance-h-2.8)
        static=[b for b in static if np.min(np.linalg.norm(uv-b[:2],axis=1))>h+hypot(b[7],b[11])+1.5]
        boats,service=timetable(i,slot,origin,a,apron,run,r,turn,tr,types,scales,sizes,paths)
        service['quay']=q[:4].tolist()
        report.append(service)
        result.extend(boats)
    if not result:raise ValueError(f'No safe port call at P{i:02}')
    return static[:40-len(result)]+result

def rock_room(boats,tracks,sizes):
    """Conservative radius budget for procedural reefs. A 6-unit cell
    reserves every orientation and time, including between track samples."""
    math_hull=[.5*hypot(l,w) for l,w,_ in sizes]
    z,x=np.mgrid[-285:288:6,-285:288:6]
    query=np.c_[x.flatten(),z.flatten()]
    allowance=np.full((97,len(query)),31.875)
    for b in boats:
        i=b[9]
        if b[5]:
            path=tracks[b[5]-1]
            xy=path[:,:2]
            # Use the actual mesh waterline dimensions, not route radius.
            radius=math_hull[b[10]]*b[3]
            gap=cKDTree(xy).query(query)[0]-radius
        else:
            gap=np.linalg.norm(query-b[:2],axis=1)-hypot(b[11],b[7])
        allowance[i]=np.minimum(allowance[i],gap-4.25-1.2)
    return np.uint8(np.clip(allowance*8,0,255)).tobytes()
