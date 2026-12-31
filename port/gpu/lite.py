#!/usr/bin/env python3
"""广场（praca）和街上、港口（north）另备的画法，只给在城里停过的手机（mtl.mm 的 townSlow）。天玑 8200 上这两道偶尔做不完，整个显卡掉线（2026-12-28 内测 某位玩家）。
正经的是“算”：整屏一点一点算好往图里写。头一版只把它写简单，照样停，一张还是 45 到 58 毫秒（正经的 48），一点没省（0.1.4821）。所以改成平常的“画”：铺满整屏的一个三角，像素着色器出图，广场一趟出两张。
底图照贴、只调一回色，水纹、树影、云、旗、海鸟、小船都不算；人、店主、货、招牌一个不少。人脚下的影子换成一团软影。按序号挑的小表都从参数或常量里读，不在函数里摆数组：摆了就落进随身内存，手机上一个点慢几倍。
lite.py plaza ｜ north：印出接在那一份源码后头的一段，all.sh 用。广场的照 plaza.metal 现裁，那边改得对不上了这里当场报错"""
import hashlib,re,sys
from own import SWAP
from pathlib import Path
T=Path(__file__).resolve().parents[2]/'main/towns'
def cut(t,name):
    i=re.search(r'^(?:kernel void|float3|int) '+name+r'\(',t,re.M).start();k=t.index('{',t.index('thread_position_in_grid',i) if name=='praca' else t.index(')',i));d=0
    for e in range(k,len(t)):
        d+=(t[e]=='{')-(t[e]=='}')
        if not d:return t[i:e+1]+'\n'
def lite(t,names,foot):
    s=''.join(cut(t,n) for n in names);s,k=re.subn(r'folkFeet\((?:[^()]|\([^()]*\))*\)',foot,s);assert k==1,'画人的写法改过，lite.py 要跟着改'
    return re.sub(r'\b('+'|'.join(names)+r')\b(?=\()',r'\1Lite',s)
FULL='''
struct LiteV{float4 at[[position]];};
vertex LiteV townLiteV(uint i[[vertex_id]]){const float2 q=float2(float((i<<1)&2u),float(i&2u));return {float4(q.x*2.-1.,1.-q.y*2.,0.,1.)};}
'''
WALL=FULL+'''
float3 wallLite(Map wall,float2 uv,constant float *s){
    float3 c=wall.sample(lin,uv).rgb;const float l=lumin(c);const int tone=int(toneOf(s));const float city=cityOf(s),plate=plateOf(s);
    if(tone==1||(tone==0&&plate<=0.&&laidOf(s)<=0.&&city<=.5))return mix(float3(l),c,.73)*float3(.971,.988,.977)+float3(.008,.023,.013);
    if(tone==0&&plate>0.)return mix(mix(float3(l),c,.713)*float3(.953,.988,1.017),float3(.591,.724,.775),.072)*.98;
    if(tone==4||(tone==0&&laidOf(s)>0.))return mix(float3(l),c,.835)*float3(.977,.996,1.018)*.983;
    if(tone==3||(tone==0&&city==2.))return mix(mix(float3(l),c,.848)*float3(.958,.994,1.023),float3(.62,.74,.86),.056)*.987;
    return mix(mix(float3(l),c,.91)*float3(.981,1.,1.018),float3(.67,.77,.84),.052)*.978;
}
'''
# 站着的客人：正经的按城分开写了十三处，每处展开一份画人的代码。这里列成一张表，只画一处。改了 plaza.metal 的 marketCustomers，这里跟着改（main 里核它的指纹）
STAND='''
constant float4 standAt[15]={float4(119,944,1.04,4),float4(833,950,1.03,5),float4(409,962,1.,7),float4(522,968,1.04,8),float4(0),
    float4(182,943,1.04,4),float4(1118,946,1.03,5),float4(573,951,1.,7),float4(677,959,1.05,8),float4(0),
    float4(787,905,1.025,5),float4(126,909,1.055,4),float4(1135,917,1.,6),float4(389,923,1.,7),float4(501,930,1.04,8)};
float3 marketCustomersLite(Map sheet,float3 c,float2 p,float t,constant float *s){
    if(p.y<665.||p.y>1004.)return c;
    const bool own=plateOf(s)>0.,laid=laidOf(s)>0.,sweden=!laid&&cityOf(s)==2.;const float meeting=t/(8.63+2.84*fract(.618034*s[46])),pace=sweden?8.4:9.5,lag=sweden?.33:.36;
    int looking=int(s[46]);
    for(int i=0;i<5;i++){
        float4 k;float beat,face=1.;int nth=0;
        if(own){
            const int off=48+4*i;if(s[off]==0.)break;
            const int pose=int(abs(s[off+2])),target=int(s[off+3]);nth=pose<7?looking++:int(s[46]);
            k=float4(s[off],s[off+1],1.003+.00122*(s[off+1]-901.)+.009*float(pose%3),pose);
            const float turn=target<0?fract(meeting-(target==-2?.385:0.)):browsingTime(t,target);beat=.79*turn+.21*sm(.33,.67,turn);face=sign(s[off+2]);
        }else{
            k=standAt[(laid?0:sweden?5:10)+i];if(k.w==0.)break;
            if(k.w<7.){nth=int(k.w)-4;beat=browsingTime(t,nth);}else beat=t/pace-(k.w==8.?lag:0.);
        }
        if(abs(p.x-k.x)>148.)continue;
        c=squareActorLite(sheet,c,p,k.xy,k.z,int(k.w),beat,face,nth);
    }
    return c;
}
'''
NORTH='''
struct SceneLite { float t,place;uint count,pad;Ped people[40];float4 lens;uint2 row[64],col[64]; };      // 和 Scene 一样排，一个 64 位的数当两个 32 位的读
fragment float4 northLiteF(LiteV v[[stage_in]],Picture plate[[texture(0)]],Picture cast[[texture(2)]],Picture cover[[texture(6)]],constant SceneLite& a[[buffer(0)]]){
    Painting base{plate,cover};float2 p=v.at.xy*float2(1672./1920.,941./1080.);p+=(a.lens.xy-p)*a.lens.z;
    float3 c=plate.sample(ink,p).rgb;c=mix(float3(dot(c,float3(.27,.59,.14))),c,.9)*float3(.99,1.,1.);
    const uint2 i=uint2(clamp(p*float2(64./1672.,64./941.),0.,63.)),near=a.row[i.y]&a.col[i.x];
    for(int h=0;h<2;h++){
        uint m=h?near.y:near.x;
        for(int n=0;n<32&&m!=0u;n++){
            const uint j=min(ctz(m)+32u*uint(h),39u);m&=m-1u;Ped k=a.people[j];
            if(k.style.w>=90.){c=paraderLite(base,cast,c,p,k,float3(1.03,1.,.965));continue;}
            const float2 r=(p-k.motion.xy)/k.motion.z;if(abs(r.x)>83.||r.y>17.||r.y< -119.)continue;
            c=folkActorLite(cast,c,p,k,1.,float3(1.03,1.,.965));
        }
    }
    return float4(saturate(c),1.);
}
'''
def plaza():
    t=(T/'square/plaza.metal').read_text();assert hashlib.md5(cut(t,'marketCustomers').encode()).hexdigest()[:12]=='3082a6932953','plaza.metal 的 marketCustomers 改过，STAND 要跟着改'
    head,stand=STAND.split('\nfloat3 ',1);t=t.replace(cut(t,'marketCustomers'),'float3 '+stand.replace('Lite(','('))
    s=lite(t,'person localRole squareFolk squareActor marketCustomers visitor walkers praca'.split(),'.6*disc(r-float2(0.,1.),float2(21.,5.))')
    def r(a,b):
        nonlocal s;assert s.count(a)==1,('plaza.metal 改过，lite.py 要跟着改',a);s=s.replace(a,b)
    for a,b in SWAP:r(a,'' if 'mids[4]' in b else b)
    s=re.sub(r'\bcenters\[j\]','(j<4?rows?s[24+j]:liteMids[j]:s[68])',s);s=re.sub(r'\bshelves\[j\]','(j<4?s[28+j]:s[28])',s)
    small=[];s=re.sub(r'const float (xs|vx|header)\[5\]=(\{[^}]*\});',lambda m:small.append(f'constant float lite_{m[1]}[5]={m[2]};') or '',s);assert len(small)==3;s=re.sub(r'\b(xs|vx|header)\[j\]',r'lite_\1[j]',s)
    s,n=re.subn(r'    if\(grown\)c=squareLight\(wall,uv,t\);.*?(?=    float fade=sm\()','    c=wallLite(wall,uv,s);\n',s,flags=re.S);assert n==1 and 'Light(' not in s,'plaza.metal 改过，lite.py 要跟着改'
    r('kernel void pracaLite(texture2d<float,access::write> clean[[texture(1)]],','struct LiteTwo{float4 clean[[color(0)]],boards[[color(1)]];};\nfragment LiteTwo pracaLiteF(LiteV v[[stage_in]],')
    r('texture2d<float,access::write> boards[[texture(5)]],','');r(',uint2 g[[thread_position_in_grid]]){','){\n    LiteTwo two;');r('float2 p=float2(g)+.5','float2 p=v.at.xy')
    r('clean.write(float4(saturate(c),1.),g);','two.clean=float4(saturate(c),1.);');r('boards.write(b,g);','two.boards=b;return two;');assert not re.search(r'\bg\b|\]=\{',s),'还有数组或格子编号没换掉'
    return WALL+head+'\nconstant float liteMids[4]={216.,538.,810.,1090.};'+''.join(small)+'\n'+s
def north():return FULL+lite((T/'ports/cities/crowd.metal').read_text(),['folkActor','parader'],'.6*exp(-dot(sole,sole))')+NORTH
if __name__=='__main__':print({'plaza':plaza,'north':north}[sys.argv[1]]())
