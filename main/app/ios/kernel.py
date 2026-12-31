"""把规则内核按 iPhone 编成一块 kernel.o。用法：kernel.py sim|phone。
照 kernel/host/Makefile 编 Mac 内核的同一份清单，只换目标系统（最低 iOS 17）和中间件放哪。
原版代码不能装进来再跑，要嵌在程序里：embed() 把每个模块分成三段，读写段只嵌到最后一个有内容的页，后面留给系统给的零页。"""
import json,os,re,shlex,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
MAIN=Path(__file__).resolve().parents[2];HOST=MAIN/'kernel/host';BAKED=MAIN/'towns/host/baked'
KINDS={'sim':('iphonesimulator','arm64-apple-ios17.0-simulator'),'phone':('iphoneos','arm64-apple-ios17.0')}
# 别的警告都不看，只有一样当错：用了 iOS 17 还没有的接口又没先问系统。写成 -w 的话连这一样也被压掉
QUIET=['-Wno-everything','-Werror=unguarded-availability']
def sdk(kind):return sp.run(['xcrun','--sdk',KINDS[kind][0],'--show-sdk-path'],capture_output=True,text=True,check=True).stdout.strip()
def target(kind):return ['-target',KINDS[kind][1],'-isysroot',sdk(kind)]
def fresh(obj,note):
    """照编译器记下的依赖看要不要重编"""
    if not obj.exists() or not note.exists():return False
    t=obj.stat().st_mtime;names=note.read_text(errors='replace').replace('\\\n',' ').split(':',1)[-1]
    return all((HOST/p).exists() and (HOST/p).stat().st_mtime<=t for p in shlex.split(names) if not p.endswith(':'))
def run_all(jobs,cwd):
    """jobs：[(名字, 命令)]，一起编；有错的都报出来"""
    def go(j):r=sp.run(j[1],cwd=cwd,capture_output=True,text=True);return j[0],r.returncode,r.stderr
    with ThreadPoolExecutor(os.cpu_count()) as pool:bad=[(n,e) for n,c,e in pool.map(go,jobs) if c]
    for n,e in bad:print('== 没编过',n,'\n'+'\n'.join([l for l in e.splitlines() if 'error:' in l][:8]))
    if bad:sys.exit(f'{len(bad)} 个没编过')
def compile(kind,out):
    plan=sp.run(['make','-n','-B','town.o'],cwd=HOST,capture_output=True,text=True,check=True).stdout
    into=target(kind);jobs=[];objs=[]
    for l in plan.splitlines():
        if not re.match(r'clang(\+\+)? .* -c ',l):continue
        a=shlex.split(l);src=next(x for x in a if re.search(r'\.(c|m|mm|cpp|cc|S)$',x));o=a.index('-o')
        obj=out/a[o+1].removeprefix('gen/');obj.parent.mkdir(parents=True,exist_ok=True);objs.append(obj);note=obj.with_suffix('.d')
        a=[x for i,x in enumerate(a) if not x.startswith('-mmacosx-version-min') and x not in('-MMD','-MP') and i not in(o,o+1) and x!='-g' and x!='-Wall']
        if not fresh(obj,note):jobs.append((src,[a[0],*into,*a[1:],*QUIET,'-MMD','-MF',str(note),'-o',str(obj)]))
    print('内核',len(objs),'个文件，要编',len(jobs));run_all(jobs,HOST);return list(dict.fromkeys(objs))
def embed(kind,out):
    """内核装载时（kernel/host/loader.c）按段名找：每个模块一段只读的原文 x0、一段读写的 W、一段加在末尾的 x1，都从整页开始、占整页。小模块（nro）合用三段，位置记在一张表里"""
    P=0x4000;up=lambda n:(n+P-1)//P*P;asm=[];cut=0
    def parts(n):
        h=dict(l[2:].split(maxsplit=1) for l in (BAKED/f'{n}.fixups.tsv').read_text().splitlines() if l[:2]=='# ');f=BAKED/f'{n}.patched.bin';b=f.read_bytes();x,p=up(int(h['TEXT_END'],16)),int(h['PATCH_OFF'],16);assert p%P==0 and x<=p<=len(b),n
        return f.resolve(),b,((0,x),(x,p),(p,up(len(b))))
    def put(f,b,lo,hi):
        n=min(hi,len(b))-lo;asm.append('.p2align 14')
        if n<=0:return
        asm.extend([f'.incbin "{f}", {lo:#x}, {n:#x}'])
        if n<hi-lo:asm.append(f'.space {hi-lo-n:#x}')
    for n in ('main','sdk'):
        f,b,(x0,w,x1)=parts(n);full=max(P,up(len(b[w[0]:w[1]].rstrip(b'\0'))));cut+=w[1]-w[0]-full
        for sect,(lo,hi) in ((f'__TEXT,__dm{n}x0',x0),(f'__DM{n}W,__img',(w[0],w[0]+full)),(f'__TEXT,__dm{n}x1',x1)):asm.append('.section '+sect);put(f,b,lo,hi)
    small=[l.split('\t')[0] for l in (BAKED/'nro.tsv').read_text().splitlines() if l and l[0]!='#' and not l.startswith('refused')];rows={n:[] for n in small}
    for i,sect in enumerate(('__TEXT,__dm_nro_x0','__DM_NRO_W,__img','__TEXT,__dm_nro_x1')):      # 小模块靠位置找，读写段不裁
        at=0;asm.append('.section '+sect)
        for n in small:f,b,x=parts(n);lo,hi=x[i];put(f,b,lo,hi);rows[n]+=[at,hi-lo];at+=hi-lo
        asm.append('.p2align 14')
    asm.extend(['.section __DATA,__dm_nro_tab','.p2align 3'])
    for n,v in rows.items():asm.extend([f'.ascii "{n}"',f'.space {32-len(n)}','.quad '+', '.join(map(str,v))])
    src=out/'embed.S';src.write_text('\n'.join(asm)+'\n');obj=out/'embed.o';sp.run(['clang',*target(kind),'-c',src,'-o',obj],check=True)
    print(f'原版代码 {obj.stat().st_size/1e6:.1f} MB，去掉空白 {cut/1e6:.1f} MB');return obj,[f'-Wl,-segprot,{s},rw,rw' for s in ('__DMmainW','__DMsdkW','__DM_NRO_W')]
def build(kind):
    out=MAIN/f'app/bin/{kind}/kernel';out.mkdir(parents=True,exist_ok=True);objs=compile(kind,out);code,flags=embed(kind,out)
    names=out/'names';names.write_text(sp.run([sys.executable,'-B',MAIN/'app/names.py'],capture_output=True,text=True,check=True).stdout)
    ko=out/'kernel.o';sp.run(['ld','-r','-arch','arm64','-exported_symbols_list',names,*objs,'-o',ko],check=True);return [ko,code],flags
if __name__=='__main__':print(build(sys.argv[1]))
