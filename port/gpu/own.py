#!/usr/bin/env python3
"""一处景一份的着色器，提前备好。城街（north）、广场（plaza）在 main/ 里能按城、按景把常量写死再编，苹果是玩家头一回进城时现编；这边现编要卡，英特尔的驱动更是整份编不出来（说成功、给空的）。
own.txt 一行一份：库 数 数 …。own.py：缺的、旧了的补上，每份约 60 千字节，放在 gen/gpu/all/<库>/own/<数_数…>/。走查日志里“没备专用的”那几行照抄进 own.txt 就行。"""
import os,re,shutil,subprocess as sp,sys,tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H=Path(__file__).resolve().parent;R=H.parents[1];T=R/'main/towns';A=H.parent/'gen/gpu'/os.environ.get('SHADERS','all')
HAND=A.name=='low'                                         # 安卓、鸿蒙那套不带 pracaSafe：它只为英伟达 591 驱动备着，174 份占 26 MB。编不动 praca 就直接用 pracaPlain
CALM='person localRole squareFolk squareActor marketCustomers visitor walkers praca'.split()
# 五个人物编号压进一个整数，每个六位
PACK=lambda *v:f'{sum(x<<6*i for i,x in enumerate(v))}u';NTH=lambda pack,i:f'int(({pack}>>(uint({i})*6u))&63u)'
SWAP=[('const int keeper[5]={40,41,28,0,1},lisboa[5]={26,0,30,28,27};',''),
 ('int who=folkEntry(bank,40,6).x>0.?keeper[slot%5]:lisboa[slot%5];','int who='+NTH('(folkEntry(bank,40,6).x>0.?'+PACK(40,41,28,0,1)+':'+PACK(26,0,30,28,27)+')','slot%5')+';'),
 ('const int backs[3]={24,25,31},right[2]={26,30};',''),('backs[seed%3]',NTH(PACK(24,25,31),'seed%3')),('right[seed%2]',NTH(PACK(26,30),'seed%2')),
 ('const float centers[5]={rows?s[24]:216.,rows?s[25]:538.,rows?s[26]:810.,rows?s[27]:1090.,s[68]};','const float mids[4]={216.,538.,810.,1090.};'),
 ('const float shelves[5]={s[28],s[29],s[30],s[31],s[28]};','')]
def calm(t):
    """pracaSafe：和 praca 算得一样，只换掉把英伟达驱动编崩的写法。2026-12-28 拿 pipec.c 拆出来的：按店面序号从小表里挑出店主的人物编号，再拿编号去取图，驱动的编译器（nvgpucomp64.dll）就崩。
    表是数组，591.74、591.86 崩（玩家日志）；改成一串条件选择，617.48 崩（亲手重现）。所以编号压进一个整数，移位取；店面的横坐标、台面高低直接从参数里按序号读。
    照 plaza.metal 现做，不另抄一份：那边改了对不上号，这里当场报错。用到的几个函数名字后头加 Safe"""
    def cut(name):
        m=re.search(r'^(?:kernel void|float|float3|int) '+name+r'\(',t,re.M);i=t.index('{',t.index(')',m.end()) if name!='praca' else t.index('thread_position_in_grid',m.end()));d=0
        for k in range(i,len(t)):
            d+=(t[k]=='{')-(t[k]=='}')
            if not d:return t[m.start():k+1]
    s='\n'.join(map(cut,CALM))
    for a,b in SWAP:assert s.count(a)==1,('plaza.metal 改过，own.py 的 SWAP 要跟着改',a);s=s.replace(a,b)
    s=re.sub(r'\bcenters\[j\]','(j<4?rows?s[24+j]:mids[j]:s[68])',s);s=re.sub(r'\bshelves\[j\]','(j<4?s[28+j]:s[28])',s);assert not re.search(r'\b(centers|shelves|keeper|lisboa|backs|right)\[',s)
    return '\n'+re.sub(r'\b('+'|'.join(CALM)+r')\b(?=\()',r'\1Safe',s)+'\n'
def source(lib):
    if lib=='plaza':
        t=(T/'square/plaza.metal').read_text();return t+('' if HAND else calm((T/'ports/cities/folk.metal').read_text()+t))+(H/'plaza_plain.metal').read_text()
    return '\n'.join((T/f'ports/{f}.metal').read_text() for f in 'north sto/weather eng/weather coast/traffic coast/weather coast/indies coast/pine coast/settlements cities/folk cities/crowd cities/paint cities/littoral cities/monsoon cities/east cities/caribbean'.split())
def short():
    """名单里少哪几种。2026-12-29：港口街景只写到第 52 种，后七种漏了，阿布哈兹等六座港在 0.1.4907 上整张黑"""
    with tempfile.TemporaryDirectory() as d:
        sp.run(['clang','-x','objective-c','-fobjc-arc','-w','-I.','-I..',str(H/'ownlist.m'),'-framework','Foundation','-framework','Metal','-o',d+'/ownlist'],cwd=T/'ports',check=True)
        need=set(sp.run([d+'/ownlist'],capture_output=True,text=True,check=True).stdout.split('\n'))-{''}
    have={l.split('#')[0].strip() for l in (H/'own.txt').read_text().splitlines()};assert len(need)>200;return sorted(need-have)
def main():
    if lost:=short():print(f'专用着色器的名单少 {len(lost)} 种，补进 own.txt：',*lost,sep='\n  ');return False
    stamp=max(p.stat().st_mtime for p in [H/'air.py',H/'plaza_plain.metal',Path(__file__),*(T/'ports').rglob('*.metal'),*(T/'square').glob('*.metal'),*(T/'host').glob('*.metal'),*(T/'assets').glob('*.metal')]);L=sorted({l.split('#')[0].strip() for l in (H/'own.txt').read_text().splitlines()}-{''});src={};W=Path(tempfile.mkdtemp(prefix='own'))
    def one(l):
        lib,*v=l.split();out=A/lib/'own'/'_'.join(v);ok=out/'shaders.json'
        if ok.exists() and ok.stat().st_mtime>stamp:return 0
        t=src.setdefault(lib,source(lib));t=re.sub(r'(\w+) \[\[function_constant\((\d+)\)\]\]',lambda m:f'{m[1]}={float(v[int(m[2])])!r}',t);t=re.sub(r'is_function_constant_defined\(\w+\)','true',t)
        d=W/f'{lib}_{"_".join(v)}';d.mkdir();f=d/f'{lib}.metal';f.write_text(t);tmp=d/'out'
        r=sp.run([sys.executable,'-B',str(H/'air.py'),str(f),str(tmp),'-I',str(T),'-I',str(R/'main')],capture_output=True,text=True)
        if r.returncode or '没转' in r.stdout:print('==',l,r.stdout[-400:],r.stderr[-400:]);return 1
        shutil.rmtree(out,ignore_errors=True);out.mkdir(parents=True);keep={'north':['north'],'plaza':['praca','pracaPlain'] if HAND else ['praca','pracaSafe','pracaPlain']}[lib]
        for p in tmp.iterdir():
            if p.name in('shaders.json','ro.bin') or p.suffix=='.spv' and p.stem in keep:shutil.copy(p,out/p.name)
        shutil.rmtree(d);return 2
    with ThreadPoolExecutor(5) as p:r=list(p.map(one,L))
    shutil.rmtree(W);S=[f.stat().st_size for l in L for f in (A/l.split()[0]/'own'/'_'.join(l.split()[1:])).glob('*.spv')];print(f'专用着色器 {len(L)} 份，新做 {r.count(2)}，没成 {r.count(1)}；最大 {max(S)/1e3:.0f} KB，共 {sum(S)/1e6:.1f} MB');return not r.count(1)
if __name__=='__main__':sys.exit(not main())
