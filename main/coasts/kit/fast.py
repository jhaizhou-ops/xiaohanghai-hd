"""Build a separately versioned renderer. The pinned P11 binary and metallib
are never written to or used as compilation destinations."""
from base import *
def once(s,pattern,patch):
    if s.count(pattern)!=1:raise RuntimeError('engine contract changed: '+pattern)
    return s.replace(pattern,patch)
def sources():
    baseline=engine()
    mm=(baseline/'ocean.mm').read_text()
    chart=(baseline/'shore/chart.inc').read_text()
    metal=(REF/'ocean.metal').read_text()
    land=(REF/'shore/land.inc').read_text()
    crowd=(REF/'shore/crowd.inc').read_text()
    chart=once(chart,'simd_float3 cachedSun={0,0,0};','simd_float3 cachedSun={0,0,0};\n'+(KIT/'native/shadow.inc').read_text())
    chart=once(chart,'    landMesh=buffer(','''    if(lisbon){
        for(const auto *tiles:{&sunPatches,&treePatches})
          for(const auto &t:*tiles)maxCaster=max(maxCaster,max(fabsf(t.y0),fabsf(t.y1)));
    }
    landMesh=buffer(''')
    chart=once(chart,'simd_float3 L=p.orbit.xyz;','simd_float3 L=p.shadowSun.xyz;')
    chart=once(chart,'simd_length_squared(cachedSun-L)<1.e-12f','simd_length_squared(cachedSun-L)==0.f')
    mm=once(mm,'simd_float4 chart;};','simd_float4 chart,shadowSun;};')
    mm=once(mm,'   advance(time,dt,frame);','   advance(time,dt,frame);\n   setShadowProjection();')
    metal=once(metal,'float4 chart; };','float4 chart,shadowSun; };')
    # Only receivers need the cached transform. On a refresh the two
    # directions are identical, so the original caster shader is unchanged.
    land=once(land,'a.world,n,L,shadow','a.world,n,p.shadowSun.xyz,shadow')
    land=once(land,'P,plane,L,sunDepth','P,plane,p.shadowSun.xyz,sunDepth')
    land=once(land,'P+.163*normal,L,sunDepth','P+.163*normal,p.shadowSun.xyz,sunDepth')
    crowd=once(crowd,'a.world+.12*N,L,shadow','a.world+.12*N,p.shadowSun.xyz,shadow')
    metal=once(metal,'a.y/p.chart.z,ground.y),sunDir(p),sunDepth','a.y/p.chart.z,ground.y),p.shadowSun.xyz,sunDepth')
    import water
    mm,metal=water.apply(mm,metal,once)
    return {'ocean.mm':mm,'shore/chart.inc':chart,'ocean.metal':metal,'shore/land.inc':land,'shore/crowd.inc':crowd,'shore/citizens.inc':(baseline/'shore/citizens.inc').read_text()}
def build(name='fast'):
    d=OUT/name
    (d/'shore').mkdir(parents=True,exist_ok=True)
    dest=d/'bin';dest.mkdir(exist_ok=True)
    assert not dest.is_symlink() and d!=OUT/'engine'
    files=sources()
    for f,s in files.items():
        if not (d/f).exists() or (d/f).read_text()!=s:(d/f).write_text(s)
    for x in ['ocean','ocean.metallib']:
        if (dest/x).is_symlink():raise ValueError(x)
    sig={n:digest(d/n) for n in files}
    sig['reference']=digest(ROOT/'P11.lock.json')
    if (d/'built.json').exists() and read(d/'built.json')==sig and all((dest/f).exists() for f in ['ocean','ocean.metallib']):return d
    sp.run(['xcrun','-sdk','macosx','metal','-std=metal3.1','-O3','-I',REF,'-I',REF/'shore','-c',d/'ocean.metal','-o',dest/'ocean.air'],check=True)
    sp.run(['xcrun','-sdk','macosx','metallib',dest/'ocean.air','-o',dest/'tmp.metallib'],check=True)
    compile_mm(d/'ocean.mm',dest/'tmp',d)
    (dest/'tmp').replace(dest/'ocean')
    (dest/'tmp.metallib').replace(dest/'ocean.metallib')
    write(d/'built.json',sig)
    return d
def compile_mm(src,dest,d):
    sp.run(['clang++','-std=c++17','-O3','-I',d,'-I',REF,'-fobjc-arc','-framework','Foundation','-framework','Metal','-framework','AppKit','-framework','MetalKit','-framework','QuartzCore',src,'-o',dest],check=True)
if __name__=='__main__':print(build())
