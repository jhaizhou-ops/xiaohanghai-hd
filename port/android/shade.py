#!/usr/bin/env python3
"""手机显卡多半没有“同一点按次序读回再写”（fragment_shader_interlock）。用到它的只有四处，各换一份，别的着色器和 Windows 版同一批（port/gen/gpu/all）：
帆影 layerF（航行、海战）：编 main/ 里给模拟器备的那种写法（SIM_GPU），靠“取小”混合，只记最近一层帆布；白刃战 sceneF、hushF：整屏只画一遍，没有谁先谁后，把锁去掉就行。
结果在 gen/android/shade/<库>.vk，只放换过的几个文件和新的 shaders.json"""
import json,re,subprocess as sp,sys
from pathlib import Path
HERE=Path(__file__).resolve().parent;PORT=HERE.parent;MAIN=PORT.parent/'main';ALL=PORT/'gen/gpu/low';OUT=PORT/'gen/android/shade';sys.path[:0]=[str(PORT/'gpu')]
import air
SEA=['-DPHONE_SEA=1']      # 手机的水面不带“老电脑”那档。Windows 也用这个文件出几份替身（port/gpu/game.py 的 free），它的正经那份是带的，叫之前清掉这个，不然两边要的数对不上
def spv(glsl,v):
    r=sp.run(['glslangValidator','-V','--target-env','vulkan1.2','-S','frag','-o',str(v),str(glsl)],capture_output=True,text=True);assert not r.returncode,r.stdout[-900:];sp.run(['spirv-opt','-O','--scalar-block-layout','--target-env=vulkan1.2',str(v),'-o',str(v)],check=True)
def source(lib,o,flags):
    """这个库的源码和编它的开关。捏船那两份（*_own）先裁再编，裁出来已经展开过，开关给裁的那步"""
    I=[x for d in('coasts/sailing/source','.','ui/logbook','coasts/sailing/build') for x in('-iquote',d)];F=['-DVOYAGE97=1',*SEA,*flags,*I]
    if not lib.endswith('_own'):return MAIN/'ocean.metal',F
    f=o/f'{lib}.metal';r=sp.run([sys.executable,'-B','forge/trim.py',str(f),str(f)+'.d',lib[:-4],'xcrun','-sdk','macosx','metal','-std=metal3.1','-DFORGE_SHIP=1',*F],cwd=MAIN,capture_output=True,text=True);assert not r.returncode,r.stdout+r.stderr[-1500:];return f,[]
def sail(lib,src,flags):
    import os;o=OUT/f'{lib}.vk';j=ALL/src/'shaders.json'
    if (o/'layerF.spv').exists() and (o/'layerF.spv').stat().st_mtime>max(x.stat().st_mtime for x in(j,Path(__file__),Path(air.__file__))):return
    o.mkdir(parents=True,exist_ok=True);os.chdir(MAIN);f,F=source(lib,o,['-DSIM_GPU=1',*flags]);t,E=air.lower(f,o,F);air.MOD=air.Mod(t);air.RO={};ro=b''
    for n,(s,ty,p,ext,raw) in air.MOD.glob.items():        # 常量表的排法照 air.main
        if s==2 and not ext and '__air_sampler_state' not in n:ro+=bytes(-len(ro)%16);air.RO[n]=len(ro);ro+=air.blob(air.MOD,ty,air.const(air.MOD,p,ty))
    assert ro==(ALL/src/'ro.bin').read_bytes(),'两种写法的常量表不一样，不能只换一个着色器'
    n,info,size=air.one((*next(e for e in E if e[0]=='layerF'),o));assert info,size;J=json.loads(j.read_text());J['layerF']=info;(o/'shaders.json').write_text(json.dumps(J,ensure_ascii=False,indent=0));[p.unlink() for k in('*.ll','*_own.metal*') for p in o.glob(k)];print(lib,'帆影',size,'字节')
PLAIN={**{n:n for n in 'waterF squallF daylightF atmosphere shipV castV castV51 layerV mirrorV submergedV83 touchV88 shoreUse floatHarbour tenderWashV harbourLapV waterMesh launch forgeV forgeCastV forgeCastV51 forgeLayerV forgeMirrorV forgeSubmergedV forgeTouchV'.split()},**dict.fromkeys('shipF opaqueF farF pitF tinyF canvasF34 canvasWholeF farSailF farSailWholeF stuffF gemF'.split(),'plainHullF')}      # 名字: 垫底时用哪一个入口编
SEATED='shipV castV castV51 layerV mirrorV submergedV83 touchV88 forgeV forgeCastV forgeCastV51 forgeLayerV forgeMirrorV forgeSubmergedV forgeTouchV'.split()
def plain(lib,src,flags):
    """垫底的海水、天空和船：有的驱动编不动正经那份（2026-12-26 内测：骁龙 8 Gen 3 的一版编不动海水，8 至尊版的一版编不动船），mtl.mm 的 stand 换这几份顶上。写法在 main/plainsea.inc、plainsky.inc、plainship.inc，和各处的 #ifdef PLAIN_SEA"""
    import os;from concurrent.futures import ProcessPoolExecutor;o=OUT/f'{lib}.vk';w=o/'plain';S=ALL/src/'shaders.json';J=json.loads((o/'shaders.json').read_text());N=[n for n in PLAIN if n in J]
    old=min([(o/f'{n}Plain.spv').stat().st_mtime if (o/f'{n}Plain.spv').exists() and n+'Plain' in J else 0 for n in N])
    if old>max(x.stat().st_mtime for x in (S,Path(__file__),Path(air.__file__),*(MAIN/'forge').glob('*.inc'),*MAIN.glob('*.inc'),*MAIN.glob('*.metal'))):return
    w.mkdir(parents=True,exist_ok=True);os.chdir(MAIN);f,X=source(lib,w,['-DPLAIN_SEA=1',*flags]);t,E=air.lower(f,w,X);air.MOD=air.Mod(t);air.RO={};ro=(ALL/src/'ro.bin').read_bytes()
    for n,(s,ty,p,ext,raw) in air.MOD.glob.items():        # 垫底的少用几张常量表，和正经那份排法不一样：数用的是正经那份的，按内容去里头找位置
        if s==2 and not ext and '__air_sampler_state' not in n:
            b=air.blob(air.MOD,ty,air.const(air.MOD,p,ty));k=ro.find(b)
            while k%16:k=ro.find(b,k+1) if k>=0 else sys.exit(f'{lib} 垫底：正经那份里没有常量表 {n}')
            air.RO[n]=k
    F=sorted({PLAIN[n] for n in N}|{'plainBareF'}|({'plainInkF'}|({'slipAimPlainF'} if 'slipAimF' in J else set()) if 'shipV' in N else set()));made={}
    for f in F:_,info,size=air.one((*next(e for e in E if e[0]==f),w));assert info,(f,size);made[f]=json.loads(json.dumps(info)),(w/f'{f}.spv').read_bytes()
    if 'slipAimPlainF' in made:J['slipAimFPlain']=made['slipAimPlainF'][0];(o/'slipAimFPlain.spv').write_bytes(made['slipAimPlainF'][1])
    for n in N:
        info,b=made[PLAIN[n]];assert all(info.get(k)==J[n].get(k) for k in('tex','buf','out','in','color','p0')),(n,'要的图、数和正经那份不一样',[(k,info.get(k),J[n].get(k)) for k in('tex','buf','out','in','color','p0') if info.get(k)!=J[n].get(k)]);J[n+'Plain']=info;(o/f'{n}Plain.spv').write_bytes(b)
        if PLAIN[n]=='plainHullF' and 'plainInkF' in made:J[n+'PlainInk']=made['plainInkF'][0];(o/f'{n}PlainInk.spv').write_bytes(made['plainInkF'][1])      # 印上颜色、花纹、国徽的，要什么都从像素段认，只给骁龙 8 至尊、8s 四代
        if PLAIN[n]=='plainHullF':J[n+'PlainPlain']=made['plainBareF'][0];(o/f'{n}PlainPlain.spv').write_bytes(made['plainBareF'][1])      # 替身自己也编不成时再退一层，名字后头又一个 Plain，登记用它自己的：采样器排法和上一层不一样，拿错了船整条发暗。mtl.mm 的 stand 会找到
    # 船的位置先算好存下：算的那道（hullSeat、forgeSeat），和只读不算的那套顶点，名字后头加 Seat。只给骁龙 8 至尊、8s 四代，见 mtl.mm 的 seatAll
    f,X=source(lib,w,['-DPLAIN_SEA=1','-DPLAIN_SEAT=1',*flags]);t,E=air.lower(f,w,X);air.MOD=air.Mod(t);air.RO={}
    for n,(s,ty,p,ext,raw) in air.MOD.glob.items():
        if s==2 and not ext and '__air_sampler_state' not in n:
            b=air.blob(air.MOD,ty,air.const(air.MOD,p,ty));k=ro.find(b)
            while k%16:k=ro.find(b,k+1) if k>=0 else sys.exit(f'{lib} 先算好位置：正经那份里没有常量表 {n}')
            air.RO[n]=k
    have={e[0] for e in E}
    for n in [n for n in N if n in SEATED]+[n for n in('hullSeat','forgeSeat') if n in have]:
        _,info,size=air.one((*next(e for e in E if e[0]==n),w));assert info,(n,size);info=json.loads(json.dumps(info));k=n+'PlainSeat' if n in SEATED else n
        if n in SEATED:assert all(info.get(x)==J[n+'Plain'].get(x) for x in('out','color')),(n,'和垫底那份交出去的不一样')
        J[k]=info;(o/f'{k}.spv').write_bytes((w/f'{n}.spv').read_bytes());print(lib,k,size,'字节')
    (o/'shaders.json').write_text(json.dumps(J,ensure_ascii=False,indent=0));[p.unlink() for p in w.iterdir()];w.rmdir();print(lib,'垫底',{f:len(b) for f,(_,b) in made.items()})
def free():
    o=OUT/'melee.vk';o.mkdir(parents=True,exist_ok=True)
    for n in('sceneF','hushF'):
        g=ALL/f'melee/{n}.glsl'
        if (o/f'{n}.spv').exists() and (o/f'{n}.spv').stat().st_mtime>max(g.stat().st_mtime,Path(__file__).stat().st_mtime):continue
        t=g.read_text();k=len(re.findall(r'(?m)^.*(interlock|Interlock).*$',t));assert k==4,(n,k);(o/f'{n}.glsl').write_text(re.sub(r'(?m)^.*(interlock|Interlock).*$','',t));spv(o/f'{n}.glsl',o/f'{n}.spv');print('去锁',n)
def files():
    """{素材里的名字: 本机文件}"""
    sail('ocean','航行',[]);sail('duel','海战',['-DDUEL_DAMAGE=1']);plain('ocean','航行',[]);plain('duel','海战',['-DDUEL_DAMAGE=1']);sail('ocean_own','捏航行',[]);sail('duel_own','捏海战',['-DDUEL_DAMAGE=1']);plain('ocean_own','捏航行',[]);plain('duel_own','捏海战',['-DDUEL_DAMAGE=1']);free();L={}
    for lib,at in(('ocean','main/coasts/sailing/build/bin'),('duel','main/coasts/sailing/build/bin'),('ocean_own','main/coasts/sailing/build/bin'),('duel_own','main/coasts/sailing/build/bin'),('melee','main/bin')):
        J=json.loads((OUT/f'{lib}.vk/shaders.json').read_text()) if (OUT/f'{lib}.vk/shaders.json').exists() else None      # 换底子时上一份留下的没登记，不收
        for p in (OUT/f'{lib}.vk').iterdir():
            if p.suffix in('.spv','.json') and (J is None or p.suffix=='.json' or p.stem in J):L[f'{at}/{lib}.vk/{p.name}']=p
    return L
if __name__=='__main__':print(*files())
