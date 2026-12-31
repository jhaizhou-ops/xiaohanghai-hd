"""原版包＋重制素材 → 一个箱子 main/romfs.pack。用法：rom.py [--root main目录] [--out 文件] [--check]。
原包 build/extract/v131072/RomFS.img 里，被 main/{portraits,story,towns,ui}/romfs 同名文件换掉的不收；简体中文版不读的别国字体、标题、动画，和程序里连名字都没有的旧音效 SE.dk4，也不收（IDLE）；
原版航海画面的船、海图块、天、天气也不收（SEA）：那个场景从 ui/logbook/watch.h 的 nextScene 起就不跑了，原程序里只有它那段代码（c0000–d0000）读这几个。
拼成的是一份 DMROMFS1 镜像（读它的在 kernel/host/hle_fs.c），再按 256 KB 一段装箱，段的标签依次加一，每段单独能解。
原包和四个目录都是原件，留在电脑里。
箱子旁边的 .sum 记着原件的单子和箱子的指纹，两样都对得上才不重打；整包重打不到两秒，不做增量。--check 把箱子整个解开，逐个文件和原件比。"""
import argparse,hashlib,json,os,re,struct
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import box
STEP=1<<18
SEA=re.compile(r'^(ship|Chip|Sky|Weather)\.dk4$',re.I)
IDLE=re.compile(r'^(TC|KR|JP)/|^(GoldRoadAnime|Title)(TC|KR|JP)\.dk4$|^SE\.dk4$')
def stock(img):
    """原包里的文件：名字 → (位置, 大小)"""
    with open(img,'rb') as f:magic,at,size,n=struct.unpack('<8sQQQ',f.read(32));assert magic==b'DMROMFS1';f.seek(at);t=f.read(size)
    E=[struct.unpack_from('<QQIHBB',t,24*i) for i in range(n)];out={}
    def walk(e,p):
        for a,b,s,l,kind,_ in E[e[0]:e[0]+e[1]]:
            name=p+t[24*n+s:24*n+s+l].decode()
            if kind:out[name]=(a,b)
            else:walk((a,b),name+'/')
    walk(E[0],'');return out
def layout(files):
    """文件名 → 大小，排成镜像：返回 [(名字, 位置)] 和 (头, 目录)。每个文件从整段处开始，改一个文件不牵动别的段。"""
    ents=[[b'','',True,0,0]];i=0
    while i<len(ents):
        _,path,isdir,*_=ents[i]
        if isdir:
            kids=sorted({(f[len(path):].split('/')[0].encode(),'/' in f[len(path):]) for f in files if f.startswith(path)});ents[i][3:]=[len(ents),len(kids)]
            ents+=[[n,path+n.decode()+('/' if d else ''),d,0,0] for n,d in kids]
        i+=1
    at=STEP;where=[]
    for e in ents:
        if not e[2]:e[3:]=[at,files[e[1]]];where.append((e[1],at));at+=-(-files[e[1]]//STEP)*STEP
    pool=b'';t=b''
    for n,_,d,a,b in ents:t+=struct.pack('<QQIHBB',a,b,len(pool),len(n),0 if d else 1,0);pool+=n
    t+=pool;return where,struct.pack('<8sQQQ',b'DMROMFS1',at,len(t),len(ents)),t,at
def seal(p):
    with open(p,'rb') as f:return hashlib.file_digest(f,'sha1').hexdigest()
def sound(p):
    """箱子和旁边的小账是不是同一回写的、写完没坏过"""
    n=p.with_suffix('.sum');return p.exists() and n.exists() and json.loads(n.read_text()).get('pack')==seal(p)
def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1]);p.add_argument('--out',type=Path);p.add_argument('--check',action='store_true');o=p.parse_args()
    root=o.root;out=o.out or root/'romfs.pack';img=root.parent/'build/extract/v131072/RomFS.img';S=stock(img);low={k.lower():k for k in S};src={k:(img,*v) for k,v in S.items() if not IDLE.search(k)}
    for d in ('portraits','story','towns','ui'):
        for f in sorted((root/d/'romfs').rglob('*')):
            if f.is_file() and f.name[0]!='.':src[low.get(str(f.relative_to(root/d/'romfs')).lower(),str(f.relative_to(root/d/'romfs')))]=(f,0,f.stat().st_size)
    src={k:v for k,v in src.items() if not SEA.search(k)}
    note=out.with_suffix('.sum');stamp=[[str(f),a,n,f.stat().st_mtime_ns] for f,a,n in src.values()]+[Path(__file__).stat().st_mtime_ns]
    if not o.check and sound(out) and json.loads(note.read_text())['stamp']==json.loads(json.dumps(stamp)):return
    where,head,index,end=layout({k:v[2] for k,v in src.items()})
    def piece(name,k):
        f,a,n=src[name];fd=os.open(f,os.O_RDONLY);b=os.pread(fd,min(STEP,n-k*STEP),a+k*STEP);os.close(fd);return b
    todo=[(n,k,at+k*STEP) for n,at in where for k in range(-(-src[n][2]//STEP))]
    if o.check:
        fmt,_,_,P=box.read(out);got=b''.join(q[5] for q in P);assert got[:32]==head and got[end:]==index
        bad=sorted({n for n,k,at in todo if (b:=piece(n,k))!=got[at:at+len(b)]});print(f'{len(src)} 个文件和原件逐字节比，不同 {bad}');return
    with ThreadPoolExecutor(6) as e:body=[(box.squeeze(head.ljust(STEP,b'\0')),STEP)]+[(z,STEP) for z in e.map(lambda t:box.squeeze(piece(*t[:2]).ljust(STEP,b'\0')),todo)]+[(box.squeeze(index),len(index))]
    n=len(body);off=32+40*n;at=0;table=b'';t=Path(f'{out}.part')
    with t.open('wb') as f:
        f.write(b'\0'*off)
        for i,(z,raw) in enumerate(body):
            table+=struct.pack('<QQIIIHHHHI',off,at,len(z),raw,i,0,0,0,0,0);f.write(z)
            off+=len(z);at+=raw
        f.seek(0);f.write(struct.pack('<4sIIIIIQ',b'UW4P',1,box.BYTES,0,0,n,at)+table)
    t.replace(out);note.write_text(json.dumps(dict(stamp=stamp,pack=seal(out))))
    print(f'{len(src)} 个文件，{sum(v[2] for v in src.values())/1e6:.0f} → {off/1e6:.0f} MB')
if __name__=='__main__':main()
