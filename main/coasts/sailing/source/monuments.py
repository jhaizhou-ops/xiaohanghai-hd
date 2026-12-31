"""公共建筑：教堂、市政厅、城郭、寺塔。先于民居落位，民居绕着它们排，周围留一圈空场。
每条：(房型, 花样, 层数, x, 离岸深度, 宽, 深, 墙高, 顶高, 朝向, 立面风格, 墙色, 顶色)，照约 1700 年还在的建筑。"""
from math import pi,sin,cos,hypot
import random
import buildkit,elevations as art
SAND=0xd8c7a0;BRICKRED=0x96553f;PLASTERED=0xece2cc;SLATE=0x5a6066;TILE=0x9b523c;DARKTILE=0x494c4e;WOODWALL=0x6d553f;ROCK=0x8d877a
plans={
 # 阿姆斯特丹：水坝广场市政厅（1655）、新教堂、老教堂、西教堂蓝冠塔、南教堂塔、港口的哭泣塔
 2:[('palace',1,3,-16,64,25,15,13.5,4.2,0,23,SAND,0x5d6a70),('church',0,1,-40,72,15,25,12.5,8.5,0,22,BRICKRED,SLATE),
    ('church',0,1,38,56,16,27,11.5,8,0,22,0xa0664c,SLATE),('tower',0,1,38,40.2,6.2,6.2,18.5,19,0,22,0xa0664c,0x55707a),
    ('tower',6,1,-78,84,7,7,25,25,0,22,0xa8694e,0x55707a),('church',0,1,-78,99,14,20,11,7,0,22,0xa8694e,SLATE),
    ('tower',0,1,86,82,5.6,5.6,19,17,0,22,0xc0a27c,0x55707a),('tower',2,1,64,11.6,7.4,7.4,10.5,7.5,0,22,BRICKRED,0x55606a)],
 # 大阪：天守 1665 年烧掉以后只剩石垣、角楼和多闻长屋；町里有御堂大屋顶和五重塔
 59:[('rampart',0,1,-77,68,33,3.4,8.8,0,0,21,ROCK,DARKTILE),('rampart',0,1,-37,68,31,3.4,8.8,0,0,21,ROCK,DARKTILE),
     ('yagura',1,3,-97,71,12.5,11,15.5,5,0,21,PLASTERED,DARKTILE),('yagura',1,2,-57,69,13,9,12,4.4,0,21,PLASTERED,DARKTILE),('yagura',1,3,-18,71,12.5,11,15.5,5,0,21,PLASTERED,DARKTILE),
     ('rampart',0,1,-97,92,33,3.4,8.8,0,pi/2,21,ROCK,DARKTILE),('rampart',0,1,-18,92,33,3.4,8.8,0,-pi/2,21,ROCK,DARKTILE),
     ('yagura',1,2,-97,112,11,9.6,12,4.4,0,21,PLASTERED,DARKTILE),('temple',0,1,-70,92,19,12,5.4,5.2,0,16,0xd9cfb8,DARKTILE),('temple',0,1,-42,96,15,10,4.8,4.4,0,16,0xd9cfb8,DARKTILE),
     ('temple',0,1,58,62,21,15,6.2,7.4,0,16,0x7d6248,DARKTILE),('temple',0,1,87,64,14,11,5,5.4,0,16,0x7d6248,DARKTILE),('pagoda',1,1,118,70,8,8,18.5,8,0,16,0x8a5a40,DARKTILE),
     ('temple',0,1,-140,46,14,11,5,5.2,0,16,0x7d6248,DARKTILE)]}
# 伦敦：雷恩重建的教堂尖塔（1680 年代起），圣玛丽勒波、圣布莱德一路
plans[0]=[('tower',0,1,-58,46,6.4,6.4,19,21,0,22,SAND,0x5d6a70),('church',1,1,-58,60,14,20,10,5,0,22,SAND,SLATE),('tower',0,1,22,74,6,6,19,18,0,22,SAND,0x5d6a70),('church',1,1,22,87,13,18,10,5,0,22,SAND,SLATE),('tower',4,1,-112,66,6.4,6.4,18,3.6,0,22,0xb9ad95,SLATE),('tower',1,1,74,92,5.6,5.6,17,16,0,22,SAND,SLATE)]
# 没有单列的欧式城：每座原有的钟楼换成钟楼加教堂
spires={1:4,3:0,4:4,5:1,6:1,7:1,8:2,9:0,10:0,90:1,14:3,15:5,16:4,17:3,20:5,23:5,91:3}
def tower_kind(i,main):return spires.get(i,{1:4,2:0,3:1,4:4,5:3,6:5,12:3,14:0,18:3,19:3}.get(main))
def raise_all(town,batch):
    """town 已经标好占地；返回 batch 里留下的那些"""
    i,r=town.site,town.r;kept=[]
    if i in plans:
        batch[:]=[b for b in batch if not((b[-1]&15)==5 and not b[-1]&0x40000)]
        for form,v,f,x,depth,w,d,H,R,a,style,wall,roof in plans[i]:put(town,form,v,f,x,town.shore(x)+depth,w,d,H,R,a,style,wall,roof)
        return
    kind=tower_kind(i,town.main)
    for b in batch:
        x,z,w,d,foot,h=b[:6];tag=b[-1]
        if (tag&15)==5 and not tag&0x40000 and kind is not None and i!=18:
            wall={1:SAND,2:BRICKRED,3:BRICKRED,4:0xcfc3a6,5:PLASTERED,6:0xc79a70}.get(town.main,PLASTERED);roof=TILE if town.main in (5,6,12,18,19) else SLATE
            n=5.6+r.uniform(0,.8);H=(16 if kind in (1,2,4) else 14)*r.uniform(.95,1.15);R={0:14,1:17,2:8,3:8,4:3.4,5:7}[kind]*r.uniform(.95,1.1)
            town.erase(x,z,w,d,b[7]);town.erase(x,z,n,n,0)
            put(town,'tower',kind,1,x,z,n,n,H,R,0,22,wall,roof)
            for L in (24,18):
                if town.free(x,z+n/2+L/2,14,L-1.5,0) and town.dry(x,z+n/2+L/2,14,L,0) and not town.wet(x,z+L-town.shore(x),8):
                    put(town,'church',1 if town.main in (5,6,12,18,19) else 0,1,x,z+n/2+L/2,13,L,10,6.5,0,22,wall,roof);break
        else:kept.append(b)
    batch[:]=kept
def put(town,form,v,f,x,z,w,d,H,R,a,style,wall,roof):
    foot=None
    town.place(x,z,w,d,a,style,None,True,(form,v),f,wall,roof,H,R)
    m=2.4 if form in ('church','palace','temple') else .6
    town.mark(x,z,w+2*m,d+2*m,a)
def release(i,batch,voids):
    """旧城市文件里一间间照抄排出来的小民居全撤掉，连同占的地，交给 streets.py 重排；台基上的、大的公共建筑留下"""
    gone=[b for b in batch if b[-1]&0x40000 and not b[-1]&0x90000 and b[-1]&15 in (0,1,3,8) and ((b[-1]>>8&255)<=20 or i<97) and not b[-1]>>25&7 and 3.3<=min(b[2],b[3]) and b[2]*b[3]<125 and 2.1<=b[5]<14]
    inside=lambda b:any(abs(b[0]-v[0])<v[2] and abs(b[1]-v[1])<v[3] and 4*v[2]*v[3]>=2.6*b[2]*b[3]+30 for v in voids)       # 圈在大院里的（出岛商馆）不动
    gone={b for b in gone if not inside(b)};batch[:]=[b for b in batch if b not in gone]
    voids[:]=[v for v in voids if not any(abs(v[0]-b[0])<1.5 and abs(v[1]-b[1])<1.5 and 4*v[2]*v[3]<2.6*b[2]*b[3]+30 for b in gone)]
FAMILY={7:'otto',8:'flat',9:'flat',10:'flat',11:'hip',13:'hut',20:'hut',15:'east',16:'machiya',17:'korea',18:'hip',5:'hip',6:'hip',12:'hip',19:'hip'}
def adopt(town,batch):
    """手工搭的公共建筑里，凡是普通房身（带坡顶或平顶、大小像房子）的，都换成构件房，尺寸颜色照旧"""
    kept=[]
    for b in batch:
        x,z,w,d,foot,h,roof,a,wall,cap,seed,tag=b;kind=tag&15;style=tag>>8&255
        if not tag&0x40000 or tag&0x80000 or kind not in (0,1,3,8) or style>20 or min(w,d)<3.3 or h<2.1 or h>14 or tag>>25&7:kept.append(b);continue
        style=style or town.main;form=FAMILY.get(style,'eave');f=max(1,min(4,tag>>4&15 or 1));v=town.r.randrange(4)
        if kind==1:                                    # 山墙临街
            if style in (1,2,3,4,5,6,12,14,18,19):form,v='gable',4 if style!=2 else town.r.choice((0,1,2))
            elif style==16:form,v,f='machiya',3,1
            else:form={13:'hut',20:'hut',11:'hip'}.get(style,'east');w,d,a=d,w,a+pi/2;v=2
        elif kind==8:form='flat'
        elif kind==3:form={16:'east',17:'korea'}.get(style,'east');v=4 if form=='east' else v%2
        elif form=='hip':v=0 if w>=d else 2
        elif form=='hut':v=0 if w>=d else 2
        f=min(f,buildkit.FLOORS[form][-1])
        town.place(x,z,w,d,a,style,None,True,(form,v),f,wall,cap,h,max(roof,.6 if form=='flat' else 1.2),0,foot)
    batch[:]=kept
# ---- 城防 ----
# 墙料：40 条石 41 乱石 42 砖 43 夯土抹灰；垛子：0 炮垛 1 方垛 2 尖垛。按这座港归谁（batteries.SITES 的样式）定
DRESS={'英国':(40,0),'砖土堡':(42,0),'北欧':(41,0),'沃邦':(40,0),'西班牙':(40,0),'葡萄牙':(43,0),'威尼斯':(40,1),'奥斯曼':(40,2),'北非':(43,2),'阿拉伯':(43,2),'印度':(42,2),'荷兰公司':(43,0),'中国':(42,1),'朝鲜':(41,1),'日本':(41,1),'琉球':(41,1),'土栅':(43,1)}
OLD={0:(41,1),91:(41,1),23:(40,1),20:(40,0)}                 # 单说的几座：伦敦塔、新堡是中世纪的方垛
HOUSE,GOODS,ROLE=0x140000,0x340000,4
def fortify(site,batch,ground):
    """旧城防是光面的盒子（role=4）。照它的位置、大小、朝向换成构件：四面城墙、圆塔、台面、岗亭、旗、巡墙的兵；
    盒子上头那些充当女墙的薄片一并撤掉。返回 (新构件, 撤掉几块)，构件接在民居后面"""
    from batteries import SITES
    name,_,ensign=SITES.get(site,('西班牙',0,None));skin,tooth=OLD.get(site,DRESS[name]);r=random.Random(9000+site)     # 补给站的小堡：条石、炮垛，不挂旗
    walls=[b for b in batch if b[-1]>>25&7==ROLE and b[-1]&0x40000 and b[-1]&15 in (12,14)];out=[]
    if not walls:return out,0
    # 立在堡里、当年没打记号的主塔、石台和小塔也算
    walls+=[b for b in batch if b[-1]&0x40000 and b[-1]&15 in (7,12,14) and not b[-1]>>25&7 and not b[-1]>>8&255 and b[5]>=2.3 and min(b[2],b[3])>=2.9 and
            any(hypot(b[0]-q[0],b[1]-q[1])<max(q[2],q[3])/2+4 for q in walls)]
    main=max((b for b in walls if b[-1]>>25&7==ROLE),key=lambda b:b[2]*b[3])[8]
    def put(form,n,f,v,x,z,w,d,foot,H,a,wall,cap,style=skin):
        out.append((x,z,w,d,foot,H,0.,a,wall,cap,buildkit.INDEX[form,n,f,v]<<22|r.getrandbits(14),HOUSE|style<<8|16))
    pale=lambda c:sum(min(255,round(q*.80+48))<<j for q,j in zip(((c>>16&255),(c>>8&255),(c&255)),(16,8,0)))
    # 同一座堡是一个采石场的石头：各块往主墙的颜色上靠
    blend=lambda a,b:sum(round(.4*(a>>j&255)+.6*(b>>j&255))<<j for j in (16,8,0))
    def soldier(x,z,y,a,span):
        coat={'英国':0x8a2f2a,'砖土堡':0x3f4f66,'北欧':0x3f4f7a,'沃邦':0xb9ad95,'西班牙':0xb5a98c,'葡萄牙':0x4c6a4a,'奥斯曼':0x8a4a34,'北非':0xd8ccac,'阿拉伯':0xe0d6b8,'印度':0xb98a5a}.get(name,0x4c5764)
        hat={'奥斯曼':4,'北非':4,'阿拉伯':4,'印度':4,'土栅':4,'中国':5,'朝鲜':5,'日本':5,'琉球':5}.get(name,3)
        out.append((x,z,span,1.,y,60.,1.,a,coat,0x3a3a3c,buildkit.INDEX['person',hat,1,0]<<22|r.getrandbits(14),GOODS|1<<8|16))
    tops=[];N=buildkit.BAYS['curtain'];near=lambda L,step:min(N,key=lambda k:abs(k-L/step))
    for b in walls:
        x,z,w,d,foot,h,_,a,wall,cap,_,tag=b;top=foot+h;wall=blend(wall,main) if tag>>25&7==ROLE else main;at=lambda u,v:(x+cos(a)*u-sin(a)*v,z+sin(a)*u+cos(a)*v);cap=pale(wall);square=max(w,d)<1.6*min(w,d)
        base=min(ground(*at(u*w/2,v*d/2)) for u in (-1,1) for v in (-1,1));base=min(max(foot,base-.4),top-1.6);H=top-base
        if tag&15==14:
            put('drum',2,1,1 if tooth==1 else tooth,x,z,w,d,base,H,a,wall,cap);tops.append((top,x,z))
        elif min(w,d)<4.5 and not square:                             # 单独立着的一道墙
            if d>w:w,d,a=d,w,a+pi/2
            if .02*x*sin(a)-cos(a)>.35 or abs(cos(a))<.35 and x*sin(a)<0:a+=pi
            put('curtain',near(w,3.4),2,(tooth or 1) if d<2.9 else tooth,x,z,w,max(d,2.),base,H,a,wall,cap)
        else:
            keep=tag&15==7;edge=(tooth or 1) if keep or min(w,d)<5 else tooth      # 主塔：窗，方垛或尖垛
            for L,D,q in ((w,d,0),(d,w,pi/2),(w,d,pi),(d,w,-pi/2)):
                t=a+q;inland=-cos(t)>.45;v=edge if not inland or edge else 3;y=2.6
                put('curtain',near(L,3.7),1,v,x+sin(t)*(D/2-1.5),z-cos(t)*(D/2-1.5),L,3.,base,H,t,wall,cap)
                if (tooth==1 and H>9 or keep and H>4.5) and L>4 and not inland:put('lights',min(4,max(1,round(L/4.6))),1,0,x+sin(t)*(D/2-1.5),z-cos(t)*(D/2-1.5),L,3.,base,H,t,wall,cap)
                if L>13 and cos(t)>.5:
                    for k in (-.25,.25)[:2 if L>22 else 1]:soldier(x+sin(t)*(D/2-y)+cos(t)*L*k,z-cos(t)*(D/2-y)+sin(t)*L*k,top+.02,t,L*.30)
            put('deck',2,1,int(min(w,d)>9),x,z,w,d,base,H,a,wall,cap)
            if abs(sin(2*a))>.5 and tooth==0:          # 斜着的棱堡，朝海那个尖上挑一座岗亭
                u,v=min(((i*(w/2+.05),j*(d/2+.05)) for i in (-1,1) for j in (-1,1)),key=lambda q:at(*q)[1]);put('bartizan',2,1,0,*at(u,v),1.,1.,top,1.,a,wall,cap)
            tops.append((top,x,z))
    # 旗：一座堡一面，挂在最高的角楼上
    done=[]
    for top,x,z in sorted(tops,key=lambda t:(-round(t[0]),t[2])):
        if ensign is None or any(hypot(x-X,z-Z)<48 for X,Z in done):continue
        done.append((x,z));put('ensign',2,1,0,x,z,1.,1.,top-.1,1.,0.,int(ensign),0)
    # 撤掉旧墙和它上面的薄片
    boxes=[(b[0],b[1],b[2],b[3],b[4]+b[5],b[7],b[-1]&15) for b in walls];gone=set(map(id,walls));kept=[]
    for b in batch:
        if id(b) in gone:continue
        x,z,w,d,foot,h=b[:6];kind=b[-1]&15;drop=False
        if b[-1]&0x40000 and kind in (12,14):
            for X,Z,W,D,top,a,_ in boxes:
                u,v=(x-X)*cos(a)+(z-Z)*sin(a),-(x-X)*sin(a)+(z-Z)*cos(a)
                if abs(u)>W/2+2 or abs(v)>D/2+2 or not -2<foot-top<2.8 or h>3.2:continue
                if min(w,d)<=2.8 and max(abs(u)/(W/2),abs(v)/(D/2))>.55 or hypot(u,v)<.7 and abs(w-W)<1.3 and h<1.3:drop=True;break
        if drop:continue
        if kind==15 and b[-1]&0x40000 and d<4.1 and w<9:   # 门洞换成城门，贴着那面墙
            for q,(X,Z,W,D,top,a,_) in zip(walls,boxes):
                u,v=(x-X)*cos(a)+(z-Z)*sin(a),-(x-X)*sin(a)+(z-Z)*cos(a)
                if h<8 and foot<top-2 and abs(u)<W/2 and -D/2-2.6<v<-D/2+2.:
                    e=D/2+.95;X,Z=X+cos(a)*u+sin(a)*e,Z+sin(a)*u-cos(a)*e;g=min(ground(X,Z),ground(X+sin(a)*3,Z-cos(a)*3));put('gateway',2,1,0,X,Z,4.7,1.9,g,max(3.7,min(4.2,top-g-.5)),a,q[8],pale(q[8]));drop=True;break
            else:                                      # 立在台上的门楼，原地换
                if any(hypot(x-X,z-Z)<max(W,D)/2+5 for X,Z,W,D,*_ in boxes):put('gateway',2,1,0,x,z,min(w,7.2),max(1.9,d),foot,h,b[7],b[8],b[8] if h<8 else 0xe6dfd0);drop=True
        if drop:continue
        kept.append(b)
    cut=len(batch)-len(kept);batch[:]=kept
    return out,cut
