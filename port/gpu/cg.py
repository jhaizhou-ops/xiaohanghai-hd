#!/usr/bin/env python3
"""CG 替身（cg*.mm）的依赖、编译、对图。cg.py 取：下依赖到 port/dl/cg ｜ 编：编出 gen/gpu/cg/libcg.a ｜ 测：两边各画一套，逐格比 ｜ 页：真页面对图计时 ｜ 换行：断行对拍 ｜ 字体：重做 font/figures.ttf ｜ 收：删掉真机上的 uw4-cg"""
import os,re,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
HERE=Path(__file__).resolve().parent;PORT=HERE.parent;ROOT=PORT.parent;MAIN=ROOT/'main';sys.path[:0]=[str(HERE)]
import win
D=PORT/'dl/cg';O=PORT/'gen/gpu/cg';SK=D/'skia';HB=D/'harfbuzz-15.2.0/src';AV=D/'libavif-1.4.2';DAV=D/'dav1d/clang64';TEST=HERE/'cgtest'
# 版本钉死。Skia 用 SkiaSharp 编好的动态库（只用它的 C 接口），HarfBuzz、libavif 自己从源码编，dav1d 用 MSYS2 编好的静态库
SKIA='4.159.0';SKREV='b2cfee470d3dd16c94fdc84e68184795aead852e';SKH='sk_types sk_canvas sk_paint sk_path sk_pathbuilder sk_image sk_shader sk_patheffect sk_pixmap sk_codec sk_data sk_stream'.split()
def fetch():
    import json,io,tarfile,zipfile,urllib.request,shutil,time
    def get(u):
        for i in range(8):
            try:
                b=urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'build'}),timeout=300).read()
                if not b.lstrip()[:5].lower()==b'<?xml':return b
            except Exception as e:print('再试',u,e)
            time.sleep(2+i*3)
        raise SystemExit('下不来 '+u)
    (SK/'include/c').mkdir(parents=True,exist_ok=True)
    if not (SK/'libSkiaSharp.dll').exists():
        z=zipfile.ZipFile(io.BytesIO(get(f'https://api.nuget.org/v3-flatcontainer/skiasharp.nativeassets.win32/{SKIA}/skiasharp.nativeassets.win32.{SKIA}.nupkg')))
        for a,b in(('runtimes/win-x64/native/libSkiaSharp.dll','libSkiaSharp.dll'),('LICENSE.txt','LICENSE.txt'),('THIRD-PARTY-NOTICES.txt','THIRD-PARTY-NOTICES.txt')):(SK/b).write_bytes(z.read(a))
    for h in SKH:
        p=SK/f'include/c/{h}.h'
        if not p.exists() or b'SK_C' not in p.read_bytes():p.write_bytes(get(f'https://raw.githubusercontent.com/mono/skia/{SKREV}/include/c/{h}.h'))
    def tar(u,keep,to):
        with tarfile.open(fileobj=io.BytesIO(get(u))) as t:t.extractall(to,[m for m in t if keep(m.name)],filter='data')
    if not HB.exists():tar('https://github.com/harfbuzz/harfbuzz/releases/download/15.2.0/harfbuzz-15.2.0.tar.xz',lambda n:'/src/' in n or n.endswith('COPYING'),D)
    if not AV.exists():tar('https://github.com/AOMediaCodec/libavif/archive/refs/tags/v1.4.2.tar.gz',lambda n:re.search(r'/(src|include|third_party)/|/LICENSE$',n),D)
    if not DAV.exists():
        (D/'dav1d').mkdir(exist_ok=True);f=D/'d.zst';f.write_bytes(get('https://repo.msys2.org/mingw/clang64/mingw-w64-clang-x86_64-dav1d-1.5.5-1-any.pkg.tar.zst'));sp.run(['tar','xf',str(f),'-C',str(D/'dav1d')],check=True);f.unlink()
    print('依赖齐了')
INC=['-I',str(SK),'-I',str(HB),'-I',str(AV/'include')]
AVC='alpha avif codec_dav1d colr colrconvert diag exif gainmap io mem obu properties rawdata read reformat reformat_libsharpyuv reformat_libyuv sampletransform scale stream utils write'.split()
def jobs():
    """（名字，源文件，参数）；win.py、game.py 可以直接并进自己的清单"""
    P=['-march=x86-64-v3','-O2','-w','-D_WIN32_WINNT=0x0A00'];C=[*win.F,*win.OBJC,*INC,*(['-gline-tables-only'] if os.environ.get('LINE') else []),*(['-DCG_COST=1'] if os.environ.get('COST') else [])]
    return [(n,HERE/f'{n}.mm',C) for n in('cg','cg_image','cg_text')]+[('cg_rc',HERE/'cg_rc.cpp',P),('cg_harfbuzz',HB/'harfbuzz.cc',[*P,'-std=c++17','-fno-exceptions','-fno-rtti','-DHB_NO_WIN1256','-DHB_NO_PAINT','-DHB_NO_COLOR','-DHB_NO_VAR','-DHB_NO_MATH'])]+[('cg_avif_'+n,AV/f'src/{n}.c',[*P,'-DAVIF_CODEC_DAV1D=1','-I',str(AV/'include'),'-I',str(AV/'src'),'-I',str(AV/'third_party/libyuv/include'),'-I',str(DAV/'include')]) for n in AVC]+[('cg_yuv_'+n,AV/f'third_party/libyuv/source/{n}.c',[*P,'-I',str(AV/'third_party/libyuv/include')]) for n in('planar_functions','row_common','scale','scale_any','scale_common')]
LIBS=[str(SK/'libSkiaSharp.dll'),str(DAV/'lib/libdav1d.a')];SHIP=[SK/'libSkiaSharp.dll']      # 链接时加的；要随程序放的动态库
def build(extra=(),out=O):
    out.mkdir(parents=True,exist_ok=True);J=[*jobs(),*extra];hs=max(p.stat().st_mtime for p in[*HERE.glob('cg*.h'),*(HERE/'inc').rglob('*.h'),*(PORT/'win').rglob('*.h'),*(HERE/'font').glob('*.ttf')])
    def go(j):
        n,s,a=j;o=out/f'{n}.o';k=out/f'{n}.cmd';own=str(HERE) in str(s)
        if o.exists() and k.exists() and k.read_text()==repr(a) and o.stat().st_mtime>max(s.stat().st_mtime,hs if own else 0):return n,0,''
        cc=win.CXX if s.suffix in('.mm','.cc','.cpp') else win.CXX[:-2];r=sp.run([cc,*a,'-c',str(s),'-o',str(o)],cwd=MAIN,capture_output=True,text=True)
        if r.returncode:o.unlink(missing_ok=True)
        else:k.write_text(repr(a))
        return n,r.returncode,r.stderr
    with ThreadPoolExecutor(8) as p:R=list(p.map(go,J))
    for n,c,e in R:
        if c:
            L=[l for l in e.splitlines() if 'error' in l];print(f'== {n} {len(L)} 处');print('\n'.join('  '+re.sub(r'^.*/(port|main)/','',l)[:260] for l in L[:int(os.environ.get('N',30))]))
    if any(r[1] for r in R):return False
    lib=out/'libcg.a';lib.unlink(missing_ok=True);sp.run([str(win.BIN/'llvm-ar'),'qc',str(lib),*[str(out/f'{j[0]}.o') for j in jobs()]],check=True);sp.run([str(win.BIN/'llvm-ranlib'),str(lib)]);return True
def extra(f):
    """三个原字体没有的：‹ ›（Mac 上在 Baskerville 里）和回车键的 ↵（Mac 借系统字体）。自己画的多边形，宽和外框照 Mac 量到的"""
    from fontTools.pens.ttGlyphPen import TTGlyphPen
    R=[(60,434),(268,217),(60,0),(31,22),(165,217),(31,412)];S={0x203a:(302,R),0x2039:(302,[(302-x,y) for x,y in reversed(R)]),0x21b5:(1000,[(90,340),(330,530),(330,385),(783,385),(783,777),(873,777),(873,295),(330,295),(330,150)])}
    for u,(w,P) in S.items():
        n=f'uni{u:04X}';p=TTGlyphPen(None);p.moveTo(P[0]);[p.lineTo(q) for q in P[1:]];p.closePath();f['glyf'][n]=p.glyph();f['hmtx'][n]=(w,min(x for x,_ in P));n in f.getGlyphOrder() or f.setGlyphOrder(f.getGlyphOrder()+[n])
        for t in f['cmap'].tables:
            if t.isUnicode():t.cmap[u]=n
    f['maxp'].numGlyphs=len(f.getGlyphOrder())
def font():
    """数字字体：Baskervville（OFL）取半粗、等宽齐高数字，裁到西文，再把每个字的宽和字距改成 Mac 上 Baskerville-SemiBold 的，排版就一个像素不差"""
    from fontTools.ttLib import TTFont,newTable;from fontTools.varLib.instancer import instantiateVariableFont;from fontTools.subset import Subsetter,Options;from fontTools.pens.ttGlyphPen import TTGlyphPen;from fontTools.pens.transformPen import TransformPen;from fontTools.pens.recordingPen import DecomposingRecordingPen;from fontTools.ttLib.tables._k_e_r_n import KernTable_format_0
    src=Path(sys.argv[2]);f=TTFont(src);instantiateVariableFont(f,{'wght':655},inplace=True);g=f['GSUB'].table;T=[l.split()[1:] for l in (HERE/'font/字宽.txt').read_text().split('\n') if l]
    def sub(tag):
        m={}
        for r in g.FeatureList.FeatureRecord:
            if r.FeatureTag==tag:
                for i in r.Feature.LookupListIndex:
                    for s in g.LookupList.Lookup[i].SubTable:m.update(getattr(getattr(s,'ExtSubTable',s),'mapping',{}))
        return m
    A,B=sub('lnum'),sub('tnum')
    for t in f['cmap'].tables:
        for k in range(48,58):
            if k in t.cmap:x=t.cmap[k];x=A.get(x,x);t.cmap[k]=B.get(x,x)
    W={int(a,16):int(b) for a,b in(x.split(':') for x in T[0])};o=Options();o.layout_features=[];o.hinting=False;o.name_IDs=[0,1,2,3,4,6,13,14];o.glyph_names=False;s=Subsetter(o);s.populate(unicodes=W);s.subset(f)
    c=f.getBestCmap();gs=f.getGlyphSet();G={};K=.945;X={int(a,16):tuple(map(int,b.split(','))) for a,b in(x.split(':') for x in T[2])};from fontTools.pens.boundsPen import BoundsPen
    def bars(u,x0,y0,x1,y1,t=90):      # 加减乘等：原字形太细，照外框和 90 的粗画直条
        cx,cy=(x0+x1)/2,(y0+y1)/2;h=t/2;R=lambda a,b,c_,d:[(a,b),(a,d),(c_,d),(c_,b)]
        if u==0x2212:return [R(x0,y0,x1,y1)]
        if u==0x3d:return [R(x0,y0,x1,y0+t),R(x0,y1-t,x1,y1)]
        P=[(-1,-h),(-1,h),(-h,h),(-h,1),(h,1),(h,h),(1,h),(1,-h),(h,-h),(h,-1),(-h,-1),(-h,-h)];r=(x1-x0)/2;P=[(p*r if abs(p)==1 else p,q*(y1-y0)/2 if abs(q)==1 else q) for p,q in P]
        if u==0xd7:k=.7071;L=r/k-h;P=[((p/r*L if abs(p)==r else p),(q/((y1-y0)/2)*L if abs(q)==(y1-y0)/2 else q)) for p,q in P];P=[(k*(p-q),k*(p+q)) for p,q in P]
        return [[(cx+p,cy+q) for p,q in P]]
    for u,n in c.items():      # 每个字撑到 Mac 那款同样的外框里；框差得太多的只按大写高缩
        if n in G:continue
        r=DecomposingRecordingPen(gs);gs[n].draw(r);b=BoundsPen(gs);gs[n].draw(b);q=TTGlyphPen(None);w=W[u];z=X.get(u)
        if u in(0x2b,0xd7,0x2212,0x3d):
            for o_ in bars(u,*z):q.moveTo(o_[0]);[q.lineTo(p_) for p_ in o_[1:]];q.closePath()
        elif z and b.bounds:
            x0,y0,x1,y1=b.bounds;sx=(z[2]-z[0])/max(1,x1-x0);sy=(z[3]-z[1])/max(1,y1-y0);sx=min(K*1.2,max(K*.8,sx));sy=min(K*1.2,max(K*.8,sy));r.replay(TransformPen(q,(sx,0,0,sy,(z[0]+z[2])/2-sx*(x0+x1)/2,(z[1]+z[3])/2-sy*(y0+y1)/2)))
        G[n]=(q.glyph(),w)
    for n,(q,w) in G.items():f['glyf'][n]=q;q.recalcBounds(f['glyf']);f['hmtx'][n]=(w,getattr(q,'xMin',0) or 0)
    k=newTable('kern');k.version=0;z=KernTable_format_0();z.coverage=1;z.format=0;z.kernTable={(c[int(a,16)],c[int(b,16)]):int(v) for a,b,v in((*x.split(':')[0].split('.'),x.split(':')[1]) for x in T[1]) if int(a,16) in c and int(b,16) in c};k.kernTables=[z];f['kern']=k
    f['hhea'].ascent,f['hhea'].descent,f['hhea'].lineGap=896,-247,0
    for r in f['name'].names:
        if r.nameID in(1,3,4):r.string='UW4 Figures'
        if r.nameID==6:r.string='UW4Figures'
    for t in('GSUB','GPOS','GDEF','STAT','DSIG','gasp','prep','fpgm','cvt '):
        if t in f:del f[t]
    extra(f);f.save(HERE/'font/figures.ttf');print('font/figures.ttf',(HERE/'font/figures.ttf').stat().st_size,'字节',len(W)-len(set(W)-set(c)),'个字，缺',[hex(x) for x in set(W)-set(c)])
FAR='uw4-cg'
if __name__=='__main__':win.FAR=FAR      # 只在单独跑这个脚本时换目录；别的脚本导入它不许改
FILES={'a.webp':'ui/logbook/art/real/hall/007.webp','b.jpg':'ui/logbook/art/paper.jpg','c.png':'ui/logbook/art/ship/04.png','d.avif':'ui/logbook/art/love/6_06.avif','e.avif':'ui/logbook/art/love/6_10.avif','LXGWWenKaiScreen.ttf':'towns/navigation/fonts/LXGWWenKaiScreen.ttf','MaShanZheng-Regular.ttf':'towns/navigation/fonts/MaShanZheng-Regular.ttf'}
MACF='-O2 -std=c++20 -w -fobjc-arc -framework Foundation -framework CoreGraphics -framework CoreText -framework ImageIO -framework AppKit'.split()
def push(L):
    import hashlib,json,tarfile
    k={n:hashlib.md5(Path(p).read_bytes()).hexdigest() for n,p in L.items()};note=O/'sent.json';was=json.loads(note.read_text()) if note.exists() else {}
    if sp.run(['ssh',*win.SSH,win.HOST,f'if exist {FAR} (echo 有) else mkdir {FAR}'],capture_output=True).stdout.strip()==b'':was={}
    new=[n for n in L if was.get(n)!=k[n]]
    if new:
        t=O/'send.tgz'
        with tarfile.open(t,'w:gz',compresslevel=1) as z:
            for n in new:z.add(L[n],n)
        sp.run(['scp','-q',*win.SSH,str(t),f'{win.HOST}:{FAR}/'],check=True);sp.run(['ssh',*win.SSH,win.HOST,f'cd {FAR} && tar xzf send.tgz && del send.tgz'],check=True);t.unlink();note.write_text(json.dumps({**was,**k}));print('送了',len(new),'个')
def exe(name,src,flags=None,more=()):
    X=[(name,src,[*(flags or win.F),*win.OBJC,*INC]),*more,('fnd' if not flags else 'fnd_game',HERE/'fnd.mm',[*(flags or win.F),*win.OBJC]),('apple',PORT/'win/apple.c',[*win.F,'-x','c','-DPORT_WIN_POSIX','-DPORT_OBJC','-fblocks']),('posix',PORT/'win/posix.c',[*win.F,'-x','c','-DPORT_WIN_POSIX']),('stub',TEST/'stub.mm',[*win.F,*win.OBJC]),('root',HERE/'root.cpp',[*win.F,'-fobjc-runtime=gnustep-2.0'])]
    if not build(X):sys.exit(1)
    e=O/f'{name}.exe';r=sp.run([win.CXX,*[str(O/f'{x[0]}.o') for x in X],str(O/'libcg.a'),*LIBS,str(win.OB.parents[1]/'b/libobjc.a'),*WLIB,'-static','-Wl,--stack,67108864','-o',str(e)],capture_output=True,text=True)
    if r.returncode:print('没链上',sorted(set(re.findall(r'undefined symbol: (.*)',r.stderr))) or r.stderr[-2000:]);sys.exit(1)
    return e
WLIB='-lpthread -lsynchronization -lwinmm -lgdi32 -luser32 -lbcrypt -lole32 -lshell32'.split()
def far(cmd,t=60):
    r=sp.run(['ssh',*win.SSH,win.HOST,f'cd {FAR} && {cmd}'],stdout=sp.PIPE,stderr=sp.STDOUT,timeout=t+20);o=r.stdout.decode(errors='replace')
    def name(m):      # 崩了：地址翻成行
        x=sp.run([str(win.BIN/'llvm-symbolizer'),'--obj='+str(O/m[1]),'--relative-address','-i','-f','-p','--functions=short',m[2]],capture_output=True,text=True).stdout.strip().replace('\n',' ← ');return m[0]+' '+x[:400]
    return re.sub(r'(\w+\.exe)\+(0x[0-9a-f]+)',name,o)
def cells(p):
    import numpy as np;b=p.read_bytes();i=0;R=[]
    while i<len(b):j=b.index(b'\n',i);n=b[i:j].decode();k=b.index(b'\n',j+1);w,h,c=map(int,b[j+1:k].split());R.append((n,np.frombuffer(b,np.uint8,w*h*c,k+1).reshape(h,w,c)));i=k+1+w*h*c
    return R
def test(name='cells',args='.',src=None,files={}):
    import numpy as np;from PIL import Image
    src=src or TEST/f'{name}.mm';M=O/'mac';M.mkdir(parents=True,exist_ok=True);L={**{n:MAIN/p for n,p in FILES.items()},**files}
    for n,p in L.items():
        q=M/n;q.is_symlink() and q.unlink();q.exists() or q.symlink_to(p)
    sp.run(['clang++',*MACF,str(src),'-o',str(M/name)],check=True);r=sp.run([str(M/name),'.'],cwd=M,capture_output=True);print('Mac',r.returncode,(r.stdout+r.stderr).decode(errors='replace').strip())
    e=exe(name,src);push({**L,f'{name}.exe':e,'libSkiaSharp.dll':SK/'libSkiaSharp.dll'});print('Win',far(f'{name}.exe {args} 2>&1').strip());sp.run(['scp','-q',*win.SSH,f'{win.HOST}:{FAR}/{name}.bin',str(O/f'{name}.bin')],check=True)
    compare(name)
def compare(name):
    import numpy as np;from PIL import Image;M=O/'mac'
    A,B=cells(M/f'{name}.bin'),cells(O/f'{name}.bin');P=O/('png' if name=='cells' else name);P.mkdir(exist_ok=True);[x.unlink() for x in P.glob('*.png')];print(f'{len(A)} 格对 {len(B)} 格\n| 格 | 平均差 | 最大差 | 差超 8 级 |\n|---|---|---|---|')
    for i,((n,a),(m,b)) in enumerate(zip(A,B)):
        if n!=m or a.shape!=b.shape:print('对不上',n,a.shape,m,b.shape);continue
        d=np.abs(a.astype(int)-b);d=d[:,:,:3] if '跳过透明' in n else d;print(f'| {n} | {d.mean():.3f} | {d.max()} | {100*(d.max(2)>8).mean():.2f}% |')
        def v(x):
            if x.shape[2]==1:return np.repeat(x,3,2)
            y=x[:,:,:3].astype(int);y=y[:,:,::-1] if '小端' in n else y;return np.clip(y+(200*(255-x[:,:,3:].astype(int))//255 if '跳过透明' not in n else 0),0,255).astype(np.uint8)
        z=np.concatenate([v(a),v(b),np.repeat(np.clip(d.max(2,keepdims=True)*8,0,255).astype(np.uint8),3,2)],1);Image.fromarray(z).save(P/f'{i:02d}.png')
def pages():
    """真页面：缺哪张图就送哪张，直到两边都不喊缺"""
    import game;I=MAIN/'coasts/sailing/source/instruments.m';C=[x for x in [*win.OBJC,*win.over()] if x!='-std=c++20'];M=O/'mac';M.mkdir(parents=True,exist_ok=True)
    for n in('towns','ui','coasts','play'):(M/n).is_symlink() or (M/n).symlink_to(MAIN/n)
    sp.run(['clang','-O2','-w','-fobjc-arc','-fblocks','-I','ui/logbook','-I','coasts/sailing/source','-iquote','.','-I','.','-c',str(I),'-o',str(M/'instruments.o')],cwd=MAIN,check=True);sp.run(['clang++',*MACF,'-I',str(MAIN),str(TEST/'pages.mm'),str(M/'instruments.o'),'-o',str(M/'pages')],check=True)
    r=sp.run([str(M/'pages')],cwd=M,capture_output=True);print('Mac',r.returncode);print((r.stdout+r.stderr).decode(errors='replace').strip())
    G=[*game.F,'-I',str(MAIN),'-I',str(HERE)];e=exe('pages',TEST/'pages.mm',G,[('instruments',I,[*game.F,*C,'-I','ui/logbook','-I','coasts/sailing/source','-iquote','.','-I',str(MAIN)])]);note=O/'art.txt';L=set(note.read_text().split('\n')) if note.exists() else set()
    for i in range(12):
        F_={'pages.exe':e,'libSkiaSharp.dll':SK/'libSkiaSharp.dll',**{'towns/navigation/fonts/'+n:MAIN/'towns/navigation/fonts'/n for n in('LXGWWenKaiScreen.ttf','MaShanZheng-Regular.ttf')},**{'ui/logbook/art/'+n:MAIN/'ui/logbook/art'/n for n in L if n}};push(F_);o=far('pages.exe 2>&1',90);new={x for x in re.findall(r'缺图 (\S+)',o) if (MAIN/'ui/logbook/art'/x).exists()}-L
        if not new:break
        L|=new;note.write_text('\n'.join(sorted(L)))
    print('Win');print('\n'.join(dict.fromkeys(o.strip().split('\n'))));sp.run(['scp','-q',*win.SSH,f'{win.HOST}:{FAR}/pages.bin',str(O/'pages.bin')],check=True);compare('pages')
def breaks():
    """断行、行宽对拍：拿 main/ 源码里写着的中文句子，两种字体、四种宽度，两边各排一遍"""
    S=set()
    for g in('ui/logbook/*.h','ui/logbook/*.m','ui/logbook/games/*.h','play/**/*.h','play/**/*.inc','coasts/sailing/source/*.inc'):
        for f in MAIN.glob(g):S|={x.replace('\\n','') for x in re.findall(r'"((?:[^"\\\n]|\\n)*)"',f.read_text(errors='replace')) if len(re.findall('[\u4e00-\u9fff]',x))>=9 and '%' not in x and '\\' not in x.replace('\\n','')}
    f=O/'lines.txt';f.write_text('\n'.join(sorted(S)));M=O/'mac';q=M/'lines.txt';q.unlink(missing_ok=True);q.symlink_to(f);sp.run([str(M/'cells'),'.','断行'],cwd=M,check=True);push({'lines.txt':f});print(far('cells.exe . 断行 2>&1').strip());sp.run(['scp','-q',*win.SSH,f'{win.HOST}:{FAR}/breaks.txt',str(O/'breaks.txt')],check=True)
    A=(M/'breaks.txt').read_text().split('\n');B=(O/'breaks.txt').read_text().split('\n');bad=[(a,b) for a,b in zip(A,B) if a!=b];w=[(a,b) for a,b in bad if a.split('|')[0]!=b.split('|')[0]];print(f'{len(S)} 句，两种字体各四种宽：{len(A)-1} 行里断行或行宽不同的 {len(bad)} 行，其中行宽、升降不同的 {len(w)} 行');print('\n'.join(a[:220]+'\n'+b[:120] for a,b in bad[:int(os.environ.get('N',12))]))
if __name__=='__main__':
    a=sys.argv[1] if len(sys.argv)>1 else ''
    if a=='取':fetch()
    elif a=='编':sys.exit(not build())
    elif a=='字体':font()
    elif a=='测':test(*sys.argv[2:3])
    elif a=='页':pages()
    elif a=='跑':e=exe(Path(sys.argv[2]).stem,Path(sys.argv[2]));push({e.name:e});print(far(e.name+' 2>&1'))
    elif a=='换行':breaks()
    elif a=='收':print(sp.run(['ssh',*win.SSH,win.HOST,f'rmdir /s /q {FAR}'],capture_output=True).returncode);(O/'sent.json').unlink(missing_ok=True)
    else:print(__doc__)
