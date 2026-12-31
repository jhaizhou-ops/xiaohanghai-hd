#!/usr/bin/env python3
"""把游戏真用到的每条管线，交给苹果工具链里自带的 Intel、AMD 显卡编译器真编一遍（不用真机，也不外传）。
forge.py [成品目录] [架构…]：成品目录默认是 Intel 版的 port/gen/mac/shade，没有就用苹果芯片版的；架构默认各代挑一种。
forge.py 查：只查哪些像素程序要从画布读回颜色（苹果独有），苹果芯片版应报出三个，Intel 版应是 0。
报每种架构编了几条、哪几条编不过、为什么。产物在 port/gen/mac/forge，看完可删。"""
import json,os,re,shutil,subprocess as sp,sys,time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
PORT=Path(__file__).resolve().parents[1];MAIN=PORT.parent/'main';OUT=PORT/'gen/mac/forge';BIN=Path(sp.check_output(['xcrun','-f','metal'],text=True).strip()).parent
ARCH={'intelgpu_kbl_gt2r0':'UHD 617、630（2018 起的 Air、mini、13 寸 Pro）','intelgpu_kbl_gt3r1':'Iris Plus 645、655','intelgpu_icl_1x8x8r7':'Iris Plus（2020 的 Air、Pro）','amdgpu_gfx803':'Radeon Pro 555X、560X、570X、580X','amdgpu_gfx900':'Vega','amdgpu_gfx1010':'Radeon Pro 5300M、5500M','amdgpu_gfx1030':'W6800X 一类'}
PF={10:'R8Unorm',25:'R16Float',30:'RG8Unorm',55:'R32Float',63:'RG16Uint',65:'RG16Float',70:'RGBA8Unorm',71:'RGBA8Unorm_sRGB',80:'BGRA8Unorm',81:'BGRA8Unorm_sRGB',92:'RG11B10Float',105:'RG32Float',115:'RGBA16Float',125:'RGBA32Float',250:'Depth16Unorm',252:'Depth32Float',253:'Stencil8',260:'Depth32Float_Stencil8'}
MASK={8:'Red',4:'Green',2:'Blue',1:'Alpha'};OP=['Add','Subtract','ReverseSubtract','Min','Max'];BF='Zero One SourceColor OneMinusSourceColor SourceAlpha OneMinusSourceAlpha DestinationColor OneMinusDestinationColor DestinationAlpha OneMinusDestinationAlpha SourceAlphaSaturated BlendColor OneMinusBlendColor BlendAlpha OneMinusBlendAlpha Source1Color OneMinusSource1Color Source1Alpha OneMinusSource1Alpha'.split()
def homes(top):
    """着色器成品的名字 → 文件"""
    D=[top] if top else [MAIN/'coasts/sailing/build/bin',MAIN/'bin',MAIN/'towns/assets/shaders'];r={}
    for d in D:
        for f in sorted(d.rglob('*.metallib')):r.setdefault(f.stem,f)
    lib=OUT/('lib' if top else 'lib苹果');lib.mkdir(parents=True,exist_ok=True)
    for n,f in r.items():      # 先剥掉调试信息：不剥，Intel 的编译器读 waterF 这几个会报“找不到私有数据”，不是着色器的错
        o=lib/f'{n}.metallib'
        shutil.copyfile(f,o);sp.run([str(BIN/'metal-strip'),str(o)],check=True)
        r[n]=o
    return r
def kernels():
    """源码里全部计算着色器的名字：单子只记带常量的，不带常量的由准备页自己数，这里也要数上"""
    T=[p for p in MAIN.rglob('*') if p.suffix in('.metal','.inc') and not {'qa','reference','build','ram'}&set(p.relative_to(MAIN).parts)]
    return {m for p in T for m in re.findall(r'\bkernel\s+void\s+(\w+)',p.read_text(errors='ignore'))}
def script(x,lib,i):
    """单子上的一条 → 编译器认的写法。函数带常量的先特化"""
    S=[]
    def fn(q):
        if not q:return None
        have=q[2] if len(q)>2 else {}
        if not have and have is not None:return f'alias:{q[0]}#{q[1]}'
        n=f'{q[1]}_{len(S)}';S.append(dict(label=n,function=f'alias:{q[0]}#{q[1]}',constant_values=[dict(id_type='FunctionConstantIndex',id=dict(data=int(k)),value_type='ConstantFloat' if isinstance(v,str) else 'ConstantUInt',value=dict(data=float(v) if isinstance(v,str) else v)) for k,v in (have or {}).items()]));return f'alias:{n}#{q[1]}'
    use=sorted({q[0] for q in (x.get('k'),x.get('v'),x.get('f')) if q});P={}
    if x.get('k'):P['compute_function']=fn(x['k']);pipe=dict(compute_pipelines=[P])
    else:
        P['vertex_function']=fn(x['v']);C=[]
        if x.get('f'):P['fragment_function']=fn(x['f'])
        P['raster_sample_count']=x['n'] or 1;P['alpha_to_coverage_enabled']=bool(x['a']);P['rasterization_enabled']=bool(x['r'])
        have={c[0]:c for c in x['c']}
        for k in range(max(have,default=-1)+1):
            if k not in have:C.append(dict(pixel_format='Invalid'));continue
            _,pf,mask,on,ro,ao,sr,dr,sa,da=have[k];q=dict(pixel_format=PF[pf],write_mask='All' if mask==15 else ' '.join(MASK[b] for b in(8,4,2,1) if mask&b) or 'None',blending_enabled=bool(on))
            if on:q.update(rgb_blend_operation=OP[ro],alpha_blend_operation=OP[ao],source_rgb_blend_factor=BF[sr],destination_rgb_blend_factor=BF[dr],source_alpha_blend_factor=BF[sa],destination_alpha_blend_factor=BF[da])
            C.append(q)
        if C:P['color_attachments']=C
        if x['z']:P['depth_attachment_pixel_format']=PF[x['z']]
        if x['s']:P['stencil_attachment_pixel_format']=PF[x['s']]
        pipe=dict(render_pipelines=[P])
    return dict(libraries=dict(paths=[dict(label=n,path=str(lib[n])) for n in use],**(dict(specialized_functions=S) if S else {})),pipelines=pipe)
def name(x):return ' '.join('/'.join(map(str,q[:2]))+(str(q[2]) if len(q)>2 and q[2] else '') for q in (x.get('k'),x.get('v'),x.get('f')) if q)
def reads(f):
    """成品里哪些像素程序要从画布读回当前颜色：普通显卡没有这一样，编译器也不吭声，只能查它自己写的参数表"""
    r=[];who=''
    for l in sp.run([str(BIN/'metal-objdump'),'--disassemble-all','--metallib',str(f)],capture_output=True,text=True,errors='replace').stdout.splitlines():
        m=re.match(r'source_filename = "(.*)"',l);who=m[1] if m else who
        if re.search(r'= !\{i32 \d+, !"air\.render_target"',l):r.append(who)
    return sorted(set(r))
def only(f):
    """成品里用了苹果独有写法的：从画布读颜色、按次序进像素（老 AMD 没有）、图块、网格。回 {函数: 哪样}"""
    r={};who=''
    for l in sp.run([str(BIN/'metal-objdump'),'--disassemble-all','--metallib',str(f)],capture_output=True,text=True,errors='replace').stdout.splitlines():
        m=re.match(r'source_filename = "(.*)"',l);who=m[1] if m else who
        for what,pat in(('从画布读颜色',r'= !\{i32 \d+, !"air\.render_target"'),('按次序进像素',r'!"air\.raster_order_group"'),('图块',r'air\.imageblock|^!air\.tile\b'),('网格',r'^!air\.(mesh|object)\b')):
            if re.search(pat,l):r[who]=what
    return r
def craft():
    """玩家捏的船用到的管线。单子（pipes.json）只记开机先备的，捏船的不在里头，这里现录：两支船队各下海、开战、断开，船台上摆一条，挂着 bake.dylib 记下来。约半分钟"""
    import duo,tempfile
    D=Path(tempfile.mkdtemp());k=D/'bake.dylib';sp.run(['clang','-O1','-fobjc-arc','-w','-dynamiclib',str(MAIN/'app/bake.m'),'-framework','Metal','-framework','Foundation','-framework','QuartzCore','-o',str(k)],check=True);S=duo.S;names=[n for n in S if n.startswith('捏船')]
    def go(n):
        e,a=S[n];a=[*a];a[2]='640x360';f=D/f'{n}.json';E={**os.environ,**duo.B,**e,'LOOSE':'1','DYLD_INSERT_LIBRARIES':str(k),'BAKE':str(f)};sp.run(['bin/world',*a],cwd=MAIN/'coasts/sailing',env={i:v for i,v in E.items() if v!=''},stdout=sp.DEVNULL,stderr=sp.DEVNULL,timeout=600);return json.loads(f.read_text()) if f.exists() else sys.exit(f'{n} 没录成')
    def yard():      # 船台：真进船厂，台子摊开，八步翻一遍
        sys.path.insert(0,str(MAIN/'coasts/sailing'));import townwalk as T
        w=D/'船台';w.mkdir();f=D/'船台.json';g=T.Game(w,4,ORIGIN='1',HP_TEST='go;gold 900000;town 1 8000 6000;dock 1;keel 8',HIT_LOG='1',LOOSE='1',DYLD_INSERT_LIBRARIES=str(k),BAKE=str(f))
        hits=lambda:[tuple(map(float,q.split(':'))) for q in re.findall(r'(\d+:-?\d+:[\d.]+:[\d.]+)',[l for l in g.log().splitlines() if l.startswith('HITS')][-1])]
        def press(a,b,t):
            end=time.time()+30
            while not (h:=next((h for h in hits() if h[:2]==(a,b)),None)) and time.time()<end:time.sleep(.3)
            g.tap(f'T{h[2]:.4f}x{h[3]:.4f}',t)
        def into():      # 点一下就等它摊开：机器忙时等得短了再点，会把刚摊开的台子点回去
            for _ in range(6):
                press(0,16,.5);end=time.time()+12
                while time.time()<end:
                    if any(h[:2]==(1,7) for h in hits()):time.sleep(2);return      # 第七个页签只有台子有，船厂那页自己也有前几个
                    time.sleep(.3)
        try:
            g.wait('照常进船厂',t=90);time.sleep(4);into();[press(1,i,2.2) for i in range(1,8)];g.tap('drag 0.62 0.40 0.70 0.33 0.5',1.5)
        finally:g.close()
        return json.loads(f.read_text())
    with ThreadPoolExecutor(4) as p:R=[*p.map(go,names),yard()]
    shutil.rmtree(D);have=[]
    for x in (x for r in R for x in r):
        if any(q and str(q[0]).endswith('_own') for q in(x.get('k'),x.get('v'),x.get('f'))) and x not in have:have.append(x)
    return have
def one(a,x,lib,i):
    d=OUT/a;d.mkdir(parents=True,exist_ok=True);j=d/f'{i}.mtlp-json';o=d/f'{i}.gpu';j.write_text(json.dumps(script(x,lib,i),ensure_ascii=False));o.unlink(missing_ok=True)
    try:r=sp.run([str(BIN/('amdgpu-nt' if a.startswith('amd') else 'intelgpu-nt')),'-arch',a,'-platform_version','macos','14.0','14.0','-N',str(j),*sorted({str(lib[q[0]]) for q in(x.get('k'),x.get('v'),x.get('f')) if q}),'-o',str(o)],capture_output=True,text=True,timeout=900)
    except sp.TimeoutExpired:return '超过十五分钟'
    e=(r.stderr+r.stdout).strip()
    return None if r.returncode==0 and o.exists() and 'error' not in e else (e or f'退出码 {r.returncode}')[-700:]
def main():
    a=sys.argv[1:]
    if a==['查']:
        for w,L in(('苹果芯片版',homes(None)),('Intel 版',homes(PORT/'gen/mac/shade'))):print(w,{l:r for l,f in L.items() if (r:=reads(f))} or f'0 个（{len(L)} 份成品）')
        return 0
    top=Path(a.pop(0)).resolve() if a and '/' in a[0] else None;top=top or ((PORT/'gen/mac/shade') if (PORT/'gen/mac/shade').exists() else None)
    S=json.loads(next(p for p in(MAIN/'coasts/sailing/bin/pipes.json',) if p.exists()).read_text());lib=homes(top)
    # 单子只记要先备的；城里的计算着色器不带常量的，准备页另外数着全译，这里也数上
    C=craft();T={l:set(re.findall(r' T (\w+)$',sp.run([str(BIN/'metal-nm'),str(lib[l])],capture_output=True,text=True).stdout,re.M)) for l in lib if l.endswith('_own')};seen=lambda:{(q[0],q[1]) for x in C for q in(x.get('k'),x.get('v'),x.get('f')) if q};n=len(C)
    turn=dict(re.findall(r'@"(\w+)":@"(\w+)"',(MAIN/'forge/own.inc').read_text().split('swap=@{',1)[1].split('}',1)[0]))      # 旧船的顶点程序换成捏船的，照 own.inc 的单子
    for x in list(S):      # 几场里没碰到的入口：照旧船那条管线原样来，只把两头换成捏船的
        f=x.get('f') or x.get('k');l=f and f[0]+'_own'
        if l not in T or f[1] not in T[l] or (l,f[1]) in seen():continue
        y=dict(x);y['f' if x.get('f') else 'k']=[l,*f[1:]]
        if v:=x.get('v'):
            if turn.get(v[1],v[1]) not in T[l]:continue      # 海怪、大本营那些和捏船不相干
            y['v']=[l,turn.get(v[1],v[1]),*v[2:]]
        C.append(y)
    S+=C;have=seen();print(f'捏的船：录到 {n} 条管线，照旧船的补 {len(C)-n} 条；{sum(map(len,T.values()))} 个入口里还没轮到的：',{l:sorted(a-{f for m,f in have if m==l}) for l,a in T.items() if a-{f for m,f in have if m==l}} or '没有')
    miss=sorted({q[0] for x in S for q in(x.get('k'),x.get('v'),x.get('f')) if q}-set(lib))
    if miss:print('没找到成品：',miss)
    S=[x for x in S if not any(q and q[0] in miss for q in(x.get('k'),x.get('v'),x.get('f')))]
    K=kernels()
    for l in lib:
        t=set(re.findall(r' T (\w+)$',sp.run([str(BIN/'metal-nm'),str(lib[l])],capture_output=True,text=True).stdout,re.M))
        S+=[dict(k=[l,m,None] if m in('north','praca','clearance34') else [l,m]) for m in sorted(t&K) if not any(x.get('k') and x['k'][:2]==[l,m] for x in S)]
    # 城街、广场按处景把常量写死另编的那两百来份（watch.inc 的 own_pipe），单子和 Windows 版共用
    S+=[dict(k=[l[0],{'north':'north','plaza':'praca'}[l[0]],{i:v for i,v in enumerate(l[1:])}]) for l in sorted({tuple(x.split('#')[0].split()) for x in (PORT/'gpu/own.txt').read_text().splitlines()}-{()}) if l[0] in lib]
    with ThreadPoolExecutor(6) as p:C=[(l,r) for l,r in zip(lib,p.map(reads,lib.values())) if r]
    print(f'从画布读回颜色的：扫了 {len(lib)} 份成品，',C or '0 个',flush=True);bad=len(C)
    for k in a or ARCH:
        with ThreadPoolExecutor(int(os.environ.get('N',max(2,os.cpu_count()-2)))) as p:R=list(p.map(lambda t:one(k,t[1],lib,t[0]),enumerate(S)))
        L=[(x,r) for x,r in zip(S,R) if r];bad+=len(L);print(f'{k}（{ARCH.get(k,"")}）：{len(S)} 条，编过 {len(S)-len(L)}，没过 {len(L)}',flush=True);G={}
        for x,r in L:G.setdefault(re.sub(r"'[^']*'",'…',r.splitlines()[-1])[:200],[]).append((name(x),r))
        for m,v in G.items():print(f'  {len(v)} 条：{m}');[print('     ',n) for n,_ in v[:int(os.environ.get("SHOW",12))]];print('      全文：',v[0][1][:500].replace('\n','\n        '))
    return bad
if __name__=='__main__':sys.exit(bool(main()))
