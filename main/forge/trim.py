"""捏船那份着色器只留用得着的入口。整份 ocean.metal 编成 FORGE_SHIP，城市、天空、海怪那些入口也会跟着来一遍，包要多十几兆。
用法：trim.py 出.metal 出.d ocean|duel 编译器和参数…　先让编译器只做预处理，再把名单外的入口连身子拿掉，写成一份能单独编的源码。少留了一个，程序第一次用到时当场报错停下（made108）
源码出两遍，合在一份里：画水、摆姿势的（SEA）照旧，海上普通船和捏的船它都要认；画船的那些另来一遍，套在名字空间 own 里，船型钉死成 29 号（own.inc 的 ownNow 给的就是 29）、一律当是捏的。
不钉死的话，着色器背着别的三十几种船的分支，A19 的编译器会每个像素往内存写三四千字节草稿（电脑上的编译器不会，看不出来），画面上只要有一条捏的船，整张就从 7 毫秒变 37。溢多少只有手机肯说：main/qa/长跑/溢出.m、试译.m"""
import re,subprocess as sp,sys
from pathlib import Path
KEEP={'forgeV','forgeMirrorV','forgeCastV','forgeLayerV','forgeFumeV','forgeFumeF',
 'opaqueF','stuffF','gemF','farF','mirrorF','castF','layerF','hardF','hardMixedF','lanternV','lanternF','washV','waterF','daylightF','squallF',
 'solvePose','forgeWatch','escortPose','paintWash','drainDeck','carry74','waterMesh','waveRow86','skin86','bead86'}
SEA={'lanternV','lanternF','washV','waterF','daylightF','squallF','solvePose','forgeWatch','escortPose','paintWash','drainDeck','carry74','waterMesh','waveRow86','skin86','bead86','crownC'}
MORE={'ocean':{'shipF','slipAimF','forgeYardV','forgeYardF','forgeGroundV','forgeGroundF','forgeBeamV','forgeBeamF','forgeDabV','forgeDabF'},'duel':{'canvasF34','canvasWholeF','farSailF','farSailWholeF','pitF','tinyF','forgeCastV51','castF51','forgeSubmergedV','submergedF83','forgeTouchV','touchF88','crownC'}}
A12={'ocean':{'launch'},'duel':{'launch','packEntries81'}}     # A12 没有成组求和，这几条另写了一份（-DPLAIN_SUM=1），单出一份小的，只有它装
def cut(t,keep):
    out=[];last=0;gone=0;have=set()
    for m in re.finditer(r'^[ \t]*(?:\[\[[^\]]*\]\][ \t]*)?(kernel|vertex|fragment)\b[^;{}]*?\b(\w+)[ \t]*\(',t,re.M):
        if m.start()<last:continue
        i=m.end();d=1
        while d:d+=(t[i]=='(')-(t[i]==')');i+=1
        if m[2] in keep:have.add(m[2]);continue
        i=t.index('{',i)+1;d=1
        while d:
            c=t[i]
            if c=='"':i=t.index('"',i+1)
            d+=(c=='{')-(c=='}');i+=1
        out.append(t[last:m.start()]);last=i;gone+=1
    return ''.join(out)+t[last:],gone,have
def once(p,to,t):
    t,n=re.subn(p,to,t)
    if n!=1:sys.exit(f'捏船着色器：“{p}”找到 {n} 处，要正好一处')
    return t
def pin(t):
    t=t[t.index('using namespace metal;')+22:];t=re.sub(r'\bp\.hull\b','29u',t)
    t=once(r'inline bool forged\(constant Params& p\)\{[^}]*\}','inline bool forged(constant Params&){return true;}',t);t=once(r'constant uint kin108 \[\[[^\]]*\]\];','',t)
    return '\nnamespace own{\n'+re.sub(r'^[ \t]*((?:\[\[[^\]]*\]\][ \t]*)?(?:kernel|vertex|fragment)\b[^;{}]*?\b(\w+)[ \t]*\()',r'[[host_name("\2")]] \1',t,flags=re.M)+'\n}\n'
if __name__=='__main__':
    to,note,which,*cc=sys.argv[1:];plain='-DPLAIN_SUM=1' in cc;keep=A12[which] if plain else KEEP|MORE[which]|({'plainHullF','plainBareF'} if '-DPLAIN_SEA=1' in cc else set())|({'forgeSeat'} if '-DPLAIN_SEAT=1' in cc else set())      # 垫底的船身：手机驱动编不动正经那份时顶上（main/plainship.inc）
    t=sp.run([*cc,'-E','-P','-MMD','-MF',note,'ocean.metal'],check=True,capture_output=True,text=True).stdout;t=re.sub(r'template \[\[host_name\([^)]*\)\]\][^;{}]*;','',t);sea,gone,have=cut(t,keep if plain else keep&SEA)
    if plain and have==keep:Path(to).write_text(sea);print(f'A12 着色器 {which}：留 {len(have)} 个入口');sys.exit()
    ship,_,more=cut(t,keep-SEA);have|=more
    if keep-have:sys.exit(f'捏船着色器：没找到入口 {sorted(keep-have)}')
    Path(to).write_text(sea+pin(ship));gone-=len(more);print(f'捏船着色器 {which}：留 {len(have)} 个入口，去掉 {gone} 个')
