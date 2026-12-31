#!/usr/bin/env python3
"""显存账：谁占了多少。先 apk.py 开 MEMLIST=/data/data/com.example.xhh/files/mem …，再 mem.py [最高｜眼下]。按“是什么＋谁要的”归堆，大的在前。
两样按真机口径折算：压缩贴图模拟器另存一份解开的（大五倍），这里照图的尺寸算；“不落地”的画布手机显卡放在片上，不占内存，这里算 0"""
import collections,re,sys
import apk
BLOCK={204:(4,4),205:(5,4),206:(5,5),207:(6,5),208:(6,6),210:(8,5),211:(8,6),212:(8,8),213:(10,5),214:(10,6),215:(10,8),216:(10,10),217:(12,10),218:(12,12)}
def real(n,what):
    m=re.match(r'图 \S+ (\d+)x(\d+)x(\d+) 层(\d+) 级(\d+)(.*) 格式(\d+)',what)
    if not m:return n
    if '不落地' in m[6]:return 0
    w,h,d,layers,mips,f=*map(int,m.groups()[:5]),int(m[7]);b=BLOCK.get(f)
    return sum(-(-max(1,w>>i)//b[0])*-(-max(1,h>>i)//b[1])*16*max(1,d>>i) for i in range(mips))*layers if b else n
def main(which='最高',top=40):
    if which=='眼下':apk.tell(['mem'],20)
    L=[l.split('\t') for l in apk.su(f"cat {apk.ME}/mem{'.最高' if which=='最高' else ''}").splitlines() if l.count('\t')==2]
    raw=sum(int(n) for n,w,_ in L if not w.startswith(('大块','记着')));L=[(real(int(n),w),w,b) for n,w,b in L if not w.startswith('记着')]
    P=sorted({a for l in L for a in l[2].split()});N=dict(zip(P,apk.names(['0x'+a for a in P],apk.U.OUT/'libvoyage.so'))) if P else {}
    skip=('take','rawBuf','owe','newBuffer','newTexture','-[V','make(','make at','shelf_','operator','std::','__','_block','berth','dispatch','objc');C=collections.Counter();K=collections.Counter()
    for n,what,pc in L:
        who=[N[a] for a in pc.split()];who=[w for w in who if not w.startswith(skip) and 'mtl.mm' not in w and 'arc.mm' not in w][:2];k=(what if what.startswith('图') else what,' ← '.join(w.replace(':0:','').split(' at ')[0][:34]+'@'+w.split(' at ')[-1].split(':0')[0][:26] for w in who));C[k]+=int(n);K[k]+=1
    all=sum(n for n,_,_ in L);print(f'{which}：真机口径 {all/1e6:.0f} MB（模拟器账面 {raw/1e6:.0f}），{len(L)} 笔')
    kinds=collections.Counter()
    for (w,_),n in C.items():kinds[w.split(' ')[0]+(' '+w.split(' ')[1] if w.startswith('图') else '')+(' 不落地' if '不落地' in w else '')]+=n
    print('  '.join(f'{k} {v/1e6:.0f}' for k,v in kinds.most_common()))
    for (w,who),n in C.most_common(top):print(f'{n/1e6:7.1f} MB ×{K[w,who]:<4d} {w}  {who}')
if __name__=='__main__':main(*sys.argv[1:2],*map(int,sys.argv[2:3]))
