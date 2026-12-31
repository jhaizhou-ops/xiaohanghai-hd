#!/usr/bin/env python3
"""竹帆旗舰的标题页：标题页画的是存档里的旗舰（读 voyage 那个小文件），内测 某位玩家 就停在这儿，旗舰是 29 型。
四种竹帆底船（28、27、29、32 型，网号 7、8、9、17），原帆和换过的帆，装作天玑、装作骁龙 8 至尊各开一回，看停没停、出没出红字，图留在 port/gen/android/竹旗。
先装好走查包（apk.py 包、装）并导过资源包。会清掉游戏的存档夹，只拿自己的模拟器跑：
  EMU=emulator-5580 python3 port/android/reed_check.py [名=值…]      带护栏转的着色器加 GUARD=1，越界的也算不过"""
import itertools,re,subprocess as sp,sys,time
from pathlib import Path
import apk
su=apk.su;V=f'{apk.ME}/voyage';O=apk.C.GEN/'竹旗';O.mkdir(parents=True,exist_ok=True);MORE=dict(a.split('=',1) for a in sys.argv[1:]);bad=[]
LIKE={'天玑':dict(WAY='2',FLAT='1',LACK='shaderClipDistance'),'8至尊':dict(OLD8='1')};SAIL={'原帆':'13 1 1 1','换过':'2 15 15 5'}
log=lambda:su(f'cat {apk.LOG} 2>/dev/null')
def one(like,kind,sail):
    ship=''.join(f'ship {10+k} {kind} 90 90 160 113 223 200 200 4 3 3 55 {SAIL[sail]}\n' for k in range(3));f=O/'voyage'
    f.write_text(f'last 23\nat 75840 47424 1.57 1\ntime 28\ngold 9000\nfatigue 0\n{ship}hour 0.5\nfound {"1"*128}\ntowns {"3"*97}\n')
    su(f'am force-stop {apk.APP}; rm -rf {V}; mkdir -p {V}; rm -f {apk.LOG}');apk.adb('push',str(f),f'{V}/voyage');su(f'chown -R $(stat -c %u:%g {apk.ME}) {V}')
    e=dict(SILENT='1',NO_OWN='1',TITLE_FIRST='1',STREAM_LOG='1',**LIKE[like],**MORE);su(f'am start -n {apk.APP}/.Sea '+' '.join(f"--es {k} '{v}'" for k,v in e.items()))
    end=time.time()+400;L='';stop=r'CRASH|掉线了|\[越界\]'
    while time.time()<end and L.count('GPU_BUDGET')<620 and not re.search(stop,L):time.sleep(3);L=log()      # 护栏每三百张报一回账，少了看不到
    n=L.count('GPU_BUDGET');why=[l[:150] for l in L.splitlines() if re.search(stop,l)][:3];ok=n>=620 and '[桁] 量完' in L and not why and bool(su(f'pidof {apk.APP}').strip())
    try:(O/f'{like}-{kind}-{sail}.png').write_bytes(sp.run([*apk.ADB,'exec-out','screencap','-p'],capture_output=True,timeout=25).stdout)
    except sp.TimeoutExpired:why.append('没截到图')
    print('过　' if ok else '不过',like,kind,'型',sail,'画了',n,'张',*why,flush=True);ok or bad.append((like,kind,sail))
if __name__=='__main__':
    T=list(itertools.product(LIKE,('28','27','29','32'),SAIL))
    for t in T:one(*t)
    su(f'am force-stop {apk.APP}');print(f'{len(T)} 种，不过 {len(bad)}');sys.exit(bool(bad))
