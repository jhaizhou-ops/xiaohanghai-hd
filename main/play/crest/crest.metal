// 画布页的画面。逐句照 交接/试玩/纹章/cloth.js 的着色器；颜色都是照 sRGB 的数预乘，和网页的画布一样混
#include <metal_stdlib>
using namespace metal;
struct Cam{float4 cam,to,eye;};                             // cam：看着哪一点、放大几倍；to：那一点落在画面哪里、画面多大；eye：眼睛在哪、多远
struct Mat{float4 a[8];};
struct Vert{packed_float3 p,n;packed_float2 t;};
struct Out{float4 at [[position]];float3 n;float2 uv;};
vertex Out clothV(uint i [[vertex_id]],const device Vert* V [[buffer(0)]],constant Cam& C [[buffer(1)]]){
    Out o;float3 p=V[i].p;o.n=V[i].n;o.uv=V[i].t;p.xy+=(p.xy-C.eye.xy)*p.z/C.eye.z;const float2 q=(p.xy-C.cam.xy)*C.cam.z*float2(1+C.cam.w,1)+C.to.xy;o.at=float4(q/C.to.zw*float2(2,-2)+float2(-1,1),0,1);return o;
}
constexpr sampler flat_(filter::linear,address::clamp_to_edge),fine(filter::linear,mip_filter::linear,address::clamp_to_edge,max_anisotropy(4)),tile(filter::linear,mip_filter::linear,address::repeat);
static float3 lin(float3 c){return pow(max(c,0.),2.2);}
static float3 srgb(float3 c){c=c/(1+max(c-.72,0.)*.55);return pow(max(c,0.),1/2.2);}
static float band(float d,float a,float b,float w){return smoothstep(a-w,a+w,d)*(1-smoothstep(b-w,b+w,d));}
static float h21(float2 p){p=fract(p*float2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
// 颜料落在布上：布纹高的地方先沾，干了就只剩高处；边上积一点
static float4 lay(float4 c,float4 w,thread float& cov){const float a=c.a;cov=smoothstep(w.r*.62-.10,w.r*.62+.20,a)*smoothstep(0.,.10,a);return float4(c.rgb/max(a,.003),cov);}
// ---- 贴片：a0 整体浓淡；a1 哪一种、时间、染色区离这件多远；a2 染什么颜色 ----
fragment float4 spriteF(Out i [[stage_in]],constant Mat& M [[buffer(0)]],texture2d<float> tex [[texture(0)]]){
    float2 t=i.uv;const int mode=int(M.a[1].x);const float T=M.a[1].y;float s=0;
    if(mode==1){s=smoothstep(.575,.60,t.y)*(1-smoothstep(.685,.698,t.y));t.x+=s*smoothstep(.014,.03,abs(t.x-.7285))*sin(t.y*640+T*1.7+sin(t.x*36+T*.5)*2)*.0011;}
    float4 c=tex.sample(flat_,t);
    if(mode==1){s=smoothstep(.585,.61,t.y)*(1-smoothstep(.685,.698,t.y));c.rgb+=s*pow(max(0.,sin(t.x*210+T*.8+sin(t.y*300)*3)*sin(t.y*520-T*1.3+t.x*60)),14.)*.10*step(.02,abs(t.x-.7285));}
    else if(mode==2){const float2 q=t*1024;const float in_=step(104.,q.x)*step(q.x,919.)*step(107.,q.y)*step(q.y,911.),mx=max3(c.r,c.g,c.b),mn=min3(c.r,c.g,c.b);c.rgb=mix(c.rgb,c.rgb*M.a[2].rgb,in_*smoothstep(.56,.70,mx)*(1-smoothstep(.38,.50,(mx-mn)/max(mx,.001))));}
    else if(mode==3)c.rgb*=mix(float3(1),M.a[2].rgb,M.a[1].z==0?1:tex.sample(flat_,t+M.a[1].zw).a);
    else if(mode==4)c=float4(M.a[2].rgb,1)*c.a;             // 只要它的影子
    else if(mode==5)c*=smoothstep(M.a[2].x,M.a[2].y,i.at.x);   // 只要右边这一截
    else if(mode==6)c.rgb*=M.a[2].rgb;                       // 整张染一点
    return c*M.a[0].a;
}
// 一团软影子或一圈亮：a0 颜色浓淡，a1.x 从半径几成起开始淡
fragment float4 blobF(Out i [[stage_in]],constant Mat& M [[buffer(0)]]){const float d=length(i.uv*2-1),a=M.a[0].a*saturate(1-(d-M.a[1].x)/(1-M.a[1].x));return float4(M.a[0].rgb*a,a);}
// 有粗细的线和色块：a1.x 边上软几成；a1.y 圆点时按半径算
fragment float4 lineF(Out i [[stage_in]],constant Mat& M [[buffer(0)]]){const float x=M.a[1].y>0?length(i.uv*2-1):abs(i.uv.x*2-1),e=max(M.a[1].x,fwidth(x)),a=M.a[0].a*(1-smoothstep(1-e,1.,x));return float4(M.a[0].rgb*a,a);}
fragment float4 shadeF(Out i [[stage_in]],constant Mat& M [[buffer(0)]]){return float4(M.a[0].rgb,1)*M.a[0].a;}   // 一整片暗
fragment float4 shadowF(Out i [[stage_in]],constant Mat& M [[buffer(0)]]){const float2 d=smoothstep(0.,.22,i.uv)*smoothstep(0.,.22,1-i.uv);return float4(0,0,0,M.a[0].a*d.x*d.y);}
// ---- 正按着的那张花样：颜料还没落定，跟着手走，显卡现画。b0 中心、1/大小、翻面；b1 转角余弦正弦、扑到几成、有没有；b2 颜料色 ----
struct Live{float4 b0,b1,b2;};
static float4 fresh(float2 q,constant Live& L,texture2d<float> plate,texture2d<float> dab){
    if(L.b1.w<.5)return 0;const float2 d=q*1024-L.b0.xy;float2 p=float2(d.x*L.b1.x+d.y*L.b1.y,-d.x*L.b1.y+d.y*L.b1.x)*L.b0.z;if(L.b0.w>.5)p.x=-p.x;
    // 先取再裁：在边界上半路返回，旁边那一点的级数会算错
    const float2 u=p/1024+.5;const float4 m=plate.sample(fine,u)*all(abs(u-.5)<.499);float a=m.a*dab.sample(flat_,q).a;
    if(L.b1.z<1){const float R=760/L.b0.z*L.b1.z*1.25+1;a*=1-saturate((length(d)/R-.72)/.28);}
    return float4(L.b2.rgb*mix(1.,.62,.3*m.r/max(m.a,.003)),1)*a;
}
// ---- 画架上的布：画了什么原样在这里。从旧画过到新画，哪里先变由 mask 定 ----
// a0 过到几成、有没有在过、挪多少；a1 压上来的那片影子；a2 掀起的半边
struct Laid{                                                // 这一点上有多少颜料
    constant Mat& M;constant Live& L;texture2d<float> paint,prev,mask,plate,dab;
    float4 at(float2 q)const{
        const float2 shift=M.a[0].zw;const float4 H=M.a[2];float4 a=paint.sample(fine,q-shift);if(any(abs(q-shift-.5)>.5))a=0;if(M.a[0].y>.5)a=mix(prev.sample(fine,q),a,saturate(max(mask.sample(flat_,q).r,M.a[0].x)));
        const float4 l=fresh(q,L,plate,dab);a=l+a*(1-l.a);if(H.x>.5&&((H.z<.5?q.x:q.y)-.5)*H.y>0)a*=1-H.w;return a;
    }
};
fragment float4 frameF(Out i [[stage_in]],constant Mat& M [[buffer(0)]],constant Live& L [[buffer(1)]],texture2d<float> paint [[texture(0)]],texture2d<float> prev [[texture(1)]],texture2d<float> wetT [[texture(2)]],texture2d<float> mask [[texture(3)]],texture2d<float> weave [[texture(4)]],texture2d<float> plate [[texture(5)]],texture2d<float> dab [[texture(6)]]){
    const float2 uv=i.uv;const float4 S=M.a[1],H=M.a[2];const Laid top{M,L,paint,prev,mask,plate,dab};
    float4 w=weave.sample(tile,uv*9);w.r=saturate(w.r*.8+weave.sample(tile,uv*2.3+.37).g*.28);float cov;const float4 c=lay(top.at(uv),w,cov);const float e=1.5/1024,hx=top.at(uv+float2(e,0)).a-top.at(uv-float2(e,0)).a,hy=top.at(uv+float2(0,e)).a-top.at(uv-float2(0,e)).a;
    const float wet=saturate(wetT.sample(flat_,uv).r*1.15-.13)*cov;const float3 n=normalize(float3(-hx*.85*(.4+wet)-(w.b-.5)*.34*(1-wet*.6),-hy*.85*(.4+wet)-(w.a-.5)*.34*(1-wet*.6),1)),l=normalize(float3(-.55,-.62,.62));
    float3 p=lin(c.rgb)*mix(1.,.70,wet)*mix(1.,.90+.20*w.r,1-wet*.5)*clamp(dot(n,l)/l.z,.35,1.5);const float s=pow(max(dot(n,normalize(l+float3(0,0,1))),0.),70.)*wet*.42,k=H.z<.5?uv.x:uv.y;
    const float sh=S.x>0?S.x*smoothstep(S.y-S.w,S.y+S.w*.2,k)*(1-smoothstep(S.z-S.w*.2,S.z+S.w,k)):0,al=cov*.965;return float4(srgb(p+s*float3(1,.97,.9))*al*(1-sh),al+sh*(1-al));
}
// 颜料和布太近时镶的细边：这一点离那种颜料不到 15（画布 1024）就镶。k 是哪几种，最高一字节 1 镶米白、2 镶深褐、0 没有。船上那张贴图里的由 paint.m 的 crest_rim 印
static float rimmed(float2 q,float4 k,constant Live& L,texture2d<float> paint,texture2d<float> plate,texture2d<float> dab,float2 gx,float2 gy,thread float3& ink){
    const uint4 d=as_type<uint4>(k);float rim=0;ink=d.x>>24==2u&&!d.y?float3(.361,.251,.169):float3(.929,.878,.761);
    for(int i=0;i<24;i++){const float an=(i<16?i:i*2+.5)*.3927;const float2 z=q+float2(cos(an),sin(an))*(i<16?.0146:.0075);float4 c=paint.sample(fine,z,gradient2d(gx,gy));const float4 v=fresh(z,L,plate,dab);c=v+c*(1-v.a);
        const float3 u=c.rgb/max(c.a,.01);bool hit=false,dark=false;for(int j=0;j<4&&d[j];j++){const float3 e=u-unpack_unorm4x8_to_float(d[j]).rgb;if(dot(e,e)<.0178)hit=true,dark=d[j]>>24==2u;}
        if(hit){const float a=smoothstep(.25,.75,c.a);if(a>rim){rim=a;ink=dark?float3(.361,.251,.169):float3(.929,.878,.761);}}}
    return rim;
}
// ---- 帆和旗 ----
// a0 布色、宽高比；a1 边色、几道边；a2 摆法、是不是旗、时间、松多少；a3 离得多近、有没有缝线、在不在过画；a4 针在布底下顶起的一道；a5 哪几种颜料要镶细边
static float2 cell(float2 uv,float asp,bool flag,float lay_,thread float& in_){
    in_=1;if(flag)return float2((uv.x-.5)*asp,uv.y-.5)/.86+.5;if(lay_<.5)return float2((uv.x-.5)*asp,uv.y-.49)/min(.80,asp*.8)+.5;
    const float rows=3,cols=max(2.,floor(asp*rows*.92+.5));const float2 m(.075/asp,.075),g=(uv-m)/(1-2*m);const float r=floor(g.y*rows),odd=fmod(r,2.),x=g.x*cols-odd*.5;in_=step(0.,g.y)*step(g.y,1.)*step(0.,x)*step(x,cols-odd)*step(0.,g.x)*step(g.x,1.);
    const float w=asp*(1-2*m.x)/cols,h=(1-2*m.y)/rows;return(float2(fract(x),fract(g.y*rows))-.5)*float2(w,h)/(min(w,h)*.86)+.5;
}
fragment float4 sailF(Out i [[stage_in]],constant Mat& M [[buffer(0)]],constant Live& L [[buffer(1)]],texture2d<float> paint [[texture(0)]],texture2d<float> prev [[texture(1)]],texture2d<float> stitch [[texture(2)]],texture2d<float> weave [[texture(4)]],texture2d<float> plate [[texture(5)]],texture2d<float> dab [[texture(6)]]){
    const float2 uv=i.uv;const float asp=M.a[0].w,hems=M.a[1].w,kind=M.a[2].x,T=M.a[2].z,slack=M.a[2].w,near_=M.a[3].x;const bool flag=M.a[2].y>.5;const float3 edge=M.a[1].rgb;
    const float2 st=uv*float2(asp,1);float in_;const float2 q=cell(uv,asp,flag,kind,in_),qq=flag?st/.86:kind<.5?st/min(.80,asp*.8):st/.27,gx=dfdx(qq),gy=dfdy(qq);const float ok=in_*step(0.,q.x)*step(q.x,1.)*step(0.,q.y)*step(q.y,1.);
    float4 raw=M.a[3].z>.5?prev.sample(fine,q,gradient2d(gx,gy)):paint.sample(fine,q,gradient2d(gx,gy));const float4 lv=fresh(q,L,plate,dab);raw=(lv+raw*(1-lv.a))*ok;
    const float4 w=weave.sample(tile,st*(flag?4:7)),big=weave.sample(tile,st*1.1+.31);const float px=length(fwidth(st));float cov;const float4 c=lay(raw,mix(float4(.45,.5,.5,.5),w,smoothstep(.012,.002,px)),cov);
    const float e=min(min(uv.x,1-uv.x)*asp,min(uv.y,1-uv.y)),aa=max(px*.7,.0006);float3 cloth=lin(M.a[0].rgb)*(.90+.16*big.g+.10*(w.r-.5));
    // 一幅幅布拼起来的缝，两道针脚
    const float seams=flag?0:7,sx=uv.x*seams+.012*sin(uv.y*7),sd=abs(fract(sx+.5)-.5)/max(seams,1.)*asp;float seam=flag?0:1-smoothstep(.002,.0055+aa,abs(sd-.004));const float sty=abs(fract(uv.y*118+step(.5,fract(sx+.5))*.5)-.5),stt=(1-smoothstep(.00035,.0008+aa,length(float2(sd-.0078,max(sty-.20,0.)/118))))*(flag?0:1)*smoothstep(.0016,.0006,px);
    seam*=mix(1.,.62,near_);cloth*=1+(flag?0:h21(float2(floor(sx),3))-.5)*.075;const float hem=1-smoothstep(.012,.016+aa,e);
    float dye=0;if(hems>.5)dye=band(e,flag?.055:.032,flag?.135:.076,aa);if(hems>1.5)dye=max(dye,band(e,flag?.165:.094,flag?.20:.112,aa));cloth=mix(cloth,lin(edge)*(.90+.2*w.r),dye*.95);
    if(as_type<uint>(M.a[5].x)){float3 ink;const float r=M.a[3].z>.5?rimmed(q,M.a[5],L,prev,plate,dab,gx,gy,ink):rimmed(q,M.a[5],L,paint,plate,dab,gx,gy,ink);cloth=mix(cloth,lin(ink)*(.88+.22*w.r),r*ok*.95*(1-smoothstep(.85,1.,cov)));}
    const float3 al=mix(cloth,lin(c.rgb)*(.88+.22*w.r),cov*.95);
    // 折痕：帆桁下面被系绳勒出的竖褶，两只帆角往外拉的放射褶
    float3 n=normalize(i.n);float2 f=0;
    if(!flag){const float g=exp(-uv.y*6.5);f.x+=cos(uv.x*50.27+sin(uv.y*9+uv.x*4)*1.2)*g*.30*(.6+.7*slack);const float2 a=float2(uv.x,1-uv.y)*float2(asp,1),b=float2(1-uv.x,1-uv.y)*float2(asp,1);const float ra=length(a),rb=length(b),ta=atan2(a.y,a.x),tb=atan2(b.y,b.x);
        f+=float2(-sin(ta),cos(ta))*sin(ta*21+ra*3)*exp(-ra*3.4)*smoothstep(0.,.05,ra)*.34+float2(sin(tb),cos(tb))*sin(tb*21+rb*3+1)*exp(-rb*3.4)*smoothstep(0.,.05,rb)*.34;f.x+=.10*sin(uv.x*17+sin(uv.y*5)*1.6)*exp(-abs(uv.y-.35)*3);}
    f+=(w.ba-.5)*mix(.16,1.,near_);f.x+=seam*.35*sign(fract(sx+.5)-.5);
    float ridge=0;const float4 N=M.a[4];if(N.x>0||N.w>0){const float2 ab=N.zw-N.xy,dq=q-N.xy-ab*saturate(dot(q-N.xy,ab)/max(dot(ab,ab),1e-6));ridge=exp(-dot(dq,dq)/.00006);f-=dq*ridge*60;}
    n=normalize(n+float3(f,0));if(n.z<0)n=-n;const float3 l=normalize(float3(-.60,-.52,.52));const float fr=max(dot(n,l),0.),up=.5-.5*n.y;const float3 sun(1.02,.91,.72),sky(.24,.30,.38),sea(.13,.14,.13),lit=sun*pow(fr,1.4)*1.10+mix(sea,sky,up)*.95;
    // 透光：背后天光穿过布，厚的地方（边、缝、颜料）透得少
    const float thin=(1-.62*hem)*(1-.45*seam)*(1-.72*cov)*(1-.35*dye)*(.86+.28*w.g);float3 col=al*lit+cloth*float3(.86,.72,.48)*thin*(.06+.24*max(n.x*.75+n.z*.12,0.))*(1-cov);
    col*=1-.50*(flag?0:exp(-uv.y*17));col*=1-.22*hem*smoothstep(.012,.002,e);
    if(!flag){                                             // 缩帆绳：一排垂着的小绳头，和它们的影子
        const float rv=uv.y-.175,cx=uv.x*22,id=floor(cx),lx=(fract(cx)-.5)/22*asp-.004*sin(id*7+T*1.7)*rv*20,len=.045+.012*h21(float2(id,1)),on=step(0.,rv)*step(rv,len),sh=(1-smoothstep(.001,.004+aa,abs(lx-.004)))*on*step(rv-.004,len),ro=(1-smoothstep(.0014,.0022+aa,abs(lx)))*on;
        col*=1-.34*sh;col=mix(col,lin(float3(.74,.62,.44))*(lit*.8+.1),ro*.9*smoothstep(.012,.003,px));col*=1-.20*(1-smoothstep(.0006,.0022+aa,abs(rv)));}
    col=mix(col,lin(float3(.86,.78,.60))*(lit*.75+.05),stt*.85);
    if(M.a[3].y>.5&&!flag){                                // 缝线：蜡过的麻线，凸起来有自己的影子
        const float4 sw=stitch.sample(fine,q,gradient2d(gx,gy))*ok,s2=stitch.sample(fine,q-float2(.0022,.0030),gradient2d(gx,gy))*ok;col*=1-.50*s2.a*(1-sw.a);col=mix(col,lin(sw.rgb/max(sw.a,.01))*(lit*.82+.10),sw.a);}
    col*=1-M.a[3].w;col+=ridge*.05*sun;const float alpha=smoothstep(0.,aa*1.3,e);return float4(srgb(col)*alpha,alpha);
}
fragment float4 ropeF(Out i [[stage_in]],constant Mat& M [[buffer(0)]]){
    const float x=i.uv.x*2-1,a=sqrt(max(0.,1-x*x)),g=.52+.48*sin(fract(i.uv.y*.42+x*.45)*6.283),e=1-smoothstep(.82,1.,abs(x));return float4(srgb(lin(M.a[0].rgb)*(.35+.65*a)*(.62+.5*g)*(1.05-.35*x))*e,e);
}
// ---- 拿来印的那块布、揭起的漏版：正反两面。a0 浓淡、哪一种；a1 这一片是画布的哪一块；a2 帆布染的颜色 ----
fragment float4 sheetF(Out i [[stage_in]],constant Mat& M [[buffer(0)]],texture2d<float> paint [[texture(0)]],texture2d<float> face [[texture(1)]],texture2d<float> weave [[texture(4)]]){
    const float2 uv=i.uv;float3 n=normalize(i.n);const bool back=n.z<0;if(back)n=-n;const float4 w=weave.sample(tile,uv*float2(5,9));const float3 l=normalize(float3(-.5,-.55,.67));const float d=max(dot(normalize(n+float3((w.ba-.5)*.3,0)),l),0.),A=M.a[0].a;
    if(M.a[0].x<.5){
        float2 q=M.a[1].xy+uv*M.a[1].zw;const float2 r=back?q:1-q;const float3 al=lin(face.sample(flat_,(128+r*768)/1024).rgb*M.a[2].rgb);float4 wf=weave.sample(tile,q*9);wf.r=saturate(wf.r*.8+weave.sample(tile,q*2.3+.37).g*.28);float cov;const float4 c=lay(paint.sample(fine,q),wf,cov);
        const float3 p=back?mix(al,lin(c.rgb)*(.90+.20*wf.r),cov*.965):al*(1-.10*c.a);return float4(srgb(p*mix(.42,1.,clamp(d/.67,0.,1.35))*mix(float3(.86,.93,1.05),float3(1),saturate(d/.67))),1)*A;}
    const float4 f=face.sample(fine,uv);return float4(srgb(lin(f.rgb/max(f.a,.01))*(d*1.25+.30))*f.a,f.a)*A;
}
// ---------- 升帆出海：自己的船在真的海上 ----------
// 和船台那台镜头是同一台：眼睛离水 eye、离船 62 个船身单位，船身正中落在画面 at 处。单位都是船身单位，y 向上，z 往里
struct Sea{float4 lens;float4 at;float4 way;float4 hull;float4 pic;float4 size;};   // lens 焦距、眼高、离船多远、时间；at 船身正中水线在画上哪里、视平线、整层浓淡；way 船头朝向（余弦正弦）、水流过去多少；hull 船尾、船头、半宽、浪多大；pic 船那张画：正中水线在画上哪里、放大几倍；末一个是船走了多远；size 画面多大、天有多高多宽（正切）
constexpr sampler wide(filter::linear,address::mirrored_repeat);
static float vnoise(float2 p){const float2 i=floor(p),f=fract(p),u=f*f*(3-2*f);return mix(mix(h21(i),h21(i+float2(1,0)),u.x),mix(h21(i+float2(0,1)),h21(i+1),u.x),u.y);}
static float froth(float2 p){return vnoise(p)*.5+vnoise(p*2.07+7.3)*.28+vnoise(p*4.3+19.1)*.22;}
static float2 skyUV(float3 d,constant Sea& S){const float2 t=d.xy/max(d.z,.05);return float2(.5+t.x/S.size.w,1-t.y/S.size.z);}
// 船身坐标里的一点：沿船身、横着
static float2 aboard(float2 q,constant Sea& S){return float2(dot(q,S.way.xy),dot(q,float2(-S.way.y,S.way.x)));}
static float beam(float a,constant Sea& S){const float m=(S.hull.x+S.hull.y)*.5,h=(S.hull.y-S.hull.x)*.5,k=(a-m)/h;return S.hull.z*sqrt(max(0.,1-k*k));}
// 船头推开的浪：高低和白沫
static float2 shove(float2 q,constant Sea& S){
    const float2 b=aboard(q,S);const float back=S.hull.y-b.x,side=abs(b.y),w=S.hull.z;if(back<-3)return 0;const float s=max(back,0.),arm=.12*w+.36*s,thin=.55+.045*s,ridge=exp(-pow((side-arm)/thin,2.))*exp(-s/30)*smoothstep(-3.,2.5,back);
    const float rub=side-beam(b.x,S),along=smoothstep(S.hull.x-1,S.hull.x+3,b.x)*step(b.x,S.hull.y),skin=exp(-max(rub,0.)/(.55+.012*s))*along;
    const float off=S.hull.x-b.x,trail=smoothstep(-2.,2.,off)*exp(-max(off,0.)/70)*(1-smoothstep(w*.55+.05*max(off,0.),w*.95+.09*max(off,0.),side));return float2(ridge*1.25+trail*.12+skin*.25,ridge*1.35+skin*1.15*(.45+.55*exp(-s/9))+trail*.80);
}
// 起伏：几列不同方向的浪叠起来，浪尖收窄。都迎着船头来（船头大约朝 3.9 弧度），从船上看水只往船尾退；有一列跟着船跑，看着就像倒流。foot 是一个像素盖住多大一块水，盖不住的细浪不算，远处才不闪
static float swell(float2 p,float t,float foot,float big,thread float2& slope){
    float h=0;slope=0;float k=.070,a=1.35*big;const float off[9]={.50,-.85,.20,1.10,-.40,.75,-1.15,.05,-.65};
    for(int i=0;i<9;i++){const float2 d=float2(cos(3.9+off[i]),sin(3.9+off[i]));const float w=sqrt(9.8*k*.25),q=dot(p,d)*k+t*w+i*1.7,s=sin(q),c=cos(q),e=exp(s-1),f=a/(1+pow(k*foot*1.1,2.));h+=f*(e-.45);slope+=f*e*c*k*d;p+=d*e*c*a*.35;k*=1.58;a*=.60;}
    return h;
}
// 正化进来的时候，船盖住的地方不画海，不然天的蓝会从半透明的帆里透出来
fragment float4 seaF(Out i [[stage_in]],constant Sea& S [[buffer(0)]],texture2d<float> sky [[texture(0)]],texture2d<float> soft [[texture(1)]],texture2d<float> ship [[texture(2)]]){
    const float F=S.lens.x,eye=S.lens.y,sailed=S.at.w<1?ship.sample(flat_,i.uv,level(0)).a:0,mist=S.at.w*(1-sailed)/max(1-S.at.w*sailed,1e-4),D=S.lens.z,T=S.lens.w;const float2 px=i.uv*S.size.xy;const float3 d=float3((px.x-S.at.x)/F,(S.at.z-px.y)/F,1);
    if(d.y>-.0004){const float3 c=lin(sky.sample(wide,skyUV(float3((px.x-S.size.x*.5)/F,d.y,1),S)).rgb);return float4(pow(c,1/2.2),1)*mist;}
    // 落到水面上哪里：先当水是平的，再照浪高挪几步
    float t=eye/-d.y;const float foot=t/F*max(1.,t/eye*.35);float2 q,g;float h=0;for(int k=0;k<4;k++){q=float2(d.x,d.z)*t-float2(0,D);const float near=1-smoothstep(260.,700.,t);h=(swell(q+S.way.zw,T,foot,S.hull.w,g)+shove(q,S).x)*near;t=mix(t,(eye-h)/-d.y,.8);}
    const float e=.12+foot*.5;const float2 sh=shove(q,S),gx=float2(shove(q+float2(e,0),S).x-sh.x,shove(q+float2(0,e),S).x-sh.x)/e;g+=gx*.8;const float2 p=q+S.way.zw;
    const float rip=1/(1+foot*foot*40);g+=(float2(vnoise(p*3.1+T*.9),vnoise(p.yx*3.3-T*.8+31))-.5)*.20*rip+(float2(vnoise(p*7.7-T*1.7),vnoise(p.yx*8.1+T*1.5+11))-.5)*.12*rip*rip;
    const float3 v=normalize(d);float3 n=normalize(float3(-g.x,1,-g.y));const float vis=max(dot(-v,n),.02);if(dot(v,n)>0)n=normalize(n-v*dot(v,n)*1.05);
    float3 r=reflect(v,n);r.y=.5*(r.y+sqrt(r.y*r.y+.022))+.03;const float fres=.02+.98*pow(1-vis,5.)*(1-.35*smoothstep(80.,500.,t));
    float3 up=lin(soft.sample(wide,skyUV(float3(r.x*.55,r.y*.9,max(r.z,.25)),S)).rgb);
    // 船照在水里：反射的那道光碰到船身中间那片竖面，取船那张画上的点
    const float2 b=aboard(q,S);{const float2 pr=float2(-S.way.y,S.way.x);const float along=dot(r.xz,pr),k=abs(along)>1e-3?-b.y/along:-1;if(k>0&&k<60){const float3 w=float3(q.x,h,q.y)+r*k;const float far=w.z+D;const float2 o=float2(F*w.x/far,F*(eye-w.y)/far-F*eye/D);const float2 u=(S.pic.xy+o*S.pic.z)/S.size.xy;if(all(u>0)&&all(u<1)&&w.y>-.2){float4 c=0;for(int j=-2;j<=2;j++)c+=ship.sample(flat_,u+float2(j*.0016,abs(j)*.0022*(j&1?1:-1)),level(0));c/=5;up=mix(up,lin(c.rgb/max(c.a,.01))*.72,c.a*.92);}}}
    up=min(up,.60);const float3 sun=normalize(float3(-.55,.62,-.56));const float crest=saturate(h/(1.1*S.hull.w)+.35);
    const float3 deep=float3(.005,.036,.074),lift=float3(.018,.120,.165);float3 c=deep+lift*(crest*crest*.55+.05)*(.55+.45*saturate(dot(n,sun)))+lift*sh.y*.35;c=mix(c,up,fres);
    c+=float3(1,.93,.80)*pow(max(dot(r,normalize(float3(-.55,.42,.72))),0.),90.)*.35*rip;
    // 白沫：船推开的，和浪尖上零星的
    const float2 fp=float2((b.x+S.pic.w)*.55,b.y)*1.25;const float nz=froth(fp+T*.10),nf=froth(fp*3.1-T*.16);float foam=saturate((sh.y*1.35-(1-nz)*.95)*2.2)*(.55+.45*nf);foam=max(foam,saturate(sh.y*.55-.06)*smoothstep(.46,.72,nf));
    const float cap=smoothstep(.80,1.15,crest)*smoothstep(.60,.80,froth(p*1.7+T*.05))*smoothstep(25.,60.,t)*(1-smoothstep(160.,420.,t));foam=saturate(max(foam,cap*.5));
    c=mix(c,float3(.80,.86,.88)*(.42+.70*saturate(dot(n,sun))),foam*.92);
    const float haze=1-exp(-max(t-120,0.)/900);c=mix(c,lin(soft.sample(wide,skyUV(float3((px.x-S.size.x*.5)/F,.012,1),S)).rgb)*float3(.42,.66,.88),haze*.62);
    return float4(pow(max(c,0.),1/2.2),1)*mist;
}
// 白沫带子。n.z 1：船身贴着水的那一圈，盖住船底的切边；0：船头撇开的浪脊，背着光的根部透出水色。uv.x 从船头往后，uv.y 从水里往上；n.x 离船头多远，花纹贴着水，随船走过的路往后退
fragment float4 spumeF(Out i [[stage_in]],constant Sea& S [[buffer(0)]]){
    const float T=S.lens.w,a=i.uv.x,y=i.uv.y;const bool skin=i.n.z>.5;const float2 p=float2((i.n.x-S.pic.w)*.8,y*3.2-T*.8);const float n=froth(p),m=froth(p*2.6+9),burst=exp(-a*7);
    if(skin){const float top=.42+.40*n+.22*burst*(.6+.4*sin(T*2.1+n*5)),f=smoothstep(top,top-.34,y)*smoothstep(0.,.16,y)*(.35+.65*smoothstep(.34,.62,m+burst*.25)),al=saturate(f*(.62+.38*burst))*smoothstep(0.,.05+.05*n,a)*smoothstep(1.,.93,a)*S.at.w;return float4(float3(.86,.91,.93)*(.80+.20*n),1)*al;}
    const float top=.48+.46*n,body=smoothstep(top,top-.22,y)*smoothstep(0.,.30,y),fade=(1-smoothstep(.35,1.,a))*smoothstep(0.,.03,a),lace=smoothstep(.38,.66,m*.75+y*.45+burst*.22);
    const float al=saturate(body*(.30+.70*lace))*fade*S.at.w;const float3 c=mix(float3(.20,.42,.50),float3(.90,.94,.95),saturate(lace*.8+y*.5));return float4(c*(.82+.18*n),1)*al;
}
