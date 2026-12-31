// 玩家捏的船：顶点怎么动（帆、桨、舵、翅膀、明轮、旗），冒的烟和火。船身后半段的着色和别的船同一套（vessel.inc），材质在 stuff.metal.inc
// 顶点缓冲最前头是帆、旗的表，四个一组（build.cpp 的 sail、flag）
struct ForgeSail{float3 a,b,c,d;float pivot,belly,brace,phase;int kind,order;float2 e;int mast;};      // mast：海战里断桅的哪一组，-1 不跟桅倒
inline ForgeSail forgeSail(device const HullPoint* h,int id){device const HullPoint* t=h+4*id;return {t[0].pos,t[1].pos,t[2].pos,t[3].pos,t[0].uv.x,t[0].uv.y,t[1].uv.y,t[3].uv.y,int(t[1].uv.x+.5),int(t[3].uv.x+.5)&7,t[2].uv,(int(t[3].uv.x+.5)>>3)-1};}
inline bool forgeStill(constant Params& p){return formRow(p,3).z>.5;}
inline float forgeSet(thread const ForgeSail& s,constant Params& p){const float open=saturate(formRow(p,3).w);return saturate(open*(1.+.35*float(s.order))-.35*float(s.order)*(1.-open)*2.);}
// 平铺时一点在哪儿：和 build.cpp 的 Sheet::flat 一模一样，改一处要改两处。open 张开几成，up 翅膀往上抬多少
float3 forgeFlat(float2 st,thread const ForgeSail& s,float open,float up){
 const float u=st.x,v=st.y;if(s.kind<4)return mix(mix(s.a,s.b,u),mix(s.c,s.d,u),v);
 if(s.kind==4){const float sc=1.-s.e.x*pow(max(0.f,sin(M_PI_F*(u*s.b.z-floor(u*s.b.z+1e-4)))),.8f),side=1.-abs(2.*u-1.),r=s.b.x*mix(sc*(1.-s.e.y*side*side),.05f,v),q=(2.*u-1.)*s.b.y*open;return s.a+float3(0,r*cos(q),r*sin(q));}
 const float sc=1.-s.e.x*pow(max(0.f,sin(M_PI_F*(u*5.-floor(u*5.+1e-4)))),.8f),L=s.b.x*(1.-.45*u)*sc,r=L*(1.-.96*v),q=mix(1.15f,mix(-.22f,1.38f,u)+.40f*s.b.y*(1.-u*.4),open),f=s.e.y+up*(1.-.35*r/s.b.x);
 return s.a+float3(-r*sin(q),r*cos(q)*sin(f)+s.b.x*.16*sin(M_PI_F*.8*r/s.b.x),s.b.z*r*cos(q)*cos(f));}
float3 forgeTurn(float3 P,thread const ForgeSail& s,constant Params& p){
 if(s.kind==5)return P;
 const float still=forgeStill(p)?1.:0.,b=s.kind==0||s.kind==4?mix(clamp(p.brace.x,-.62f,.62f),-.30f*clamp(2.5f*sin(2.f*p.yaw),-1.f,1.f),still):s.kind==1||s.kind==3?mix(clamp(p.brace.y,-.60f,.60f)*.8f,-.10f,still):mix(clamp(p.brace.x,-.6f,.6f)*.5f,-.06f,still);
 P.xz=float2(s.pivot,0)+swing(P.xz-float2(s.pivot,0),b*s.brace-(s.mast<0||still>0.||(s.kind==2&&all(s.c==s.d))?0.:p.fend107[s.mast]));return P;      // 末一项：两船挨着时桁让开，转角在 fend107.inc 里算，照每组桅给
}
float3 forgeCloth(float2 st,thread const ForgeSail& s,constant Params& p){
 if(s.kind==5){const bool still=forgeStill(p);const float t=p.t/.82,open=saturate(formRow(p,49).w),beat=still?0.:s.brace*sin(1.75*t+s.a.x*.25)+.12*s.brace*sin(3.5*t);float3 P=forgeFlat(st,s,mix(.10f,1.f,open),beat+(1.-open)*.55);P.y-=s.belly*sin(M_PI_F*fract(st.x*5.))*sin(M_PI_F*saturate(1.-st.y))*(.7+(still?0.:.3*sin(2.1*t-3.*st.x)));return P;}
 const float u=st.x,v=st.y,set=forgeSet(s,p),t=p.t/.82;const float3 head=mix(s.a,s.b,u),foot=mix(s.c,s.d,u),rest=mix(head,foot,v);
 const bool still=forgeStill(p);const float fill=still?.80:clamp(abs(s.kind==0?p.pressure.x:p.pressure.y),.10f,1.f),gust=still?0.:.07*sin(2.3*t+s.phase+3.*u)+.04*sin(5.1*t+s.phase*1.7-6.*v+4.*u);
 if(s.kind==4){float3 P=forgeFlat(st,s,mix(.05f,1.f,set),0);const float w=saturate(1.-v);P.x+=set*(fill+gust)*s.belly*(sin(M_PI_F*.5*w)*.8+.35*w*abs(sin(M_PI_F*u*s.b.z)));return forgeTurn(P,s,p);}
 if(s.kind==3){const float3 h=mix(foot+float3(0,.10*s.belly,0),head,set),q=mix(h,foot,v);const float dir=still?1.:clamp(p.fill.w*7.f,-1.f,1.f),puff=abs(sin(M_PI_F*v*s.e.x));const float lean=dir<0.?.12+.88*smoothstep(.04,.42,abs(q.x-s.pivot)/max(.1f,abs(s.d.x-s.c.x))):1.;float3 P=q;P.z+=lean*dir*s.belly*(fill+gust)*sin(M_PI_F*min(1.f,.08f+.92f*u))*(.45+.42*puff)*mix(.35f,1.f,set)+(1.-set)*.5*s.belly*puff;return forgeTurn(P,s,p);}
 float3 P=mix(head,rest,set);const float side=sin(M_PI_F*saturate(u));
 if(s.kind==0){
  const float down=1.-pow(1.-v,2.1f);const float bag=s.belly*set*(fill+gust)*(down*(.30+.70*pow(side,.75f))*(1.-.42*v*v)-.0f);
  P.x+=bag;P.y+=set*side*v*v*v*length(foot-head)*.115;P.z*=1.-.045*set*fill*sin(M_PI_F*v);
  const float loose=(1.-set);P.x+=loose*.10*(1.+cos(u*50.))*sin(M_PI_F*v);P.y-=loose*(.10+.06*cos(u*50.))*sin(M_PI_F*v);
 }else{
  const float dir=still?1.:clamp(p.fill.w*7.f,-1.f,1.f);const float bag=s.belly*set*(fill+gust)*side*sin(M_PI_F*min(1.f,.10f+.90f*v))*(1.-.25*v);
  P.z+=dir*bag+(s.kind==1&&dir<0.?-.18*bag:0.);P.y-=(1.-set)*.12*sin(M_PI_F*v);
 }
 // 收起来的布捆在桁下：一卷，隔一段被绳子勒细
 const float roll=1.-smoothstep(0.f,.22f,set);if(roll>0.){const float r=roll*(.13+.15*pow(abs(sin(M_PI_F*u*7.)),.6f))*(.55+.45*side)/formRow(p,1).z,a=2.*M_PI_F*v;if(s.kind==0)P+=float3(r*cos(a),-r*(1.+sin(a))*.9,0);else P+=float3(0,-r*(1.+sin(a))*.8,r*cos(a));}
 return forgeTurn(P,s,p);
}
// 手绘的那幅画落在这张布的哪儿。画布是 0..1 见方；从背面看过去就左右翻过来，免得字是反的
float2 forgePicture(float2 st,float3 P,float3 at,float set,thread const ForgeSail& s,constant Params& p,device const Pose& q){
 const int kind=int(formRow(p,49).x+.5),mode=kind==4?0:kind-1;float2 g,size;float3 along=float3(0,0,1);
 if(s.kind==0){const float w=.5*(abs(s.b.z-s.a.z)+abs(s.d.z-s.c.z)),h=length(.5*(s.a+s.b)-.5*(s.c+s.d));size=float2(w,h);g=float2(mix(mix(s.a.z,s.b.z,st.x),mix(s.c.z,s.d.z,st.x),st.y)/w+.5,st.y);if(mode==2&&s.e.y>1.5){g.y=(s.e.y-1.-float(s.order)+g.y)/s.e.y;g.x=(g.x-.5)*pow(.76f,float(s.order))+.5;size=0;}}
 else if(s.kind==4){const float3 f=forgeFlat(st,s,1,0)-s.a;const float a=min(s.b.y,1.5708f),w=2.*s.b.x*sin(a),k=s.e.y>0.?.44:.80;size=float2(w,s.b.x);g=float2(f.z/w+.5,1.-f.y/s.b.x);if(mode!=1){g=float2(f.z,s.b.x*(s.e.y>0.?.35:.52)-f.y)/(s.b.x*k)+.5;size=0;}}
 else if(s.kind==5){const float3 f=forgeFlat(st,s,1,0)-s.a;size=float2(s.b.x*1.1,s.b.x);g=float2(.5-f.x/size.x-.25,1.-abs(f.z)/size.y);along=float3(-1,0,0);}
 else{const float3 lo=min(min(s.a,s.b),min(s.c,s.d)),hi=max(max(s.a,s.b),max(s.c,s.d)),f=forgeFlat(st,s,1,0);size=(hi-lo).xy;g=float2(f.x-lo.x,hi.y-f.y)/size;along=float3(1,0,0);
  if(s.kind!=3){const float3 mid=(s.a+s.b+s.c)/3.;const float r=.62*min(size.x,size.y);g=mode==1?g:(float2(f.x-mid.x,mid.y-f.y)/r+.5);size=0;}}
 if(mode==0&&size.x>0.){const float m=min(size.x,size.y)*.94;g=(g-.5)*size/m+.5;}
 const float3 w=along.x*q.a+along.z*q.c,o=q.o+p.scale*at;if(w.x*o.z<w.z*o.x)g.x=1.-g.x;return g;}
HullV forgeObject(device const HullPoint* H,uint id,constant Params& p,device const Pose& q,thread half3& smoothN){
 const HullPoint h=H[id];float3 P=h.pos;float2 uv=h.uv;const uint joint=kin108==1u?0u:h.shade>>28;uint m=(h.shade>>24)&15u;half3 pleat=0;smoothN=0;
 int stick=-1;float foot=h.pos.x;                             // 跟哪组桅倒，桅脚在哪
 const float3 c=float3((h.shade>>16)&255,(h.shade>>8)&255,h.shade&255)/255.;const float t=p.t/.82;const bool still=forgeStill(p);uint mark=0;float2 art=0;
 if(joint==1u){
  const int k=keyOf(floor((uv.y+3.5)/8.),63);const ForgeSail s=forgeSail(H,k);stick=s.mast;foot=s.pivot;uv.y-=8.*k;const float set=forgeSet(s,p);P=forgeCloth(uv,s,p);
  const float2 e=float2(.03,0);const float3 a=forgeCloth(saturate(uv+e),s,p)-forgeCloth(saturate(uv-e),s,p),b=forgeCloth(saturate(uv+e.yx),s,p)-forgeCloth(saturate(uv-e.yx),s,p),n=cross(a,b);const float l=dot(n,n);if(l>1e-9)smoothN=half3((q.a*n.x+q.b*n.y+q.c*n.z)*rsqrt(l));
  pleat=half3(half(uv.x),half(-max(.02f,uv.y*set)-.02f),half(1.-set));if(s.kind==0)uv.y=1.-set+uv.y*set;m|=uint(k%3)<<7;
  if(formRow(p,49).x>.5&&s.kind!=5&&H[4*k].shade==0u){      // 表头那一格记着 1 的，这面帆不画徽
   mark=1u<<20;art=forgePicture(h.uv-float2(0,8.*k),P,P.x*q.a+P.y*q.b+P.z*q.c,set,s,p,q);}
  if(s.kind==4){const float3 f=forgeFlat(h.uv-float2(0,8.*k),s,1,0)-s.a;uv=float2(f.z/(2.*s.b.x)+.5,1.-f.y/s.b.x);}      // 扇面的布纹横平竖直，不跟着扇骨散开
 }else if(joint==2u){const ForgeSail s=forgeSail(H,keyOf(uv.x+.5,63));stick=s.mast;foot=s.pivot;P=forgeTurn(P,s,p);uv=0;
 }else if(joint==9u){stick=int(uv.x+.5);uv=m==13u?float2(0,-7000.):float2(0);
 }else if(joint==3u){
  const int g=keyOf(uv.y+.5,255);const ForgeSail s=forgeSail(H,g/4);stick=s.mast;foot=s.pivot;const int k=g%4;const float2 st=float2(k==1||k==3?1.:0.,k>1?1.:0.);const float3 rest=k==0?s.a:k==1?s.b:k==2?s.c:s.d;P+=(forgeCloth(st,s,p)-rest)*uv.x;P.y-=.12*sin(M_PI_F*uv.x)*(k>1?.6:.25);
 }else if(joint==4u){
  const float z=floor(uv.y),pz=z/64.*(P.z<0.?-1.:1.),py=(uv.y-z)*32.-8.;const float3 o=float3(uv.x,py,pz);const float side=sign(pz),way=still?0.:saturate(formRow(p,1).w),beat=1.9*t;
  const float swingA=mix(.10,.36*sin(beat),way),lift=mix(.10,.10-.17*cos(beat),way);float3 d=P-o;const float ca=cos(lift*side),sa=sin(lift*side);d.yz=float2(ca*d.y+sa*d.z,-sa*d.y+ca*d.z);d.xz=swing(d.xz,swingA*side);P=o+d;uv=0;
 }else if(joint==5u){
  {device const HullPoint* on=H+4*keyOf(floor((uv.y+3.5)/8.),63)+1;stick=int(on->pos.x+.5)-1;foot=on->pos.y;}      // 插在哪组桅顶，桅倒旗也倒
  const int k=keyOf(floor((uv.y+3.5)/8.),63);uv.y-=8.*k;device const HullPoint* s=H+4*k;const float3 top=s[0].pos;const float2 size=s[0].uv;const float2 way=still?normalize(float2(-1.,.25)):normalize(p.flow.xy+float2(1e-4,0));const float u=uv.x,w=u*(1.-.16*u),x=t*9.-7.5*u+uv.y*1.1;
  P=top+float3(way.x,0,way.y)*(size.x*w)+float3(-way.y,0,way.x)*(.16*size.x*u*sin(x));P.y-=size.y*(uv.y*(1.-.25*u)+.125*u)+.10*size.x*u*u+.05*size.x*u*cos(x*.8);
  if(formRow(p,49).x>.5&&formRow(p,49).y>.5){mark=1u<<20;const float a=size.x/max(.01f,size.y),m0=min(1.f,a)*.98;art=(uv-.5)*float2(a,1)/m0+.5;const float3 d=way.x*q.a+way.y*q.c,o=q.o+p.scale*(P.x*q.a+P.y*q.b+P.z*q.c);if(d.x*o.z<d.z*o.x)art.x=1.-art.x;}
  pleat=half3(half(u),half(-uv.y-.02f),0);m=4u;
 }else if(joint==7u){                                       // 钉在布上的骨
  const int k=keyOf(floor((uv.y+3.5)/8.),63);const float2 st=uv-float2(0,8.*k);const ForgeSail s=forgeSail(H,k);P=forgeCloth(st,s,p)+(P-forgeFlat(st,s,1,0));uv=0;
 }else if(joint==8u){P.xy=uv+swing(P.xy-uv,still?.13f:1.15f*t*(.35+saturate(formRow(p,1).w)));uv=0;      // 明轮
 }else if(joint==6u){const float x=formRow(p,0).x-formRow(p,3).y*0.;P.xz=float2(x,0)+swing(P.xz-float2(x,0),still?.0f:-p.brace.w);uv=0;}
 if(m==12u&&joint>=2u&&joint<=9u&&joint!=5u){m=13u;uv=float2(0,-10200.f-600.f*float(h.shade&15u)-255.f);pleat=0;}      // 会动的硬件（帆桁、舵、桨）换了料：料号放在颜色末四位里，朝向现算
 else if(uv.y<carvedMark){pleat=carvedNormal(uv,m);pleat=half3(q.a*pleat.x+q.b*pleat.y+q.c*pleat.z);}
#ifdef DUEL_DAMAGE
 if(p.battery50.w>0.){                                       // 断桅绕着桅脚倒，断开的船身各走各的；倒了的帆烧着、破着，照三组桅记
  if(stick>=0){const float hinge=forgeSheer(foot,p)+.12,a=p.rig51[stick],cr=cos(a),sr=sin(a);if(joint!=9u||h.pos.y>hinge){const float y=P.y-hinge,z=P.z;P.y=hinge+cr*y+sr*z;P.z=-sr*y+cr*z;}if(joint==1u)m|=(1u+uint(stick))<<10u;}
  if(h.uv.y<1900.||joint!=0u)P=section52(P,hullBand52(stick>=0?foot:h.pos.x,p.fracture52),p);
 }
#endif
 const float roll=formRow(p,1).y;float3 T=P;if(roll!=0.){const float cr=cos(roll),sr=sin(roll),y=P.y-formRow(p,0).z;T.y=formRow(p,0).z+cr*y-sr*P.z;T.z=sr*y+cr*P.z;}
 const float3 R=T.x*q.a+T.y*q.b+T.z*q.c;HullV o={float4(0),P,R,c,uv,m|mark,pleat};o.art=art;return o;
}
// 值更的人：姿势照底船那套算好了，这里把每个人连同手里的东西整个搬到自己甲板上站得住的一处。spots：x、甲板高、z、人放大几倍（底船和这条船一格合的米数不一样）
kernel void forgeWatch(device Bone* bones [[buffer(8)]],constant float4* spots [[buffer(9)]],uint id [[thread_position_in_grid]]){
 device Bone* b=bones+id*joints;const float4 to=spots[id];const float3 root=b[0].o;const float low=min(b[12].o.y,b[13].o.y)-.108f;      // 只认两只脚（crew.inc 里脚踝离甲板 .108）：索、舵、海图也记在这些格子里，拿它们的最低处当脚底，人会悬在半空
 const float3 from=float3(root.x,low,root.z);for(uint j=0;j<joints;j++){b[j].x*=to.w;b[j].y*=to.w;b[j].z*=to.w;b[j].o=to.xyz+(b[j].o-from)*to.w;}
 if(id>=2u&&id<=5u){const float4 mast=spots[8u+id];if(mast.w>0.)b[16]=segment(b[16].o,mast.xyz,float3(1,0,0));else for(uint j=14u;j<17u;j++)b[j]={float3(0),float3(0),float3(0),b[j].o};}      // 原来通到底船的帆上，换到自己的桅
}
#define FORGE_IN uint id [[vertex_id]],constant Params& p [[buffer(0)]],device const HullPoint* h [[buffer(1)]],device const Pose& q [[buffer(2)]] SEAT_IN
#ifdef PLAIN_SEAT
HullV forgeSeated(device const HullPoint* h,uint id,constant Params& p,device const Pose& q,thread half3& n,float3 at){HullV o=forgeObject(h,id,p,q,n);o.rel=at;return o;}
#define FORGED forgeSeated(h,id,p,q,n,float3(seat[id]))
kernel void forgeSeat(constant Params& p [[buffer(0)]],device const HullPoint* h [[buffer(1)]],device const Pose& q [[buffer(2)]],device packed_float3* seat [[buffer(13)]],uint id [[thread_position_in_grid]]){half3 n;seat[id]=forgeObject(h,id,p,q,n).rel;}
#else
#define FORGED forgeObject(h,id,p,q,n)
#endif
vertex HullV forgeV(FORGE_IN){half3 n;HullV o=FORGED;o.canvasNormal=n;o.screen=projectHull(q.o+o.rel*p.scale,p);return o;}
vertex HullV forgeMirrorV(FORGE_IN){half3 n;HullV o=FORGED;float3 at=q.o+o.rel*p.scale;at.y=-2*p.eye-at.y;o.screen=projectHull(at,p);return o;}
vertex float4 forgeCastV(FORGE_IN){half3 n;return float4(lightSpace(FORGED.rel,sunDir(p)),1.);}
vertex LayerV44 forgeLayerV(FORGE_IN){half3 n;HullV o=FORGED;o.kind&=0xfffffu;return projectLayer44(o,p,q);}
#ifdef DUEL_DAMAGE
vertex HullV forgeCastV51(FORGE_IN){half3 n;HullV o=FORGED;o.screen=float4(lightSpace(o.rel,sunDir(p)),1.);return o;}
vertex HullV forgeSubmergedV(FORGE_IN){half3 n;HullV o=FORGED;o.screen=projectHull(q.o+p.scale*o.rel,p);return o;}
vertex Touch88 forgeTouchV(FORGE_IN,constant Params& lead [[buffer(10)]],constant Pool85& g [[buffer(11)]],texture2d_array<half> dis [[texture(0)]]){half3 n;const HullV v=FORGED;return touched88(v,h[id].pos,p,q,lead,g,dis);}
#endif
// —— 烟、火、流萤：一处一把小片，年纪从时间里算，不存状态 ——
struct ForgePuff{float4 at,dir,ink;};                                    // at.w 哪一种，dir.w 多大
struct FumeV{float4 pos [[position]];float2 at;half4 tone;float age,seed;int kind [[flat]];half4 mist;};      // mist：蒙多厚的雾、雾什么颜色，和船身一个算法
constexpr constant int forgeMotes=36;
inline float fumeHash(float n){return fract(sin(n*127.1+311.7)*43758.5453);}
vertex FumeV forgeFumeV(uint v [[vertex_id]],uint i [[instance_id]],constant Params& p [[buffer(0)]],constant ForgePuff* puffs [[buffer(1)]],device const Pose& q [[buffer(2)]]){
 const ForgePuff f=puffs[i/forgeMotes];const int kind=int(f.at.w+.5),j=int(i%forgeMotes);const float m=1./formRow(p,1).z,t=p.t/.82+11.*fumeHash(float(i/forgeMotes)),seed=fumeHash(float(i)*1.31+3.);const bool still=forgeStill(p);
 const float life=kind==0?.95:kind==1?.85:kind==2?6.5:kind==3?7.:3.6,x=t/life+float(j)/forgeMotes,age=fract(x),lap=floor(x),a=fumeHash(seed*91.+lap),b=fumeHash(seed*37.+lap*1.7),c=fumeHash(seed*11.+lap*2.3);
 const float3 d=f.dir.xyz,s=normalize(cross(d,abs(d.y)>.9?float3(1,0,0):float3(0,1,0))),u=cross(s,d);const float w=f.dir.w*m,speed=still?.25:1.;float3 P=f.at.xyz;float r=0,k=1;
 const float2 jig=float2(cos(6.283*a),sin(6.283*a))*sqrt(b);
 if(kind==0){P+=float3(0,1,0)*age*w*1.7+float3(jig.x,0,jig.y)*w*.20*(1.-.75*age)+float3(-.55*speed*age*age,0,.10*sin(9.*t+6.*a)*age)*w;r=w*mix(.42f,.10f,age)*(.7+.5*c);k=smoothstep(0.,.12,age)*(1.-age);}
 else if(kind==1){P+=d*w*(6.5*age-1.6*age*age)+(s*jig.x+u*jig.y)*w*(.08+.95*age)+float3(0,.9*age*age*w,0);r=w*mix(.34f,1.55f,age)*(.75+.5*c);k=smoothstep(0.,.03,age)*pow(1.-age,.95f)*(.80+.20*sin(t*2.3));}
 else if(kind==2){const float rise=1.-exp(-1.7*age);P+=d*w*2.6*rise+float3(-speed*age*(4.2+3.*age),1.7*rise+1.1*age,.5*sin(2.*a+3.*age))*w*1.15+float3(jig.x,.6*(c-.5),jig.y)*w*(.16+1.15*age);r=w*mix(.42f,2.1f,sqrt(age))*(.75+.5*b);k=smoothstep(0.,.05,age)*pow(1.-age,1.25f)*.62;}
 else if(kind==3){const float g=6.283*(a+.12*t*(b-.5));P+=float3(cos(g)*1.7*c,1.5*(b-.35)+.35*sin(t*(.6+a)+6.*c),sin(g)*1.7*c)*w*1.3;r=w*.13*(.6+.8*b);k=sin(3.1416*age)*(.45+.55*sin(t*(2.+3.*a)+9.*c));if(j==0){P=f.at.xyz;r=w*.62;k=.9;}}
 else{P+=float3(-age*(still?2.2:8.5),.25*sin(5.*age-2.2*t+3.*a)*age+.10*(b-.5),.42*sin(3.6*age-1.6*t)*age+(c-.5)*.30*(1.+age))*w*1.25;r=w*mix(.46f,.07f,age)*(.55+.7*b);k=pow(1.-age,1.2f)*smoothstep(0.,.03,age);}
 const float2 e=float2(v&1,v>>1)*2.-1.;const float spin=6.283*c+(kind==2?.5*age:0.);const float2 o=kind==2||kind<2?float2(e.x*cos(spin)-e.y*sin(spin),e.x*sin(spin)+e.y*cos(spin)):e;
 const float roll=formRow(p,1).y;if(roll!=0.){const float cr=cos(roll),sr=sin(roll),y=P.y-formRow(p,0).z;P.yz=float2(formRow(p,0).z+cr*y-sr*P.z,sr*y+cr*P.z);}
 float3 at=q.o+p.scale*(P.x*q.a+P.y*q.b+P.z*q.c);at.xy+=o*r*p.scale;at-=normalize(at)*r*.5*p.scale;const float veil=still?0.:shipHaze45(length(at),at.y+p.eye,p.overcast,p);return {projectHull(at,p),e,half4(half3(f.ink.rgb),half(k)),age,seed,kind,half4(half3(shoulder(shipVeil45(normalize(-at),sunDir(p),p))),half(veil))};}
fragment half4 forgeFumeF(FumeV v [[stage_in]],constant Params& p [[buffer(0)]]){
 const float d=length(v.at);if(d>=1.)discard_fragment();const float3 ink=float3(v.tone.rgb);const float day=p.drydock?1.:p.skyTime.y;
 if(v.kind==2){const float n=iceSoft(float3(v.at*1.6+v.seed*17.,v.age*1.4+v.seed*5.)),a=float(v.tone.a)*smoothstep(1.,.25,d+.55*(n-.5))*.9;const float lit=.55+.45*saturate(.5+.55*(v.at.y*-1.+.4*v.at.x)+.6*(n-.5));const float3 c=mix(ink,float3(.62),.45*v.age)*lit*mix(.10f,1.05f,day);return half4(mix(half3(c),v.mist.rgb,v.mist.a)*half(a),half(a));}
 float body=exp(-3.4*d*d)*(1.-smoothstep(.8,1.,d));if(v.kind<2){const float n=iceSoft(float3(v.at*2.1+v.seed*23.,v.age*4.+v.seed*3.));body*=smoothstep(.18,.62,n+.35*(1.-d));}
 const float heat=float(v.tone.a)*body;if(v.kind<2){const float a=saturate(heat*2.1),hot=saturate(1.5*heat+.55*(1.-v.age)-.45);const float3 c=mix(mix(ink*.50,ink,saturate(a*1.2)),mix(ink,float3(1.,.95,.72),.88),hot)*a*1.12;const half cover=half(a*mix(.45f,.85f,day));return half4(mix(half3(c),v.mist.rgb*cover,v.mist.a),cover);}      // 火：白天也要压得住天，不能只往上加光
 const float hot=saturate(heat*.9);const float3 c=mix(ink*(v.kind<2?mix(.55f,1.f,hot):1.f),mix(ink,float3(1.,.97,.86),.82),hot*hot)*heat*(v.kind<2?1.25:1.);const half cover=half(heat*(v.kind<2?.55:.18)*mix(.6f,1.f,day));return half4(mix(half3(c),v.mist.rgb*cover,v.mist.a),cover);}
#ifndef DUEL_DAMAGE
// —— 船台：场地是一张画，地上有影子、枕木、撑木 ——
struct ForgeYardV{float4 pos [[position]];float2 at;};
vertex ForgeYardV forgeYardV(uint v [[vertex_id]],constant float4& f [[buffer(0)]]){const float2 k=float2(v&1,v>>1)*2.-1.;return {float4(k,.99999,1),float2(.5)+k*float2(.5,-.5)*f.xy+f.zw};}
fragment half4 forgeYardF(ForgeYardV v [[stage_in]],texture2d<half> art [[texture(0)]],constant float4& tone [[buffer(0)]]){constexpr sampler s(coord::normalized,address::mirrored_repeat,filter::linear,mip_filter::linear);return half4(art.sample(s,v.at).rgb*half3(tone.rgb),1);}
vertex ForgeYardV forgeGroundV(uint v [[vertex_id]],constant Params& p [[buffer(0)]],constant float4* hull [[buffer(1)]],device const Pose& q [[buffer(2)]]){const float2 k=float2(v&1,v>>1)*2.-1.;const float4 h=hull[0];const float2 at=float2(h.x+k.x*h.y*1.6,k.y*(h.z*2.2+5.));return {projectHull(q.o+p.scale*(q.a*at.x+q.b*h.w+q.c*at.y),p),at};}
fragment half4 forgeGroundF(ForgeYardV v [[stage_in]],constant float4* hull [[buffer(1)]]){const float4 h=hull[0];const float2 d=float2((v.at.x-h.x)/h.y,v.at.y/(h.z*1.15)),e=float2(d.x*1.04,v.at.y/(h.z*.45));const float a=clamp(.40*exp(-1.9*dot(d*d,float2(d.x*d.x*2.2,1.)))+.36*exp(-1.6*dot(e*e,float2(e.x*e.x*2.6,1.))),0.,.62)*(1.-smoothstep(1.05,1.6,abs(d.x)))*(1.-smoothstep(1.2,2.,abs(d.y)));return half4(half3(.115,.079,.048)*a,a);}
struct ForgeBeam{float4 a,b,wide;};struct ForgeBeamV{float4 pos [[position]];float3 at,n,tone;};
vertex ForgeBeamV forgeBeamV(uint v [[vertex_id]],uint j [[instance_id]],constant Params& p [[buffer(0)]],constant ForgeBeam* beams [[buffer(1)]],device const Pose& q [[buffer(2)]]){
 const ForgeBeam b=beams[j];const float3 u=normalize(b.b.xyz-b.a.xyz),s=abs(u.x)>.9?float3(0,1,0):float3(1,0,0),w=normalize(cross(u,s)),r=cross(w,u);const uint face=v/6,axis=face/2;constexpr float2 K[6]={{-1,-1},{1,-1},{1,1},{1,1},{-1,1},{-1,-1}};const float2 k=K[v%6];const float side=face&1?1.:-1.;const float3 c=axis==0?float3(side,k):axis==1?float3(k.x,side,k.y):float3(k,side),L=b.b.xyz-b.a.xyz;
 const float3 P=.5*(b.a.xyz+b.b.xyz)+.5*(L*c.x+r*b.wide.x*c.y+w*b.wide.y*c.z),n=axis==0?u*side:axis==1?r*side:w*side;return {projectHull(q.o+p.scale*(q.a*P.x+q.b*P.y+q.c*P.z),p),float3((c.x*.5+.5)*length(L),c.y*b.wide.x,c.z*b.wide.y),q.a*n.x+q.b*n.y+q.c*n.z,float3(b.wide.z,axis==0?1.:0.,float(j))};}
fragment half4 forgeBeamF(ForgeBeamV v [[stage_in]],constant float3& sun [[buffer(1)]]){const float across=v.tone.y>.5?v.at.y:abs(v.at.y)+abs(v.at.z)*.7,grain=.5+.5*sin(across*34.+sin(v.at.x*1.7+v.tone.z*2.4)*1.6+v.tone.z*5.1),lit=.50+.55*max(0.,dot(normalize(v.n),sun));return half4(half3(float3(.66,.53,.37)*v.tone.x*lit*(.86+.18*grain)*(v.tone.y>.5?.82:1.)),1);}
// 把手：一颗铜钉，正抓着的亮一圈；手指划过的一道是一串小圆点
struct DabV{float4 pos [[position]];float2 at;float look [[flat]];};
vertex DabV forgeDabV(uint v [[vertex_id]],uint i [[instance_id]],device const float4* d [[buffer(0)]],constant float& ratio [[buffer(1)]]){const float2 k=float2(v&1,v>>1)*2.-1.;const float4 q=d[i];return {float4((q.x*2.-1.)+k.x*q.z*2.*ratio*1.35,(1.-q.y*2.)-k.y*q.z*2.*1.35,0,1),k*1.35,q.w};}
fragment half4 forgeDabF(DabV v [[stage_in]]){
 const float r=length(v.at),w=fwidth(r);if(v.look>2.5)return half4(half3(1.,.84,.47),1)*half(.85*(1.-smoothstep(1.-w,1.f+w,r)));
 const float in=1.-smoothstep(1.-w,1.f+w,r),shade=.5*(1.-smoothstep(.9,1.35,length(v.at-float2(0,.12))));const float g=saturate(length(v.at-float2(-.28,-.34))/1.25);float3 c=mix(float3(.984,.886,.627),float3(.773,.553,.208),smoothstep(0.,.55,g));c=mix(c,float3(.435,.278,.090),smoothstep(.55,1.,g));
 const float rim=smoothstep(.80,.90,r);c=mix(c,v.look>.5&&v.look<1.5?float3(1.,.95,.80):float3(.23,.14,.05),rim*(v.look>.5&&v.look<1.5?1.:.75));return half4(half3(c)*half(in),half(in+shade*(1.-in)));}
#endif
