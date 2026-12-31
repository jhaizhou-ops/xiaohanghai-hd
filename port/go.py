#!/usr/bin/env python3
"""编好两头再跑一次：go.py <native|x86|both> <剧本> [参数…]。日志在 port/gen/run/<哪头>.log，存档在 port/gen/run/<哪头>/save"""
import os,shutil,subprocess as sp,sys
from pathlib import Path
PORT=Path(__file__).resolve().parent;sys.path[:0]=[str(PORT)]
import host
RUN=PORT/'gen/run'
def start(who,play,save=None,secs=100,env={},tag=None):
    t=tag or who;d=RUN/t;shutil.rmtree(d,ignore_errors=True);(d/'save').mkdir(parents=True);(d/'out').mkdir()
    if save:shutil.copytree(save,d/'save',dirs_exist_ok=True)
    return sp.Popen(['perl','-e','alarm shift;exec @ARGV',str(secs),'zsh',str(PORT/'check/run_voyage.sh'),who,play,str(d/'save'),str(d/'out')],stdout=open(RUN/f'{t}.txt','w'),stderr=open(RUN/f'{t}.log','w'),env={**os.environ,**env})
def main():
    if host.link('voyage.m','voyage'):sys.exit('没链上')
    who=['native','x86'] if sys.argv[1]=='both' else [sys.argv[1]];BASE=PORT.parent/'main/towns/host/run/save';P=[(w,start(w,*sys.argv[2:3],save=BASE if '--接档' in sys.argv else None,env={'SCRIPT_LOAD':'1'} if '--接档' in sys.argv else {})) for w in who]
    for w,p in P:
        r=p.wait();print('==',w,'退出',r);L=(RUN/f'{w}.log').read_text(errors='replace').splitlines()
        print('\n'.join(l[:260] for l in L if any(k in l for k in('[剧本','RED','CRASH','FATAL','译文','[dm] bt')))[:6000])
if __name__=='__main__':main()
