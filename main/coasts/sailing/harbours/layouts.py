"""Pack the regional massing pass separately from authored ports.
All coordinates refer to the compressed game, never to surveyed real shorelines."""
from pathlib import Path
import struct,csv,math,random
import numpy as np
from scipy.ndimage import map_coordinates
root=Path(__file__).resolve().parents[1];assets=root/'assets'
from terrain import Foothills
land=Foothills()
records=list(csv.reader((assets/'ports.tsv').open(),delimiter='\t'))
sites=list(csv.DictReader((root.parent/'reference/atlas/sites.csv').open()))
detailed=set(map(int,(assets/'patches.ids').read_text().split()))
field=np.fromfile(assets/'world.bin','<f2').reshape(1250,2500,2).astype('f')
def ground(x,y):
    return map_coordinates(field[:,:,0],[y/96,x/96],order=1,mode='grid-wrap')*96
def survey(i,centre,bearing,supply):
    # Test alternate tangents against both the waterline and the inland
    # extent. A quay may only occupy the land side of the navigable contour.
    angles=bearing+np.radians(np.arange(-72,73,3))[:,None,None]
    C,S=np.cos(angles),np.sin(angles)
    X=np.arange(-120,121,6)[None,:,None]; Z=np.arange(6,213,3)[None,None,:]
    D=ground(centre[0]+X*C+Z*S,centre[1]+X*S-Z*C)
    hits=np.where(D<=0,Z,999).min(2)
    target=24 if supply else 45 if i in [2,88] else 114 if i in large else 96 if i in mids else 78
    best=None
    for w in range(target,17,-6):
        idx=np.abs(X[0,:,0])<=w
        x=X[0,idx,0]
        sample=hits[:,idx]
        height=np.clip(sample[:,len(x)//2],38,80)
        curve=np.clip(((sample-height[:,None])@x**2)/(x**4).sum(),-.0038,.0038)
        z=height[:,None]+curve[:,None]*x**2
        err=sample-z
        delta=err.max(axis=1)
        # Pull back from water instead of filling a narrow channel.
        shift=np.maximum(0.,delta-2.6)
        z+=shift[:,None]
        inside=D[:,idx,:]
        limit=np.where((Z>z[:,:,None]+4)&(inside>2),Z-z[:,:,None],999).min(axis=(1,2))
        maxDepth=26 if supply else 53 if i in [2,88] else min(135,w*1.19)
        depth=np.minimum(limit-7,maxDepth)
        score=w+.40*depth-.92*np.abs(np.arange(-72,73,3))-1.1*shift-.83*np.abs(err).mean(1)
        score[(height+shift>96)|(depth<min(24,maxDepth*.75))|(np.min(z,axis=1)<32)]=-1e5
        k=int(np.argmax(score))
        if score[k]>-1e4 and (best is None or best[0]<score[k]):
            best=(score[k],float(angles[k,0,0]),float(height[k]+shift[k]),float(curve[k]),w,float(depth[k]))
    if best is None:raise ValueError((i,'no dry site'))
    return best[1:]
# The game's city class defines the main centres. Allow broad trading
# fronts at secondary sites without giving each the same tower count.
directory=root.parents[1]/'towns/ports/atlas/ports.csv'
with directory.open() as source:roles={r['id']:(r['name'],r['kind']) for r in csv.DictReader(source)}
assert all(roles[row[0]][0]==row[1] for row in records[:97])
centres={i for i,r in enumerate(records[:97]) if roles[r[0]][1]=='城市'}
large=centres|{9,16,18,45,49,95}
mids={1,3,4,6,8,10,14,17,19,23,24,27,28,31,35,37,39,40,43,44,48,51,56,57,58,60,62,63,67,69,75,78,80,81,83,84,90,91,94}
# Palette and shape studies, not identifications of historical buildings.
# name, walls, roofs, roof pitch, upper storey chance, roof type, ground rise
styles={
 'north':('北海山墙','a7553d 965343 a87555 c1a88a d2b585 95583d','734234 95513a 564745 414449',.42,.91,1,.055),
 'baltic':('波罗的海坡屋','b58658 ab5b3d c9aa78 a26443 c88859 d9c49d','8f4633 5b4140 694735 4a4040',.4,.64,1,.104),
 'south':('南欧坡屋','d7bd93 d9c8ad c29e76 e2c999 c48156 b79776','a24b32 a85836 88432d b76137',.26,.73,0,.126),
 'maghreb':('地中海南岸','d5ba8a f0dfbb d6c29e c6a681 e7c99c','b39165 cfaf7e c6ad89 957954',.06,.49,2,.102),
 'gulf':('西亚平顶','c39e68 d1b47f e2ceaa b59574 e0c099','9f805c b1956b c2a377',.039,.39,2,.067),
 'indian':('印度洋街区','c19863 d5b78a e3ceab ba845d b7a787','926038 8f4c2c 944731 715239',.32,.31,0,.077),
 'africa':('非洲沿岸','b2824b cdaa78 996340 b7865b cba478','735335 956638 67513c',.36,.08,0,.084),
 'straits':('南洋滨水','b59a6a 805139 b69b71 ceaa79 a67750','78593f 594a3a 925233 846542',.49,.24,0,.065),
 'china':('东亚院落','d2c4a9 b79875 e0d1ab b38860 c6b69a','544f48 575653 534941 65554c',.29,.19,3,.085),
 'japan':('东亚坡屋','b7a489 d3c7ae a98e6f 745843 caad83','434446 494b4a 565652 3e4145',.35,.27,3,.117),
 'atlantic':('大西洋港镇','ceb88f c9a479 e7d0ae bd8558 d6b27d','8f4734 9e5638 785039',.27,.38,0,.092),
 'post':('自然补给岸','a08967 79573c a2835e','655444 654b39',.31,0,0,.054)
}
def family(i):
    if i>=97:return 'post'
    if i in {0,1,2,3,4,5,88,90}:return 'north'
    if 6<=i<=10:return 'baltic'
    if i in {19,20,21,22,24,25,26,27,28,87,92}:return 'maghreb'
    if i in {14,15,16,17,18,23,30,31,91}:return 'south'
    if i in {37,38,39,40,41,76}:return 'gulf'
    if i in {42,43,44,45,75,77,78,79}:return 'indian'
    if i in {29,32,33,34,36,72,73,74}:return 'africa'
    if i in {54,55,56,57,85,89,94}:return 'china'
    if i in {58,59,60,95}:return 'japan'
    if 46<=i<=53 or 80<=i<=84 or i==93:return 'straits'
    return 'atlantic'
flat={0,2,3,5,6,9,10,18,25,38,45,50,54,59,81,82,88,95}
ridge={1,7,8,15,16,19,20,22,23,24,27,30,31,40,56,58,64,69,73,91,94}
# 2-unit lots, 1 bit per lot. Keep tree trunks and crowns out of all
# rotated footprints. Coordinates are measured from the anchor, pre-bend.
lots=np.zeros((len(sites),128,128),np.uint8)
allblocks=bytearray();index=[];report=[]
def generate(i,row):
    tag,name,typ,x,y,u,v,ang,status=row
    cx,cy=float(u)*96,float(v)*96
    delta=math.hypot(float(x)-float(u),float(y)-float(v))
    if i in detailed:
        index.append([0]*12)
        report.append([tag,name,typ,sites[i]['area'],status,round(delta,2),u,v,ang,'专属港区','独立资源','','',''])
        return
    post=i>=97
    phi,front,k,span,depth=survey(i,[cx,cy],math.radians(float(ang)),post)
    key=family(i);region,pig,tiles,pitch,tall,shape,rise=styles[key]
    rng=random.Random(94131+i*1467)
    pick=rng.choice;U=rng.uniform
    if i in flat:rise=.013
    if i in ridge:rise=.134
    rise*=U(.86,1.14)
    measured=land.project(row,math.cos(phi),math.sin(phi),front)
    if measured is not None:rise=measured
    # The berth line bends inland only. A broader inlet separates the
    # quarters, while a flatter commercial bank stays near the water.
    mode=0 if post else (i*37+int(front))%5
    if i in (0,2,5,54,18,38,45,50):mode=2
    if i in (7,9,22,30,49,56,58):mode=3
    if measured is not None and not post:
        if rise<.033:mode=2
        elif rise>.113:mode=3
    bend=0 if post else min((2.,6.5,9.,13.,4.5)[mode],.14*depth,span*.115)
    shift=U(-.52,.52)*span
    if mode==2:shift*=.31
    def inlet(x):
        t=max(0,1-abs(x-shift)/(.51*span))
        return bend*t*t*(3-2*t)
    def slope(x):
        return math.atan(2*k*x+(inlet(x+.5)-inlet(x-.5)))
    C,S=math.cos(phi),math.sin(phi)
    start=len(allblocks)//48
    def place(x,inset,w,d,h,rh,yaw,style,wall,roof,floors,off=0.):
        z=front+k*x*x+inset+inlet(x)
        floor=1.54+max(inset,0)*rise+off
        floor+=min(1.,max(0.,(inset-5)/23.))*min(1.,rise*11)*(.94*math.sin(x*.059+inset*.07)+.51*math.cos(inset*.184-x*.029))
        radius=math.hypot(w,d)*.5+4
        col=int((x+128)//2);line=int(z//2);r=math.ceil(radius/2)
        sy=slice(max(0,line-r),min(128,line+r+1))
        sx=slice(max(0,col-r),min(128,col+r+1))
        ux=np.arange(sx.start,sx.stop)*2-127-x
        vz=np.arange(sy.start,sy.stop)[:,None]*2+1-z
        co,si=math.cos(yaw),math.sin(yaw)
        lots[i,sy,sx]|=(abs(ux*co+vz*si)<w*.5+3.1)&(abs(vz*co-ux*si)<d*.5+3.1)
        allblocks.extend(struct.pack('<8f4I',x,z,w,d,floor,h,rh,yaw,int(wall,16),int(roof,16),rng.getrandbits(24),int(style)+16*floors))
    # Low sloping landing for a post, stepped frontage for a town.
    if not post:
        for j in range(-span,span,6):
            a=j+3
            if abs(a)>(.73 if key in ('africa','straits') else .88)*span:continue
            if mode in (1,3) and abs(a-shift)<span*.14:continue
            place(a,1.54,6.22/math.cos(slope(a)),3.48,.24,0,slope(a),4,'877762','b09c82',0)
        # Alternate long wharves and short reaches of natural landing.
        if span>50:
            for j in range(2+int(i in large)):
                x=span*(-.61+j*(.59 if i in large else 1.08))+U(-5.,5.)
                length=U(6.1,10.3)
                if abs(x-shift)<9:continue
                place(x,-length*.39,4.1,length+2.,.16,0,slope(x),4,'635748','8c7c61',0)
    else:
        place(0,1.23,5.8,10.6,.07,0,0,4,'806a4a','806749',0)
    # Larger centres have several quarters. A small roadstead leaves
    # most of its skyline to the trees, an estate or a single landmark.
    if i in (25,26,27,28,92):
        import medina
        count,depth=medina.build(i,span,depth,front,k,rise,rng,place,inlet,slope,ground,cx,cy,C,S)
        region='阿尔及尔山城' if i==27 else '北非港区'
    else:
        clusters=1 if post or span<53 or i not in large|mids else 2 if span<87 or i not in large else 3
        focal=[(j+.47)*2*span/clusters-span+U(-6,6) for j in range(clusters)]
        count=0
        # Setbacks define a handful of distinct neighbourhoods. The block
        # edges follow the contour of the shore, leaving connected open ground.
        phase=U(-3.,3.)
        frontGap=U(2.1,4.8)
        central=U(-span*.33,span*.33)
        density=1. if i in large else .84 if i in mids else .62
        coreDepth=depth*density
        for rownum in range(1 if post else 16):
            setback=9+rownum*(9.8 if key in ('north','baltic') else 10.9)
            if setback>max(10.,coreDepth-4):break
            width=span*(.95-.26*(setback/depth)**1.6)
            if post:width=16
            centreline=(span-width)*.67*math.sin(phase+rownum*.34)
            x=-width+U(0,3)+centreline
            while x<width-4.+centreline:
                w=U(4.3,7.4) if key in ('north','baltic') else U(6.6,11.7)
                d=U(5.3,8.4)
                centre=x+w*.5
                x+=w+U(.42,1.87)+(4.2 if rng.random()<.14 else 0)
                if centre>w*.5+width-4.+centreline:break
                offset=min(abs(a-centre) for a in focal)
                # Gaps between clusters grow inland, especially on steep ground.
                if not post and rownum and offset>span/clusters*(1.13-.37*setback/coreDepth-.51*rise+.09*math.sin(phase+rownum)):continue
                if not post and (offset<2.2 or (rownum and rng.random()<(.026+.21*(setback/depth)**2+.16*min(1.,offset/40)))):continue
                back=setback+U(-1.34,1.34)+1.46*math.sin(.067*centre+rownum*.28)
                district=.5+.5*math.sin(phase+.082*centre+.37*rownum)
                if rownum==0 and abs(centre-central)<span*.13:continue
                if not post and mode in (1,3) and abs(centre-shift)<span*.115 and rownum<4:continue
                if not post and abs(centre)>.77*span and rownum>2 and district<.47:continue
                if rownum>1 and district<.12 and rng.random()<.56:continue
                back+=district*frontGap
                if back>depth-3-inlet(centre):continue
                floors=1+int(rng.random()<tall*(.72+.42*district))
                if i in large and floors==2 and rng.random()<(.17+.35*district if i in centres else .21):floors+=1
                h=U(2.19,2.77)*floors*(1. if post else .91+.21*district)
                roof=pick(tiles.split());wall=pick(pig.split())
                if key=='maghreb' and i in (19,20,21,22,87):
                    roof=pick(['704336','885a3a','984e35','aa6a44'])
                yaw=slope(centre)+U(-.136,.136)+.146*math.sin(back*.18+centre*.07)
                style=shape
                grade=pitch
                if key=='maghreb' and i in (19,20,21,22,87):
                    grade=.245;style=0
                if shape==1 and rng.random()<.26:style=0
                if not post:
                    # Preserve a common street bearing inside a neighbourhood.
                    # Break its silhouette where the contour bends toward
                    # another quarter, without adding more draw instances.
                    grain=math.sin(.103*centre+phase+.073*back)
                    terrace=math.cos(.056*centre-phase+.127*back)
                    if key in ('north','baltic'):
                        grade*=1.13+.16*grain
                        h*=1+.18*terrace
                        if rownum<2 and district>.43:style=1
                    elif key in ('china','japan','straits'):
                        grade*=1.09+.12*terrace
                        h*=.89+.11*district
                        yaw=.59*yaw+.41*slope(centre)+.09*grain
                    elif key in ('gulf','maghreb') and style==2:
                        style=8;h*=1+.31*grain;grade*=.72
                    else:
                        yaw+=.14*grain
                        h*=1+.12*terrace+.11*grain
                    back+=min(2.08,.05*back)*terrace
                place(centre,back,w,d,h,grade*min(w,d)*U(.76,1.04),yaw,style,wall,roof,floors)
                count+=1
            if post:break
        if post and count<2:
            place(-9.,17.,6.,5.5,2.7,1.8,.19,0,'95795a','674736',1);count+=1
        if not post:
            for j,x in enumerate(focal):
                if j and i not in centres:break
                if i not in large|mids and i%3:break
                if i in (2,88) and j:break
                if j and key not in ('china','japan','straits','indian','africa') and (i+j)%3:
                    z=min(coreDepth*.55,coreDepth-8)
                    place(x,z,15.,8.1,6.22,2.2 if shape!=2 else .34,slope(x),shape,pig.split()[1],tiles.split()[0],2)
                    continue
                z=min(coreDepth-7,coreDepth*(.33+.37*float(j%2)))
                if key in ('china','japan','straits'):
                    place(x,z,13,9,5.5,3.55,0,3,'c3a276',tiles.split()[0],2)
                    place(x,z,8.1,5.3,2.3,2.15,0,3,'a6845f',tiles.split()[0],1,7.8)
                elif key in ('africa','indian'):
                    place(x,z,11,9,5.2,3.4,0,0,'b98c5c',tiles.split()[0],2)
                else:
                    high=U(9.,14.)+(5.1 if i in centres else 1.3 if i in large else .0)
                    w=U(3.,4.6) if shape==2 else U(4.8,6.5)
                    place(x,z,w,w,high,2.5 if shape==2 else U(4.3,7.7),0,5,pig.split()[0],tiles.split()[-1],4)
                    place(x-6.,z+3.,10.,11.,7.6,2.8 if shape!=2 else .6,0,shape,pig.split()[-1],tiles.split()[1],2)
        # Continue compatible quarters behind the main terrace. A shoulder
        # follows the fall line and tapers out instead of ending at a straight
        # row. Check the actual rotated footprint against the chart, including
        # a conservative inland buffer. No footprint or quay changes at posts.
        if not post and span>=54 and (i in centres or rise>=.087 or i in large):
            high=rng.choice(focal)
            extension=min(238-front-coreDepth,78 if i in centres or rise>.125 else 47)
            end=coreDepth
            produced=0
            for level in range(1,9):
                rowZ=coreDepth+level*10.8
                if rowZ>coreDepth+extension:break
                t=level*10.8/extension
                mid=high*(.96-.32*t)+math.sin(phase+level*.69)*10
                radius=span*(.73-.42*t)
                x=max(-span+8,mid-radius)+U(0,4)
                while x<min(span-9,mid+radius):
                    w=U(5.4,9.7);d=U(5.4,8.6)
                    centre=x+w*.5;x+=w+U(.9,3.2)
                    if abs(centre)>span-9 or rng.random()<.14+.25*t:continue
                    if abs(centre-mid+4*math.sin(.5*level))<3:continue
                    back=rowZ+U(-1.6,1.6)+2*math.sin(.091*centre+phase)
                    z=front+k*centre*centre+back+inlet(centre)
                    if z>245 or back>202:continue
                    vx=centre+np.array([0,-9,9,-9,9]);vz=z+np.array([0,-9,-9,9,9])
                    if ground(cx+vx*C+vz*S,cy+vx*S-vz*C).max()>-10:continue
                    prominence=abs(centre-mid)<radius*.48
                    floors=1+int(rng.random()<tall*(1.27 if prominence else .6))
                    if i in centres and floors==2 and rng.random()<.31:floors=3
                    height=U(2.13,2.77)*floors
                    style=shape;grade=pitch
                    if key=='maghreb' and i in (19,20,21,22,87):style=0;grade=.245
                    place(centre,back,w,d,height,grade*min(w,d)*U(.78,1.),.65*slope(centre)+.21*math.cos(level*.73+phase)+U(-.14,.14),style,pick(pig.split()),pick(tiles.split()),floors)
                    produced+=1;count+=1;end=max(end,back+7)
                    if produced>=(44 if i in centres else 29):break
                if produced>=(44 if i in centres else 29):break
            depth=max(depth,end)
    n=len(allblocks)//48-start
    assert count>0,(i,count)
    index.append([C,S,front,k,span,depth,rise,1 if post else 0,start,n,bend,shift])
    report.append([tag,name,typ,sites[i]['area'],status,round(delta,2),u,v,round(math.degrees(phi),1),region,'补给点布局' if post else '港镇布局',span*2,round(depth),count])
for i,row in enumerate(records[:len(sites)]):generate(i,row)      # 后来加的站不在这份测绘里，见 source/districts.py 的 ADDED
np.packbits(lots,bitorder='little').tofile(assets/'lots.bin')
np.array(index,dtype='<f4').tofile(assets/'waterfront.idx')
(assets/'waterfront.bin').write_bytes(allblocks)
with (root/'世界港区覆盖.csv').open('w',encoding='utf-8-sig') as f:
    w=csv.writer(f);w.writerow(['游戏ID','港名','类型','海区','港址依据','港址到锚地格数','锚地X','锚地Y','临岸轴角度','构图方向','表现层','岸宽','进深','普通建筑体块'])
    w.writerows(report)
with (assets/'terrain.csv').open('w') as f:
    w=csv.writer(f);w.writerow(['id','name','p95_m','inferred_inland_deg','slope'])
    w.writerows(land.audit)
with (assets/'foothills.csv').open('w') as f:
    csv.writer(f).writerows([y,x,w,v] for (y,x),(w,v) in land.blends.items())
print('sites' ,len(index),'dedicated',len(detailed),'towns',97-len(detailed),'posts',len(records)-97,'units',len(allblocks)//48)
