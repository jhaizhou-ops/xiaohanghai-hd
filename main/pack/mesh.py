"""船模、专属港的网格 → 素材箱，除了海和船的贴图，全部无损，解开逐字节一致；船打包时多两步：海战那份抽掉里壳（bare），再瘦一遍（slim.py）。用法：mesh.py [--root main目录] [--out main目录] [--check]。船厂或港口脚本重出了网格，就跑一遍。
model/<名>.vtx、.idx、.json → 同目录 <名>.pack：标签 1 顶点（一行 6 个整数）、2 索引、3 零件表，海战的船还有 4 切口封板、5 桅环，船都有 6 朝向；前两样先换成相邻差再压，比直接压小一半多。
model/ao<号>.vol → ao<号>.pack。
海和船用的 8 张贴图（craft、fronts、crowns……）→ 同名 .pack，ASTC 4×4 带逐级小图；relief、finish、needles 也带小图但不压。都用 pack_layers 读；这 8 张是唯一有损的。
coasts/sailing/assets/fronts/P<号>/ 的 cape.p32、cape.idx、casters.idx、trees.idx、mirror.idx → 同目录 cape.pack，标签依次 1–5；assets/ 和 assets/ports/P<号>/ 各港自己的贴图、海深（streets、bays、tide）→ 同名 .pack。
只收程序会读的船模：名单照 sea.h 的 loadMesh 和 naval34/fleet.h 推出来，多数船只读带 Open 的那份。.vtx .idx .json .vol 是船厂脚本的产物，留在电脑里。
原件没动过的跳过（pack/mesh.sum 记着）；--check 把每个箱子解开和原件逐字节比。"""
import argparse,json,os,re
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import numpy as np
import box,slim
ROWS=1<<16                                                  # 一段多少行：几段一起解
def fleet(root):
    s=(root/'sea.h').read_text();line=next(l for l in s.split('\n') if 'NSString* path=lod>=58?' in l)
    name={int(a):b for a,b in re.findall(r'lod==(\d+)\?@"model/(\w+)"',line)};one,zero=re.search(r':lod\?@"model/(\w+)":@"model/(\w+)";',line).groups();name|={1:one,0:zero}
    chart=re.search(r'mesh\[\]=\{([^}]*)\}',(root/'model/atlas41.h').read_text())[1];name|={58+i:n for i,n in enumerate(re.findall(r'"model/(\w+)"',chart))}
    # 哪些编号加 Open，条件直接取自 sea.h，改了那边这里跟着变
    test=lambda k:re.search(rf'bool {k}=(.*?);',s)[1].replace('&&',' and ').replace('||',' or ')
    rule=[test('iber'),test('eastHull'),test('arabHull'),test('yard34'),re.search(r'if\((lod>=80 .*?)\)path=',s)[1].replace('&&',' and ')]
    far={n+('Open' if any(eval(r,{'lod':k}) for r in rule) else '') for k,n in name.items()}
    near=re.findall(r'"(\w+)"',re.search(r'models34\[\]=\{([^}]*)\}',(root/'model/naval34/fleet.h').read_text())[1])
    return sorted(far)+['naval34/'+n for n in near]
def bare(src):
    """去掉里壳（HoldC 开头的三件）：弹孔改涂黑以后谁也看不见它。它的顶点在船模里自成一段、别的零件和桅环都不用，抽掉后面的往前挪。→ 五份字节"""
    v,x,g,seal,ring=src[0].read_bytes(),np.fromfile(src[1],'<u4'),json.loads(src[2].read_text()),src[3].read_bytes(),src[4].read_bytes()
    rows=[];gone=np.zeros(len(x),bool)
    for r in g:
        if r[0].startswith('HoldC '):gone[r[2]:r[2]+r[3]]=True
    if not gone.any():return [v,x.astype('<u4').tobytes(),json.dumps(g,ensure_ascii=False).encode(),seal,ring]      # 新船壳造的时候就没带里壳
    a=np.unique(x[gone]);lo,hi=int(a[0]),int(a[-1])+1;y=x[~gone]
    assert len(a)==hi-lo and not((y>=lo)&(y<hi)).any() and np.frombuffer(ring,'<u4').max()<lo,src[0]
    before=np.concatenate(([0],np.cumsum(gone)))
    for r in g:
        if not r[0].startswith('HoldC '):rows.append([r[0],r[1],int(r[2]-before[r[2]]),*r[3:]])
    return [v[:lo*24]+v[hi*24:],(y-(y>=hi)*(hi-lo)).astype('<u4').tobytes(),json.dumps(rows,ensure_ascii=False).encode(),seal,ring]
def lean(src):
    """船都瘦一遍（slim.py，画面不变），海战那份先抽掉里壳。→ 四份或六份字节"""
    if len(src)==5:v,x,g,seal,ring=bare(src)
    else:v,x,g=(f.read_bytes() for f in src);ring=b''
    w,y,rows,r,way=slim.slim(np.frombuffer(v,'V24'),np.frombuffer(x,'<u4'),json.loads(g),np.frombuffer(ring,'<u4'))
    return [w.tobytes(),y.tobytes(),json.dumps(rows,ensure_ascii=False).encode(),*([seal,r.tobytes()] if len(src)==5 else []),way.astype('<u2').tobytes()]
def ship(rows):return rows[:3]==(6,1,0)
def tags(rows):return [*range(1,len(rows)+1),*([6] if ship(rows) else [])]      # 船多一样：6 每个三角三个角各朝哪边，两字节，合粗网格用
def bytes_of(src,rows):return lean(src) if ship(rows) else [f.read_bytes() for f in src]
SKIN,PLAIN='ASTC 4×4 最高档，小图二','不压，小图二'
def halve(a,x):
    """沿第 x 轴缩一半，按面积平均；单数边长时每格盖住两格多一点"""
    n=a.shape[x];m=n//2;t=lambda k:a[(slice(None),)*x+(slice(k,k+2*m-1 if m else None,2),)];g=lambda v:v.reshape((-1,)+(1,)*(a.ndim-1-x))
    if n==1:return a
    if n%2==0:return (t(0)+t(1))/2
    i=np.arange(m,dtype=np.float32);return (t(0)*g(m-i)+t(1)*m+t(2)*g(i+1))/n
def skin(raw,w,h,tight=True):
    """一摞 w×h 的 RGBA → [(级数<<16|层, 0,0, 宽, 高, ASTC 4×4，或没压的)]。小图从小数一路平均下来，只在存的时候取整，比显卡现做的略准"""
    f=np.frombuffer(raw,'u1').reshape(-1,h,w,4).astype(np.float32);n=len(f);out=[];level=0
    while 1:
        a=np.rint(f).astype('u1');h,w=a.shape[1:3]
        if tight:p=np.pad(a,((0,0),(0,-h%4),(0,-w%4),(0,0)),'edge');t=p.reshape(-1,p.shape[2],4);tall=8192//p.shape[1]*p.shape[1];z=b''.join(box.astc(t[y:y+tall],4,'Highest') for y in range(0,len(t),tall))
        else:z=a.tobytes()
        one=len(z)//n
        out+=[(level<<16|k,0,0,w,h,z[k*one:(k+1)*one]) for k in range(n)]
        if w==h==1:return out
        f=halve(halve(f,2),1);level+=1
def cut(tag,raw,row):
    step=ROWS*row*4 if row else 1<<20;return [(tag,0,0,0,0,raw[i:i+step],row) for i in range(0,len(raw),step)]
def jobs(root):
    m=root/'model'
    # 海战的船再带两样：4 切口封板（一个顶点 6 个整数）、5 桅环
    for n in fleet(root):
        own=n.startswith('naval34/');yield f'model/{n}',[m/f'{n}{e}' for e in ('.vtx','.idx','.json',*(('.seal','.rings') if own else ()))],(6,1,0,*((6,1) if own else ()))
    # 三艘终极船的船壳（model/legend.py），海战那份同样带封板、桅环、抽里壳
    for f in sorted(m.glob('legend/*.vtx')):
        war=f.stem.endswith('_war');yield f'model/legend/{f.stem}',[f.with_suffix(e) for e in ('.vtx','.idx','.json',*(('.seal','.rings') if war else ()))],(6,1,0,*((6,1) if war else ()))
    for f in sorted(m.glob('ao*.vol')):yield f'model/{f.stem}',[f],(0,)
    for f in sorted(m.glob('legend/*_ao.vol')):yield f'model/legend/{f.stem}',[f],(0,)
    yield 'model/craft',[m/'craft.rgba'],(SKIN,2048,1024)
    a='coasts/sailing/assets/'
    for d in sorted((root/a/'fronts').glob('P*/')):yield f'{a}fronts/{d.name}/cape',[d/x for x in ('cape.p32','cape.idx','casters.idx','trees.idx','mirror.idx')],(8,1,1,1,1)
    # 这三张不压：海岸起伏缩小后全是细碎噪点，针叶靠透明度抠形，岩层近看，一压画面上就有差
    for n,w,h in (('relief',1024,1024),('ports/P11/finish',512,512),('../../reference/shore/needles',1024,1024)):yield os.path.normpath(a+n),[root/a/f'{n}.rgba'],(PLAIN,w,h)
    # 海和船用的贴图：显卡压缩格式，带逐级小图。画质对照见 交接/交付/素材包.md
    for n,w,h in (('fronts',256,96),('frontdeep',128,48),('skins',1024,1024),('crowns',1280,1920),('wetland',1280,1280),('handwork',256,256),('district-lanes',128,128)):
        yield os.path.normpath(a+n),[root/a/f'{n}.rgba'],(SKIN,w,h)
    # 各港自己的贴图、海深：相邻差一样好使
    for n in [f'ports/{d.name}/{x}' for d in sorted((root/a/'ports').glob('P*/')) for x in ('tide.bin','streets.rgba','bays.rgba')]:
        f=root/a/n;yield os.path.normpath(f'{a}{n}').rpartition('.')[0],[f],(1,)
def one(a):
    (n,src,rows),out,check,fresh=a;t=out/f'{n}.pack';was=sum(f.stat().st_size for f in src)
    if check and rows[0]==SKIN:                             # 压缩过的不会逐字节一样：看最大那级离原件多远
        a=np.frombuffer(src[0].read_bytes(),'u1').reshape(-1,rows[2],rows[1],4);P=[p for p in box.read(t)[3] if p[0]<65536]
        d=np.concatenate([box.unastc(b''.join(p[5] for p in P[i:i+8]),rows[1],rows[2]*len(P[i:i+8])) for i in range(0,len(P),8)]).reshape(a.shape) if rows[2]%4==0 else a
        e=((a.astype(np.float32)-d)**2).mean((0,1,2));db=min(10*np.log10(65025/max(1e-6,x)) for x in e);print(f'{n} 压缩，最差的通道 {db:.1f} 分贝',flush=True);return n,was,t.stat().st_size,db>28
    if check and rows[0]==PLAIN:return n,was,t.stat().st_size,b''.join(p[5] for p in box.read(t)[3] if p[0]<65536)==src[0].read_bytes()
    if check:
        got={}
        for p in box.read(t)[3]:got[p[0]]=got.get(p[0],b'')+p[5]
        return n,was,t.stat().st_size,[got[i] for i in tags(rows)]==bytes_of(src,rows)
    if not fresh:
        t.parent.mkdir(parents=True,exist_ok=True)
        if rows[0] in(SKIN,PLAIN):box.write(t,box.ASTC4 if rows[0]==SKIN else box.RGBA8,rows[1],rows[2],skin(src[0].read_bytes(),*rows[1:],rows[0]==SKIN));return n,was,t.stat().st_size,True
        box.write(t,box.BYTES,0,0,[p for i,f,r in zip(tags(rows),bytes_of(src,rows),(*rows,0)) for p in cut(i,f,r)])
    return n,was,t.stat().st_size,True
def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1]);p.add_argument('--out',type=Path);p.add_argument('--check',action='store_true');o=p.parse_args()
    out=o.out or o.root;book=box.Ledger(out/'pack/mesh.sum')
    slim.编()      # 先编好，免得几个进程抢着编
    with ProcessPoolExecutor(6) as e:L=list(e.map(one,[(j,out,o.check,book.fresh(out/f'{j[0]}.pack',j[1],list(j[2])+['瘦18']*ship(j[2]))) for j in jobs(o.root)]))
    if not o.check:book.save()
    for k in ('model/','coasts/'):print(k,f'{sum(x[1] for x in L if x[0].startswith(k))/1e6:.1f} → {sum(x[2] for x in L if x[0].startswith(k))/1e6:.1f} MB')
    print(f'{len(L)} 个箱子，{sum(x[1] for x in L)/1e6:.1f} → {sum(x[2] for x in L)/1e6:.1f} MB'+(f'；和原件不同的 {[x[0] for x in L if not x[3]]}' if o.check else ''))
if __name__=='__main__':main()
