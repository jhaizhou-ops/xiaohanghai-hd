"""各地炮台的样式。零件在 fortress.py。每种照一座约 1700 年已有的海边堡垒，缩成六门炮的小炮台；依据写在各自的函数里。
末尾 SITES 是 97 座港口各用哪一种、墙的颜色偏什么、挂什么旗。"""
import struct,sys
from concurrent.futures import ProcessPoolExecutor
from fortress import *
from harbour_craft import rim,RIM
from fortress import Fort,star,rounds,block,edges,lerp,H,HOLE

def venice(b):
    """威尼斯：圣安德烈堡（Forte di Sant'Andrea，Sanmicheli，十六世纪中叶）。
    意大利国有资产局资料页（agenziademanio.it，Reinventing Cities，Forte Sant'Andrea）：中间一座塔，三百米临水墙，贴水一排四十个炮位，平台上还有一层炮；
    页上实景照片：白石粗面墙、正中半柱三拱的水门、门后砖塔镶白石转角和石雕圣马可狮子、砖营房配红瓦四坡顶；
    Vasari 记 Sanmicheli 用伊斯特拉石粗面砌（historywalksvenice.com/?p=13788）。角上的棱堡是游戏原来的外廓，不是圣安德烈堡的。"""
    b.ground(star(),istria,ASHLAR);b.breast(brick,BRICK);b.floor(pave,PAVE);b.ports()
    # ---- 水门：三开间，粗面石，四根带箍的半柱，一圈陇间板檐
    Z=-12.75;Y0,Y1=-1.4,5.05
    for x0,x1,w,sp in ((-5.85,-1.95,1.9,2.55),(-1.95,1.95,2.35,2.95),(1.95,5.85,1.9,2.55)):
        mid=x0<0<x1;b.arch(x0,x1,w,Y0,sp,Y1,Z,Z+(.95 if mid else .50),back=0x4b3a2b if mid else tone(istria,.86),bm=PLANK if mid else ASHLAR)
        cx=(x0+x1)/2;b.box(cx,sp+w/2-.08,Z-.10,.52,.78,.34,istria,0,MARBLE);b.ring(cx,sp+w/2+.10,Z-.26,.21,.17,[(0,.5),(.10,1),(.26,1.05),(.40,.7),(.46,.2)],[tone(istria,.95)],1,9,MARBLE)          # 券顶石上的狮头
        if mid:
            for u in (-.6,0,.6):b.rod((cx+u,Y0+1.3,Z+.90),(cx+u,sp+.9-abs(u)*.5,Z+.90),.06,0x2b2a28,1,IRON,False)
            for v in (.9,1.9,2.9):b.rod((cx-1.12,v,Z+.88),(cx+1.12,v,Z+.88),.10,0x2b2a28,1,IRON,False)
            b.rod((cx,.1,Z+.86),(cx,sp+w/2-.1,Z+.86),.07,0x2d231a,1,round_=False)
        else:
            b.box(cx,1.02,Z+.40,.86,.74,.2,istria,0,MARBLE);b.box(cx,1.12,Z+.31,.62,.54,.05,0x0b0a09,0,HOLE);b.tube([(cx,1.38,Z+.35),(cx,1.38,Z+.02),(cx,1.38,Z-.05)],[.14,.13,.17],0x2c2a27,1,IRON,9)
    for x in (-6.45,6.45):b.quad((x-.6,Y0,Z),(x+.6,Y0,Z),(x+.6,Y1,Z),(x-.6,Y1,Z),istria,ASHLAR,0,uv=lambda i,j,p:(p[0],p[1]),hint=(0,0,-1),step=1.)
    for s in sides:b.quad((s*7.05,Y0,Z),(s*7.05,Y0,-10.8),(s*7.05,Y1,-10.8),(s*7.05,Y1,Z),istria,ASHLAR,0,uv=lambda i,j,p:(p[2],p[1]),hint=(s,0,0),step=1.)
    for x in (-5.85,-1.95,1.95,5.85):
        # 粗面柱：一鼓粗一鼓细，棱边清楚
        for k in range(7):
            q=(.375 if k%2 else .47)*(1-.018*k);y=.55+.60*k;b.ring(x,y,Z-.05,q,q,[(0,.93),(.05,1),(.54,1),(.60,.93)] if k%2==0 else [(0,1),(.60,1)],[tone(istria,.94+.03*(k%3))],0,14,MARBLE,sharp=True)
        b.box(x,-1.4,Z-.10,1.14,1.72,1.0,tone(istria,.95),0,ASHLAR);b.box(x,.32,Z-.08,1.04,.24,.94,istria,0,MARBLE)
        b.tube([(x,4.72,Z-.05),(x,4.80,Z-.05),(x,4.90,Z-.05)],[.37,.46,.50],istria,1,MARBLE,12,caps=False);b.box(x,4.88,Z-.05,1.06,.17,1.02,istria,0,MARBLE)
    for y0,y1,d in ((5.05,5.32,.30),(5.32,5.36,.38),(5.36,5.80,.28),(5.80,5.92,.48),(5.92,6.08,.72),(6.08,6.18,.80)):b.slab(-7.05-d+.28,7.05+d-.28,y0,y1,Z-d,-10.6,istria,MARBLE,0,2.4)
    for i in range(19):
        x=(i-9)*.76;b.box(x,5.37,Z-.31,.30,.42,.09,istria,1,MARBLE);b.box(x,5.83,Z-.55,.34,.08,.34,tone(istria,.9),2,MARBLE)
        for u in (-.07,.07):b.rod((x+u,5.38,Z-.36),(x+u,5.76,Z-.36),.035,0x6d695e,2,MARBLE,False)
    for k in range(4):b.slab(-2.3-.2*k,2.3+.2*k,-1.4,.62-.24*k,Z-.55-.42*(k+1),Z-.4,tone(istria,.92-.05*k),MARBLE,0,2.)
    b.piles()
    # ---- 主塔：砖，四角白石，朝海一面嵌飞狮和两块碑
    x,z0,z1=6.6,.55,8.65;y=13.05
    lo=[(-x-.22,z0-.22),(x+.22,z0-.22),(x+.22,z1+.22),(-x-.22,z1+.22)];hi=[(-x,z0),(x,z0),(x,z1),(-x,z1)];keep=b.turn;b.turn=1 if sum(hi[i-1][0]*hi[i][1]-hi[i][0]*hi[i-1][1] for i in range(4))>0 else -1
    b.girdle(lo,hi,H-.05,y,brick,BRICK,1.3);o=offset(hi,.16);b.girdle(o,o,y,y+.30,istria,MARBLE,2.,1);b.girdle(hi,o,y-.08,y,istria,MARBLE,2.,1);b.quad((-x-.16,y+.3,z0-.16),(x+.16,y+.3,z0-.16),(x+.16,y+.3,z1+.16),(-x-.16,y+.3,z1+.16),tone(pave,.86),PAVE,0,uv=lambda i,j,p:(p[0],p[2]),hint=up)
    # 塔顶一圈矮胸墙、压石、出入口的小棚
    for q0,q1,q2,q3 in ((-x-.05,x+.05,z0-.05,z0+.45),(-x-.05,x+.05,z1-.45,z1+.05),(-x-.05,-x+.45,z0+.45,z1-.45),(x-.45,x+.05,z0+.45,z1-.45)):
        b.slab(q0,q1,y+.3,y+.98,q2,q3,brick,BRICK,0,1.4);b.slab(q0-.07,q1+.07,y+.98,y+1.10,q2-.07,q3+.07,istria,MARBLE,0,2.)
    b.slab(2.6,4.4,y+.3,y+1.75,5.6,7.4,brick,BRICK,0,1.4);b.hip(2.6,4.4,5.6,7.4,y+1.75,.55,over=.2);b.box(3.5,y+.3,5.57,.8,1.3,.06,0x50402f,0,PLANK)
    for (qx,qz) in hi:
        sx,sz=(1 if qx>0 else -1),(1 if qz>(z0+z1)/2 else -1)
        for k in range(13):
            y0=H+.02+k*.505;f=.22*(1-(y0-H)/(y-H));a,c=(.92,.52) if k%2 else (.52,.92);b.box(qx+sx*(f+.05-a/2),y0,qz+sz*(f+.05-c/2),a,.485,c,tone(istria,.93+.05*(k%3)),0,MARBLE)
    b.box(0,H,z0-.30,2*x+.9,.42,.5,istria,0,MARBLE)
    b.box(0,10.05,z0-.12,3.9,2.25,.22,istria,0,MARBLE);b.box(0,10.22,z0-.245,3.5,1.90,.04,tone(istria,.72),0,MARBLE);b.box(0,12.28,z0-.2,4.3,.20,.42,istria,0,MARBLE);b.box(0,9.86,z0-.2,4.2,.20,.40,istria,0,MARBLE);b.lion(-.10,11.02,z0-.25,1.40,tone(istria,.93))
    for s in sides:
        b.box(s*4.35,10.35,z0-.10,1.25,1.45,.20,istria,0,MARBLE);b.box(s*4.35,10.50,z0-.215,.95,1.12,.03,tone(istria,.78),1,MARBLE);b.ring(s*4.35,10.72,z0-.23,.30,.05,[(0,.5),(.2,1),(.5,.9),(.68,.4)],[istria],1,8,MARBLE)
        b.window(s*2.1,7.45,z0-.17,.72,1.05,(0,-1));b.window(s*(x+.11),8.6,3.,.8,1.2,(s,0));b.window(s*(x+.11),8.6,6.2,.8,1.2,(s,0))
    b.window(0,6.5,z0-.21,1.25,2.2,(0,-1),bars=False);b.box(0,6.45,z0-.23,1.2,2.2,.05,0x54402e,0,PLANK)
    b.turn=keep
    b.house(8.7,14.7,1.5,8.3,2.75,1.55,tone(brick,1.02),BRICK,0x3f5a45);b.house(-14.4,-9.0,2.4,7.6,2.3,1.4,0xb99a80,PLASTER)
    for x,z,h in ((10.0,5.6,11.55),(13.2,3.7,11.2)):b.chimney(x,z,9.6,h,pot=tile)
    for s in sides:b.sentry(s*15.4,-16.35)
    b.battery(0x4a4f5c,look=(-2.2,13.36,2.2));b.clutter();b.well()

def baltic(b):
    """荷兰、北德、里加：砖面棱堡、砂石压边、墙顶土草，中间一座圆火药塔，阶梯山墙的营房。
    只有大形有把握，砖面和火药塔是按这一带常见做法画的，没有找到一座能逐项对上的堡。"""
    red=0x84503f;sand=0xb7a88a;b.ground(star(),red,BRICK,.75,cordon=sand);b.breast(red,BRICK,sand,thick=2.3);b.floor(0x8d8471,PAVE);b.gate(sand,ASHLAR,pediment=True);b.piles()
    b.turret(-1.6,4.6,H-.05,11.6,4.1,3.9,red,BRICK);b.ring(-1.6,8.9,4.6,1,1,[(0,4.0),(.16,4.16),(.32,4.02)],[sand],0,20,MARBLE,sharp=True)
    b.ring(-1.6,11.5,4.6,1,1,[(0,3.92),(.12,4.35),(.22,4.35),(1.1,2.9),(2.0,1.35),(2.5,.42),(2.75,.12)],[sand,0x4f6157,0x4f6157],0,20,SLATE);b.ring(-1.6,14.2,4.6,.12,.12,[(0,1),(.2,1.1),(.34,.2)],[0xb0924e],1,8,MARBLE)
    for a in (-2.3,-1.57,-.85):b.window(-1.6+4.05*cos(a),7.4,4.6+4.05*sin(a),.6,.9,(cos(a),sin(a)),frame=sand);b.window(-1.6+3.98*cos(a),9.6,4.6+3.98*sin(a),.5,.7,(cos(a),sin(a)),frame=sand)
    b.house(5.6,14.6,1.6,8.2,2.5,2.1,tone(red,1.06),BRICK,0x3a4b3f,(0x9a5238,TILE,'双坡'),sand,sand);b.house(-14.4,-8.4,2.,7.6,2.2,1.8,0xb8a988,PLASTER,0x5b3a2e,(0x9a5238,TILE,'双坡'),sand,sand)
    # 阶梯山墙
    for x,z0,z1,h,rise in ((5.55,1.6,8.2,2.5,2.1),(14.65,1.6,8.2,2.5,2.1)):
        for k in range(5):w=(z1-z0)*.5*(1-k/5)+.3;b.slab(x-.16,x+.16,H+h-.1+k*rise/5,H+h+(k+1)*rise/5+.12,(z0+z1)/2-w,(z0+z1)/2+w,tone(red,1.06),BRICK,0,2.);b.slab(x-.2,x+.2,H+h+(k+1)*rise/5+.12,H+h+(k+1)*rise/5+.20,(z0+z1)/2-w-.04,(z0+z1)/2+w+.04,sand,MARBLE,1,3.)
    b.chimney(10.1,5.9,9.4,11.6);b.palisade([(-9,-8.2),(-14.5,-13.),(-19.6,-10.4),(-15.6,-6.)],H+.9,H+2.2);b.palisade([(9,-8.2),(14.5,-13.),(19.6,-10.4),(15.6,-6.)],H+.9,H+2.2)
    b.battery(0x3d4b66,look=None);b.clutter()

def english(b):
    """英国：照蒂尔伯里堡（1685 年大体完工）：壁垒外包砖（english-heritage.org.uk，Tilbury Fort）；水门约 1682 年，砖墙、南面贴石、
    柱子和王徽（british-history.ac.uk/rchme/essex/vol4/pp169-171）。皇家港的 Fort Charles 也是砖砌。白木板营房没查到出处。"""
    red=0x8a5a48;port_=0xc6bfae;b.ground(star(),red,BRICK,.6,cordon=port_);b.breast(red,BRICK,port_,thick=2.0);b.floor(0x8c8676,PAVE);b.ports(col=port_,skip=7.5)
    # 白石水门：两层，柱子、盾徽、弧形楣
    Z=-12.7;b.arch(-2.6,2.6,2.3,-1.4,2.6,5.2,Z,Z+.9,port_,ASHLAR,0x4b3a2b,PLANK)
    for s in sides:
        b.quad((s*2.6,-1.4,Z),(s*2.6,-1.4,-10.7),(s*2.6,5.2,-10.7),(s*2.6,5.2,Z),port_,ASHLAR,0,uv=lambda i,j,p:(p[2],p[1]),hint=(s,0,0),step=1.)
        for x in (1.55,2.25):b.tube([(s*x,.6,Z-.22),(s*x,2.6,Z-.22),(s*x,4.5,Z-.22)],[.25,.25,.21],port_,0,MARBLE,12);b.box(s*x,.1,Z-.2,.66,.5,.6,port_,0,MARBLE);b.box(s*x,4.5,Z-.2,.66,.26,.6,port_,0,MARBLE)
    b.slab(-3.0,3.0,4.76,5.25,Z-.62,-10.7,port_,MARBLE,0,2.)
    for k in range(4):b.slab(-2.1-.2*k,2.1+.2*k,-1.4,.62-.24*k,Z-.62-.42*(k+1),Z-.3,tone(port_,.92-.05*k),MARBLE,0,2.)
    b.slab(-1.7,1.7,H-.1,8.5,-11.75,-11.05,port_,ASHLAR,0,1.);b.slab(-1.95,1.95,8.5,8.72,-11.95,-10.9,port_,MARBLE,0,2.);b.ring(0,7.0,-11.82,.72,.10,[(0,.55),(.35,1),(.85,.95),(1.15,.4)],[0xb7a47c],0,12,MARBLE)
    for s in sides:b.sack(s*1.25,H+.35,-11.95,.9,port_)
    b.piles(6.6)
    # 塔楼：砖，白石转角，铅皮平顶加钟亭
    b.slab(-5.2,3.6,H-.05,11.2,1.3,8.2,red,BRICK,0,1.4);b.slab(-5.45,3.85,11.2,11.5,1.05,8.45,port_,MARBLE,0,2.4);b.slab(-5.3,3.7,8.75,8.92,1.2,8.3,port_,MARBLE,0,2.4)
    for x in (-5.2,3.6):
        for k in range(9):w=.85 if k%2 else .5;b.box(x-(w/2-.05)*(1 if x>0 else -1),H+.02+k*.53,1.3+.2,w,.5,.55,port_,0,MARBLE)
    for x in (-4.,-2.,.4,2.4):b.window(x,7.2,1.3,.7,1.1,(0,-1),frame=port_);b.window(x,9.3,1.3,.7,1.15,(0,-1),frame=port_)
    b.roof(-5.2,3.6,1.3,8.2,11.5,1.5,0x5d6468,SLATE,.1);b.ring(-.8,12.8,4.75,.55,.55,[(0,1),(.7,1)],[0xc9c3b4],0,8,PLANK,sharp=True);b.dome(-.8,4.75,13.35,.6,0x59656a,drum=.05,N=12,shape=.9)
    b.chimney(-4.2,6.6,11.3,13.6);b.chimney(2.8,6.6,11.3,13.6)
    b.house(6.4,14.6,1.8,8.2,2.5,1.7,0xb9b5a6,PLANK,0x3e4a40,(0x7d4a3a,TILE,'双坡'),0xc9c3b4,None);b.house(-14.4,-8.6,2.2,7.6,2.2,1.5,tone(red,1.05),BRICK,None,(0x7d4a3a,TILE,'四坡'),port_,port_);b.chimney(10.5,5.8,9.,11.4)
    b.battery(0x7a2d2a,crew=(0x7a2d2a,0x4c5568,0x8c7f68));b.clutter()

def vauban(b):
    """法国：照圣马罗 Fort Royal（今 Fort National，1691–92 年建）：花岗岩方石加毛石、高炮台开炮眼、中央一栋长屋、石板瓦
    （sites-vauban.org 的 Saint-Malo.pdf，pop.culture.gouv.fr/notice/merimee/IA35032906）。角上哨亭的年代没查到。"""
    g=0xaaa498;b.ground(star(),g,ASHLAR,.8,cordon=tone(g,1.06));b.breast(g,ASHLAR,tone(g,1.05),thick=2.0,top='石');b.floor(0x958f82,PAVE);b.gate(tone(g,1.05),ASHLAR,wide=5.0,pediment=True);b.piles();b.ports(col=tone(g,1.05),skip=7.5)
    sl=0x4d5866;w=0xc4b99f
    b.house(-6.2,6.2,1.0,8.3,3.6,3.0,w,PLASTER,0x5f6d74,(sl,SLATE,'四坡'),tone(g,1.05),g,every=2.05,p=.5,win=(.72,1.25),over=.3)
    for x in (-4.1,-1.4,1.4,4.1):b.slab(x-.5,x+.5,H+3.7,H+4.9,.95,1.9,w,PLASTER,0,1.4);b.window(x,H+3.85,.95,.55,.8,(0,-1),frame=tone(g,1.05));b.roof(x-.5,x+.5,.95,2.2,H+4.9,.42,sl,SLATE,.14,'双坡')
    b.chimney(-5.4,4.6,10.,14.1,w,PLASTER,g);b.chimney(5.4,4.6,10.,14.1,w,PLASTER,g)
    b.house(8.4,14.6,2.0,8.0,2.3,1.9,g,ASHLAR,0x5f6d74,(sl,SLATE,'四坡'),tone(g,1.05),None,p=.6);b.house(-14.4,-8.4,2.2,7.8,2.3,1.9,g,ASHLAR,None,(sl,SLATE,'四坡'),tone(g,1.05),None,p=.6)
    for s in sides:b.sentry(s*15.4,-16.35,tone(g,1.05))
    b.battery(0x56617a,crew=(0x56617a,0x9a917f,0x8c7f68));b.clutter()

def spanish(b):
    """西班牙：照哈瓦那 Real Fuerza（1577 年完工）：石灰岩墙、四角棱堡、1630 年代的钟塔（es.wikipedia.org/wiki/Castillo_de_la_Real_Fuerza_de_La_Habana）。
    圣胡安 El Morro 现在的样子约 1790 年才成，没有照画。礼拜堂和红瓦营房是按常见做法画的。旗用勃艮第十字（nps.gov/saju/faqs.htm）。"""
    c=0xb19c79;b.ground(star(),c,RUBBLE,1.0,cordon=tone(c,1.1));b.breast(c,RUBBLE,tone(c,1.12),top='石',thick=1.7);b.floor(0x9c8d72,PAVE);b.gate(tone(c,1.14),ASHLAR);b.piles()
    # 灯塔：圆，两层收分，顶上小灯亭
    b.turret(-3.6,4.8,H-.05,11.6,2.5,2.0,0xc4b698,PLASTER);b.ring(-3.6,11.55,4.8,1,1,[(0,2.0),(.1,2.35),(.24,2.35)],[tone(c,1.15)],0,18,MARBLE,sharp=True);b.crown(-3.6,4.8,11.95,2.15,tone(c,1.1),MARBLE,9,.5)
    b.ring(-3.6,11.8,4.8,1,1,[(0,.95),(1.2,.95)],[0xc4b698],0,10,PLASTER,sharp=True);b.dome(-3.6,4.8,12.95,1.0,0x9c4c36,drum=.05,shape=.8,N=10)
    for a in (-2.2,-1.2):b.window(-3.6+2.3*cos(a),8.2,4.8+2.3*sin(a),.5,.8,(cos(a),sin(a)))
    # 礼拜堂：山墙上开钟洞
    w=0xcfc7b4;b.house(1.2,6.6,1.6,8.2,3.3,1.5,w,PLASTER,None,(0xa05a3e,TILE,'双坡'),tone(c,1.12),tone(c,1.1),every=9);b.slab(2.4,5.4,H+3.2,H+5.9,1.5,2.0,w,PLASTER,0,1.);b.slab(2.2,5.6,H+5.9,H+6.1,1.4,2.1,tone(c,1.12),MARBLE,0,2.)
    for x in (3.3,4.5):b.window(x,H+4.4,1.5,.55,.95,(0,-1),bars=False,frame=tone(c,1.12));b.ring(x,H+4.5,1.42,.2,.12,[(0,1),(.25,.8),(.42,.3)],[0x7d6a3a],1,8,MARBLE)
    b.house(8.2,14.8,1.8,8.2,2.6,1.4,w,PLASTER,0x4d6450,(0xa05a3e,TILE,'四坡'),tone(c,1.12),tone(c,1.1));b.house(-14.4,-8.4,2.4,7.8,2.4,1.3,w,PLASTER,0x4d6450,(0xa05a3e,TILE,'四坡'),tone(c,1.12),tone(c,1.1))
    for s in sides:b.sentry(s*15.4,-16.35,tone(c,1.12),PLASTER,(w,PLASTER))
    b.battery(0x8a7a5a,hats=('帽','巾','帽','红帽','巾','帽'),crew=(0x8f7f5e,0x6c3b34,0x8c7f68));b.clutter();b.well(col=tone(c,1.1))

def portuguese(b):
    """葡萄牙：白灰墙、石头包角、瓜棱顶角亭。角亭取自贝伦塔（en.wikipedia.org/wiki/Belém_Tower），那座是裸石墙；白灰墙和堡里的教堂是按海外葡堡常见做法画的，没查到逐项出处。"""
    w=0xcdc5b2;st=0xa39884;b.ground(star(),w,PLASTER,.7,cordon=st);b.breast(w,PLASTER,st,top='石',thick=1.7);b.floor(0x9b9180,PAVE);b.gate(st,ASHLAR,pediment=True);b.piles()
    # 六个朝外的转角包石头
    for (x,z),(fx,fz) in zip(b.plan,b.foot):
        if abs(x)>15:
            for k in range(11):y=-.2+k*.52;t=1-(y+1.4)/6.82;X,Z=x+(fx-x)*t,z+(fz-z)*t;b.ring(X-.10*(1 if x>0 else -1),y,Z-.10*(1 if z>0 else -1),.44 if k%2 else .34,.44 if k%2 else .34,[(0,1),(.5,1)],[tone(st,.94+.05*(k%3))],0,6,MARBLE,sharp=True)
    r=0xa8583c;b.house(-4.2,4.2,1.0,8.4,4.0,1.9,w,PLASTER,None,(r,TILE,'双坡'),st,st,every=3,win=(.8,1.4))
    # 教堂正面：曲线山墙、玫瑰窗、一座钟塔
    prof=[(-4.4,0),(-4.4,4.2),(-3.6,4.5),(-3.0,5.3),(-1.9,5.7),(-1.3,6.5),(0,7.0),(1.3,6.5),(1.9,5.7),(3.0,5.3),(3.6,4.5),(4.4,4.2),(4.4,0)]
    b.mesh([[(x,H,.92),(x,H+y,.92)] for x,y in prof[1:-1]],w,PLASTER,0,uv=lambda i,j,p:(p[0],p[1]),hint=(0,0,-1));b.tube([(x,H+y,.95) for x,y in prof[1:-1]],[.13]*11,st,0,MARBLE,6);b.mesh([[(x,H+3.8,1.25),(x,H+y,1.25)] for x,y in prof[1:-1]],w,PLASTER,1,uv=lambda i,j,p:(p[0],p[1]),hint=(0,0,1))
    b.window(0,H+.02,.90,1.4,2.4,(0,-1),bars=False,frame=st);b.box(0,H+.04,.86,1.35,2.35,.08,0x5a4532,0,PLANK);b.ring(0,H+3.9,.86,.62,.06,[(0,.3),(.3,.9),(.62,1),(.95,.9),(1.24,.3)],[st],1,14,MARBLE)
    for x in (-2.6,2.6):b.window(x,H+2.4,.92,.6,1.1,(0,-1),frame=st)
    b.slab(4.3,6.7,H-.05,12.4,1.0,3.4,w,PLASTER,0,1.3);b.slab(4.15,6.85,12.4,12.6,.85,3.55,st,MARBLE,0,2.);b.window(5.5,10.8,1.0,.8,1.2,(0,-1),bars=False,frame=st);b.dome(5.5,2.2,12.55,1.1,w,PLASTER,.12,shape=.95,N=12)
    b.house(8.4,14.8,2.0,8.2,2.5,1.4,w,PLASTER,0x355a6b,(r,TILE,'四坡'),st,st);b.house(-14.4,-6.0,2.4,8.0,2.4,1.4,w,PLASTER,0x355a6b,(r,TILE,'四坡'),st,st)
    for s in sides:b.sentry(s*15.4,-16.35,st,PLASTER,(w,PLASTER),'尖',w)
    b.battery(0x3f5a4a,crew=(0x3f5a4a,0x8c7f68,0x6b3a34));b.clutter()

def company(b):
    """荷兰东印度公司：照开普敦好望堡（1666–79 年）：五角棱堡，门上八角钟塔 1684 年用黄红小砖砌
    （en.wikipedia.org/wiki/Castle_of_Good_Hope，odysseytraveller.com 的城堡一文）。墙刷成赭黄是现在的样子，1700 年是否已经刷黄没查到。"""
    o=0xbfa878;bl=0x7f8587;w=0xd0c8b4;b.ground(star(),o,PLASTER,.6,cordon=bl);b.breast(o,PLASTER,bl,thick=2.0);b.floor(0x7f8483,PAVE);b.piles()
    b.gate(bl,ASHLAR,wide=4.6,pediment=True)
    b.slab(-1.9,1.9,H-.05,11.4,-7.6,-4.6,o,PLASTER,0,1.3);b.slab(-2.1,2.1,11.4,11.62,-7.8,-4.4,bl,MARBLE,0,2.)
    b.ring(0,11.6,-6.1,1.05,1.05,[(0,1),(.25,1)],[w],0,8,MARBLE,sharp=True)
    for k in range(6):a=k*pi/3+.5;b.tube([(.85*cos(a),11.8,-6.1+.85*sin(a)),(.85*cos(a),13.1,-6.1+.85*sin(a))],[.09,.09],w,0,MARBLE,6)
    b.ring(0,12.1,-6.1,.32,.32,[(0,1),(.3,.8),(.5,.3)],[0x7d6a3a],0,10,MARBLE);b.dome(0,-6.1,13.05,1.05,0x5a6a66,drum=.04,shape=.75,N=8);b.window(0,8.6,-7.6,.8,1.3,(0,-1),frame=bl)
    # 总督房：两层，平顶檐，正中荷式山墙
    r=0x8f4c38;b.house(-6.4,6.4,1.4,8.4,4.2,2.0,w,PLASTER,0x3e5a48,(r,TILE,'四坡'),bl,bl,every=1.85,win=(.72,1.2))
    for x in (-5.5,-3.7,-1.8,1.8,3.7,5.5):b.window(x,H+2.85,1.4,.68,1.05,(0,-1),shut=0x3e5a48,frame=bl)
    G=[(-1.9,0),(-1.9,1.0),(-1.5,1.3),(-1.35,2.0),(-.8,2.3),(-.5,2.9),(0,3.05),(.5,2.9),(.8,2.3),(1.35,2.0),(1.5,1.3),(1.9,1.0),(1.9,0)]
    b.mesh([[(x,H+4.1,1.25),(x,H+4.1+y,1.25)] for x,y in G[1:-1]],w,PLASTER,0,uv=lambda i,j,p:(p[0],p[1]),hint=(0,0,-1));b.tube([(x,H+4.1+y,1.32) for x,y in G[1:-1]],[.10]*11,bl,0,MARBLE,6);b.window(0,H+4.8,1.25,.7,1.0,(0,-1),frame=bl)
    b.house(8.4,14.8,1.8,8.2,2.5,1.7,w,PLASTER,0x3e5a48,(r,TILE,'双坡'),bl,bl);b.house(-14.6,-8.4,2.0,8.0,2.4,1.7,w,PLASTER,0x3e5a48,(r,TILE,'双坡'),bl,bl)
    b.battery(0x3a4a68,crew=(0x3a4a68,0x8c7f68,0x5d6b56),look=None);b.clutter()

def ottoman(b):
    """奥斯曼：照达达尼尔的 Kilitbahir（1462–63 年建）：石墙夹砖、外墙约 7 米高、圆塔比墙略高
    （canakkalesavaslariansiklopedisi.com/kilitbahir-kalesi）。小礼拜殿的铅顶没查到出处。"""
    c=0xaca289;b.ground(rounds(),c,ASHLAR,.45,cordon=None);b.breast(c,ASHLAR,tone(c,1.05),top='石',y1=7.2,thick=1.0,merlon=(1.15,.55,.85,'方'));b.floor(0x958a76,PAVE);b.gate(tone(c,1.08),ASHLAR,wide=5.2,top=5.9);b.piles()
    for y in (1.6,3.6):q=b.batter*(1-(y+1.4)/6.82)+.02;d=offset(b.plan,q);b.girdle(d,offset(b.plan,q-.03),y,y+.34,0x8c5a48,BRICK,2.4,1)
    b.ports(3.6,7.5,col=tone(c,1.06))
    # 礼拜殿和宣礼塔
    w=0xc3bba6;lead=0x6f7a80;b.slab(-3.6,3.6,H-.05,10.0,1.4,8.2,w,ASHLAR,0,1.3);b.slab(-3.8,3.8,10.0,10.2,1.2,8.4,tone(w,1.05),MARBLE,0,2.);b.ring(0,10.1,4.8,1,1,[(0,3.3),(.9,3.3)],[w],0,12,ASHLAR,sharp=True);b.dome(0,4.8,10.9,3.05,lead,drum=.05,shape=.78)
    for x in (-2.3,0,2.3):
        b.arch(x-1.1,x+1.1,1.5,H,H+1.5,H+2.9,-.2,.4,w,ASHLAR) if x else b.arch(x-1.1,x+1.1,1.5,H,H+1.5,H+2.9,-.2,.4,w,ASHLAR,0x4b3a2b,PLANK);b.dome(x,.6,H+2.85,.98,lead,drum=.02,shape=.7,N=12,finial=lead)
    b.slab(-3.6,3.6,H+2.8,H+2.95,-.3,1.5,tone(w,1.05),MARBLE,0,2.);b.window(-2.,8.3,1.4,.6,1.0,(0,-1));b.window(2.,8.3,1.4,.6,1.0,(0,-1))
    b.turret(4.9,3.0,H-.05,12.2,.78,.66,w,ASHLAR,4,12);b.ring(4.9,12.0,3.0,1,1,[(0,.66),(.25,1.0),(.75,1.0)],[tone(w,1.05)],0,12,MARBLE,sharp=True);b.ring(4.9,12.7,3.0,1,1,[(0,.5),(.9,.5),(.92,.62),(1.85,.06)],[w,lead,lead],0,10,MARBLE,sharp=True)
    b.house(8.4,14.8,1.8,8.2,2.5,1.2,w,PLASTER,None,(0x9c5a40,TILE,'四坡'));b.house(-14.6,-7.6,2.0,8.0,2.4,1.2,w,PLASTER,None,(0x9c5a40,TILE,'四坡'))
    b.battery(0x7a3330,('缠头','缠头','缠头','红帽','缠头','缠头'),(0x2f5a63,0x7a3330,0x8c7f4a),0x7b6638,legs=0x6a5a44);b.clutter('箱袋桶')

def barbary(b):
    """北非：照阿尔及尔灯塔堡 Bordj el-Fanar：立在礁石上，1541 年建八角灯塔，墙顶有垛口（algeroisementvotre.free.fr，alger-roi.fr；垛口是 1830 年的描述）。刷白没查到当时记载。"""
    w=0xcfc8b6;t=0xb39c74;b.ground(rounds(),t,RUBBLE,.55,cordon=None);b.breast(w,PLASTER,w,top='石',y1=7.2,thick=1.0,merlon=(.95,.50,.95,'圆'),capm=PLASTER);b.floor(0xa39578,PAVE);b.gate(0xb9a47c,ASHLAR,wide=5.0,top=5.9);b.piles()
    d=offset(b.plan,.27);b.girdle(d,offset(b.plan,.03),2.6,5.42,w,PLASTER,1.4)
    b.slab(-6.4,2.2,H-.05,10.2,1.6,8.4,w,PLASTER,0,1.3);b.slab(-6.55,2.35,10.2,10.42,1.45,8.55,0x4c7360,TILE,0,2.);b.slab(-6.4,2.2,10.4,11.0,1.6,2.0,w,PLASTER,0,2.);b.dome(-2.1,5.2,10.4,1.9,w,PLASTER,.5)
    for x in (-5.,-3.,-1.,1.):b.window(x,8.2,1.6,.55,.95,(0,-1),frame=0xb9a47c)
    b.window(-2.1,H,1.55,1.3,1.9,(0,-1),bars=False,frame=0xb9a47c);b.box(-2.1,H+.02,1.52,1.25,1.85,.08,0x4c6f74,0,PLANK)
    b.ring(4.8,H-.05,3.2,1,1,[(0,1.55),(1.6,1.5),(5.6,1.25)],[w],0,8,PLASTER,sharp=True);b.ring(4.8,11.9,3.2,1,1,[(0,1.25),(.16,1.7),(.34,1.7)],[0xb9a47c],0,8,MARBLE,sharp=True);b.ring(4.8,10.9,3.2,1,1,[(0,1.33),(.55,1.31)],[0x4c7360],0,8,TILE,sharp=True)
    b.ring(4.8,12.2,3.2,1,1,[(0,.85),(1.15,.80)],[0xb8a878],0,8,GLASS,sharp=True);b.ring(4.8,13.3,3.2,1,1,[(0,1.05),(.5,.6),(.85,.08)],[0x4c7360],0,8,TILE);b.window(4.8,9.0,1.95,.5,.9,(0,-1),frame=0xb9a47c)
    b.house(8.2,14.8,1.8,8.2,2.6,.5,w,PLASTER,None,None,0xb9a47c,None);b.house(-14.6,-8.0,2.2,8.0,2.4,.5,w,PLASTER,None,None,0xb9a47c,None)
    b.battery(0x8c6a3a,('缠头','缠头','红帽','红帽','布','缠头'),(0xb9ad95,0x7a3330,0x4c6f74),0x7b6638,0x8b5f40,0x9a8c72);b.clutter('箱袋桶');b.well(6.9,-5.4,0xb9a47c)

def arab(b):
    """阿拉伯、波斯湾、东非：土黄墙、大圆塔、尖垛子。圆塔取自尼兹瓦堡（1650–60 年代，en.wikipedia.org/wiki/Nizwa_Fort）；
    马斯喀特 Jalali 现在的两座圆塔是 1749 年以后加的，没有当作依据。"""
    e=0xb3976a;b.ground(rounds(5.8,False),e,RUBBLE,.9,cordon=None);b.breast(e,EARTH,e,top='石',y1=7.15,thick=.95,merlon=(.82,.28,.95,'尖'),capm=EARTH);b.floor(0xa08a66,EARTH);b.gate(tone(e,1.08),EARTH,wide=4.6,top=5.9);b.piles(rope_=False)
    d=offset(b.plan,.50);b.girdle(d,offset(b.plan,.03),2.2,5.42,e,EARTH,1.4)
    b.turret(2.2,4.7,H-.05,12.6,3.9,3.3,tone(e,1.05),EARTH);b.crown(2.2,4.7,12.75,3.3,tone(e,1.05),EARTH,14,.95,'尖')
    for a in (-2.4,-1.9,-1.3,-.7):b.window(2.2+3.6*cos(a),9.8,4.7+3.6*sin(a),.42,.8,(cos(a),sin(a)),bars=False,frame=tone(e,1.12))
    b.turret(-10.6,4.6,H-.05,10.4,3.3,2.9,tone(e,1.02),EARTH);b.crown(-10.6,4.6,10.5,2.9,tone(e,1.02),EARTH,12,.8,'尖')
    b.house(-6.2,-2.2,2.0,8.0,3.0,.6,tone(e,1.1),EARTH,None,None,tone(e,1.15),None,win=(.5,.8));b.house(8.2,14.6,2.0,8.0,2.8,.6,tone(e,1.1),EARTH,None,None,tone(e,1.15),None,win=(.5,.8))
    # 晒台上搭的棕榈棚
    for x in (9.2,13.6):
        for z in (3.,7.):b.rod((x,9.1,z),(x,10.6,z),.10,0x5c4a39,0)
    b.roof(9.2,13.6,3.,7.,10.55,.35,0x8f7a4e,THATCH,.4,'双坡')
    b.battery(0xb9ad95,('缠头',)*6,(0xb9ad95,0x7a5a3a,0x4a5a63),0x7b6638,0x7d5236,0xb0a58d);b.clutter('袋桶');b.well(6.6,-4.8,tone(e,1.1))

def chinese(b):
    """清初海防：石墙、女墙、城门楼，取自福建崇武城（1387 年建，康熙年间大修，花岗岩墙高约 7 米，maigoo.com/citiao/137865.html，出处一般）。上半截三合土和号旗没查到逐项出处；虎门炮台 1717 年才建，没有照画。"""
    g=0x9d968a;m=0xb2a68e;b.ground(block(17,11.2,2.2),g,ASHLAR,.55,3.0,cordon=None);p=b.plan;b.girdle(offset(p,.10),p,3.0,5.55,m,EARTH,1.35);b.y1=5.42
    b.breast(0x82807a,BRICK,0x74726c,top='石',y1=7.25,thick=1.1,merlon=(1.5,.42,.85,'方'),capm=BRICK);b.floor(0x8f897c,PAVE);b.gate(tone(g,1.05),ASHLAR,wide=5.4,top=5.6,door=0x5b2b22);b.piles(rope_=False)
    r=0x5a5e5d;red=0x74302a;w=0xc2b9a5
    # 城楼：下层红柱回廊，上层木格窗，灰筒瓦翘角
    b.slab(-5.2,5.2,H-.05,H+.45,.9,8.4,g,ASHLAR,0,1.6);b.slab(-4.0,4.0,H+.4,H+3.2,2.0,7.6,w,PLASTER,0,1.4)
    for x in (-4.8,-2.4,0,2.4,4.8):
        for z in (1.3,8.1):b.tube([(x,H+.45,z),(x,H+3.1,z)],[.17,.16],red,0,MARBLE,10);b.ring(x,H+.44,z,.26,.26,[(0,1),(.14,.85)],[g],1,10,MARBLE)
    for x in (-3.6,-1.2,1.2,3.6):b.box(x,H+2.62,1.3,2.3,.30,.12,red,1,PLANK)
    for x in (-2.6,2.6):b.window(x,H+1.0,2.0,1.6,1.4,(0,-1),frame=red,bars=True)
    b.box(0,H+.45,1.95,1.7,2.2,.1,red,0,PLANK)
    b.roof(-4.6,4.6,1.4,8.0,H+3.05,1.25,r,TILE,.85,'四坡',1.35,.55)
    b.slab(-3.0,3.0,H+3.6,H+5.55,3.1,6.6,red,PLANK,0,1.4)
    for x in (-2.1,-.7,.7,2.1):b.window(x,H+4.2,3.1,.95,.95,(0,-1),frame=0x8a4a38)
    b.roof(-3.0,3.0,3.1,6.6,H+5.5,1.75,r,TILE,.95,'歇山',1.4,.6,(.17,0x6b6e6a),(red,PLANK))
    b.house(8.0,14.6,2.2,7.8,2.3,1.3,w,PLASTER,None,(r,TILE,'双坡'),0x6f3b30,g,door=red,p=1.25,cornice=False);b.house(-14.6,-8.0,2.2,7.8,2.3,1.3,w,PLASTER,None,(r,TILE,'双坡'),0x6f3b30,g,door=red,p=1.25,cornice=False)
    # 两侧插的号旗、火药缸
    for s in sides:
        for k in range(3):
            X=s*(8.4+2.6*k);b.rod((X,H,-7.0),(X,H+4.6,-7.0),.07,0x5a4633,0);b.sail(lambda u,v,X=X:(X+u*1.5,H+4.5-v*1.15*(1-u*.85),-7.0+.10*sin(5*u)),5,2,(0x8f3a2c,0xa98a3c,0x3f5f55)[k],FLAG)
    b.battery(0x35506b,('笠',)*6,(0x35506b,0x7a3a30,0x6f6a55),0x4a4438);b.clutter('袋桶')
    for x in (5.6,6.4,7.1):b.jar(x,H,-3.4,1.3)

def korean(b):
    """朝鲜：照江华岛望洋墩（1679 年）：花岗石块逐层内收，方形，每边约 32 米，朝海一面开炮位
    （dh.aks.ac.kr，망양돈대）。墩里的亭子没查到，是为了挂旗和冒烟画的；1700 年没有石门楼，也没画。"""
    g=0xa39c8d;b.ground(block(17,11.2,4.2,1.2),g,RUBBLE,.7,cordon=None);b.breast(0x8b8579,BRICK,0x7a756b,top='石',y1=7.25,thick=1.0,merlon=(1.3,.38,.80,'方'),capm=BRICK);b.floor(0x8f8a72,EARTH);b.gate(tone(g,1.05),ASHLAR,Z=-12.9,wide=5.0,top=5.6,door=0x4b2f26);b.piles(rope_=False)
    r=0x56595a;red=0x7d3a30;green=0x3f6457
    # 望楼：开敞的八柱亭，丹青梁枋
    b.slab(-4.6,4.6,H-.05,H+.7,1.0,8.2,g,RUBBLE,0,1.6)
    for x in (-3.9,-1.3,1.3,3.9):
        for z in (1.7,7.5):b.tube([(x,H+.7,z),(x,H+3.5,z)],[.18,.17],red,0,MARBLE,10);b.ring(x,H+.68,z,.3,.3,[(0,1),(.16,.8)],[g],1,8,MARBLE)
    for z in (1.7,7.5):b.box(0,H+3.05,z,8.2,.36,.16,green,0,PLANK);b.box(0,H+3.42,z,8.6,.16,.30,red,1,PLANK)
    for x in (-3.9,3.9):b.box(x,H+3.05,4.6,.16,.36,5.9,green,0,PLANK)
    b.box(0,H+.7,4.6,8.4,.12,6.4,0x7a6246,0,DECK)
    for x in (-3.9,-1.3,1.3):b.box(x+1.3,H+1.45,1.7,2.3,.08,.08,red,1,PLANK);b.box(x+1.3,H+1.05,1.7,2.3,.06,.06,red,2,PLANK)
    b.roof(-4.1,4.1,1.5,7.7,H+3.55,2.6,r,TILE,1.1,'歇山',1.4,.55,(.18,0xb9b3a4),(0xb9ac90,PLASTER))
    b.house(8.0,14.6,2.4,7.6,2.1,1.5,0xb5a88c,EARTH,None,(0x9a8557,THATCH,'四坡'),0x6b523c,None,cornice=False,p=.8);b.house(-14.6,-8.0,2.4,7.6,2.1,1.3,0xb8ad98,PLASTER,None,(r,TILE,'双坡'),0x6b523c,g,cornice=False,p=1.25)
    b.battery(0x8f8a78,('笠','布','笠','笠','布','笠'),(0xb9b2a0,0x36506a,0xb9b2a0),0x4a4438);b.clutter('袋桶')
    for x in (5.6,6.4,7.1):b.jar(x,H,-3.4,1.3,0x5a3a2a)

def japanese(b):
    """日本：长崎港口的番所炮台。1648 年番所改为正式建筑并设炮台（city.nagasaki.lg.jp/page/1083.html）；
    1690 年代 Kaempfer 亲见两处番所隔港相对、围着木栅（archive.org，historyofjapanto02kaem）。
    石垣的样子、屋顶料没查到，按当时一般做法。现存的石台场多属 1808 年以后，没有照画。"""
    g=0x8e8b82;wd=0x5d4d3d;b.ground(block(17,11.2,2.0),g,RUBBLE,1.7,5.5,1.7,cordon=None,stones=(140,0x827e74));b.breast(wd,PLANK,0x4a3d31,top='石',y1=7.35,thick=.9,capm=PLANK);b.floor(0x9a917c,EARTH);b.piles(rope_=False)
    back=[(16.5,-7),(16.5,9.2),(14.6,10.7),(-14.6,10.7),(-16.5,9.2),(-16.5,-7)];b.palisade(back,H-.2,H+2.7,0x6d5a45)
    for y in (H+1.1,H+2.0):b.tube([(x,y,z*.985) for x,z in back],[.07]*6,0x4a3d31,1,SPAR,5,caps=False)
    for k in range(9):b.slab(-2.2,2.2,-1.4,5.7-.66*k,-11.6-.46*(k+1),-11.0,tone(g,1.06-.02*k),MARBLE,0,1.6)
    for s in sides:b.tube([(s*2.0,5.6,-11.3),(s*2.0,H+3.3,-11.3)],[.19,.17],0x4a3d31,0,SPAR,8)
    b.box(0,H+2.9,-11.3,5.4,.30,.26,0x4a3d31,0,PLANK);b.box(0,H+2.35,-11.3,4.2,.18,.18,0x4a3d31,1,PLANK)
    k_=0x54585b;w=0xbdb6a6;br=0x43382f
    # 番所：板墙白壁，瓦顶；上头一间望楼
    b.slab(-5.4,3.0,H-.05,H+.6,1.0,8.4,g,RUBBLE,0,1.4);b.slab(-4.8,2.4,H+.5,H+3.2,1.6,7.8,w,PLASTER,0,1.3);b.slab(-4.88,2.48,H+.5,H+1.7,1.52,7.88,br,PLANK,0,1.6)
    for x in (-4.8,-3.0,-1.2,.6,2.4):b.rod((x,H+.5,1.55),(x,H+3.2,1.55),.15,br,0,round_=False)
    b.roof(-4.8,2.4,1.6,7.8,H+3.1,1.25,k_,TILE,.9,'四坡',1.15,.22);b.slab(-3.2,.8,H+3.7,H+5.5,2.9,6.6,wd,PLANK,0,1.3);b.roof(-3.2,.8,2.9,6.6,H+5.45,1.6,k_,TILE,.75,'歇山',1.15,.22,(.17,0x6b7074),(wd,PLANK))
    for x in (-3.9,.0+1.5):b.window(x,H+1.95,1.52,1.3,.8,(0,-1),frame=br)
    for x in (-2.3,-1.2,-.1):b.window(x,H+4.3,2.9,.85,.7,(0,-1),bars=False,frame=br)
    b.box(-1.2,H+.52,1.45,1.5,1.9,.1,br,0,PLANK)
    b.house(5.4,14.6,2.0,8.0,2.3,1.9,wd,PLANK,None,(k_,TILE,'双坡'),0x4a3d31,g,cornice=False,p=1.1,win=(.9,.8),every=1.7);b.house(-14.6,-7.6,2.4,7.8,2.2,1.9,w,PLASTER,None,(0x7d6b4c,THATCH,'四坡'),0x54483c,None,cornice=False)
    # 藩的幕：炮位后头拉一道
    for x0,x1 in ((-11.,-3.),(3.,11.)):
        b.sail(lambda u,v,a=x0,c=x1:(a+(c-a)*u,H+1.75-v*1.4-.10*sin(pi*((u*4)%1)),-5.2+.07*sin(17*u)),16,3,0xb9b4a8,CLOTH)
        for k in range(5):x=x0+(x1-x0)*k/4;b.rod((x,H,-5.25),(x,H+1.95,-5.25),.06,0x5a4633,1)
        for k in range(4):x=x0+(x1-x0)*(k+.5)/4;b.ring(x,H+.72,-5.31,.30,.02,[(0,.35),(.12,.8),(.3,1),(.48,.8),(.6,.35)],[0x2b3040],1,12,MARBLE)
    b.battery(0x2f3d55,('笠','布','笠','布','布','笠'),(0x2f3d55,0x4a4f48,0x6b5a45),0x57492f,legs=0x4a4a50);b.clutter('袋桶')

def ryukyu(b):
    """琉球：那霸港口的三重城、屋良座森城，1546 年前后建，琉球石灰岩砌在海里，长堤连岸，架小炮封港
    （en.wikipedia.org/wiki/Mie_Castle，ja.wikipedia.org/wiki/屋良座森城）。墙高、炮眼、房子没查到；望楼是 1879 年后才有，没画。"""
    c=0xb5ac98;b.ground(block(17,11.2,5.0,1.6),c,RUBBLE,1.5,5.42,1.5,cordon=None,stones=(170,0x9a927f));b.breast(c,RUBBLE,tone(c,1.05),top='石',y1=7.3,thick=1.7,capm=RUBBLE);b.floor(0xa39b88,PAVE);b.gate(tone(c,1.05),RUBBLE,Z=-13.2,wide=5.2,top=5.7,door=0x3a2f27);b.piles(rope_=False)
    r=0x6b645b;w=0x7a6347;b.slab(-4.8,2.8,H-.05,H+.8,1.0,8.4,c,RUBBLE,0,1.4)
    for x in (-4.3,-2.4,-.5,1.4,2.4):
        for z in (1.5,7.9):b.tube([(x,H+.8,z),(x,H+3.4,z)],[.13,.12],0x6b4a34,0,SPAR,8)
    b.slab(-3.6,1.6,H+.8,H+3.4,2.6,7.0,w,PLANK,0,1.3);b.roof(-4.2,2.2,1.6,7.8,H+3.4,2.9,r,TILE,.9,'四坡',1.12,.18,(.17,0xa39b88))
    for x in (-2.6,.6):b.window(x,H+1.5,2.6,1.1,.9,(0,-1),frame=0x6b4a34)
    b.house(6.6,14.4,2.4,7.8,2.1,1.9,w,PLANK,None,(0x8b7549,THATCH,'四坡'),0x5c4937,c,cornice=False,p=.85);b.house(-14.4,-7.4,2.4,7.8,2.0,1.9,w,PLANK,None,(0x8b7549,THATCH,'四坡'),0x5c4937,c,cornice=False,p=.85)
    # 船旗杆下的石香炉和祷告处
    b.slab(5.0,6.0,H,H+.5,-3.6,-3.0,c,MARBLE,1,1.);b.battery(0x4a5f6b,('巾','布','笠','布','巾','笠'),(0x4a5f6b,0x8c7a50,0x6b5a45),0x57492f,legs=0x5a5548);b.clutter('袋桶')
    for x in (-8.4,-7.6):b.jar(x,H,-4.6,1.4)

def stockade(b):
    """南洋、马达加斯加的土垒木栅：两道大木栅加土台，取自 1637–38 年棉兰老 Lamitan、苏禄 Jolo 的记载（gutenberg.org/files/38748）。那两处当时已被攻下，只当类型参考；屋子是当地高脚棕榈屋。"""
    e=0x86704f;b.ground(block(17,11.2,3.4,1.0),e,EARTH,1.5,4.9,1.25,toe=False,cordon=None,stones=(90,0x7d7464));b.y1=5.42;p=b.plan;b.girdle(p,p,4.9,5.6,e,EARTH,1.5,1)
    # 护坡的木桩和横木
    q=offset(p,1.62);b.palisade([*q,q[0]],-1.6,2.1,0x5f4c38,.42);t=offset(p,1.42)
    for y in (.8,1.6):b.tube([(x,y,z) for x,z in (*t,t[0])],[.09]*(len(t)+1),0x4d3d2d,1,SPAR,5,caps=False)
    b.breast(e,EARTH,tone(e,.9),y1=7.35,thick=2.2,capm=EARTH,lawn_=0x565a34);b.floor(0x8b7654,EARTH)
    back=[(16.4,-7),(16.4,8.4),(13.4,10.6),(-13.4,10.6),(-16.4,8.4),(-16.4,-7)];b.palisade(back,H-.4,H+2.9)
    # 木头水门和栈桥
    for s in sides:b.tube([(s*1.7,-1.6,-13.2),(s*1.7,6.8,-13.2)],[.22,.18],0x5c4937,0,SPAR,8);b.tube([(s*1.7,-1.6,-15.6),(s*1.7,1.7,-15.6)],[.17,.15],0x5c4937,0,SPAR,7)
    b.tube([(-2.4,6.3,-13.2),(2.4,6.3,-13.2)],[.17,.17],0x5c4937,0,SPAR,7);b.box(0,.85,-14.2,3.4,.12,3.2,0x7a6246,0,DECK);b.box(0,-.2,-12.7,3.2,5.6,.2,0x4b3a2b,0,PLANK)
    th=0x8b7549
    def stilt(x0,x1,z0,z1,y,h,rise,kind='四坡'):
        for x in (x0+.2,(x0+x1)/2,x1-.2):
            for z in (z0+.2,z1-.2):b.tube([(x,H-.1,z),(x,y+h,z)],[.13,.12],0x5c4937,0,SPAR,6)
        b.box((x0+x1)/2,y-.12,(z0+z1)/2,x1-x0+.5,.14,z1-z0+.5,0x7a6246,0,DECK);b.slab(x0+.15,x1-.15,y,y+h,z0+.15,z1-.15,0x927b50,CANE,0,1.6);b.roof(x0,x1,z0,z1,y+h,rise,th,THATCH,.85,kind,.9,ridge=(.16,tone(th,.8)),cheek=(0x8a744c,CANE))
        n=max(2,round((x1-x0)/2.4))
        for i in range(n):b.window(x0+(x1-x0)*(i+.5)/n,y+.7,z0+.15,.8,.75,(0,-1),bars=False,frame=0x5c4937)
    stilt(-5.6,2.4,1.4,8.0,H+1.0,2.3,2.8);stilt(7.0,14.2,2.0,8.0,H+.6,1.8,2.1);stilt(-14.4,-8.2,2.4,7.8,H+.6,1.8,2.1,'双坡')
    b.rod((-3.0,H,1.1),(-3.0,H+1.05,.1),.10,0x5c4937,1)
    for k in range(5):b.rod((-3.5,H+.2+k*.18,.2+k*.18),(-2.5,H+.2+k*.18,.2+k*.18),.06,0x6b5640,1)
    # 望楼
    for x in (4.2,5.8):
        for z in (4.6,6.2):b.tube([(x+(.35 if x<5 else -.35)*-1,H-.1,z+(.3 if z<5 else -.3)*-1),(x,11.4,z)],[.13,.10],0x5c4937,0,SPAR,6)
    b.box(5.0,11.3,5.4,2.3,.12,2.3,0x7a6246,0,DECK);b.roof(4.1,5.9,4.5,6.3,12.7,1.4,th,THATCH,.45);[b.rod((x,11.3,z),(x,12.75,z),.09,0x5c4937,0) for x in (4.1,5.9) for z in (4.5,6.3)]
    b.battery(0x7a3a30,('布','布','笠','笠','布','布'),(0x7a3a30,0x3a5a55,0x8a7440),0x7b6638,0x7d5236,0x5a4a3c);b.clutter('袋桶')
    for x in (3.2,3.9):b.jar(x,H,-3.2,1.3)

def nordic(b):
    """瑞典、丹麦、挪威：照哥德堡外的 Nya Älvsborg（1653 年动工）：又高又厚的灰石墙、部分墙段上下两层炮眼、墙顶土胸墙、
    正中方塔包铅顶、门在塔下（sv.wikipedia.org/wiki/Nya_Älvsborg）。塔的年代有 1686 和 1691–1709 两说，1700 年可能还没完工。"""
    g=0x8f8c86;st=0xb0aa9c;b.ground(star(),g,RUBBLE,.7,cordon=st);b.breast(g,RUBBLE,st,thick=2.3,lawn_=0x4c5434);b.floor(0x8a867b,PAVE);b.ports(col=st,skip=7.5);b.gate(st,ASHLAR,wide=4.8,pediment=True);b.piles()
    w=0xb5aa92;ld=0x67757a
    b.slab(-3.4,3.4,H-.05,11.6,1.6,8.2,g,RUBBLE,0,1.4);b.slab(-3.6,3.6,11.6,11.85,1.4,8.4,st,MARBLE,0,2.);b.roof(-3.4,3.4,1.6,8.2,11.85,1.5,ld,SLATE,.12,'四坡',.6);b.ring(0,13.1,4.9,1.,1.,[(0,1.05),(.06,.85),(.62,.85)],[ld,0xb5aa92],0,8,PLANK,sharp=True);b.ring(0,13.7,4.9,1,1,[(0,1.),(.25,.75),(.5,.2),(.62,.05)],[ld],0,8,SLATE)
    for x in (-2.1,0,2.1):b.window(x,9.6,1.6,.55,.95,(0,-1),frame=st)
    b.window(0,H,1.55,1.4,2.2,(0,-1),bars=False,frame=st);b.box(0,H+.02,1.52,1.35,2.15,.08,0x4a3a2d,0,PLANK)
    red=0x7c3f34;b.house(5.4,14.6,1.8,8.2,2.4,2.0,red,PLANK,0xb7ad98,(0x6d5a4d,TILE,'双坡'),0xb7ad98,g);b.house(-14.6,-5.4,2.0,8.0,2.4,2.0,w,PLASTER,0x4b5a4e,(0x6d5a4d,TILE,'双坡'),st,g)
    for x in (8.,12.):b.chimney(x,5.,9.6,11.2)
    b.chimney(-10.,5.,9.6,11.2);b.battery(0x3f5578,crew=(0x3f5578,0x8c7f68,0x5b4a3a));b.clutter()

def indian(b):
    """印度沿海：圆棱堡一圈，取自 Murud-Janjira 海堡（红土石、石灰，圆棱堡十九座以上，en.wikipedia.org/wiki/Murud-Janjira）。角亭和礼拜殿是按莫卧儿常见样子画的。"""
    l=0x86553f;b.ground(rounds(),l,ASHLAR,.6,cordon=None);b.breast(l,ASHLAR,tone(l,1.08),top='石',y1=7.2,thick=1.1,merlon=(1.0,.22,.95,'尖'),capm=ASHLAR);b.floor(0x96755a,PAVE);b.gate(0xb09a78,ASHLAR,wide=5.4,top=5.9);b.piles(rope_=False);b.ports(3.8,7.5,col=0xa58c6c)
    w=0xc6baa2
    def pavilion(x,z,y,r,h=1.7):
        b.ring(x,y,z,1,1,[(0,r*1.15),(.18,r*1.15)],[0xb09a78],0,8,MARBLE,sharp=True)
        for k in range(8):a=pi/8+k*pi/4;b.tube([(x+r*.9*cos(a),y+.18,z+r*.9*sin(a)),(x+r*.9*cos(a),y+h,z+r*.9*sin(a))],[.10,.09],w,0,MARBLE,6)
        b.ring(x,y+h,z,1,1,[(0,r*1.0),(.12,r*1.4),(.20,r*1.4),(.26,r*1.0)],[w],0,8,MARBLE,sharp=True);b.dome(x,z,y+h+.2,r,w,MARBLE,.10,shape=1.05,N=14)
    b.slab(-5.4,4.4,H-.05,9.9,1.4,8.2,w,PLASTER,0,1.4);b.slab(-5.9,4.9,9.7,9.86,.9,8.7,0xb09a78,MARBLE,0,2.);b.slab(-5.4,4.4,9.9,10.5,1.4,1.7,w,PLASTER,0,2.);b.slab(-5.4,4.4,9.9,10.5,7.9,8.2,w,PLASTER,0,2.)
    for x in (-3.9,-1.7,.6,2.8):b.arch(x-1.1,x+1.1,1.4,H,H+1.7,H+3.2,1.1,1.5,w,PLASTER)
    pavilion(-.5,4.8,10.2,1.45,1.9);pavilion(-4.4,2.6,9.95,.8,1.3);pavilion(3.4,2.6,9.95,.8,1.3)
    b.house(7.6,14.8,1.8,8.2,2.5,1.5,w,PLASTER,None,(0x965a40,TILE,'四坡'),0xb09a78,None,p=1.15,over=.7);b.house(-14.6,-7.4,2.0,8.0,2.4,1.5,0x8f7852,CANE,None,(0x8b7549,THATCH,'四坡'),0x6b5640,None,cornice=False)
    b.battery(0xb06a34,('缠头',)*6,(0xb06a34,0xb9ad95,0x3f6a62),0x7b6638,0x7d5236,0xb9ad95);b.clutter('袋桶');b.well(6.0,-4.6,0xb09a78)

# 每种样式：旗杆立在哪儿；投到地上的影子用几块方盒代替（x,z,宽,深,脚,高）
MODELS={'威尼斯':(venice,(0,13.2,4.6),[(0,4.6,13.2,8.1,6,7.1),(11.7,4.9,6,6.8,6,4)]),'砖土堡':(baltic,(-1.6,14.0,4.6),[(-1.6,4.6,7.4,7.4,6,6),(10.1,4.9,9,6.6,6,4)]),
 '北欧':(nordic,(0,14.0,4.9),[(0,4.9,6.8,6.6,6,6.5),(10,5,9,6.4,6,3.6)]),'英国':(english,(2.6,12.6,4.8),[(-.8,4.7,8.8,6.9,6,6),(10.5,5,8,6.4,6,3.6)]),'沃邦':(vauban,(0,12.8,4.6),[(0,4.6,12.4,7.3,6,5),(11.5,5,6,6,6,3.4)]),
 '西班牙':(spanish,(-3.6,13.6,4.8),[(-3.6,4.8,4.4,4.4,6,7),(5,5,14,6.4,6,3.4)]),'葡萄牙':(portuguese,(0,13.2,1.2),[(0,4.7,8.4,7.4,6,6),(5.5,2.2,2.4,2.4,6,7)]),'荷兰公司':(company,(0,14.2,-6.1),[(0,4.9,12.8,7,6,5.4),(0,-6.1,3.8,3,6,7)]),
 '奥斯曼':(ottoman,(-2.9,10.0,7.4),[(0,4.8,7.2,6.8,6,6),(4.9,3,1.5,1.5,6,8)]),'北非':(barbary,(4.8,14.2,3.2),[(-2.1,5,8.6,6.8,6,4.6),(4.8,3.2,2.4,2.4,6,7.5)]),'阿拉伯':(arab,(2.2,12.4,4.7),[(2.2,4.7,7,7,6,7),(-10.6,4.6,6,6,6,4.6)]),
 '印度':(indian,(-4.4,12.9,2.6),[(-.5,4.8,9.8,6.8,6,4.5),(11.2,5,7.2,6.4,6,3.4)]),'中国':(chinese,(5.6,6.4,.4),[(0,4.7,9.2,6.6,6,5.6),(11.3,5,6.6,5.6,6,3.2)]),'朝鲜':(korean,(5.6,6.4,.4),[(0,4.6,9.4,7.4,6,5.6),(11.3,5,6.6,5.2,6,3)]),
 '日本':(japanese,(3.6,6.4,.6),[(-1.2,4.6,6.4,6,6,6.6),(10,5,9.2,6,6,3.4)]),'琉球':(ryukyu,(4.4,6.4,.8),[(-1,4.7,8,7,6,5.6),(10.5,5,8,5.6,6,3.4)]),'土栅':(stockade,(5.0,13.9,5.4),[(-1.6,4.7,8,6.6,7,4),(10.6,5,7.2,6,6,3)])}
英,法,西,葡,圣马可,荷,丹,瑞典,汉萨,热那亚,土,巴巴里,阿曼,清,朝,日,土王,拉古札,琉球=range(19)
W=(1,1,1)
SITES=dict([(k,(m,t,f)) for m,t,f,ks in [
 ('英国',W,英,(0,1,64,72)),('英国',(1.10,1.08,1.02),英,(45,78)),('砖土堡',W,荷,(2,88)),('砖土堡',(1.06,1.02,.94),西,(3,)),('砖土堡',(.92,.93,.95),汉萨,(5,6)),('砖土堡',(1.04,1.03,1.0),瑞典,(10,)),
 ('北欧',W,瑞典,(7,)),('北欧',(.94,.97,1.02),丹,(8,)),('北欧',(1.06,1.04,.98),丹,(9,)),('沃邦',W,法,(4,90)),('沃邦',(1.14,1.02,.90),法,(16,)),('沃邦',(1.06,.98,.86),法,(71,)),
 ('西班牙',(1.08,.98,.86),西,(12,13,14,31)),('西班牙',(1.0,1.02,1.06),热那亚,(15,)),('西班牙',(1.18,1.17,1.10),拉古札,(23,)),('西班牙',(1.16,1.10,.96),西,(17,)),('西班牙',(1.10,.96,.76),西,(91,)),
 ('西班牙',(.98,1.0,1.02),西,(61,63,65,67)),('西班牙',(1.10,1.02,.88),西,(62,66,68,70,96)),('西班牙',(.90,.92,.92),西,(49,)),
 ('葡萄牙',W,葡,(11,30,32)),('葡萄牙',(1.06,.99,.86),葡,(33,34,36,43)),('葡萄牙',(1.02,1.02,1.0),葡,(56,69,73)),('威尼斯',W,圣马可,(18,)),
 ('奥斯曼',W,土,(19,20,22)),('奥斯曼',(1.10,1.05,.92),土,(21,24,25)),('奥斯曼',(.90,.92,.94),土,(87,)),('北非',W,巴巴里,(27,28)),('北非',(1.06,.90,.76),巴巴里,(26,)),('北非',(1.04,.98,.86),巴巴里,(92,)),
 ('阿拉伯',W,阿曼,(40,)),('阿拉伯',(1.08,1.07,1.02),阿曼,(37,75)),('阿拉伯',(.92,.86,.80),阿曼,(39,76)),('阿拉伯',(1.04,.96,.86),土,(38,41)),('印度',W,土王,(42,)),('印度',(1.16,1.18,1.14),土王,(77,79)),
 ('荷兰公司',W,荷,(35,)),('荷兰公司',(1.08,1.12,1.18),荷,(29,44)),('荷兰公司',(1.05,.98,.92),荷,(47,50)),('荷兰公司',(.96,.98,1.0),荷,(52,53,83,93)),
 ('中国',W,清,(54,85)),('中国',(1.06,.98,.90),清,(55,89)),('朝鲜',W,朝,(57,)),('朝鲜',(.92,.94,.96),朝,(94,)),('日本',W,日,(58,59,95)),('琉球',W,琉球,(60,)),
 ('土栅',W,土王,(46,48,51,80,81,82,84)),('土栅',(1.06,.92,.80),土王,(74,)),('土栅',(1.04,1.0,.92),西,(86,))] for k in ks])
def one(k):
    build,mast,cast=MODELS[k];w=Fort(build);n=np.cumsum([len(d)//2 for d in w.bands]);I=b''.join(w.bands);return k,struct.pack('<2I',len(I)//2,len(w.points)//32)+I+(b'\0\0' if len(I)%4 else b'')+bytes(w.points),[int(x) for x in n],len(w.points)//32,rim([(float(x),float(z)) for x,z in w.toe])
def bake(only=None):
    names=list(MODELS);assert sorted(SITES)==list(range(97)),sorted(set(range(97))-set(SITES));meta=b''
    with ProcessPoolExecutor(6) as e:
        for i,(k,raw,n,v,line) in enumerate(e.map(one,names)):
            store(f'fort-{i}.pack',raw);cast=MODELS[k][2];meta+=struct.pack('<3I3fI',*n,*MODELS[k][1],len(cast))+b''.join(struct.pack('<6f',*c) for c in cast)+bytes(24*(4-len(cast)))+struct.pack(f'<{2*RIM}f',*(v_ for q in line for v_ in q));print(i,k,'三角',*(x//3 for x in n),'点',v,flush=True)
    store('forts.pack',struct.pack('<I',len(names))+b''.join(struct.pack('<5f',names.index(SITES[s][0]),*SITES[s][1],SITES[s][2]) for s in range(97))+meta)
if __name__=='__main__':bake()
