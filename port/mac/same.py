#!/usr/bin/env python3
"""苹果芯片、iPhone 版没被这条线动到：main/ 里改过的文件，拿主线原文和现在的，按两种版本各自的开关展开，逐字比。要全同，成品才会一个字节不变。约 10 秒。"""
import json,subprocess as sp,sys,tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];MAIN=ROOT/'main';base=sys.argv[1] if len(sys.argv)>1 else 'refs/heads/main';git=lambda *a:sp.run(['git','-C',str(ROOT),'-c','core.quotepath=off',*a],capture_output=True,check=True).stdout
D=Path(tempfile.mkdtemp());C=[x for x in git('diff','--name-only',git('merge-base','HEAD',base).decode().strip(),'--','main').decode().splitlines() if x.endswith(('.inc','.h','.mm','.metal','.m','.c'))];old=git('merge-base','HEAD',base).decode().strip();roots=[]
for f in C:t=D/f.replace('/','_');t.write_bytes(git('show',f'{old}:{f}'));roots.append(dict(type='file',name=str(ROOT/f),**{'external-contents':str(t)}))
(D/'y').write_text(json.dumps(dict(version=0,roots=roots)));P=[x for p in('coasts/sailing/source','.','ui/logbook','coasts/sailing/build') for x in('-iquote',str(MAIN/p))]
S=[(f'{n}.mm',['clang++','-std=c++17','-fobjc-arc','-DVOYAGE97=1',*P]) for n in('ocean','sea_make','sea_step','sea_draw','sea_shapes','sea_battle','sea_voyage','sea_slip')]+[('melee/melee.mm',['clang++','-std=c++17','-fobjc-arc'])]
J=[(f'{n} {w}',[*c,*a,'-E','-P',str(MAIN/n)]) for n,c in S for w,a in(('Mac',['-arch','arm64','-mmacosx-version-min=14.0']),('iPhone',['-target','arm64-apple-ios17.0','-isysroot',sp.check_output(['xcrun','--sdk','iphoneos','--show-sdk-path'],text=True).strip()])) if not(n=='ocean.mm' and w=='iPhone')]      # ocean.mm 只是电脑版的入口
J+=[(f'{n} {w}',['xcrun','-sdk',k,'metal','-std=metal3.1',*P,*a,'-E','-P',str(MAIN/n)]) for n,k0 in(('ocean.metal',1),('melee/melee.metal',0)) for w,k,a in(('航行','macosx',['-DVOYAGE97=1']),('海战','macosx',['-DVOYAGE97=1','-DDUEL_DAMAGE=1']),('iPhone','iphoneos',['-DVOYAGE97=1']),('模拟器','iphoneos',['-DVOYAGE97=1','-DSIM_GPU=1']))]
def go(j):
    n,c=j;a=sp.run(c,capture_output=True);b=sp.run([*c[:-3],'-ivfsoverlay',str(D/'y'),*c[-3:]],capture_output=True)
    if a.returncode or b.returncode:return n,'展不开 '+(a.stderr+b.stderr).decode()[:300]
    return n,None if b''.join(a.stdout.split())==b''.join(b.stdout.split()) else '不一样'
with ThreadPoolExecutor(8) as p:R=list(p.map(go,J))
bad=[(n,e) for n,e in R if e];print(f'main/ 里动过 {len(C)} 个源文件：{" ".join(Path(f).name for f in C)}\n展开后逐字比 {len(R)} 份，不同 {len(bad)}',bad or '');sys.exit(bool(bad))
