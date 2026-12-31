#!/usr/bin/env python3
"""给它自己那份《大航海时代 IV》解开以后的数据，在本机写出游戏资源包里由原版直接转得出来的那部分，再和 总单 逐个核指纹。只在一份代码仓里跑，写进这份仓的 build/ 和 main/。
出原版.py RomFS（夹子或镜像） ExeFS夹子 总单.tsv [改写工具夹子]
要的是解好的数据：程序不解密，不碰主机的密钥，也不联网。版本要 1.0.2（131072），别的版本指纹对不上，会停。
做不出来的：掺着我们重画的图的那些段、剪过的录音、开局存档、对账的答案。末尾会数清楚做出来几个、还缺几个。"""
import hashlib,os,re,shutil,struct,subprocess as sp,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];B=ROOT/'build';PATCHED=B/'patched_v131072'
def sha(p):
    with open(p,'rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def image(src,dst):
    """RomFS 夹子 → 一个镜像文件：头 32 字节，文件一个挨一个，末尾是目录（同一层按名字的字节排，一层一层往下编号）"""
    E=[[b'',src,True,0,0]];i=0
    while i<len(E):
        if E[i][2]:
            K=sorted((x.name.encode(),x,x.is_dir()) for x in E[i][1].iterdir() if x.name not in('.listing','.DS_Store'));E[i][3:]=[len(E),len(K)];E+=[[*k,0,0] for k in K]
        i+=1
    at=32;pool=t=b''
    with open(dst,'wb') as o:
        o.write(bytes(32))
        for e in E:
            if e[2]:continue
            with open(e[1],'rb') as f:shutil.copyfileobj(f,o,1<<22)
            e[3:]=[at,e[1].stat().st_size];at+=e[4]
        for n,_,d,a,b in E:t+=struct.pack('<QQIHBB',a,b,len(pool),len(n),0 if d else 1,0);pool+=n
        t+=pool;o.write(t);o.seek(0);o.write(struct.pack('<8sQQQ',b'DMROMFS1',at,len(t),len(E)))
def files(img):
    with open(img,'rb') as f:
        m,at,size,n=struct.unpack('<8sQQQ',f.read(32));assert m==b'DMROMFS1','不是认得的镜像';f.seek(at);t=f.read(size);E=[struct.unpack_from('<QQIHBB',t,24*i) for i in range(n)]
    def walk(e,q):
        for a,b,s,l,kind,_ in E[e[0]:e[0]+e[1]]:
            name=q+t[24*n+s:24*n+s+l].decode()
            if kind:yield name,a,b
            else:yield from walk((a,b),name+'/')
    return walk(E[0],'')
def step(what,f):
    try:r=f();print('  做好了' if r is None else f'  {r}',what,flush=True)
    except (Exception,SystemExit) as e:print('  没做成',what,'：',repr(e)[:200],flush=True)
def main(rom,exe,want,tool):
    assert not B.is_symlink(),'build/ 是个快捷方式，指着别处；换一份干净的代码仓来跑';X=B/'extract/v131072';(X/'ExeFS').mkdir(parents=True,exist_ok=True);img=X/'RomFS.img'
    image(rom,img) if rom.is_dir() else shutil.copyfile(rom,img)
    for p in exe.iterdir():p.is_file() and p.name[0]!='.' and shutil.copyfile(p,X/'ExeFS'/p.name)
    W={n:h for h,_,n,_,_ in (l.split('\t') for l in want.read_text(encoding='utf-8').splitlines())};h=W['苹果/build/extract/v131072/RomFS.img'];assert sha(img)==h,'数据和我们用的那一版不一样：要 1.0.2（131072）'
    print('原版数据对得上');N=B/'nro_v131072';N.mkdir(exist_ok=True);L=[]
    with open(img,'rb') as f:
        R={n:(f.seek(a),f.read(b))[1] for n,a,b in files(img) if n.startswith(('.nro/','.nrr/'))};listed=b''.join(d for n,d in R.items() if n.endswith('.nrr'))
        for n,d in R.items():
            if n.endswith('.nro') and (k:=hashlib.sha256(d)).digest() in listed:L.append((k.hexdigest(),n,d))      # 夹子里不止这些，只有登记过的才会被装进来
    L.sort();PATCHED.mkdir(parents=True,exist_ok=True)
    for i,(_,_,d) in enumerate(L):(N/f'nro{i}.nro').write_bytes(d)
    t='# name\tsha256\tsize\tnrr\twhere\n'+''.join(f'nro{i}\t{h}\t{len(d)}\tDK4PK.nrr\tloose {n}\n' for i,(h,n,d) in enumerate(L));(PATCHED/'nro.tsv').write_text(t)
    def rewrite():
        if not tool:return '跳过：没给改写工具，'
        J=[(X/'ExeFS/main','main'),(X/'ExeFS/sdk','sdk'),*((N/f'nro{i}.nro',f'nro{i}') for i in range(len(L)))];P=[sp.Popen([sys.executable,'-B',str(tool/'patch_nso.py'),str(a),str(PATCHED),n],env={**os.environ,'DM_GAME':'0100F0E0136BE000'},stdout=sp.DEVNULL,stderr=sp.PIPE) for a,n in J]
        for p in P:e=p.communicate()[1];assert p.returncode==0,e.decode(errors='replace')[-300:]
    step('改写原版程序（十个模块）',rewrite);H=ROOT/'main/towns/host'
    def hook():
        k=B/'挂钩';sp.run(['clang','-O1','-w','bake.c','-o',str(k)],cwd=H,check=True);shutil.rmtree(H/'baked',ignore_errors=True);sp.run([str(k),str(PATCHED),'baked'],cwd=H,check=True,stdout=sp.DEVNULL);k.unlink()
    step('挂钩（只有 Mac 上做得了）',hook)
    def flow():
        g=(PATCHED/'main.patched.bin').read_bytes();(ROOT/'main/coasts/sailing/source/seaflow.inc').write_text('// 海流：原版的表 402aea，全世界 50×25 格，不分季节。低四位流去的方向，高四位流速，读法与天风相同（见 tradewind.inc）。只有海战的航速用它。\nstatic constexpr uint8_t seaFlow112[25][50]={\n'+',\n'.join('{'+','.join(f'0x{x:02x}' for x in g[a:a+100:2])+'}' for a in range(0x402aea,0x402aea+2500,100))+TAIL,encoding='utf-8')
    step('海流表',flow)
    for what,cmd,cwd in(('海战台词',['model/talk119.py'],'main'),('人物资质',['melee/tools/roster.py'],'main'),('世界海图、航线',['catalog.py'],'main/coasts/sailing'),('近岸细图',['patches.py'],'main/coasts/sailing')):
        def run():r=sp.run([sys.executable,'-B',*cmd],cwd=ROOT/cwd,capture_output=True,text=True);assert r.returncode==0,r.stderr[-200:]
        step(what,run)
    good=[];off=[];gone=[];size={n:int(z) for _,z,n,_,_ in (l.split('\t') for l in want.read_text(encoding='utf-8').splitlines())}
    for h,_,n,b,how in (l.split('\t') for l in want.read_text(encoding='utf-8').splitlines()):
        if b!='游戏' or how:continue
        p=ROOT/n.split('/',1)[1];(gone if not p.is_file() else good if sha(p)==h else off).append(n)
    z=lambda L:sum(size[n] for n in L)/1e6;print(f'游戏资源包里该有 {len(good)+len(off)+len(gone)} 个：做出来而且指纹一样的 {len(good)} 个（{z(good):.0f} MB），做出来不一样的 {len(off)} 个（{z(off):.1f} MB），做不出来的 {len(gone)} 个（{z(gone):.0f} MB）')
    for n in off[:12]:print('  不一样',n)
    return gone
TAIL='};\n'
if __name__=='__main__':
    if len(sys.argv)<4:sys.exit(__doc__)
    a=[Path(x).resolve() for x in sys.argv[1:]];main(a[0],a[1],a[2],a[3] if len(a)>3 else None)
