"""白刃战人物 → <名>.pack。用法：fighter.py [--root main目录] [--out 目录] 名 …；不写名字就是全部。
只收 plan/cells.json 里打得到的格。图、法线、清单都只认 --root 这一处，不许从副本凑：旧法线配新图，时间戳看不出来。可以反复跑：贴图和法线没变的动作原样搬过去，只重编变过的。
哪个动作整段没有法线，这个人先不出，缺几格的照出并报数（播放时用最近的一格顶上）。
取料用 melee/tools/bake_fig.py 的 prep：抠边、平滑、算好皮肤和身形，再交给 movie.py 编码。"""
import argparse,json,os,sys,time
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image
import movie
def load(root):
    global B,normals,light,kit
    sys.path.insert(0,str(Path(root)/'melee/tools'));import bake_fig as B,normals,light,kit
def cell(j):
    k,n,fix=j;im=Image.open(B.FRAY/'cast/assets'/k/'clean'/f'{n:03}.png').convert('RGBA');nm=Image.open(normals.path(k,n)).convert('RGB')
    b=im.getbbox();b=(b[0]//2*2,b[1]//2*2,(b[2]+1)//2*2,(b[3]+1)//2*2);im.getbbox=lambda *a:b                # 取景框四边取双数，放大 1.5 倍后落在整像素上
    rgb,al,nn,skin,body,b=B.prep(im,nm,fix);w,h=b[2]-b[0],b[3]-b[1];u8=lambda v:(np.clip(v,0,1)*255+.5).astype(np.uint8)
    fit=lambda v,s,how:u8(np.asarray(Image.fromarray(v.astype(np.float32)).resize(s,how)));big=(w*3//2,h*3//2)
    return dict(number=n,x=b[0],y=b[1],w=w,h=h,soles=B.soles(np.asarray(im)[...,3]/255.),
        color=np.dstack([fit(v,big,Image.BICUBIC) for v in (rgb[...,0],rgb[...,1],rgb[...,2],al)]),
        surface=np.dstack([fit(v,(w,h),Image.BOX) for v in (nn[...,0]*.5+.5,nn[...,1]*.5+.5,skin,body)]))
def one(a):k,js=a;return movie.move(k,[cell(j) for j in js])
def main():
    p=argparse.ArgumentParser();p.add_argument('--root',default=Path(__file__).resolve().parents[1]);p.add_argument('--out');p.add_argument('who',nargs='*');o=p.parse_args();load(o.root)
    out=Path(o.out or Path(o.root)/'melee/fig');out.mkdir(parents=True,exist_ok=True);tail={t:w for w,(_,t,_,_) in kit.WHO.items()};want={}
    for k,v in json.load(open(B.FRAY/'plan/cells.json')).items():want.setdefault(tail[kit.tail(k)],{})[k]=sorted(v)
    art=lambda k,n:B.FRAY/'cast/assets'/k/'clean'/f'{n:03}.png'
    with ProcessPoolExecutor(int(os.environ.get('JOBS',6)),initializer=load,initargs=(o.root,)) as e:
        for w in o.who or sorted(want):
            t=time.time();f=out/f'{w}.pack';by={k:[n for n in v if normals.path(k,n).exists()] for k,v in want[w].items()};none=[k for k,v in by.items() if not v]
            if none:print(f'{w}：先不出，{len(none)} 段整段没有法线',flush=True);continue
            mark,old=movie.read(f) if f.exists() else (0,{});at=f.stat().st_mtime if f.exists() else 0;now=lambda k,n:max(art(k,n).stat().st_mtime,normals.path(k,n).stat().st_mtime)
            keep={k for k,v in by.items() if mark==movie.mark(movie.TIER) and k in old and old[k][6]==v and max(now(k,n) for n in v)<=at};todo=[k for k in by if k not in keep]
            if todo or set(old)-set(by):
                fix=light.steady([dict(key=k,frame=n) for k in todo for n in by[k]],e.map)
                M=[old[k] for k in keep]+list(e.map(one,[(k,[(k,n,fix[k,n]) for n in by[k]]) for k in sorted(todo,key=lambda k:-len(by[k]))]));movie.write(f,sorted(M,key=lambda m:m[0]));os.utime(f,(t,t))      # 记开工的时刻：编的当口又改了的，下回认得出
            c=sum(map(len,by.values()));z=f.stat().st_size;print(f'{w}：{len(by)} 段 {c} 格，缺 {sum(map(len,want[w].values()))-c} 格；重编 {len(todo)} 段；{z/1e6:.1f} MB，每格 {z/c/1e3:.1f} KB，{time.time()-t:.0f} 秒',flush=True)
if __name__=='__main__':main()
