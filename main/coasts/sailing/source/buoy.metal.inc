// 点哪儿去哪儿的浮标，尺寸和位子见 buoy.inc
struct BuoyDot {packed_float3 p,n;packed_float2 uv;float mat;};
struct BuoyPose {float4 at,lean,flag,more;};
float waterSpan(constant Params& p);
// 眼前画出来的水面，在某一处多高：网格上记的是平海面的一点被浪挪到了哪儿，倒回去找三遍
inline float buoySea(float2 to,constant Params& p,texture2d_array<half> mesh){
    float2 flat=to;float high=0.;
    for(int i=0;i<4;i++){
        flat.y=max(flat.y,1.f);const float down=p.eye*focal/flat.y,across=flat.x*focal/flat.y;
        const float2 grid=float2(across/(mix(1.14,1.39,p.orbit.w)*p.width/p.height)+.5,(down-.00023)/waterSpan(p));
        const float3 o=float3(mesh.sample(lin,(grid*float2(p.nx,p.ny)+.5)/float2(p.nx+1,p.ny+1),0,level(0)).xyz);high=o.y;flat=to-o.xz;
    }
    return high;
}
// 木桶沉，浪过来它慢半拍，所以浪头会没过桶脚。x 水面多高，yz 往右、往里斜多少
kernel void floatBuoy(constant Params& p [[buffer(0)]],constant BuoyPose* list [[buffer(1)]],device float4* kept [[buffer(2)]],texture2d_array<half> mesh [[texture(0)]],uint i [[thread_position_in_grid]]){
    const BuoyPose b=list[i];if(b.at.z<=0.)return;const float r=1.5*b.at.z;const float2 c=b.at.xy;
    const float mid=buoySea(c,p,mesh),e=buoySea(c+float2(r,0.),p,mesh),w=buoySea(c-float2(r,0.),p,mesh),n=buoySea(c+float2(0.,r),p,mesh),s=buoySea(c-float2(0.,r),p,mesh);
    const float3 now=float3(.4*mid+.15*(e+w+n+s),clamp(float2(e-w,n-s)/(2.*r),-.5,.5));
    kept[i]=b.more.z>.5?float4(now,1.):float4(mix(kept[i].x,now.x,1.-exp(-p.dt*4.6)),mix(kept[i].yz,now.yz,1.-exp(-p.dt*3.6)),1.);
}
struct BuoyView {float4 clip [[position]];float3 eye,local,normal;float2 uv;float mat [[flat]];half3 light;};
// 自己的坐标 → 镜头坐标。桶绕着吃水线歪，朝向跟着海图，镜头转过去看见的是另一面
inline float3 buoyTurn(float3 v,BuoyPose b,float4 water,constant Params& p){
    const float c=cos(b.flag.w),s=sin(b.flag.w);v.xz=seaBasis(float2(c*v.x-s*v.z,s*v.x+c*v.z),p.world.zw);
    const float2 lean=-1.05*water.yz*b.lean.z+b.lean.yx;const float cx=cos(lean.x),sx=sin(lean.x),cz=cos(lean.y),sz=sin(lean.y);
    v.xy=float2(cx*v.x+sx*v.y,cx*v.y-sx*v.x);v.zy=float2(cz*v.z+sz*v.y,cz*v.y-sz*v.z);return v;
}
inline float3 buoyPut(float3 v,BuoyPose b,float4 water,constant Params& p){return float3(b.at.x,water.x-p.eye+b.at.w*b.at.z,b.at.y)+buoyTurn(v,b,water,p)*b.at.z;}
// 旗布：顺着风一节节接出去，风小就垂下来。旗杆已经歪了，风的方向不跟着歪
inline float3 buoyCloth(float u,float v,BuoyPose b,constant Params& p){
    const float gust=b.flag.z*(.80+.20*sin(.53*p.t+b.flag.w)),t=p.t+b.flag.w;float3 a=0.;const int N=8;
    for(int i=0;i<N;i++){const float s=(float(i)+.5)/float(N)*u,free=smoothstep(0.,.3,s),yaw=free*(.55*sin(6.4*s-7.3*t+.8*v)+.25*sin(12.7*s-11.9*t+2.*v)),dip=-(.06+.85*(1.-gust)*(.4+s))+.10*free*sin(5.3*s-6.1*t);
        a+=float3(cos(yaw)*cos(dip),sin(dip),sin(yaw)*cos(dip))*(3.1*u/float(N));}
    a.y-=1.55*(v-.5)*(1.-.94*u)+.04*u;return float3(b.flag.x*a.x-b.flag.y*a.z,a.y,b.flag.y*a.x+b.flag.x*a.z);
}
inline BuoyView buoyShape(BuoyDot d,BuoyPose b,float4 water,constant Params& p,texture2d<half> light){
    BuoyView o;float3 v=float3(d.p),n=float3(d.n);const int mat=int(d.mat);const float far=b.lean.w;
    if(mat==6){
        const float3 foot=buoyPut(float3(0.,1.2+(5.42-1.2)*far,0.),b,water,p),a=buoyCloth(d.uv.x,d.uv.y,b,p),du=buoyCloth(d.uv.x+.02,d.uv.y,b,p)-a,dv=buoyCloth(d.uv.x,d.uv.y+.03,b,p)-a;
        o.eye=foot+a*b.at.z*far;n=cross(du,dv);n=dot(n,n)>1e-12?normalize(n):float3(0.,0.,-1.);v=float3(d.uv.x*3.1,5.4+(.5-d.uv.y)*1.5,0.);
    }else{
        if(v.y>1.45){const float up=v.y;v=float3(v.x*far,1.2+(up-1.2)*far,v.z*far);}
        o.eye=buoyPut(v,b,water,p);n=buoyTurn(n,b,water,p);
    }
    o.local=v;o.normal=n;o.uv=mat==6?float2(d.uv.x,.5+(d.uv.y-.5)*(1.-.94*d.uv.x)):float2(d.uv);o.mat=d.mat;const Lighting E=incidentAt(light,o.eye,p);o.light=half3(E.sun,E.ambient,E.veil);o.clip=projectHull(o.eye,p);return o;
}
#define BUOY_IN uint id [[vertex_id]],constant Params& p [[buffer(0)]],device const BuoyDot* dots [[buffer(1)]],device const float4* water [[buffer(2)]],constant BuoyPose& b [[buffer(3)]],constant uint& which [[buffer(5)]],texture2d<half> light [[texture(0)]]
vertex BuoyView buoyV(BUOY_IN){return buoyShape(dots[id],b,water[which],p,light);}
vertex BuoyView buoyMirrorV(BUOY_IN){
    BuoyView o=buoyShape(dots[id],b,water[which],p,light);const float level=water[which].x;o.eye.y=2.*(level-p.eye)-o.eye.y;o.clip=projectHull(o.eye,p);return o;
}
#undef BUOY_IN
inline half4 buoyColour(BuoyView a,constant Params& p,constant BuoyPose& b,uint4 mark,texture2d<half> noise,texture2d<half> sky,texture2d<half> ink,texture2d<half> lion,bool mirror){
    const int m=int(a.mat+.5);const float3 L=sunDir(p),V=normalize(-a.eye);float3 N=normalize(a.normal);if(m==6&&dot(N,V)<0.)N=-N;
    float3 dye=float3(.30,.20,.12);float ao=1.,shine=0.,through=0.,rough=.4;const float aa=fwidth(a.uv.x),y=a.local.y;
    const float3 w=float3(noise.sample(tile,float2(a.uv.x*.9+.1*b.flag.w,y*.11)).rgb);
    if(m==0||m==2){                                                    // 旧木：一条条桶板，缝里黑，日晒的地方发白，吃水那截发绿
        const float across=m==0?a.uv.x*14.:a.local.x*3.4+.5,k=floor(across),f=across-k,fw=max(.001f,fwidth(across)),tone=fract(sin(k*12.99+b.flag.w)*437.5);
        const float3 grain=float3(noise.sample(tile,m==0?float2(across*.23+tone,y*.07+tone):float2(across*.23,a.local.z*.09)).rgb);
        const float gap=(1.-smoothstep(.035,.035+max(.05f,fw),min(f,1.-f)))*(1.-smoothstep(.35,.9,fw));
        dye=mix(float3(.40,.275,.17),float3(.55,.475,.375),saturate(.55*tone+1.1*(grain.x-.38)))*(.78+.62*(grain.y-.5)+.20*tone);
        if(m==0){                                                      // 上半截漆过一道玩家旗的颜色，磨得斑驳
            const float3 paint=mark.x&1u?unpack_unorm4x8_srgb_to_float(mark.w).rgb:float3(.40,.050,.030);const float worn=smoothstep(.36,.52,.5*grain.x+.5*w.y+.20*(1.-abs(y-.80)/.30));dye=mix(dye,sqrt(paint)*(.70+.6*grain.y),.84*worn*smoothstep(.555,.575,y)*(1.-smoothstep(.985,1.0,y)));
        }
        dye*=1.-.74*gap;ao*=1.-.35*gap;shine=.10;if(m==2){ao*=.62;const float r=length(a.local.xz);dye*=mix(1.f,.45f,smoothstep(.45,.70,r));}
    }else if(m==1){const float green=smoothstep(.44,.70,w.x+.3*w.z);dye=mix(float3(.47,.285,.115),float3(.20,.34,.275),.75*green)*(.62+.75*w.y);shine=.95*(1.-.75*green);rough=.22;}
    else if(m==3){dye=float3(.60,.51,.39)*(.70+.60*w.y);shine=.08;}
    else if(m==4){dye=float3(.13,.115,.10);shine=.45;}
    else if(m==5){dye=float3(.62,.58,.45);shine=.7;}
    else if(m==7){dye=float3(.60,.50,.33)*(.70+.30*sin((a.uv.x*6.28+a.uv.y*46.)));}
    else{                                                              // 三角旗：玩家画过纹章就是那面的布色、压边和图案，没画过就是旗舰那面
        const float2 q=a.uv;const float rim=.5*(1.-.94*q.x)-abs(q.y-.5),fa=max(fwidth(q.y),.004);through=.45;
        if(mark.x&1u){
            const float3 cloth=unpack_unorm4x8_srgb_to_float(mark.w).rgb,edge=unpack_unorm4x8_srgb_to_float(mark.z).rgb;dye=mix(cloth,edge,(mark.x>>1&3u)?.94*(1.-smoothstep(.085,.085+fa,rim)):0.);
            constexpr sampler s(coord::normalized,address::clamp_to_zero,filter::linear,mip_filter::linear);const float reach=max(1.f,float(mark.x>>8&255u)/128.f);const float2 t=float2((q.x-.24)*2.,q.y-.5)/.27;const float4 art=float4(ink.sample(s,t*.5*reach+.5));dye=mix(dye,art.rgb/max(art.a,.003f),.95*smoothstep(.18f,.48f,art.a));
        }else dye=mix(bannerDye(float2(.06+q.x*.80,q.y),fa,0.,p,mark,ink,lion),float3(.80,.73,.56),1.-smoothstep(.052,.052+fa,rim));      // 没画过纹章的，四边镶一道本色布，深蓝的海上才看得出来
        dye*=.94+.12*w.x;
    }
    if(m<3||m==7){                                                     // 泡着的地方深一截、长青苔，刚被浪打过的也湿
        const float soak=1.-smoothstep(.12,.50,y+.35*(w.x-.5)),slime=1.-smoothstep(-.55,.16,y+.5*(w.z-.5));dye=mix(dye*mix(1.f,.66f,soak),float3(.17,.215,.105)*(.7+.7*w.y),.62*slime);shine+=.55*soak;rough=mix(rough,.16,soak);ao*=mix(1.f,.84f,smoothstep(.3,-.4,y));
    }
    if(m==6)dye=sqrt(max(dye,0.f));      // 旗布的颜色是线性的，别的都照看着的样子写
    const float cosine=dot(N,L),face=saturate(cosine)+through*saturate(-cosine),up=saturate(.5+.5*N.y);const Lighting E={float(a.light.x),float(a.light.y),float(a.light.z)};
    const float3 air=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.48+.59*E.ambient),blue=mix(float3(.102,.367,.451),float3(.095,.182,.252),E.veil),solar=sunlightColor(p)*float3(1.188,1.105,1.047);
    float3 col=illuminate(dye,air,blue,up,ao,1.,1.,solar*E.sun*face);
    const float3 H=normalize(L+V);const float gleam=pow(saturate(dot(N,H)),mix(70.f,12.f,rough))*shine,sheen=shine*.22*pow(1.-saturate(dot(N,V)),4.);col+=solar*E.sun*gleam*.55+air*sheen;
    const float lamp=lampsOn(p);
    if(!mirror)col=sceneLight(col,p);
    if(lamp>.002){                                                     // 灯照着自己的杆、桶和旗
        const float3 fire=float3(1.,.55,.17);const float fl=.9+.1*sin(p.t*8.7+b.flag.w)*sin(p.t*5.1);
        if(m==5)col=mix(col,float3(1.,.80,.45)*1.15*fl,lamp);
        else{const float3 to=float3(-.52,3.7,0.)*float3(b.lean.w,1.,b.lean.w)-a.local;const float d2=dot(to,to);col+=lamp*fl*dye*fire*(m==6?.42:.95/(1.+.55*d2)*(m==4?.5:1.));}
    }
    if(mirror)return half4(half3(col),1.h);
    return half4(half3(coastAir(col,length(a.eye.xz)/p.chart.z,max(.1f,y),a.clip.xy,p,sky)),1.h);
}
#define BUOY_SEEN BuoyView a [[stage_in]],constant Params& p [[buffer(0)]],constant BuoyPose& b [[buffer(3)]],constant uint4& mark [[buffer(4)]],texture2d<half> noise [[texture(1)]],texture2d<half> sky [[texture(2)]],texture2d<half> ink [[texture(27)]],texture2d<half> lion [[texture(28)]]
fragment half4 buoyF(BUOY_SEEN){return buoyColour(a,p,b,mark,noise,sky,ink,lion,false);}
fragment half4 buoyMirrorF(BUOY_SEEN){return buoyColour(a,p,b,mark,noise,sky,ink,lion,true);}
#undef BUOY_SEEN
// 桶脚的水：贴着桶一圈暗影和碎沫，刚落水时一圈浪推开去。每个点都落在画出来的水面上
struct BuoyWash {float4 clip [[position]];float2 q;float off;half3 light;};
vertex BuoyWash buoyWashV(uint v [[vertex_id]],constant Params& p [[buffer(0)]],constant BuoyPose& b [[buffer(3)]],texture2d<half> light [[texture(0)]],texture2d_array<half> mesh [[texture(1)]]){
    const uint cell=v/6u,ring=cell/40u;const float2 c=cardCorner(v%6u);const float turn=(float(cell%40u)+c.x)/40.*6.2831853;constexpr float stop[4]={.80,1.45,2.5,5.2};const float r=stop[ring+uint(c.y>.5)];
    const float2 dir=float2(cos(turn),sin(turn)),at=b.at.xy+dir*r*b.at.z;const float3 eye=float3(at.x,buoySea(at,p,mesh)-p.eye+.05*b.at.z,at.y);const Lighting E=incidentAt(light,eye,p);
    return {projectHull(eye,p),seaInverse(dir*r,p.world.zw),r,half3(E.sun,E.ambient,E.veil)};
}
fragment half4 buoyWashF(BuoyWash a [[stage_in]],constant Params& p [[buffer(0)]],constant BuoyPose& b [[buffer(3)]],texture2d<half> noise [[texture(1)]]){
    const float2 drift=float2(.05,-.03)*p.t;const float3 wide=float3(noise.sample(tile,a.q*.075+drift*.5+b.flag.w).rgb),fine=float3(noise.sample(tile,a.q*.29+drift).rgb);
    const float beat=.5+.5*sin(1.7*p.t+3.*wide.x+b.flag.w),edge=1.02+.30*beat+.5*(wide.y-.5),lace=smoothstep(.40,.66,.5*fine.x+.5*fine.y+.20*(wide.z-.5));
    float foam=(1.-smoothstep(.0,.70,abs(a.off-edge)))*(.22+.78*lace)*(.62+.38*beat);foam=max(foam,.55*lace*(1.-smoothstep(1.2,3.1,a.off))*smoothstep(.45,.62,wide.x));
    const float h=b.more.x;if(h>0.&&h<2.6){const float R=1.0+2.6*(1.-exp(-1.7*h)),wave=1.-smoothstep(.0,.40+.4*h,abs(a.off-R));foam=max(foam,(wave*(.35+.65*lace)+(1.-smoothstep(.6*R,R,a.off))*.55*lace)*exp(-1.25*h));}      // 落水推开的一圈
    const float shade=.42*(1.-smoothstep(.85,1.9,a.off)),alpha=saturate(foam);const Lighting E={float(a.light.x),float(a.light.y),float(a.light.z)};
    const float3 dark=float3(.018,.075,.085)*(.55+.45*E.ambient),c=mix(dark,whiteWater(E,.55,.7),alpha/(alpha+shade+1e-4));
    return half4(half3(sceneLight(c,p)),half(saturate(max(.92*alpha,shade))*b.more.y));
}
// 水里的倒影。海面自己只照船身附近那一圈，浮标单铺一片：从桶脚铺到倒影的顶，贴着浪面，取倒影图上同一处，被波纹揉碎；夜里另有灯拖下来的一道
struct BuoyGlass {float4 clip [[position]];float3 eye;float2 site;float down;float lamp;half3 light;};
vertex BuoyGlass buoyGlassV(uint v [[vertex_id]],constant Params& p [[buffer(0)]],device const float4* water [[buffer(2)]],constant BuoyPose& b [[buffer(3)]],constant uint& which [[buffer(5)]],texture2d<half> light [[texture(0)]],texture2d_array<half> mesh [[texture(1)]]){
    const uint cell=v/6u;const float2 c=cardCorner(v%6u);const float x=(float(cell%6u)+c.x)/6.*2.-1.,k=(float(cell/6u)+c.y)/14.,z=b.at.z;const float tall=(1.2+5.7*b.lean.w+max(0.f,b.at.w))*z,reach=1.12*tall/(p.eye+tall),keep=1.-k*reach;
    const float2 at=b.at.xy*keep+float2(x*3.8*z*b.lean.w,0.);const float3 eye=float3(at.x,buoySea(at,p,mesh)-p.eye+.04*z,at.y);const Lighting E=incidentAt(light,eye,p);const float3 lamp=buoyPut(float3(-.52*b.lean.w,1.2+2.5*b.lean.w,0.),b,water[which],p);
    return {projectHull(eye,p),eye,seaInverse(at-b.at.xy,p.world.zw)/z,k,(at.x-lamp.x*keep)/z,half3(E.sun,E.ambient,E.veil)};
}
fragment half4 buoyGlassF(BuoyGlass a [[stage_in]],constant Params& p [[buffer(0)]],constant BuoyPose& b [[buffer(3)]],texture2d<half> noise [[texture(1)]],texture2d<half> mir [[texture(4)]]){
    constexpr sampler s(coord::normalized,address::clamp_to_zero,filter::linear,mip_filter::linear);
    const float2 wind=float2(.11,-.07)*p.t;const float2 chop=float2(noise.sample(tile,a.site*.060+wind*.5+b.flag.w).rg)-.5,fine=float2(noise.sample(tile,a.site*.21-wind).rg)-.5,bend=(1.1*chop+.55*fine)*(.35+a.down);
    const float px=b.at.z*focal*p.height/a.eye.z;const float2 screen=a.clip.xy/float2(p.width,p.height)+bend*float2(.85,2.3)*(.7+1.1*p.rough)*px/float2(p.width,p.height);
    const float4 m=float4(mir.sample(s,screen,level(.4+1.3*p.rough+1.6*a.down)));const float grazing=1.-saturate(-a.eye.y/length(a.eye)),show=(.30+.34*grazing*grazing)*(1.-.45*float(a.light.z))*(1.-.45*p.rough)*(1.-smoothstep(.55,1.,a.down));
    const float cover=m.a*show*(.55+.9*saturate(.5+1.6*fine.y+chop.x));float3 c=sceneLight(m.rgb/max(m.a,.01f),p);
    const float on=lampsOn(p)*(b.at.w<-2.?0.:1.),line=exp(-pow((a.lamp+2.6*bend.x)/(.22+.42*a.down),2.))*smoothstep(.16,.34,a.down)*(1.-smoothstep(.62,1.,a.down)),bits=smoothstep(-.10,.22,fine.y+.7*chop.y),fire=on*line*bits*.85;
    const float all=saturate(cover+fire);c=mix(c,float3(1.,.60,.22),fire/max(all,.001f));return half4(half3(c),half(all*b.more.y));
}
// 落水溅起的一小圈水珠
struct BuoyDrop {float4 clip [[position]];float2 q;float show;half3 light;};
vertex BuoyDrop buoyDropV(uint v [[vertex_id]],uint i [[instance_id]],constant Params& p [[buffer(0)]],device const float4* water [[buffer(2)]],constant BuoyPose& b [[buffer(3)]],constant uint& which [[buffer(5)]],texture2d<half> light [[texture(0)]]){
    const float3 r=fract(sin(float3(i)*float3(12.99,78.23,37.72)+b.flag.w)*float3(4375.5,2371.3,1931.7));const float h=b.more.x,turn=12.5663706*(float(i)/70.+.05*r.x),out=1.1+2.4*r.y,up=3.6+4.6*r.z;const float2 dir=float2(cos(turn),sin(turn));
    const float high=up*h-7.5*h*h;const float2 c=cardCorner(v)*2.-1.;const float z=b.at.z;float3 eye=float3(b.at.x+dir.x*(.85+out*h)*z,water[which].x-p.eye+high*z,b.at.y+dir.y*(.85+out*h)*z);const Lighting E=incidentAt(light,eye,p);
    const float size=(.045+.10*r.x*r.x)*(1.+.8*h)*z;const float2 way=normalize(float2(dir.x*out,up-15.*h)+1e-4);const float2 s=way*c.y*size*2.1+float2(-way.y,way.x)*c.x*size;eye.xy+=s;return {projectHull(eye,p),c,(high>-.1?1.f:0.f)*(1.-smoothstep(.55,1.05,h)),half3(E.sun,E.ambient,E.veil)};
}
fragment half4 buoyDropF(BuoyDrop a [[stage_in]],constant Params& p [[buffer(0)]]){
    const float d=1.-smoothstep(.25,1.,length(a.q));if(d*a.show<.01)discard_fragment();const Lighting E={float(a.light.x),float(a.light.y),float(a.light.z)};return half4(half3(sceneLight(whiteWater(E,.8,.9),p)),half(.80*d*a.show));
}
// 夜里：灯周围一小团晕，水面上淡淡一片亮
struct BuoyGlow {float4 clip [[position]];float2 q;float power;uint part [[flat]];};
vertex BuoyGlow buoyGlowV(uint v [[vertex_id]],constant Params& p [[buffer(0)]],device const float4* water [[buffer(2)]],constant BuoyPose& b [[buffer(3)]],constant uint& which [[buffer(5)]]){
    const float2 c=cardCorner(v%6u)*2.-1.;const uint part=v/6u;const float on=lampsOn(p)*(.9+.1*sin(p.t*8.7+b.flag.w)*sin(p.t*5.1))*(b.at.w<-2.?0.:1.),z=b.at.z,far=b.lean.w;
    float3 eye;if(part==0u){eye=buoyPut(float3(-.52*far,1.2+2.5*far,0.),b,water[which],p);eye*=1.-.6*z/max(length(eye),z);eye.xy+=c*1.5*far*z;}else{eye=float3(b.at.x+c.x*6.*z,water[which].x-p.eye+.25*z,b.at.y+c.y*6.*z);}
    return {projectHull(eye,p),c,on,part};
}
fragment half4 buoyGlowF(BuoyGlow a [[stage_in]]){
    const float r=length(a.q),k=saturate(1.-r);const float3 warm=float3(1.,.52,.17);return half4(half3(a.part==0u?(warm*.40*pow(k,2.6)+float3(1.,.80,.46)*.75*smoothstep(.16,.05,r))*a.power:warm*.16*pow(k,1.8)*a.power),0.h);
}
