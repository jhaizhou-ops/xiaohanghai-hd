"""船模瘦身，新旧船共用，打包时做（mesh.py），船厂脚本的原件不动。三步：
一、程序读进来就跳过的旧饰牌不装。
二、贴图坐标：铁件、木件、鎏金件每个小面都带着占位用的 (0,0)(1,0)(1,1)(0,1)，着色器从来不读，却逼着同一个点存三份。清成零，点就能共用。
   程序现合的粗网格（sea.h 的 thin）要看每个角原来朝哪边，点一合用就看不出了，所以在这儿照原来的船模算好带上。逐像素不变。
三、炮和炮窗上几厘米大的铁钉不要：只有造新船时开（model/legend.py），旧船不去。
最后一模一样的点并成一个，没人用的清掉，按头一次用到的先后排。"""
import ctypes as C,os,re,subprocess as sp
from pathlib import Path
import numpy as np
钉=re.compile(r'Caravel (Gun deck|Rebates|Shutter)|Battery')      # 去钉只碰这几件
空=re.compile(r'Trade deck |Caravel Figure ')                      # sea.h 的 loadMesh 读到就跳过的
不读=(0,1,2,3,13)                                                  # 着色器和 thin 都不看贴图坐标的硬料。哪种料开始读坐标，从这里拿掉
HERE=Path(__file__).resolve().parent;LIB=HERE.parent/'bin/slim.dylib';F=np.dtype([('p','3<f4'),('m','<u4'),('uv','2<f4')])
def 编():
    if not LIB.exists() or LIB.stat().st_mtime<(HERE/'slim.cpp').stat().st_mtime:
        LIB.parent.mkdir(exist_ok=True);t=LIB.with_name(f'slim{os.getpid()}.tmp');sp.run(['clang++','-std=c++17','-O3','-shared','-fPIC',str(HERE/'slim.cpp'),'-o',str(t)],check=True);t.replace(LIB)
    L=C.CDLL(str(LIB));L.ways.argtypes=[C.c_void_p,C.c_int,C.c_void_p,C.c_int,C.c_void_p];return L
def 块(k):                                                          # k：每个三角三个点号；返回每个三角属于哪一块（连在一起的算一块）
    n=int(k.max())+1;根=np.arange(n)
    while True:
        m=np.minimum(np.minimum(根[k[:,0]],根[k[:,1]]),根[k[:,2]]);新=根.copy();[np.minimum.at(新,k[:,j],m) for j in range(3)];新=新[新]
        if (新==根).all():return np.unique(根[k[:,0]],return_inverse=True)[1]
        根=新
def 去钉(p,q,s):                                                    # 一件的索引 q，外框不到 s 格的整块不要
    a=p[q];_,k=np.unique(a.round(4),axis=0,return_inverse=True);l=块(k.ravel().reshape(-1,3));t=a.reshape(-1,3,3);n=l.max()+1;lo=np.full((n,3),9e9);hi=-lo;np.minimum.at(lo,l,t.min(1));np.maximum.at(hi,l,t.max(1));return q.reshape(-1,3)[(hi-lo).max(1)[l]>=s].ravel()
def 类(名):                                                         # 装船时照次序表给顶点改记号的零件（sea.h 的 loadMesh）：船壳甲板一类，每根桅的索各一类。点不许跨类合用；索在海战里会改成活动的，thin 那时要看它的贴图坐标，不清
    if 名.endswith('oak shell') or 名.endswith('Working decks'):return 1
    return 2<<int(名.split(' ')[-1]) if 名.startswith('Caravel Standing gear ') and 名.split(' ')[-1].isdigit() else 0
def slim(v,x,rows,g,小=lambda n:0):
    """v 顶点（一个 24 字节），x 索引，rows 零件表 [名, 装配, 起, 个数, …]，g 桅环、炮口环（一行 25 个：几个、哪几个顶点），小(名) 多大以下算钉（格，0 不去）。→ 新的 v x rows g、每个三角三个角的朝向（三位一个）"""
    v=np.frombuffer(v.tobytes(),F).copy();g=np.array(g,'<u4').reshape(-1,25);留=[r for r in rows if not 空.match(r[0])];L=编();全=np.concatenate([x[r[2]:r[2]+r[3]] for r in 留]).astype('<u4');面=np.zeros(len(v),'u1');L.ways(v.ctypes.data,len(v),全.ctypes.data,len(全),面.ctypes.data);归=np.zeros(len(v),'u1')
    for r in 留:归[x[r[2]:r[2]+r[3]]]|=类(r[0])
    反号=np.signbit(v['uv'][:,0])|(归&1>0);共=np.zeros(len(v),bool)
    for r in 留:                                                    # 海战装船给船壳、甲板的点打负号。一件里有的点带负号有的不带（炮窗盖和船壳共用一圈点），thin 就要比坐标，整件不清
        q=x[r[2]:r[2]+r[3]]
        if len(q) and 反号[q].any() and not 反号[q].all():共[q]=True
    归[共]|=128
    处=np.zeros(len(v),[('p','V12'),('m','u1')]);处['p']=np.ascontiguousarray(v['p']+0.).view('V12').ravel();处['m']=v['m']>>24;处=处.view('V13');归[np.isin(处,处[归>127])]|=128      # 别的件同一处的点也不清：thin 会到隔壁件里挑坐标最近的
    环=np.concatenate([np.zeros(0,'<u4'),*[r[1:1+r[0]] for r in g if r[0]]]);硬=(v['m']>>28)==0
    v['uv'][硬&(归==0)&np.isin(v['uv'],(0.,1.)).all(1)&np.isin((v['m']>>24)&15,不读)]=0
    新=[];表=[];at=0
    for r in 留:
        q=x[r[2]:r[2]+r[3]].astype('<u4')
        if len(q) and 钉.match(r[0]) and 小(r[0]):q=去钉(v['p'],q,小(r[0]))
        表.append([r[0],r[1],at,len(q),*r[4:]]);at+=len(q);新.append(q)
    x=np.concatenate(新);用=np.unique(np.concatenate([x,环,np.nonzero(归>127)[0].astype('<u4')]));带=np.zeros(len(用),[('v','V24'),('c','u1')]);带['v']=v[用].view('V24');带['c']=归[用]&127;w,原,号=np.unique(带.view('V25'),return_index=True,return_inverse=True);w=w.view(带.dtype)['v'].copy().view(v.dtype);改=np.zeros(len(v),'<u4');改[用]=号.ravel()
    y=改[x];有,首=np.unique(y,return_index=True);次=np.concatenate([有[np.argsort(首)],np.setdiff1d(np.arange(len(w)),y)])
    # 同一处几个点的相对先后要照旧（船壳那些处连没人用的也留着）：一样近的，thin 先碰上谁就用谁。它从头一个看起，再从最后一个倒着往回看，所以重样的点里头一个之外都照最后那个排
    末=np.zeros(len(w),'i8');np.maximum.at(末,号.ravel(),np.arange(len(用)));组=np.unique(处[用[原]],return_inverse=True)[1].ravel();头=np.full(组.max()+1,len(用));np.minimum.at(头,组,原);键=np.where(原==头[组],-1,末)
    位=np.arange(len(w));甲=np.lexsort((位,组[次]));乙=np.lexsort((键[次],组[次]));新次=次.copy();新次[甲]=次[乙];次=新次
    反=np.zeros(len(w),'<u4');反[次]=np.arange(len(w),dtype='<u4')
    for r in g:
        if r[0]:r[1:1+r[0]]=反[改[r[1:1+r[0]]]]
    e=面[x].reshape(-1,3).astype('<u2');return w[次],反[y].astype('<u4'),表,g,e[:,0]|e[:,1]<<3|e[:,2]<<6
