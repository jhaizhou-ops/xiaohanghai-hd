// 我们的整页盖上原画面（lb：开合页、缩放换页）；海上值班时原程序那块画摆在画布正中、四周透明（bare），整张送到海面上头那一层（k）
#include <metal_stdlib>
using namespace metal;
#include "../play/lantern/rain.h"
#include "../ui/logbook/ground.metal.h"
// 中间那块 1920×1080 的画，边外面照镜子接着画，一出边就很快化开，只剩颜色和明暗，认不出字和牌子。v 是中间那块里的几分之几，t 要带缩小的各级
static float4 beyond(texture2d<float> t,float2 v){
    constexpr sampler s(filter::linear,mip_filter::linear,address::mirrored_repeat);
    const float2 d=max(max(-v,v-1),0.)*float2(1920,1080);const float far=max(d.x,d.y);
    if(far<=0)return t.sample(s,v,level(0));
    const float e=6*sqrt(saturate(far/70));const float2 r=exp2(e)*.75/float2(1920,1080);float4 c=0;float sum=0;
    for(int y=-2;y<3;y++)for(int x=-2;x<3;x++){const float w=exp(-.5*(x*x+y*y));c+=w*t.sample(s,v+float2(x,y)*r,level(e));sum+=w;}   // 多取几点，免得看出方格
    return c/sum*float4(float3(1-.20*smoothstep(0.,260.,far)),1);
}
static float2 middle(uint2 i,float2 z){const float2 all=z*max(1920/z.x,1080/z.y);return ((float2(i)+.5)/z*all-(all-float2(1920,1080))/2)/float2(1920,1080);}   // z：成品多大，和画布同比例
// 标题：天海、船和标题字是一整幅，等比放大盖满，上下左右裁在没有字和船的地方；底下那行版权小字照原大小原位补上，边上化进海里
static float4 poster(texture2d<float> t,float2 v,float2 z){
    constexpr sampler s(filter::linear,mip_filter::linear,address::clamp_to_edge);const float2 all=z*max(1920/z.x,1080/z.y);const float k=max(all.x/1920,all.y/1080);
    const float2 p=v*float2(1920,1080)+(all-float2(1920,1080))/2,room=float2(1920,1080)-all/k;                 // p：画布上的点；room：横竖各裁掉多少
    float4 c=t.sample(s,(p/k+room*float2(.5,.49))/float2(1920,1080),level(0));if(room.y<30)return c;
    const float2 q=v*float2(1920,1080)-float2(960,1049),d=abs(q)/float2(440,17);const float m=(1-smoothstep(.9,1.,d.x))*(1-smoothstep(.75,1.,d.y));
    return mix(c,t.sample(s,v,level(0)),m);
}
// 带框海图：四角照原大小贴在屏幕角上，四条边顺着拉长，框里的图等比放大盖满
static float4 framed(texture2d<float> t,float2 v,float2 z){
    constexpr sampler s(filter::linear,mip_filter::linear,address::clamp_to_edge);const float2 size(1920,1080),all=z*max(1920/z.x,1080/z.y),p=v*size+(all-size)/2,far=min(p,all-p),in=(all-104)/(size-104);const float k=max(in.x,in.y);                          // 图只取框里面的
    const float4 inside=t.sample(s,((p-all/2)/k+size/2)/size,level(0));
    const float2 q=select(select(size/2+(p-all/2)*(size-320)/(all-320),size-(all-p),all-p<160),p,p<160);          // 离边 160 以内照原样，中间那段按比例
    const float4 rim=t.sample(s,q/size,level(0));const float band=1-smoothstep(44.,52.,min(far.x,far.y)),corner=1-smoothstep(120.,150.,max(far.x,far.y));
    return mix(inside,rim,max(band,corner));
}
kernel void fill(texture2d<float> a[[texture(0)]],texture2d<float,access::write> o[[texture(1)]],constant int& how[[buffer(0)]],uint2 i[[thread_position_in_grid]]){
    const float2 z(o.get_width(),o.get_height()),v=middle(i,z);constexpr sampler s(filter::linear,address::clamp_to_edge);
    o.write(how==1?a.sample(s,v):how==2?poster(a,v,z):how==3?framed(a,v,z):beyond(a,v),i);
}
kernel void bare(texture2d<float> a[[texture(0)]],texture2d<float,access::write> o[[texture(1)]],uint2 i[[thread_position_in_grid]]){
    constexpr sampler s(filter::linear);const float2 v=middle(i,float2(o.get_width(),o.get_height()));o.write(all(v>=0&&v<=1)?a.sample(s,v):float4(0),i);
}
// 剧情：底下的画按屏幕取景（screen.inc 算好取哪一块），字和对话那张纸摆在正中原位；纸外头接着它边上的颜色，整屏压黑、上下黑边才连得过去
struct Laid{float4 uv[3],ink[3];float2 wide;int n,cuts;float4 cut[4];};
kernel void laid(array<texture2d<float>,3> pic[[texture(0)]],texture2d<float> over[[texture(3)]],texture2d<float,access::write> o[[texture(4)]],constant Laid& f[[buffer(0)]],uint2 i[[thread_position_in_grid]]){
    constexpr sampler s(filter::linear,address::clamp_to_edge);const float2 u=(float2(i)+.5)/float2(o.get_width(),o.get_height());float3 c=0;
    for(int k=0;k<f.n;k++)c=mix(c,pic[k].sample(s,f.uv[k].xy+u*f.uv[k].zw).rgb*f.ink[k].rgb,f.ink[k].a);
    const float2 at=((u-.5)*f.wide+.5)*float2(1920,1080);for(int k=0;k<f.cuts;k++)c*=1-saturate(dot(at,f.cut[k].xy)-f.cut[k].z+.5);      // 斜着切黑的
    const float4 t=over.sample(s,(u-.5)*f.wide+.5);o.write(float4(t.rgb+c*(1-t.a),1),i);
}
// 整页盖上去。a 是底下的画面，和成品一样大；p 是这一页，q 是上一页
kernel void lb(texture2d<float> a[[texture(0)]],texture2d<float> p[[texture(1)]],texture2d<float> q[[texture(2)]],texture2d<float,access::write> o[[texture(3)]],constant float* c[[buffer(0)]],uint2 i[[thread_position_in_grid]]){
    constexpr sampler s(filter::linear,address::clamp_to_edge);const float2 z(o.get_width(),o.get_height()),z0(p.get_width(),p.get_height());const float2 u=((float2(i)+.5)/z-.5)*float2(c[7],c[8])+.5;const float open=c[0],turn=c[1];float4 n;   // c[7]、c[8] 平时是 1；页和屏幕比例不一样时把页按比例摆正
    if(c[2]==1){const float2 v=(u-.5)*(1+(1-open)*.018)+.5;n=mix(q.sample(s,v),p.sample(s,v),turn);}
    else{                                                  // 两页各自缩放，落点重合
        const float2 A(c[3],c[4]),B(c[5],c[6]),x=u*z0;const float t=turn,e=t*t*t*(t*(6*t-15)+10),S=pow(c[2],e);const float2 C=mix(A,B,e),v=(A+(x-C)/S)/z0,w=(B+(x-C)*c[2]/S)/z0;
        float m=smoothstep(.12,.8,t);
        if(c[2]>1){const float2 b=smoothstep(0.,.05,min(w,1-w));m=mix(m*b.x*b.y,1.,smoothstep(.8,1.,t));}
        else{const float2 b=smoothstep(0.,.0001+.05*min(1.,t*5),min(v,1-v));m=max(m,1-b.x*b.y);}
        n=mix(q.sample(s,v),p.sample(s,w),m);
    }
    if(any(u<0||u>1))n=float4(0,0,0,1);
    const float4 b=a.read(i);o.write(float4(b.rgb*(1-n.a*open)+n.rgb*open,b.a*(1-n.a*open)+n.a*open),i);
}
kernel void k(texture2d<float> a[[texture(0)]],texture2d<float,access::write> o[[texture(1)]],uint2 i[[thread_position_in_grid]]){float4 c=a.read(i);o.write(float4(min(c.rgb,c.a),c.a),i);}

// ---------- 剧情和影片换画面 ----------
// 原程序九种花样（3ff30）一格一格挪像素块，每秒 30 格。这里旧画、新画各一张，按同样的花样和方向化开：先算每一点什么时候轮到（0～1），再让一道湿边扫过去。
// 湿边里两张画互相渗一点，不加白、不加光。四周延展出去的部分一起变，任何屏幕都不露边。
struct Turn{float t;int kind,dir;float pad;};
static float turnHash(float2 p){p=fract(p*float2(.1031,.1030));p+=dot(p,p.yx+33.33);return fract((p.x+p.y)*p.x);}
static float turnMist(float2 p){float s=0,k=.5;for(int i=0;i<4;i++){float2 a=floor(p),f=fract(p);f=f*f*(3-2*f);s+=k*mix(mix(turnHash(a),turnHash(a+float2(1,0)),f.x),mix(turnHash(a+float2(0,1)),turnHash(a+1),f.x),f.y);p=p*2.03+17.7;k*=.5;}return s/.9375;}
static float2 turnCell(float2 p){                         // 不规则的格子：离这一格中心多远，这一格的随机数
    const float2 b=floor(p);float2 r=float2(9,0);for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){const float2 c=b+float2(x,y),o=c+.5+.7*(float2(turnHash(c+1.7),turnHash(c+9.2))-.5);const float d=distance(p,o);if(d<r.x)r=float2(d,turnHash(c+4.4));}return r;
}
kernel void turn(texture2d<float> was[[texture(0)]],texture2d<float> now[[texture(1)]],texture2d<float,access::write> to[[texture(2)]],constant Turn& f[[buffer(0)]],uint2 g[[thread_position_in_grid]]){
    constexpr sampler s(coord::normalized,filter::linear,address::clamp_to_edge);
    const float2 size=float2(to.get_width(),to.get_height()),u=(float2(g)+.5)/size;float2 q=(u-.5)*float2(size.x/size.y,1);
    const float ease=f.t*f.t*(3-2*f.t);
    if(f.kind==1){                                         // 推移：新画从一边推进来，旧画从对面推出去
        const float2 way=f.dir==0?float2(0,1):f.dir==1?float2(0,-1):f.dir==2?float2(1,0):float2(-1,0);const float2 a=u-way*ease,b=a+way;
        to.write(all(b>=0)&&all(b<=1)&&!(all(a>=0)&&all(a<=1))?now.sample(s,b):was.sample(s,a),g);return;
    }
    if(f.kind==2){to.write(mix(was.sample(s,u),now.sample(s,u),ease),g);return;}
    const float far=length(float2(size.x/size.y,1)*.5),r=length(q)/far;float a=u.y,wide=.18,rough=.16;float2 oldAt=u,newAt=u;
    switch(f.kind){
    case 3:{const float across=f.dir==1?u.y:u.x*size.x/size.y,along=f.dir==1?u.x:u.y,b=across*6+.5*(turnMist(q*3+5)-.5),n=floor(b),e=abs(fract(b)-.5)*2;a=.62*along+.30*turnHash(float2(n,3.1))+.08*e*e*e;wide=.14;rough=.2;break;}   // 百叶窗：六道宽笔，先后不一地刷过去
    case 4:a=(u.x+u.y)*.5;break;                                                                              // 斜着扫过去
    case 5:a=smoothstep(.22,.78,turnMist(q*4.2+40+1.1*float2(turnMist(q*6+9),turnMist(q*6+70))));if(f.dir==0)a=1-a;wide=.34;rough=.16;break;              // 方格：颜料东一片西一片地洇开
    case 6:{const float2 c=turnCell(q*5+.35*(turnMist(q*9)-.5));a=.6*c.y+.4*(f.dir==1?r:1-r);wide=.12;rough=.16;const float e=f.dir==1?ease:1-ease,z=1+e*(.05+.16*c.y);if(f.dir==1)oldAt=.5+(u-.5)/z;else newAt=.5+(u-.5)/z;break;}      // 碎块：漆皮一片片剥落，或者一片片贴上
    case 7:a=f.dir==0?u.y:f.dir==1?1-u.y:f.dir==2?u.x:1-u.x;break;                                             // 扫过去
    case 8:{const float n=2.4,x=r*n-atan2(q.y,q.x)/6.2831853+.5;a=(floor(x)+smoothstep(.45,1.,fract(x))+atan2(q.y,q.x)/6.2831853+.5)/(n+1.6);if(f.dir==0)a=1-a;wide=.2;rough=.12;break;}      // 螺旋
    case 9:a=f.dir==1?r:1-r;break;                                                                            // 圆
    }
    const float mist=turnMist(q*7+3),fine=turnMist(q*31+9);a=saturate(a)+rough*(.72*mist+.28*fine-.5);
    const float k=mix(f.t,ease,.5),m=smoothstep(0.,1.,(k*(1+wide+rough)-rough*.5-a)/wide),wet=4*m*(1-m);
    const float2 run=wet*.010*float2(mist-.5,fine-.5);
    float4 c=mix(was.sample(s,oldAt+run),now.sample(s,newAt-run),m);
    c.rgb*=1-.10*wet*smoothstep(.42,.7,fine);                // 颜料在湿边上积得深一点
    to.write(c,g);
}
// 片尾名单的暗影（roll.inc）：量画布眼下最浓多少；比留着的浓就换一张干净的字；字的轮廓缩到四分之一抹开；垫回字底下，字和影一起淡
kernel void rollFar(texture2d<float> t [[texture(0)]],device atomic_uint *far [[buffer(0)]],uint2 p [[thread_position_in_grid]]){
    float a=0;for(uint y=0;y<4;y++)for(uint x=0;x<4;x++)a=max(a,t.read(p*4+uint2(x,y)).a);if(a>0)atomic_fetch_max_explicit(far,uint(round(a*255)),memory_order_relaxed);
}
kernel void rollKeep(texture2d<float> t [[texture(0)]],texture2d<float,access::write> o [[texture(1)]],constant uint *far [[buffer(0)]],uint2 p [[thread_position_in_grid]]){
    if(!far[2]&&far[0]>far[1]&&far[0]<=far[1]+far[3])o.write(saturate(t.read(p)*255/far[0]),p);
}
kernel void rollSoft(texture2d<float> t [[texture(0)]],texture2d<float,access::write> o [[texture(1)]],uint2 p [[thread_position_in_grid]]){
    constexpr sampler s(filter::linear,address::clamp_to_edge);const float2 c=(float2(p)+.5)/float2(480,270);float a=0;for(int y=-3;y<=3;y++)for(int x=-3;x<=3;x++)a+=t.sample(s,c+float2(x,y)*2/float2(1920,1080)).a*exp(-float(x*x+y*y)/7);o.write(saturate(a/16),p);
}
kernel void rollDusk(texture2d<float> t [[texture(0)]],texture2d<float> q [[texture(1)]],texture2d<float,access::write> o [[texture(2)]],constant uint *far [[buffer(0)]],uint2 p [[thread_position_in_grid]]){
    constexpr sampler s(filter::linear,address::clamp_to_edge);const float4 c=t.read(p);const float2 u=(float2(p)+.5)/float2(1920,1080);float a=0,w=0;for(int y=-4;y<=4;y++)for(int x=-4;x<=4;x++){const float g=exp(-float(x*x+y*y)/9);a+=q.sample(s,u+float2(x,y)*1.5/float2(480,270)).r*g;w+=g;}
    const float h=.80*(1-exp(-3.6*a/w)),all=1-(1-c.a)*(1-h);o.write(float4((c.rgb*c.a+float3(.055,.035,.02)*h*(1-c.a))/max(all,.002),far[2]||far[0]>far[1]+far[3]?0:all*far[0]/255),p);
}
