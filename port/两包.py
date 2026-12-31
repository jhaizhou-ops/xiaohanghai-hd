#!/usr/bin/env python3
"""拆成几个资源包，和合回去。归哪份只看 归类.py。
两包.py 拆 零件夹 出到哪     零件夹里是 编译/ 素材/ 资源包/ 苹果/，原样的整套文件。出：美术、美术·编 Mac 和 iPhone 用、待定两份、游戏，各一个 zip
两包.py 合 放包的夹子 铺到哪   只用标准库，哪个系统都能跑。把几个包合成 编译/ 素材/ 资源包/ 苹果/，逐个核指纹，缺哪个、归哪个包说清楚。铺资源.py 认得这一套就调它
每个包里有一张 单子.tsv：指纹、大小、路径、来路。游戏包里另有一张 总单.tsv，记着全套该有哪些、各在哪个包，缺没缺照它查。
一个文件里既有原版又有重画的（romfs.pack），按段拆在两个包里，单子上写成“拼”；从别的文件解得出来的（原版格式的图包）不装，写成“解”。"""
import hashlib,json,os,struct,sys,zipfile
from pathlib import Path
美,重,域,游='美术','待定·照原版重画','待定·模型许可有地域限制','游戏'
名={美:'小航海时代-美术资源包.zip',美+'·苹果':'小航海时代-美术资源包-编Mac和iPhone用.zip',重:'小航海时代-待定-照原版重画.zip',域:'小航海时代-待定-模型许可有地域限制.zip',游:'小航海时代-游戏资源包.zip'}
STORE=('.pack','.webp','.jpg','.png','.avif','.mov','.m4a','.mp3','.hailu','.z','.spell','.apk','.so')
sha=lambda b:hashlib.sha256(b).hexdigest()
def shaf(p):
    h=hashlib.sha256()
    with open(p,'rb') as f:
        while c:=f.read(1<<22):h.update(c)
    return h.hexdigest()
def segments(b):
    """素材箱里每一段在文件里的位置：[(起, 长, 解开后的位置, 原长)]"""
    assert b[:4]==b'UW4P';n=struct.unpack_from('<I',b,20)[0];return [(lambda q:(q[0],q[2],q[1],q[3]))(struct.unpack_from('<QQIIIHHHHI',b,32+40*i)) for i in range(n)]
def seal(D,to):
    """资源包/ 装回 .hailu，和当初冻住的那一个一个字节都不差（装法照 main/pack/res.py 的 freeze）"""
    b=(D/'res.tsv').read_bytes();L=[l.split('\t') for l in b.decode().splitlines()];out=Path(to)/f'小航海时代-资源包-{L[0][2]}.hailu';t=out.with_suffix('.part')
    zipfile.ZIP64_LIMIT=(1<<32)-1        # 过 2 GB 也照老格式写，和冻的时候一样
    with zipfile.ZipFile(t,'w',allowZip64=False) as z:
        for n in ['res.tsv',*(l[2] for l in L[1:])]:
            size=(D/n).stat().st_size;k=zipfile.ZipInfo(n,(2026,1,1,0,0,0));k.external_attr=0o644<<16;k.create_system=3;g=16384 if size>=65536 else 4;q=-(z.fp.tell()+30+len(n.encode()))%g
            if q:q+=g if q<4 else 0;k.extra=struct.pack('<HH',0xd935,q-4)+bytes(q-4)
            k.file_size=size
            with z.open(k,'w') as o,open(D/n,'rb') as f:
                while c:=f.read(1<<20):o.write(c)
            k.extra=b''
    t.replace(out);return out
# ---------- 拆 ----------
def romfs_split(p,root):
    """romfs.pack：哪几段整段都是重画的。一段里只要有 16 个字节和原版同一处一样（全是同一个字的不算），整段算原版"""
    import numpy as np;sys.path.insert(0,str(root/'main/pack'));import box,rom
    raw=p.read_bytes();T=segments(raw);body=[q[5] for q in box.read(p)[3]];img=root/'build/extract/v131072/RomFS.img';S=rom.stock(img);mm=np.memmap(img,np.uint8,'r');low={k.lower():k for k in S};all_=b''.join(body);out=[]
    _,at,size,n=struct.unpack_from('<8sQQQ',all_);t=all_[at:at+size];E=[struct.unpack_from('<QQIHBB',t,24*i) for i in range(n)];F=[]
    def walk(e,q):
        for a,b,s,l,kind,_ in E[e[0]:e[0]+e[1]]:
            name=q+t[24*n+s:24*n+s+l].decode();F.append((a,b,name)) if kind else walk((a,b),name+'/')
    walk(E[0],'');ours={str(f.relative_to(root/'main'/d/'romfs')).lower() for d in('portraits','story','towns','ui') for f in (root/'main'/d/'romfs').rglob('*') if f.is_file()}
    pool=None;good=set();rep=[]
    for a,b,name in F:
        if name.lower() not in ours:continue
        k=low.get(name.lower());same=S.get(k,(0,-1))[1]==b;mine=0;theirs=0
        if not same and k:                                  # 大小变了：到原版那份里哪儿都找
            o=np.asarray(mm[S[k][0]:S[k][0]+S[k][1]]);o=o[:len(o)//16*16].reshape(-1,16);o=o[(o!=o[:,:1]).any(1)];pool=np.unique(o.copy().view('V16'))
        for i,(_,_,u,m) in enumerate(T):
            if not (a<=u<a+b):continue
            q=np.frombuffer(body[i],np.uint8)[:min(m,a+b-u)];q=q[:len(q)//16*16].reshape(-1,16);live=(q!=q[:,:1]).any(1)
            if same:
                o=np.asarray(mm[S[k][0]+u-a:S[k][0]+u-a+len(q)*16]).reshape(-1,16);bad=((q==o).all(1)&live).any()
            else:bad=k is not None and np.isin(q[live].copy().view('V16'),pool).any()
            if bad:theirs+=1
            else:mine+=1;good.add(i)
        rep.append((name,mine,theirs))
    return raw,T,good,rep
def split(D,O,root):
    from 归类 import 归,NO
    D,O=Path(D),Path(O);O.mkdir(parents=True,exist_ok=True);Z={b:zipfile.ZipFile(O/(n+'.part'),'w',allowZip64=True) for b,n in 名.items()};L={b:[] for b in 名};A=[];P=sorted(p for t in('编译','素材','资源包','苹果') for p in (D/t).rglob('*') if p.is_file() and not NO.search(p.as_posix()))
    def put(b,n,data=None,path=None):
        i=zipfile.ZipInfo(n,(2026,12,31,0,0,0));i.external_attr=0o644<<16;i.compress_type=zipfile.ZIP_STORED if n.lower().endswith(STORE) else zipfile.ZIP_DEFLATED
        if data is not None:Z[b].writestr(i,data,compresslevel=6);return
        i.file_size=path.stat().st_size
        with Z[b].open(i,'w',force_zip64=i.file_size>1<<31) as w,open(path,'rb') as f:
            while c:=f.read(1<<22):w.write(c)
    from_pack={}
    for p in [q for q in P if q.name in('romfs.pack','romfs.app.pack')]:
        n=p.relative_to(D).as_posix();raw,T,good,rep=romfs_split(p,root);h=sha(raw);parts={重:[],游:[]};at=0;runs=[]
        for i in range(len(T)):runs.append((重 if i in good else 游,T[i][0],T[i][1]))
        cover=[(游,0,T[0][0])]+sorted(runs,key=lambda r:r[1]);assert all(a[1]+a[2]==b[1] for a,b in zip(cover,cover[1:])) and cover[-1][1]+cover[-1][2]==len(raw),'段没挨着'
        J=[]
        for b,s,l in cover:
            if J and J[-1][0]==b:J[-1][2]+=l
            else:J.append([b,s,l])
        for b in(重,游):
            q='拼/'+n+('.重画' if b==重 else '.原版');blob=b''.join(raw[s:s+l] for x,s,l in J if x==b);put(b,q,blob);L[b].append((sha(blob),len(blob),q,归(n)[1] if b==游 else '剧情图、立绘、界面、宝物：OpenAI 图片模型，照原版重画；装在原版的图包格式里'))
        put(游,'拼/'+n+'.拼法.json',json.dumps([[0 if b==重 else 1,l] for b,s,l in J]).encode());A.append((h,len(raw),n,重+'+'+游,'拼'));print(n,len(T),'段，整段重画的',len(good),'，归游戏包的',len(T)-len(good),'；重画',round(sum(l for b,s,l in J if b==重)/1e6,1),'MB，原版',round(sum(l for b,s,l in J if b==游)/1e6,1),'MB',flush=True)
        (O/f'{p.name}.逐个.tsv').write_text(''.join(f'{a}\t重画 {b} 段\t归游戏 {c} 段\n' for a,b,c in rep))
    un=unpacked(D)
    for p in P:
        n=p.relative_to(D).as_posix()
        if p.name in('romfs.pack','romfs.app.pack'):continue
        h=shaf(p);z=p.stat().st_size;m=n.split('/romfs/',1)
        if n.startswith('苹果/main/') and len(m)==2 and (g:=un.get(m[1].lower())) and (g[1] is not None) and sha(g[1]())==h:A.append((h,z,n,重+'+'+游,'解 '+g[0]));continue
        b,w=归(n);b=美+'·苹果' if b==美 and n.startswith('苹果/') else b;put(b,n,path=p);L[b].append((h,z,n,w));A.append((h,z,n,b,''))
    q=seal(D/'资源包',O);A.append((shaf(q),q.stat().st_size,q.name,美+'+'+重+'+'+域+'+'+游,'封'));print('封好的资源包',q.name,A[-1][:2],flush=True);q.unlink()
    put(游,'总单.tsv',''.join('\t'.join(map(str,r))+'\n' for r in sorted(A,key=lambda r:r[2])).encode())
    for b,z in Z.items():
        put(b,'单子.tsv',''.join('\t'.join(map(str,r))+'\n' for r in sorted(L[b],key=lambda r:r[2])).encode())
        put(b,'先看这个.md',about(b,L[b]).encode())
        z.close();(O/(名[b]+'.part')).replace(O/名[b]);print(名[b],len(L[b]),'个',round(sum(r[1] for r in L[b])/1e6),'MB →',(O/名[b]).stat().st_size,shaf(O/名[b]),flush=True)
讲={美:'这一包里都是自己做的，或者开源的，可以公开传。原版游戏的数据一样都没有：每个文件都拿原版的全部数据按 64 字节一段比过，图另外缩小了比过像不像。\n\n单有这一包编不出游戏：还差原版那部分，和照原版重画的、模型许可有地域限制的两份。合的时候会说清楚缺哪几个、在哪一包里。',
    重:'这一包是照着原版的画面重新画的：人物、剧情、街景、宝物、海图。画是新的，样子跟着原版。',
    域:'这一包是两家模型出的内容：白刃战和城里的人物动作、赌场对手（MiniMax H3），船首像、霸者之证、终极船和新船型的雕件（混元 3D 2.1）。它们的许可证划了地域，见下面。',
    游:'**这一包不外传。** 里头是原版《大航海时代 IV》的数据和程序、掺着原版的文件，和来路没追清的声音。只给自己有这款游戏的人在自己电脑上编译用。没有主机的密钥，也没有谁的存档；开局存档是出厂样子的。'}
def about(b,L):
    c={}
    for _,z,_,w in L:x=c.setdefault(w,[0,0]);x[0]+=1;x[1]+=z
    k=b.split('·苹果')[0];mac='只有编 Mac、iPhone 才要这一包，编安卓、鸿蒙、Windows 用不着。\n\n' if '苹果' in b else ''
    T=[f'# {名[b][:-4]}','',mac+讲[k],'',f'不用解开。几个包放在同一个夹子里，在代码仓里跑一条命令，它自己铺到原位、逐个核指纹：','','```bash','python3 port/铺资源.py 放包的夹子','```','','`单子.tsv` 记着每个文件的 SHA-256、大小、路径、来路。','','## 里头是什么','','| 是什么、哪来的 | 个数 | 大小 |','|---|---|---|',*(f'| {w} | {n} | {z/1e6:.1f} MB |' for w,(n,z) in sorted(c.items(),key=lambda q:-q[1][1])),'']
    return '\n'.join(T)+'\n'+(Path(__file__).with_name('素材许可.md')).read_text(encoding='utf-8')
def unpacked(D):
    """romfs.pack 里每个文件解得出什么：小写名字 → (从哪份解, 取内容)。app 那份盖在资源包那份上头"""
    out={}
    for n in('资源包/main/romfs.pack','素材/main/romfs.app.pack'):
        p=Path(D)/n
        if not p.is_file():continue
        try:raw=p.read_bytes();T=segments(raw);all_=bytearray(max(u+m for _,_,u,m in T))
        except Exception:continue
        got=lzfse()
        if not got:return {}
        for s,l,u,m in T:all_[u:u+m]=raw[s:s+l] if l==m else got(raw[s:s+l],m)
        if all_[:8]!=b'DMROMFS1':continue
        _,at,size,k=struct.unpack_from('<8sQQQ',all_);t=bytes(all_[at:at+size]);E=[struct.unpack_from('<QQIHBB',t,24*i) for i in range(k)];view=bytes(all_)
        def walk(e,q):
            for a,b,s,l,kind,_ in E[e[0]:e[0]+e[1]]:
                name=q+t[24*k+s:24*k+s+l].decode()
                if kind:out[name.lower()]=(n,lambda v=view,a=a,b=b:v[a:a+b])
                else:walk((a,b),name+'/')
        walk(E[0],'')
    return out
def lzfse():
    """系统自带的解法，只有苹果电脑有。要“解”的那些本来也只有编 Mac、iPhone 才用"""
    if sys.platform!='darwin':return None
    import ctypes;f=ctypes.CDLL('/usr/lib/libcompression.dylib').compression_decode_buffer;f.argtypes=[ctypes.c_void_p,ctypes.c_size_t,ctypes.c_char_p,ctypes.c_size_t,ctypes.c_void_p,ctypes.c_int];f.restype=ctypes.c_size_t
    def go(b,n):o=ctypes.create_string_buffer(n);assert f(o,n,b,len(b),None,0x801)==n;return o.raw
    return go
# ---------- 合 ----------
def join(where,to,say=print):
    where,to=Path(where),Path(to);have={}
    for b,n in 名.items():
        if (where/n).is_file():have[b]=zipfile.ZipFile(where/n)
    if 游 not in have:return ['没有 '+名[游]]
    A=[l.split('\t') for l in have[游].read('总单.tsv').decode().splitlines()];K={b:set(z.namelist()) for b,z in have.items()};lost={};bad=[];n_=0;late=[];box=None
    def write(n,b):p=to/n;p.parent.mkdir(parents=True,exist_ok=True);p.unlink(missing_ok=True);p.write_bytes(b)
    for h,z,n,b,how in A:
        if how.startswith('解'):late.append((h,n));continue
        if how=='封':box=(h,n);continue
        if how=='拼':
            miss=[x for x in(重,游) if x not in have]
            if miss:lost.setdefault(名[miss[0]],[]).append(n);continue
            a,c=have[重].read('拼/'+n+'.重画'),have[游].read('拼/'+n+'.原版');i=[0,0];out=[]
            for w,l in json.loads(have[游].read('拼/'+n+'.拼法.json')):s=(a,c)[w];out.append(s[i[w]:i[w]+l]);i[w]+=l
            d=b''.join(out)
            if sha(d)!=h:bad.append(n)
            write(n,d);n_+=1;continue
        if b not in have or n not in K[b]:lost.setdefault(名[b],[]).append(n);continue
        p=to/n;p.parent.mkdir(parents=True,exist_ok=True);p.unlink(missing_ok=True);g=hashlib.sha256()
        try:
            with have[b].open(n) as f,open(p,'wb') as o:
                while c:=f.read(1<<22):o.write(c);g.update(c)
        except zipfile.BadZipFile:g=hashlib.sha256()
        if g.hexdigest()!=h:bad.append(n)
        n_+=1
    U=unpacked(to) if late else {};skip=0
    for h,n in late:
        g=U.get(n.split('/romfs/',1)[1].lower())
        if not U:skip+=1;continue
        d=g[1]() if g else b''
        if sha(d)!=h:bad.append(n)
        else:write(n,d);n_+=1
    say(f'该有 {len(A)-bool(box)} 个，铺好 {n_} 个，指纹不对 {len(bad)} 个'+(f'；编 Mac、iPhone 才要的 {skip} 个只能在苹果电脑上解，这里没铺' if skip else ''))
    if box and not bad and not any(n.startswith('资源包/') for v in lost.values() for n in v):
        q=seal(to/'资源包',to);ok=shaf(q)==box[0];say(q.name+('，和发布的那一个一个字节都不差' if ok else '，指纹不对'));ok or bad.append(q.name)
    for k,v in lost.items():say(f'  缺 {len(v)} 个，在《{k}》里：{"、".join(v[:3])}…')
    for n in bad[:20]:say('  指纹不对',n)
    return bad+[x for v in lost.values() for x in v]
if __name__=='__main__':
    if len(sys.argv)<4:sys.exit(__doc__)
    if sys.argv[1]=='拆':split(sys.argv[2],sys.argv[3],Path(sys.argv[4]) if len(sys.argv)>4 else Path(__file__).resolve().parents[1])
    elif sys.argv[1]=='合':sys.exit(bool(join(sys.argv[2],sys.argv[3])))
    else:sys.exit(__doc__)
