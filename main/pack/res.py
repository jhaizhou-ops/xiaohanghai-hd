"""app 和资源包分开。格式和分法见 交接/分包.md。
res.py 冻 几 [出到哪个夹]     照现在的素材出第几版资源包：小航海时代-资源包-几.hailu，清单记进 pack/frozen/几.tsv（入库）
res.py 记段 几 资源包.hailu    照出好的那版补记 romfs.pack 里每个文件一段一段的指纹（pack/frozen/几.part.json，入库），新冻的自己会记
res.py 比 [几]                现在的素材和冻住那版比：app 要带哪几个、多少 MB。不写几就是最新一版
别的打包脚本用 split()：app 该带的素材和 res.txt 都由它给，不自己比"""
import hashlib,json,os,re,struct,subprocess as sp,sys,zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import box,manifest,rom
HERE=Path(__file__).resolve().parent;MAIN=HERE.parent;FROZEN=HERE/'frozen';FORMAT=1;PAGE=16384;ROM='main/romfs.pack';LOUD=300e6
HOLD=set('.pack .webp .jpg .png .avif .mov .m4a .wav .pcm .ttf .rgba .r8 .u8 .f32 .z .bin'.split())      # 这些进资源包，别的素材归 app
zipfile.ZIP64_LIMIT=0xfffffff0                             # Python 过 2 GB 就要换新格式；老格式本来到 4 GB
name=lambda v:f'小航海时代-资源包-{v}.hailu'
def digest(p):
    with open(p,'rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
class Book:                                                # 没动过的文件不重算：照大小、修改时刻、系统记的变动时刻认。最后一样拷贝、touch 都改不回去，前两样会被带旧
    def __init__(s):s.path=MAIN/'bin/res.json';s.old=json.loads(s.path.read_text()) if s.path.exists() else {};s.new={}
    def of(s,p):
        t=p.stat();k=str(p);v=[t.st_size,t.st_mtime_ns,t.st_ctime_ns];w=s.old.get(k);s.new[k]=w if w and w[:3]==v else [*v,digest(p)];return s.new[k][3]
    def save(s):s.path.parent.mkdir(exist_ok=True);s.path.write_text(json.dumps({**s.old,**s.new}))
def goods(root):
    """该进资源包的：{game/ 底下的路径: (本机文件, 大小, SHA-256)}"""
    L={'main/'+f.relative_to(root).as_posix():f.resolve() for f in manifest.files(root) if f.suffix in HOLD};b=Book()
    with ThreadPoolExecutor(8) as e:H=dict(zip(L,e.map(b.of,L.values())))
    b.save();return {n:(p,p.stat().st_size,H[n]) for n,p in L.items()}
def inner(root):
    """romfs.pack 里头逐个文件的 SHA-256。照箱子自己的目录解开来算，不看原件"""
    f=root/'romfs.pack';note=root/'bin/res-rom.json';key=[f.stat().st_size,f.stat().st_mtime_ns,f.stat().st_ctime_ns]
    if note.exists() and (o:=json.loads(note.read_text()))['key']==key:return o['of']
    m=Image(f);R={n:hashlib.sha256(m.get(n)).hexdigest() for n in m.files};note.write_text(json.dumps(dict(key=key,of=R)));return R
class Image:
    """romfs.pack 当一份镜像读"""
    def __init__(s,path):
        s.f=open(path,'rb');m,v,_,_,_,n,s.size=struct.unpack('<4sIIIIIQ',s.f.read(32));assert (m,v)==(b'UW4P',1);s.part=[struct.unpack('<QQIIIHHHHI',s.f.read(40)) for _ in range(n)]
        magic,at,size,k=struct.unpack('<8sQQQ',s.read(0,32));assert magic==b'DMROMFS1';t=s.read(at,size);E=[struct.unpack_from('<QQIHBB',t,24*i) for i in range(k)];s.files={}
        def walk(e,p):
            for a,b,o,l,kind,_ in E[e[0]:e[0]+e[1]]:
                x=p+t[24*k+o:24*k+o+l].decode()
                if kind:s.files[x]=(a,b)
                else:walk((a,b),x+'/')
        walk(E[0],'')
    def read(s,at,n):
        out=b''
        for i in range(at//rom.STEP,-(-(at+n)//rom.STEP)):s.f.seek(s.part[i][0]);out+=box.unsqueeze(s.f.read(s.part[i][2]),s.part[i][3])
        a=at%rom.STEP;return out[a:a+n]
    def get(s,name):return s.read(*s.files[name])
def pieces(f):
    """romfs.pack 里每个文件，256 KB 一段的指纹，连成一串"""
    m=Image(f);S=rom.STEP;R={}
    for n in sorted(m.files):b=m.get(n);R[n]=' '.join(hashlib.sha256(b[k:k+S]).hexdigest()[:12] for k in range(0,len(b),S))
    return R
def patch(b,was):
    """只变了几段的，出成补丁：“UW4D”、几段、整份多大、各是第几段，占头一段；后头是那几段的新样子。省不下三成的、大小变了的，回 None，整份带。读它的在 kernel/host/hle_fs.c"""
    S=rom.STEP;P=[b[k:k+S] for k in range(0,len(b),S)];was=was.split()
    if len(P)!=len(was):return None
    K=[i for i,x in enumerate(P) if hashlib.sha256(x).hexdigest()[:12]!=was[i]]
    if len(K)>.7*len(P):return None
    return (struct.pack(f'<4sIQ{len(K)}I',b'UW4D',len(K),len(b),*K).ljust(S,b'\0')+b''.join(P[i].ljust(S,b'\0') for i in K))
def small(root,names,to,part={}):
    """只装 names 这几份的小箱子，排法和 romfs.pack 一样。part 里有的，能出补丁就只带变了的几段，名字后头加个 ~"""
    m=Image(root/'romfs.pack');D={}
    for n in names:b=m.get(n);p=patch(b,part[n]) if n in part else None;D[n+'~' if p else n]=p or b
    files={n:len(b) for n,b in D.items()};where,head,index,end=rom.layout(files);S=rom.STEP;P=[head.ljust(S,b'\0')]
    for n,at in where:
        b=D[n];assert at==len(P)*S;P+=[b[k:k+S].ljust(S,b'\0') for k in range(0,len(b),S)]
    assert end==len(P)*S;to.parent.mkdir(parents=True,exist_ok=True);box.write(to,box.BYTES,0,0,[(i,0,0,0,0,b) for i,b in enumerate([*P,index])])
def load(v=None):
    """冻住那版：(版号, 清单原文, {路径:(SHA-256,大小)}, romfs 里头)"""
    V=sorted(int(p.stem) for p in FROZEN.glob('*.tsv') if p.stem.isdigit());v=V[-1] if v is None and V else v;assert v in V,'还没有冻住的资源包，先 res.py 冻'
    b=(FROZEN/f'{v}.tsv').read_bytes();L=b.decode().splitlines();h=L[0].split('\t');assert h[:3]==['hailu',str(FORMAT),str(v)];R={n:(s,int(k)) for s,k,n in (l.split('\t') for l in L[1:])}
    assert int(h[3])==len(R) and int(h[4])==sum(k for _,k in R.values());return v,b,R,json.loads((FROZEN/f'{v}.rom.json').read_text())
FIRST=['main/ui/logbook/art/chart/7.jpg','main/ui/logbook/art/ship/04.png','main/ui/logbook/art/scene/logo.png']      # 导入那一页要用的，那时候还没有资源包，app 也带一份
def letters(root,to):
    """导入那一页的字：从写着那些字的源码里数出来，只留这些，几十 KB"""
    from fontTools import subset
    from fontTools.ttLib import TTFont
    src=root/'towns/navigation/fonts/LXGWWenKaiScreen.ttf';at=[p for p in(root/'app/ios/loading.inc',root/'app/ios/intake.inc',root/'app/parcel.h',root/'app/carry.h',root/'app/carry_apple.inc',root/'app/prep.inc',root.parent/'port/gpu/bring.inc',root.parent/'port/gpu/carry_win.inc',root.parent/'port/android/bring.inc',root.parent/'port/android/bring.cpp') if p.exists()];K=sorted({ord(c) for p in at for c in p.read_text() if ord(c)>0x7f}|set(range(0x20,0x7f)))
    f=TTFont(src,recalcTimestamp=False);o=subset.Options();o.name_IDs=['*'];o.notdef_outline=True;s=subset.Subsetter(o);s.populate(unicodes=K);s.subset(f);to.parent.mkdir(parents=True,exist_ok=True);f.save(to);return to
def yard(root):
    """(主仓的 main/, 备料的账)。自己就是主仓、或者不在 git 工作区里（Studio 上那份，没有 .git，可外层夹子是个仓，git 会往上认错），回 (None, 为什么)"""
    r=sp.run(['git','rev-parse','--path-format=absolute','--git-common-dir','--git-path','beiliao.json'],cwd=root,capture_output=True,text=True)
    if r.returncode or not (root.parent/'.git').exists():return None,'没核旧素材：这里不是 git 工作区，给玩家的包别在这儿打'
    a,b=map(Path,r.stdout.splitlines());top=a.parent/'main';return (None,'') if top.resolve()==root.resolve() else (top,b)
def guard(root,new,gone):
    """分支工作区里常留着主仓已经换掉、删掉的旧素材，会盖住资源包里新的。打 app 前拦住：备料拷来、自己没动过、又和主仓不一样的，就是旧货；
    主仓有、这里从没备过的，就是漏了备料。自己做的、改过的放行，回一句话点出名字。new、gone：和冻住那版比，多了变了的、少了的。
    该随包走的样样拿主仓当准比，不先看它和冻住那版一不一样：旧货正好就是冻住那版的，主仓换了新的，包里会一声不响地没带上（安卓 0.1.3819 漏了 direct.bin、traffic.pack，2026-12-27）。
    那两样还是 main-build 在各工作区自己重烘的：和冻住那版一字不差的，不管账，一律不算自己做的。
    比的都是内容：大小会碰巧一样，时间会被拷贝带旧（2026-12-27）。
    环境里有 HAILU_FORMAL=1（出给玩家的包，各平台打包脚本自己设）：连自己做的、自己删的也不许有"""
    top,book=yard(root)
    if not top:return book
    had=json.loads(book.read_text()) if book.exists() else {};b=Book()
    if any(isinstance(v,list) for v in had.values()):sys.exit('备料的账还是老格式（只记大小和时间，核不准），不打包：先重跑 zsh 交接/工具/备料.sh')
    A,B=({'main/'+f.relative_to(r).as_posix():f for f in manifest.files(r)} for r in (root,top));ours,theirs=(set(sp.run(['git','ls-files','-z','.'],cwd=r,capture_output=True,text=True,check=True).stdout.split('\0')) for r in(root,top))      # 进版本库的归版本库管，在这边改了名、删了的也是
    def differ(n):
        return n not in B or b.of(A[n].resolve())!=b.of(B[n].resolve())
    def mine(n):
        if n not in new and Path(n).suffix in HOLD:return False
        return had.get(n)!=b.of(A[n].resolve())                # 和 备料.sh 同一个认法
    odd=[n for n in sorted(A) if n[5:] not in ours and differ(n)];old=[n for n in odd if not mine(n)];own=[n for n in odd if mine(n)];b.save()
    less=sorted(n for n in set(B)-set(A) if n[5:] not in ours|theirs and n not in had);cut=sorted(n for n in gone if n in B and n in had)
    if old or less:
        T=['这个工作区的素材没跟上主仓，不打包：']
        if x:=[n for n in old if n in B]:T.append(f'  主仓换过、这里还是旧的 {len(x)} 个：'+'、'.join(x[:12]))
        if x:=[n for n in old if n not in B]:note=root/'bin/旧素材.txt';note.write_text(''.join(str(A[n])+'\n' for n in x));T.append(f'  主仓已经删掉、这里还留着的 {len(x)} 个：'+'、'.join(x[:12])+f'\n    全单在 {note}，核过就删')
        if less:T.append(f'  主仓有、这里没备过的 {len(less)} 个：'+'、'.join(less[:12]))
        sys.exit('\n'.join([*T,'  旧的和没备过的，合上主线再跑 zsh 交接/工具/备料.sh']))
    if (own or cut) and os.environ.get('HAILU_FORMAL')=='1':sys.exit(f'给玩家的包不打：和主仓不一样、自己做的 {len(own)} 个，自己删的 {len(cut)} 个：'+'、'.join([*own,*cut][:12])+'。先交进主仓；是合主线以前重烘出来的，重跑 main-build，或者删掉它再跑 zsh 交接/工具/备料.sh')
    return f'和主仓不一样、自己做的 {len(own)} 个，自己删的 {len(cut)} 个（给玩家的包两样都该是 0）'+('：'+'、'.join([*own,*cut][:40]) if own or cut else '')
def baked(root,app):
    """素材清单以外、也跟着 app 走的：编的时候顺手烘出来的航道表、先备画法的单子、机器码和它的地址表，还有开局档。它们不归备料管，旧了没人说
    （安卓带着旧航道、少 74 条的单子打过两回包，2026-12-26）。样样和主仓比，差一份、主仓没有，都点名；给玩家的包就停。
    着色器成品不在这儿比：各平台各编各的，拿源码核（iPhone 打包时现编；Mac 见 mac/build.py；安卓 apk.py 的 fresh；Windows game.py 的 stale）"""
    top,_=yard(root)
    if not top:return ''
    good={'main/'+f.relative_to(root).as_posix() for f in manifest.files(root)};git=set(sp.run(['git','ls-files','-z','.'],cwd=root,capture_output=True,text=True,check=True).stdout.split('\0'));bad=[]
    L={n:p for n,p in app.items() if n not in good and n[5:] not in git and n not in('main/app/first.ttf','main/romfs.app.pack')};L.update({'main/towns/host/baked/'+f.name:f for f in (root/'towns/host/baked').glob('*.bin')})      # 机器码 iPhone 是嵌在程序里的，也核。前两样是打包时现做的
    for n,p in sorted(L.items()):
        q=top/n[5:]
        if not q.is_file():bad.append(n+'（主仓没有）')
        elif digest(p)!=digest(q):      # 都小，直接算，不走 Book 的账
            x,y=p.stat(),q.stat();bad.append(f'{n}（这里 {x.st_size:,}，主仓 {y.st_size:,}，{"这里" if x.st_mtime<y.st_mtime else "主仓"}的早）')
    s=f'烘出来的 {len(L)} 份都和主仓比过，不一样 {len(bad)} 份'+('：'+'、'.join(bad[:12]) if bad else '')
    if bad and os.environ.get('HAILU_FORMAL')=='1':sys.exit('给玩家的包不打：'+s+'\n  合上主线，在 main 里重跑 ./main-build town、./main-build all；还不一样，就是主仓那份没重出')
    return s
def like(app,need,root):
    """照放出去的那版核。主仓的素材往前走了，还要从老切点补出一个平台，就拿同一切点已经放出去的 Mac 版当准，不跟主仓比。
    要明写才走：HAILU_LIKE=那个包的路径，HAILU_LIKE_SHA=它的 SHA-256。校验码对不上，素材、航道表、机器码、res.txt 多一个、少一个、差一个字节，都不打。
    着色器成品（.metallib）各平台各编各的，不在这儿比；程序本身也是"""
    src=Path(os.environ['HAILU_LIKE']);want=os.environ.get('HAILU_LIKE_SHA','').lower()
    if not src.is_file() or not re.fullmatch('[0-9a-f]{64}',want) or digest(src)!=want:sys.exit(f'不打包：参照的包不对，或者校验码没给、对不上：{src}')
    if src.suffix=='.apk':return f'照 {src.name} 核（{want[:16]}），没跟主仓比：逐个在 port/android/apk.py 的 like 里核'      # 安卓从老切点出补版
    mine={n:digest(p) for n,p in app.items()};mine.update({'main/towns/host/baked/'+f.name:digest(f) for f in (root/'towns/host/baked').glob('*.bin')});mine['res.txt']=hashlib.sha256(need.encode()).hexdigest();at='/Contents/Resources/game/'
    with zipfile.ZipFile(src) as z:
        ref={n.split(at,1)[1]:hashlib.sha256(z.read(i)).hexdigest() for i in z.infolist() if at in (n:=i.filename if i.flag_bits&0x800 else i.filename.encode('cp437').decode('utf8')) and not i.is_dir() and not n.endswith('.metallib')}
    mine={n:h for n,h in mine.items() if not n.endswith('.metallib')};more,less,odd=sorted(set(mine)-set(ref)),sorted(set(ref)-set(mine)),sorted(n for n in mine if n in ref and mine[n]!=ref[n])
    if len(ref)<100:sys.exit(f'不打包：参照的包里只找到 {len(ref)} 个素材，不像 Mac 版')
    if more or less or odd:sys.exit(f'不打包：和 {src.name} 不一样\n  多出来 {len(more)} 个：'+'、'.join(more[:20])+f'\n  缺 {len(less)} 个：'+'、'.join(less[:20])+f'\n  内容不同 {len(odd)} 个：'+'、'.join(odd[:20]))
    return f'照 {src.name} 核过（{want[:16]}）：{len(ref)} 个，多 0，少 0，不同 0。没跟主仓比'
def split(root=MAIN,v=None,work=None):
    """打 app 用。回 (app 要带的 {路径: 本机文件}, res.txt 的内容, 说明)。不分平台的都在这儿，开局档、原版程序的地址表、航道也在；着色器和机器码各平台自己加"""
    v,b,was,rw=load(v);now=goods(root);app={'main/'+f.relative_to(root).as_posix():f.resolve() for f in manifest.files(root) if f.suffix not in HOLD};B=root/'coasts/sailing/build'
    saves={p for s in re.findall(r'"(towns/[^"]+/save)"',(B/'tables.h').read_text()) for p in (root/s).rglob('*') if p.is_file()}
    app.update({'main/'+f.relative_to(root).as_posix():f.resolve() for f in {*saves,*(p for p in (root/'towns/host/baked').glob('*') if p.suffix!='.bin')}});app['main/coasts/sailing/build/fairways.bin']=B/'fairways.bin';app['main/coasts/sailing/build/bin/pipes.json']=root/'coasts/sailing/bin/pipes.json'
    new=[n for n,(p,k,s) in now.items() if was.get(n,('',))[0]!=s];gone=sorted(set(was)-set(now));cover={};old='HAILU_LIKE' in os.environ;said='' if old else guard(root,new,gone)
    for n in new:
        if n==ROM and ROM in was:
            r=inner(root);N=sorted(x for x in r if rw.get(x)!=r[x]);to=(work or root/'bin')/'romfs.app.pack'
            if N:q=FROZEN/f'{v}.part.json';small(root,N,to,json.loads(q.read_text()) if q.exists() else {});cover['main/romfs.app.pack']=to
        else:cover[n]=now[n][0]
    more='' if old else baked(root,app);app.update(cover);app.update({n:(root/n[5:]).resolve() for n in FIRST if n not in app});app['main/app/first.ttf']=letters(root,(work or root/'bin')/'first.ttf');size=sum(p.stat().st_size for p in cover.values());T=[f'配第 {v} 版资源包：app 带素材 {len(app)} 个，{sum(p.stat().st_size for p in app.values())/1e6:.1f} MB；其中盖掉或新加的 {len(cover)} 个，{size/1e6:.1f} MB；资源包里不要了的 {len(gone)} 个']
    if cover:T.append('  盖掉或新加的：'+'、'.join(sorted(cover)[:12])+(f' 等 {len(cover)} 个' if len(cover)>12 else ''))
    if said:T.append(said)
    if more:T.append(more)
    if size>LOUD:T.append('盖掉的过了 300 MB，报作者定要不要出下一版')
    need='\n'.join(['\t'.join(['hailu',str(FORMAT),str(v),hashlib.sha256(b).hexdigest()]),*gone])+'\n'
    if old:T.append(like(app,need,root))
    return app,need,'\n'.join(T)
def same(L):
    """冻之前和主仓逐个比，差一个都不冻"""
    top,why=yard(MAIN);assert top or not why,'冻要在工作区里冻，好和主仓比'
    if not top:return
    M={'main/'+f.relative_to(top).as_posix():f for f in manifest.files(top) if f.suffix in HOLD};more,less=sorted(set(L)-set(M)),sorted(set(M)-set(L))
    with ThreadPoolExecutor(8) as e:D=[n for n,h in zip(M,e.map(digest,M.values())) if n in L and L[n][2]!=h]
    assert not more and not less and not D,('和主仓的素材不一样，先对齐：我多、我少、内容不同',more[:9],less[:9],D[:9]);print(f'和主仓逐个比过：多 0，少 0，不同 0（{len(M)} 个）')
def freeze(v,to):
    L=goods(MAIN);same(L);bad=[n for n in L if not re.fullmatch(r'[A-Za-z0-9._/-]+',n)];assert not bad,('名字只许英文数字',bad[:5]);assert len({n.lower() for n in L})==len(L),'有只差大小写的名字'
    N=sorted(L,key=str.encode);head='\t'.join(['hailu',str(FORMAT),str(v),str(len(N)),str(sum(L[n][1] for n in N))]);b=('\n'.join([head,*(f'{L[n][2]}\t{L[n][1]}\t{n}' for n in N)])+'\n').encode()
    FROZEN.mkdir(exist_ok=True);t=FROZEN/f'{v}.tsv';assert v==0 or not t.exists() or t.read_bytes()==b,f'第 {v} 版已经冻住，内容和现在的不一样；冻住的不许改，出下一版'
    out=Path(to)/name(v);part=out.with_suffix('.part')
    with zipfile.ZipFile(part,'w',allowZip64=False) as z:
        def put(n,size,write):
            k=zipfile.ZipInfo(n,(2026,1,1,0,0,0));k.external_attr=0o644<<16;k.create_system=3;to=PAGE if size>=65536 else 4;q=-(z.fp.tell()+30+len(n.encode()))%to
            if q:q+=to if q<4 else 0;k.extra=struct.pack('<HH',0xd935,q-4)+bytes(q-4)
            k.file_size=size
            with z.open(k,'w') as o:write(o)
            k.extra=b''                                        # 垫的字节只在本地头里有用；不清掉，关包时末尾的目录会把它们再抄一遍，白占 32 MB
        put('res.tsv',len(b),lambda o:o.write(b))
        for n in N:
            def copy(o,p=L[n][0],want=L[n][2]):
                h=hashlib.sha256()
                with p.open('rb') as f:
                    while c:=f.read(1<<20):h.update(c);o.write(c)
                assert h.hexdigest()==want,('打包时素材变了，重来',p)
            put(n,L[n][1],copy)
    assert part.stat().st_size<1<<32;part.replace(out);t.write_bytes(b);(FROZEN/f'{v}.rom.json').write_text(json.dumps(inner(MAIN),indent=0,sort_keys=True,ensure_ascii=False)+'\n');(FROZEN/f'{v}.part.json').write_text(json.dumps(pieces(MAIN/'romfs.pack'),indent=0,ensure_ascii=False)+'\n')
    print(out,f'{out.stat().st_size/1e6:.0f} MB，{len(N)} 个文件；清单 {hashlib.sha256(b).hexdigest()[:16]}，整包 {digest(out)[:16]}');return out
if __name__=='__main__':
    a=sys.argv[1:]
    if a[:1]==['冻'] and len(a)>1:freeze(int(a[1]),a[2] if len(a)>2 else MAIN/'bin')
    elif a[:1]==['记段'] and len(a)>2:
        import tempfile
        v=int(a[1]);want=load(v)[2]
        with zipfile.ZipFile(a[2]) as z,tempfile.NamedTemporaryFile() as f:
            assert hashlib.sha256(z.read('res.tsv')).hexdigest()==hashlib.sha256(load(v)[1]).hexdigest(),'不是这一版的资源包'
            with z.open(ROM) as i:
                while c:=i.read(1<<22):f.write(c)
            f.flush();assert digest(f.name)==want[ROM][0],'箱子和清单对不上';R=pieces(f.name);(FROZEN/f'{v}.part.json').write_text(json.dumps(R,indent=0,ensure_ascii=False)+'\n');print(f'记了 {len(R)} 个文件、{sum(len(x.split()) for x in R.values())} 段')
    elif a[:1]==['比']:
        A,t,said=split(v=int(a[1]) if len(a)>1 else None);print(said);[print('  盖',n,f'{p.stat().st_size/1e6:.1f} MB') for n,p in sorted(A.items()) if Path(n).suffix in HOLD and n not in FIRST and n not in('main/app/first.ttf','main/coasts/sailing/build/fairways.bin')][:60];[print('  不要',l) for l in t.splitlines()[1:]]
    else:sys.exit(__doc__)
