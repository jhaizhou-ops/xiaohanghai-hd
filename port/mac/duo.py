#!/usr/bin/env python3
"""同一场各跑一遍：左苹果芯片版，右 Intel 版（Rosetta 下跑 x86，INTEL=1 装成 Intel 显卡）。离屏，不开窗、不出声、不碰存档。
duo.py 场名|全 [CHECK=1 开 Metal 的查错层]：并排图和日志在 port/gen/mac/duo，报每点差多少、缺图红字、显卡每帧。"""
import os,re,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
HERE=Path(__file__).resolve().parent;sys.path[:0]=[str(HERE)]
MAIN=HERE.parents[1]/'main';TREE=HERE.parent/'gen/mac/tree/main';OUT=HERE.parent/'gen/mac/duo'
B=dict(SILENT='1',DM_AUDIO_MUTE='1',WORLD_TEST='1',SHIP_CODE='14',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.25',SHOT='3',SEA='1',ORIGIN='50',ENEMY_CODE='22')
raw=lambda n=60,last=2:['raw','1','1280x720',str(n),'60',str(last)]
S={'阿姆斯特丹':(dict(SHOT=''),raw()),'远洋起帆':(dict(SHOT='',HOUR='10',ORIGIN='11'),raw()),'夜里':(dict(HOUR='22',ORIGIN='11'),raw()),'暴雨':(dict(SEA='3',ORIGIN='11'),raw()),'亚洲船':(dict(SHIP_CODE='28',ORIGIN='70'),raw()),
 '新船海战':(dict(SEA_DUEL='1',DUEL_DEMO='1',STEADY='1',PACE85='60',SHIP_CODE='28',MATES='28,28',ENEMY_CODE='14',ENEMY_MATES='28,8',FAME34='4,0,4,0',SAILORS='170',SAILORS_2='170',SAILORS_3='170',DUEL_CLEAN='1',HOUR='13.5'),raw(240)),
 '海战':(dict(SEA_DUEL='1'),raw(240)),'船厂':({},['yard']),'大本营':(dict(HOMEPORT='40,0',HOMEPORT_AT='narvik',ORIGIN='112',AT_ANCHOR='1'),raw()),
 '单挑':(dict(SHIP_CODE='15',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',SOLO_RAM='1',FULL_DECK='1'),raw(1300,4)),
 '混战':(dict(SHIP_CODE='15',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',SOLO_RAM='1',FULL_DECK='1',SOLO_ALL='1'),raw(1300,4))}
# 玩家捏的船：图纸在 main/qa/捏船/图纸，摆法照那边的 看.py。一场五条，把木、金属、玉石、布、烟火各种料和两种桅都占上
def ships(*names,when=13.5):      # when：航程里记的钟点，盖过 HOUR
    T='';F=[];own=lambda s:(s&3)<<16|(s>>2&7)<<28
    for k,n in enumerate(names):F.append(f'{17+k}={MAIN}/qa/捏船/图纸/{n}.ship');T+=f'ship {k+2} 14 80 80 150 114 284 200 200 4 3 1 {own(17+k)} 13 3 1 1\n'
    f=OUT/'航程'/('-'.join(names)+f'海{when}')/'voyage';p=OUT/'航程'/('-'.join(names)+f'港{when}')/'voyage';f.parent.mkdir(parents=True,exist_ok=True);p.parent.mkdir(parents=True,exist_ok=True);head=lambda s:f'{s}\ntime 28\nhour {when}\ngold 9\nfatigue 0\n{T}found {"1"*128}\ntowns {"3"*97}\n';f.write_text(head('last 23\nat 141515 9547 3.2297 0'));p.write_text(head('last 11\nat 113952 34464 0.7 1'))
    return dict(FORGE_TEST=','.join(F)),str(f.parent),str(p.parent)      # SEA_VOYAGE 要的是夹子
def pinch():
    R={}
    for tag,L in(('甲',('起手0','起手1','起手2','起手3','三体')),('乙',('最费','龙','蜗牛','鸭子','单桅'))):
        e,sea,port=ships(*L);fight=dict(SEA_DUEL='1',DUEL_DEMO='1',STEADY='1',PACE85='60',MATES='14,14,14,14',ENEMY_MATES='8',ENEMY_CODE='14',FAME34='17,0,18,19,20,21')
        R[f'捏船海上{tag}']=(dict(e,SEA_VOYAGE=sea,AT97='94560,37920,2.0',HOUR='13.5',PORT_SCENE='',OCEAN_CAPE=''),raw(90,2));R[f'捏船夜里{tag}']=(dict(e,SEA_VOYAGE=ships(*L,when=22)[1],AT97='94560,37920,2.0',HOUR='22',PORT_SCENE='',OCEAN_CAPE=''),raw(90,2))
        R[f'捏船在港{tag}']=(dict(e,SEA_VOYAGE=port,ORIGIN='11',AT_ANCHOR='1',HOUR='10'),raw(90,2));R[f'捏船海战{tag}']=(dict(e,SEA_VOYAGE=sea,HOUR='13.5',**fight),raw(240))
        R[f'捏船断开{tag}']=(dict(e,SEA_VOYAGE=sea,HOUR='13.5',FORGE_SPLIT='0,2',FORGE_SNAP='2,0,1',**fight),raw(240))
    return R
S.update(pinch())
# 换过骰子的（build.py 骰子）：开打几秒就单挑，招招奥义
def arts():return {i:n for i,n in re.findall(r'\{(\d+),"(\w+)"\}',(MAIN/'melee/show.mm').read_text()) if 0x22D39EF67A>>int(i)&1}
S.update({f'奥义{n}':(dict(DICE='1',SHIP_CODE='15',ENEMY_CODE='19',SEA_DUEL='1',STEADY='1',HOUR='15.3',SAILORS='400',SAILORS_1='400',DUEL_DEMO='1',RAM_MELEE='0',RAM_ART='1',SOLO_ME='7',SOLO_FOE=i,SOLO_SEED='7'),['raw','1','640x360','1300','24']) for i,n in arts().items()})
BAD=re.compile(r'缺图|红字|render error|error|failed|assert|漏过来|装成 Intel|没找到|ERROR|Invalid',re.I)
def one(n,who):
    e,a=S[n];d=OUT/n;d.mkdir(parents=True,exist_ok=True);E={**os.environ,**B,**e,**({'HAILU_TREE':str(TREE if who=='intel' else MAIN)} if e.get('DICE') else {}),**({'INTEL':'1','PLAIN_TELL':'1'} if who=='intel' else {})}
    if os.environ.get('CHECK'):E.update(MTL_DEBUG_LAYER='1',MTL_DEBUG_LAYER_ERROR_MODE='nslog',MTL_DEBUG_LAYER_WARNING_MODE='nslog')
    top=(TREE if who=='intel' else MAIN)/'coasts/sailing'
    with open(d/f'{who}.raw','wb') as o,open(d/f'{who}.log','w') as l:r=sp.run([str(HERE.parent/'gen/mac/dice'/who/'world') if e.get('DICE') else 'bin/world',*a],cwd=top,env={k:v for k,v in E.items() if v!=''},stdout=o,stderr=l,timeout=600)
    return r.returncode
def frames(f,w,h):
    n=w*h*4;m=np.memmap(f,dtype=np.uint8,mode='r');return m[:len(m)//n*n].reshape(-1,h,w,4)
def run(n):
    from PIL import Image
    with ThreadPoolExecutor(2) as p:R=list(p.map(lambda w:one(n,w),('apple','intel')))
    d=OUT/n;log=(d/'intel.log').read_text(errors='replace');bad=[l for l in log.splitlines() if BAD.search(l) and '开着：' not in l and '收尾：' not in l and '显卡占用' not in l];g=re.search(r'GPU_ms p50=([\d.]+)',log);g0=re.search(r'GPU_ms p50=([\d.]+)',(d/'apple.log').read_text(errors='replace'))
    t=f'{n}：退出 苹果 {R[0]} Intel {R[1]}；显卡每帧 {g0 and g0[1]} → {g and g[1]} 毫秒；可疑的话 {len(bad)} 句'
    if S[n][1][0]=='raw' and not any(R):
        w,h=map(int,S[n][1][2].split('x'));a,b=frames(d/'apple.raw',w,h),frames(d/'intel.raw',w,h);k=min(len(a),len(b));q=sorted({0,k//2,k-1}) if k else []
        if k>400:      # 长片子每 6 帧看一眼。两边等素材花的真实时间不一样，播放会错开几格：前后 30 格里找最像的那一格再比，并报最多错开几格
            small=lambda m:m[:,::8,::8,:3].astype(np.int16);sa,sb=small(a),small(b);z=[];last=0
            for i in range(0,k,6):
                c=min(((np.abs(sa[i]-sb[j]).mean(),abs(j-i),j) for j in range(max(0,i-30),min(k,i+31))));z.append((c[0],i,c[2]))
            w0,i0,j0=max(z);t+=f'\n   每 6 帧一看，共 {len(z)} 帧：平均差 {np.mean([v[0] for v in z]):.2f} 级，最差第 {i0} 帧 {w0:.2f} 级，最多错开 {max(abs(v[2]-v[1]) for v in z)} 格';Image.fromarray(np.hstack([a[i0][:,:,2::-1],b[j0][:,:,2::-1]])).save(d/'并排最差.png')
        for i in q:
            A,B_=a[i][:,:,2::-1],b[i][:,:,2::-1];x=np.abs(A.astype(int)-B_).max(2);t+=f'\n   第 {i} 帧：差不到 3 级 {(x<3).mean()*100:.1f}%，超过 32 级 {(x>32).mean()*100:.2f}%，亮度 {A.mean():.1f} {B_.mean():.1f}';Image.fromarray(np.hstack([A,B_])).save(d/f'并排{i}.png')
    for f in('apple.raw','intel.raw'):(d/f).unlink(missing_ok=True)
    for l in dict.fromkeys(b[:220] for b in bad[:400]):t+='\n   ! '+l
    m=re.search(r'收尾：(.*)',log);t+=f'\n   {m[1]}' if m else ''
    m=re.findall(r'累计 (\d+) → (\d+) MB',log)
    if m:t+=f'\n   压缩贴图 {m[-1][0]} MB 解开成 {m[-1][1]} MB'
    print(t[:3500],flush=True);return R
if __name__=='__main__':
    a=sys.argv[1:];a=[n for n in S if not n.startswith('奥义')] if not a or a==['全'] else [n for n in S if n.startswith(a[0])] if a in(['奥义'],['捏船']) else a
    with ThreadPoolExecutor(int(os.environ.get('LANES',1))) as p:list(p.map(run,a))
