// 剧情小游戏的画面。底图是画好的一整张，桌上的东西是真的立体：按底图的机位投影，按底图的灯打光，影子落在桌面上。
#include <metal_stdlib>
using namespace metal;
struct Look{float4 size;float4 eye;float4 lens;float4 lamp;float4 mix;};   // size：画布宽高、时间、整体浓淡；eye：相机，整幅放大几倍；lens：俯角的余弦正弦、焦距、整幅往上挪多少（说话时镜头往下探）；lamp：灯在哪、忽明忽暗到几成；mix：第二张底图几成、整幅往右挪多少、压暗几成、第几个游戏
struct Body{float4 at;float4 q;float4 more;};              // 位置、大小；朝向；more：哪一面图、浓淡、离桌面多高
static float3 spin(float4 q,float3 v){return v+2*cross(q.xyz,cross(q.xyz,v)+q.w*v);}
static float4 project(float3 p,constant Look& L){           // 画布以正中为原点，和 den.h 的 den_point 是同一个式子
    const float3 r=p-L.eye.xyz;const float c=L.lens.x,s=L.lens.y,z=r.z*c-r.y*s;
    const float k=2*L.eye.w;return float4((L.lens.z*r.x*k+2*L.mix.y*z)/L.size.x,(L.lens.z*(r.y*c+r.z*s)*k+2*L.lens.w*z)/L.size.y,(z-2)*z/(z+60),z);
}
// ---- 底图 ----
struct Sheet{float4 at [[position]];float2 p;};
vertex Sheet backV(uint i [[vertex_id]],constant Look& L [[buffer(0)]]){Sheet o;const float2 u(i&1?3:-1,i&2?3:-1);o.at=float4(u,0,1);o.at.z=.99999;o.p=u*float2(.5,-.5)*L.size.xy;return o;}
static float hash(float2 p){return fract(sin(dot(p,float2(127.1,311.7)))*43758.5453);}
static float noise(float2 p){const float2 i=floor(p),f=fract(p),u=f*f*(3-2*f);return mix(mix(hash(i),hash(i+float2(1,0)),u.x),mix(hash(i+float2(0,1)),hash(i+1),u.x),u.y);}
// life：这张底图哪里是活的。红是水面，绿是火焰，蓝是照进来的光
fragment float4 backF(Sheet i [[stage_in]],constant Look& L [[buffer(0)]],texture2d<float> a [[texture(0)]],texture2d<float> b [[texture(1)]],texture2d<float> life [[texture(2)]]){
    constexpr sampler s(filter::linear,address::mirrored_repeat);const float t=L.size.z;float2 p=(i.p+float2(-L.mix.y,L.lens.w))/L.eye.w;float3 lit=1;
    if(L.mix.w<2.5){                                       // 赌桌：人在呼吸，胸口往上轻轻起伏，桌沿以下不动；灯火和炉火各有各的明暗
        const float2 d=(p-float2(20,-190))/float2(330,250);const float in=exp(-dot(d,d)*1.3)*(1-smoothstep(-70.,-15.,p.y));
        const float fire=.93+.07*sin(t*7.3)*sin(t*4.1+1)+.05*sin(t*11.7),f=exp(-length_squared((p-float2(960,-470))/float2(330,260)));lit=mix(1.,L.lamp.w,.55)*(1+(fire-1)*2.2*f);p+=in*float2(.7*sin(t*.61),2.1*sin(t*1.55));
    }else if(!is_null_texture(life)){
        const float3 m=life.sample(s,(p+float2(1280,720))/float2(2560,1440)).rgb;
        if(m.r>.01){const float2 q=p*float2(.011,.034);p+=m.r*float2(3.2*(noise(q+float2(t*.35,t*.5))-.5)+2.2*(noise(q*2.3-float2(t*.6,-t*.3))-.5),5.5*(noise(q*1.4+float2(-t*.25,t*.8))-.5));lit+=m.r*.10*(noise(q*float2(2.2,3.1)+float2(t*.5,t*1.3))-.5);}
        const float flick=.62*sin(t*9.1+p.x*.004)*sin(t*5.3+p.x*.011)+.38*sin(t*14.7+p.x*.02);p.x+=m.g*2.2*sin(t*7.7+p.y*.06);lit*=1+m.g*.22*flick;
        lit*=1+m.b*.16*(noise(p*.004+float2(t*.12,t*.05))-.45);
    }
    const float2 u=(p+float2(1280,720))/float2(2560,1440);float3 c=mix(a.sample(s,u).rgb,b.sample(s,u).rgb,L.mix.x);return float4(c*lit*(1-L.mix.z),1);
}
// ---- 片子：抠好的图贴进场景 ----
struct Card{float4 at,uv,more,quad;};                      // 和 den.h 的 DenCard 一样
struct Slip{float4 at [[position]];float2 u,p;uint k [[flat]];};
vertex Slip cardV(uint i [[vertex_id]],uint k [[instance_id]],constant Look& L [[buffer(0)]],constant Card* C [[buffer(1)]]){
    const Card c=C[k];const float2 g(i&1,i>>1);float2 p=c.at.xy+g*c.at.zw;
    if(c.more.w==3)p.x=mix(i&1?c.quad.y:c.quad.x,i&1?c.quad.w:c.quad.z,g.y);
    else if(c.more.z!=0){const float2 o=c.at.xy+float2(.5,1)*c.at.zw,d=p-o;const float s=sin(c.more.z),n=cos(c.more.z);p=o+float2(d.x*n-d.y*s,d.x*s+d.y*n);}
    Slip o;o.p=p;const float2 q=((p-float2(1280,720))*L.eye.w+float2(L.mix.y,-L.lens.w))*2/L.size.xy;o.at=float4(q.x,-q.y,0,1);o.u=g;o.k=k;return o;
}
fragment float4 cardF(Slip i [[stage_in]],constant Look& L [[buffer(0)]],constant Card* C [[buffer(1)]],texture2d<float> sheet [[texture(0)]],texture2d<float> back [[texture(1)]]){
    constexpr sampler s(filter::linear,address::clamp_to_edge);const Card c=C[i.k];const int how=int(c.more.w);const float t=L.size.z;float2 g=i.u;
    if(how==1){const float2 d=g*2-1;const float r=length(d);return float4(0,0,0,c.more.x*(1-L.mix.z)*exp(-r*r*2.6)*smoothstep(1.,.75,r));}
    if(how==3){const float2 e=min(g,1-g)*float2(1,1);const float m=smoothstep(0.,.12,min(e.x,e.y));return float4(float3(1.,.80,.46)*.42*c.more.x*m,0);}   // 只加光，不盖
    if(how==5){const float2 d=g*2-1;float n=0,w=.5;float2 v=i.p*.0052+c.quad.xy+float2(0,t*.16);for(int o=0;o<5;o++){n+=w*noise(v);v=float2x2(1.6,1.2,-1.2,1.6)*v+float2(3.1,t*.07);w*=.5;}const float r=length(d),a=c.more.x*smoothstep(1.,.05,r)*smoothstep(.18,.86,n+.25*(1-r));return float4(mix(float3(.34,.30,.26),float3(.62,.56,.48),n)*(1-c.more.y),1)*a;}
    const float2 size(sheet.get_width(),sheet.get_height());if(c.uv.z<0)g.x=1-g.x;float4 q;
    if(how==2){                                            // 倒影：上下翻过来，被水波扯开，越远越淡
        g.y=1-g.y;const float w=noise(i.p*float2(.02,.06)+float2(t*.4,t*1.4))-.5,far=1-g.y;g.x+=w*.05*(.3+far);q=sheet.sample(s,(c.uv.xy+saturate(g)*float2(abs(c.uv.z),c.uv.w))/size);q*=c.more.x*(1-far*.8);q.rgb*=float3(.50,.58,.46);return q;
    }
    q=sheet.sample(s,(c.uv.xy+g*float2(abs(c.uv.z),c.uv.w))/size);
    if(how==4){const float2 d=i.u*2-1;const float a=fract(atan2(d.x,d.y)/6.2832+.62);q*=smoothstep(c.quad.x+.02,c.quad.x-.02,a);}   // 红墨圈一笔画过来
    return float4(q.rgb*(1-c.more.y)*(1-L.mix.z),q.a)*c.more.x;
}
// ---- 影子：灯是一团有大小的光，东西越高影子越散；贴着桌面那一圈最黑 ----
struct Shade{float4 at [[position]];float2 p;float4 disc [[flat]];float2 far [[flat]];};
vertex Shade shadeV(uint i [[vertex_id]],uint n [[instance_id]],constant Look& L [[buffer(0)]],constant Body* B [[buffer(1)]]){
    const Body b=B[n];const float h=max(b.at.y,0.);const float3 way=normalize(b.at.xyz-L.lamp.xyz);const float2 mid=b.at.xz-way.xz/way.y*h;const float r=b.at.w*1.5+.25+h*.9;
    const float2 q=mid+float2(i&1?r:-r,i&2?r:-r);Shade o;o.at=project(float3(q.x,0,q.y),L);o.at.z=.9999*o.at.w;o.p=q;o.disc=float4(b.at.xyz,b.at.w);o.far=float2(b.more.y,n);return o;
}
fragment float4 shadeF(Shade i [[stage_in]],constant Look& L [[buffer(0)]],constant Body* B [[buffer(1)]]){
    const Body b=B[uint(i.far.y)];const float3 p(i.p.x,0,i.p.y),n=spin(b.q,float3(0,1,0)),l=L.lamp.xyz-p;
    const float k=dot(b.at.xyz-p,n)/(abs(dot(l,n))<1e-3?1e-3:dot(l,n));const float3 x=p+l*k-b.at.xyz;const float away=k<0?9:length(x)-b.at.w,soft=.03+.11*max(b.at.y-.04,0.);   // 从桌面往灯看，隔不隔着这枚
    const float cast=.66*(1-smoothstep(-soft,soft,away));
    const float gap=length(i.p-b.at.xz)-b.at.w,near=.62*exp(-max(gap,0.)*13)*exp(-max(b.at.y-.04,0.)*5)*smoothstep(-.2,.0,gap+.2);
    return float4(0,0,0,(1-(1-cast)*(1-near))*i.far.x);
}
// ---- 硬币 ----
struct Vert{packed_float3 p,n;float part;};                 // part：0 边 1 上面 2 下面
struct Coin{float4 at [[position]];float3 w,n,tx,tz;float2 uv;float part [[flat]];float3 more [[flat]];};
vertex Coin coinV(uint i [[vertex_id]],uint k [[instance_id]],constant Look& L [[buffer(0)]],constant Body* B [[buffer(1)]],constant Vert* V [[buffer(2)]]){
    const Body b=B[k];const Vert v=V[i];Coin o;const float3 p=float3(v.p)*b.at.w;o.w=b.at.xyz+spin(b.q,p);o.at=project(o.w,L);o.n=spin(b.q,float3(v.n));o.tx=spin(b.q,float3(1,0,0));o.tz=spin(b.q,float3(0,0,1));
    o.uv=float3(v.p).xz;o.part=v.part;o.more=b.more.xyz;return o;
}
// 屋里四面是什么：硬币照出来的就是这些。rough 越大越糊
static float lobe(float3 d,float3 to,float sharp){return exp((dot(d,normalize(to))-1)*sharp);}
static float3 room(float3 d,float rough,constant Look& L){
    const float k=1/(rough*rough+.02);float3 c=mix(float3(.055,.045,.040),float3(.20,.165,.135),smoothstep(-.2,.9,d.y));
    c+=float3(1.,.86,.66)*L.lamp.w*(3.2*lobe(d,L.lamp.xyz,min(k*1.6,60.))+.5*lobe(d,L.lamp.xyz,2.));      // 吊灯
    c+=float3(.42,.40,.38)*lobe(d,float3(.25,.80,-.62),min(k,7.));                                        // 这一头屋顶的反光，看清币面靠它
    c+=float3(.20,.30,.48)*lobe(d,float3(-.72,.25,.6),min(k,14.));                                        // 窗
    c+=float3(1.1,.48,.16)*lobe(d,float3(.80,.22,.56),min(k,12.));                                        // 炉火
    c+=float3(.16,.03,.03)*lobe(d,float3(0,.30,1),5.);                                                    // 对面的红衣裳
    return mix(c,float3(.105,.062,.036),smoothstep(.05,-.18,d.y));                                         // 往下是桌面
}
fragment float4 coinF(Coin i [[stage_in]],constant Look& L [[buffer(0)]],texture2d<float> face [[texture(0)]]){
    constexpr sampler s(filter::linear,mip_filter::linear,max_anisotropy(8),address::clamp_to_edge);
    float3 n=normalize(i.n);float pit=.62,top=.5;const float r=length(i.uv);
    if(i.part>.5){                                         // 正面、反面各取一半；放大一点，边上留一圈光边
        const bool under=i.part>1.5;float2 u=float2(under?-i.uv.x:i.uv.x,-i.uv.y)*.5+.5;u=clamp(u,.004,.996);u.y=(u.y+(i.more.x>1.5?(under?1.:0.):i.more.x))*.5;const float4 t=face.sample(s,u,bias(-.4));
        const float2 g=(t.xy*2-1)*1.08;const float3 x=under?-i.tx:i.tx;n=normalize(n+x*g.x-i.tz*g.y);pit=t.w;top=t.z;
    }else{const float a=atan2(i.uv.y,i.uv.x)*70;n=normalize(n+normalize(float3(-i.uv.y,0,i.uv.x))*.2*sin(a)*step(abs(i.n.y),.6));pit=.5+.2*cos(a);}
    const bool gold=i.more.x<.5||i.more.x>1.5;const float3 v=normalize(L.eye.xyz-i.w),l3=L.lamp.xyz-i.w,l=normalize(l3),h=normalize(l+v);const float nv=max(dot(n,v),.04),nl=max(dot(n,l),0.);
    const float grime=smoothstep(.60,.36,pit),worn=smoothstep(.55,.9,top)*.5+smoothstep(.52,.66,pit)*.5;      // 凹处积垢，高处磨亮
    float3 f0=gold?float3(.93,.63,.25):float3(.74,.72,.67);f0=mix(f0,f0*(gold?float3(.36,.24,.15):float3(.20,.19,.19)),grime*.85);f0=mix(f0,min(f0*1.14+.03,1.),worn);
    const float rough=clamp(.43+.22*grime-.11*worn,.2,.7),a2=pow(rough,4.),nh=max(dot(n,h),0.),dd=nh*nh*(a2-1)+1;const float3 F=f0+(1-f0)*pow(1-max(dot(h,v),0.),5.);
    const float gv=nv/(nv*(1-rough*.5)+rough*.5),gl=nl/(nl*(1-rough*.5)+rough*.5);
    float3 c=F*(a2/(3.14159*dd*dd))*gv*gl/(4*nv)*float3(1.,.86,.66)*2.4*L.lamp.w;                          // 灯直照
    const float3 rd=reflect(-v,n);c+=room(rd,rough,L)*mix(f0,float3(1),pow(1-nv,5.)*.5)*(.42+.58*smoothstep(.25,.62,pit));
    c+=f0*float3(.10,.085,.07)*(.4+.6*max(n.y,0.));                                                        // 屋里散着的光
    c*=1-.35*smoothstep(.10,.0,i.w.y)*(i.part<.5?1.:0.);                                                    // 贴桌的那一线压暗
    c=c*(1+c*.18)/(1+c*.62);c=pow(max(c,0.),1/2.2);return float4(c,1)*i.more.y;
}
// ---- 原程序那一层：说话框 ----
struct Over{float4 at [[position]];float2 u;};
vertex Over overV(uint i [[vertex_id]],constant Look& L [[buffer(0)]]){Over o;o.u=float2(i&1,i>>1);const float2 p=(o.u-.5)*float2(1920,1080)*2/L.size.xy;o.at=float4(p.x,-p.y,0,1);return o;}
fragment float4 overF(Over i [[stage_in]],texture2d<float> t [[texture(0)]]){constexpr sampler s(filter::linear);return t.sample(s,i.u);}
fragment float4 fadeF(Sheet i [[stage_in]],constant Look& L [[buffer(0)]],texture2d<float> t [[texture(0)]]){constexpr sampler s(filter::linear,address::clamp_to_edge);return t.sample(s,i.p/L.size.xy+.5)*L.size.w;}
// ---- 水晶杯：杯壁和金口金脚是画好的一张（黑底取反光），里面的水现算：杯子怎么歪，水面都是平的 ----
struct Cup{float4 at,water,more;float marks[10];float pad[2];};                         // 杯脚位置、多高、歪多少；水面多高、装了几成、晃几成、刻几格；浓淡、拿着
struct Bowl{float4 at [[position]];float2 p;uint k [[flat]];};
constant float CUP_LOW=.268,CUP_DEEP=.732,CUP_DIP=.105;    // 杯底、杯深，占杯高几成；俯看的角度（金口椭圆量出来的）
vertex Bowl cupV(uint i [[vertex_id]],uint k [[instance_id]],constant Look& L [[buffer(0)]],constant Cup* C [[buffer(1)]]){
    const Cup c=C[k];const float2 g(i&1,i>>1);Bowl o;o.p=c.at.xy+(g*2-1)*c.at.z*1.2-float2(0,c.at.z*.5);const float2 q=((o.p-float2(1280,720))*L.eye.w+float2(L.mix.y,-L.lens.w))*2/L.size.xy;o.at=float4(q.x,-q.y,0,1);o.k=k;return o;
}
static float wide(constant float* R,float h){const float k=sqrt(saturate((h-CUP_LOW)/CUP_DEEP))*32;const int i=min(int(k),31);return mix(R[i],R[i+1],k-i);}
fragment float4 cupF(Bowl i [[stage_in]],constant Look& L [[buffer(0)]],constant Cup* C [[buffer(1)]],constant float* R [[buffer(2)]],texture2d<float> glass [[texture(0)]],texture2d<float> back [[texture(1)]]){
    constexpr sampler s(filter::linear,address::mirrored_repeat),z(filter::linear,address::clamp_to_zero);const Cup c=C[i.k];const float S=c.at.z,sn=sin(c.at.w),cs=cos(c.at.w),t=L.size.z,px=1/(S*L.eye.w);
    const float2 q=(i.p-c.at.xy)/S,u(q.x*cs+q.y*sn,q.y*cs-q.x*sn);                                             // 屏幕上的一点 → 杯子自己的画面，下为正
    const float2 uv(((602-62)+u.x*1305)/1080,((1470-60)+u.y*1305)/1500);float4 g=glass.sample(z,uv);if(any(uv<0)||any(uv>1))g=0;
    const float x=u.x,y=-u.y;float4 out=0;float inside=0;
    if(y>CUP_LOW-.03&&y<1.02){                                                                                 // 视线进杯里：前壁、后壁各在哪
        float n=0,f=0;bool hit=true;for(int k=0;k<6;k++){const float a=wide(R,y-CUP_DIP*n),b=wide(R,y+CUP_DIP*f);n=sqrt(max(a*a-x*x,0.));f=sqrt(max(b*b-x*x,0.));if(max(a,b)<abs(x))hit=false;}
        const float w=max(wide(R,y),1e-3),edge=saturate((w-abs(x))/(px*1.6));
        if((hit||edge>0)&&c.water.y>.004){
            // 水面是过杯轴那一点的水平面。杯子坐标里：上方是 (sn, cs)；从前（-n）往后（+f）走，画面上同一点实际更高
            const float2 up(-sn,cs);const float lv=CUP_LOW+CUP_DEEP*c.water.x,wob=c.water.z*(.012*sin(x*26-t*13)+.007*sin(x*47+t*17))+.0012*sin(x*31+t*2.1);
            const float h0=dot(float2(x,y-lv),up)+wob;                                                         // 视线在杯子正中那一层比水面高多少
            const float ts=-h0/CUP_DIP;const float wet=clamp(ts,-n,f)+n;                         // 这条视线泡在水里多长
            const float body=saturate(wet/.10)*edge,full=saturate(wet/.5);
            if(body>0){
                const float2 lens=float2(-x*(1.75-.4*full)*cs,(.5*(lv+CUP_LOW)-y)*.9);                              // 盛水的杯是一块凸透镜：后面的东西左右翻过来、压扁
                const float rip=c.water.z*.02*sin(y*70+t*16);float3 b=back.sample(s,(c.at.xy+float2(q.x+lens.x+rip,-.55-(y-.62)*.5-.12)*S)/float2(2560,1440)).rgb;
                const float e=saturate(abs(x)/w);b=b*float3(.62,.86,.90)*(1.05-.5*smoothstep(.55,1.,e))+float3(.055,.115,.125)*(1-.5*e);
                b+=float3(.62,.66,.60)*exp(-pow((x/w-.16)*2.6,2.)-pow((y-CUP_LOW-.09)*9.,2.))*.24;                 // 杯底聚起的亮
                b+=float3(.48,.66,.66)*.20*smoothstep(CUP_LOW,lv,y)*(1-e*e)+float3(1.,.94,.8)*.30*smoothstep(.10,.0,abs(e-.86))*(x>0?1.:.55);
                const float3 cau=pow(.5+.5*sin(float3(x*38+sin(y*22+t*.8)*2+t*.5)),8.);b+=cau*.05*float3(1,.98,.9)*full;
                out=mix(out,float4(b,1),body);
            }
            if(ts>-n&&ts<f){                                                                                   // 看见的水面：一片窄椭圆，越远越映出顶上的天光
                const float d=(ts+n)/max(n+f,1e-3),r=length(float2(x,ts))/max(wide(R,y+CUP_DIP*ts),1e-3);float3 m=mix(float3(.42,.44,.38),float3(.86,.84,.72),smoothstep(.1,.95,d+.10*sin(x*30+t*1.3)*c.water.z));
                m+=float3(.5,.47,.38)*exp(-pow((x/w+.28)*3.4,2.))*d+c.water.z*.07*sin(r*21-t*13);m=mix(m,out.rgb,.38);
                const float lip=smoothstep(.90,.985,r);m+=float3(.45,.45,.40)*lip;out=mix(out,float4(m,1),edge*.94);
            }
        }
        inside=edge;
        // 刻度：右边一列磨出来的短线，第几条就是几成，水面对着数
        for(int m=1;m<=int(c.water.w+.5);m++){const float yk=CUP_LOW+CUP_DEEP*c.marks[m-1]-CUP_DIP*w*.87,a=smoothstep(px*2.0,px*.5,abs(y-yk-.012*x)-.0012),lo=(m==int(c.water.w+.5)||m==5)?.40:.46;out+=float4(float3(1.,.93,.74)*.62,.5)*a*smoothstep(lo,lo+.02,x/w)*smoothstep(.66,.64,x/w)*(1-out.a*.2);}
    }
    const float shine=1+.25*c.more.y+.12*smoothstep(.0,.3,out.a)*(1-smoothstep(.6,.95,g.a));                         // 里头有水，刻花更亮
    out=float4(g.rgb*shine,g.a)+out*(1-g.a);return saturate(out)*c.more.x*float4(float3(1-L.mix.z),1);
}
// 水柱：从口沿弯下去，越落越细，中间亮两边暗
struct Jet{float4 at [[position]];float2 p;};
vertex Jet jetV(uint i [[vertex_id]],constant Look& L [[buffer(0)]],constant float* J [[buffer(1)]]){const float2 a(J[0],J[1]),b(J[2],J[3]);const float2 lo=min(a,b)-40,hi=max(a,b)+float2(40,14);Jet o;o.p=mix(lo,hi,float2(i&1,i>>1));const float2 q=((o.p-float2(1280,720))*L.eye.w+float2(L.mix.y,-L.lens.w))*2/L.size.xy;o.at=float4(q.x,-q.y,0,1);return o;}
fragment float4 jetF(Jet i [[stage_in]],constant Look& L [[buffer(0)]],constant float* J [[buffer(1)]],texture2d<float> back [[texture(1)]]){
    constexpr sampler s(filter::linear,address::mirrored_repeat);const float2 a(J[0],J[1]),b(J[2],J[3]);const float k=(i.p.y-a.y)/max(b.y-a.y,1.);if(k<0||k>1.02||i.p.y>J[5])return 0;
    const float t=L.size.z,x=mix(a.x,b.x,sqrt(saturate(k)))+1.6*sin(k*19-t*21)*k,w=J[4]*(1.25-.55*sqrt(saturate(k)))*(1+.12*sin(k*31-t*34));const float e=(i.p.x-x)/w,m=smoothstep(1.,.72,abs(e));if(m<=0)return 0;
    float3 c=back.sample(s,(i.p+float2(-e*26,0))/float2(2560,1440)).rgb*float3(.75,.93,.95)+float3(.20,.27,.27);c+=float3(1,.98,.92)*(.62*smoothstep(.22,.0,abs(e+.38))+.18*smoothstep(.15,.0,abs(e-.55)))*(.7+.3*sin(k*40-t*40));return float4(c,1)*m*.9;
}
