// 海豚、美人鱼、礁石。at[0..12]：脊柱（船的单位，y 从平海面量起），up：背朝哪边。礁石不弯，at[0] 是它的位置，up[0] 是转角和大小
struct OmenPoint {packed_float3 rest,normal;uchar4 tint;};
struct OmenBody {float4 form,at[13],up[13];};        // form：身长、种类 0 游的 1 不动的、湿、明暗
struct OmenV {float4 screen [[position]];float3 world,normal,rest;half4 tint;float gap,kind;};
vertex OmenV omenBodyV(uint id [[vertex_id]],uint who [[instance_id]],constant Params& p [[buffer(0)]],constant OmenPoint* v [[buffer(1)]],constant OmenBody* bodies [[buffer(2)]],
 texture2d_array<half> dis [[texture(0)]],texture2d<half> trail [[texture(1)]]){
 constant OmenBody& b=bodies[who];float3 q=v[id].rest,n=v[id].normal,P,N;const float s=p.scale;OmenV o;
 float2 mid=b.at[b.form.y>.5?0:6].xz;const float sea=level52(p.focus+mid*s,p,dis,trail)/s;
 if(b.form.y>.5){const float2 c=b.up[0].xy;const float k=b.up[0].z;P=b.at[0].xyz+k*float3(c.x*q.x-c.y*q.z,q.y,c.y*q.x+c.x*q.z);N=float3(c.x*n.x-c.y*n.z,n.y,c.y*n.x+c.x*n.z);}
 else{
   const float x=clamp(q.x,0.,1.)*12.;const int j=min(11,int(x));const float f=x-j,f2=f*f,f3=f2*f;
   const float3 p1=b.at[j].xyz,p2=b.at[j+1].xyz,p0=j?b.at[j-1].xyz:2.*p1-p2,p3=j<11?b.at[j+2].xyz:2.*p2-p1,m1=.5*(p2-p0),m2=.5*(p3-p1);
   const float3 A=(2.*f3-3.*f2+1.)*p1+(f3-2.*f2+f)*m1+(3.*f2-2.*f3)*p2+(f3-f2)*m2,T=normalize((6.*f2-6.*f)*p1+(3.*f2-4.*f+1.)*m1+(6.*f-6.*f2)*p2+(3.*f2-2.*f)*m2);
   float3 U=mix(b.up[j].xyz,b.up[j+1].xyz,f);U=normalize(U-T*dot(U,T));const float3 S=cross(U,T);const float over=q.x-clamp(q.x,0.f,1.f);
   P=A+b.form.x*(U*q.y+S*q.z+T*over);N=T*n.x+U*n.y+S*n.z;
 }
 P.y+=sea;o.world=float3(p.focus.x+P.x*s,P.y*s-p.eye,p.focus.y+P.z*s);o.normal=N;o.rest=q;o.tint=half4(v[id].tint)/255.h;o.gap=P.y-sea;o.kind=b.form.y;
 o.screen=projectHull(o.world,p);return o;
}
static float3 omenLook(float3 R,float3 w,float k,texture2d<half> noise){return w.x*float3(noise.sample(aniso,R.zy*k).rgb)+w.y*float3(noise.sample(aniso,R.xz*k).rgb)+w.z*float3(noise.sample(aniso,R.xy*k).rgb)-.5;}
fragment half4 omenBodyF(OmenV in [[stage_in]],constant Params& p [[buffer(0)]],texture2d<half> noise [[texture(0)]],texture2d<half> light [[texture(1)]],texture2d_array<half> dis [[texture(2)]],texture2d<half> trail [[texture(3)]]){
 const float s=p.scale;const bool rock=in.kind>.5;float3 N=normalize(in.normal),V=normalize(-in.world),L=sunDir(p),dye=float3(in.tint.rgb);dye*=dye*(.45+.55*dye)+.42*(1.-dye);
 const float gap=(in.world.y+p.eye-level52(in.world.xz,p,dis,trail))/s;const float3 R=in.rest;
 float3 g1,g2;
 if(rock){                                        // 三个方向各投一遍，免得立面上拉丝
   const float3 w=pow(abs(N),3.)/dot(pow(abs(N),3.),1.);
   g1=omenLook(R,w,.075,noise);g2=omenLook(R,w,.31,noise);dye*=1.+1.25*g1.x+1.1*g2.y;N=normalize(N+.75*g1.yzx*float3(1.,.6,1.)+.62*g2);
   const float damp=1.-smoothstep(1.4,6.,gap+4.*g1.y);dye*=mix(1.,.52,damp);
 }else{g1=float3(noise.sample(aniso,R.xy*3.+R.z).rgb)-.5;g2=float3(noise.sample(aniso,R.xz*9.+R.y*4.).rgb)-.5;dye*=1.+.16*g1.x;N=normalize(N+.05*g2);}
 Lighting E=incidentAt(light,in.world,p);const float up=saturate(.5+.5*N.y),face=saturate(dot(N,L)),gloss=rock?.55*float(in.tint.a)*(1.-smoothstep(1.5,7.,gap)):float(in.tint.a);
 const float3 sky=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.48+.59*E.ambient),blue=mix(float3(.102,.367,.451),float3(.095,.182,.252),E.veil)*(.41+.58*E.ambient+.26*E.sun),solar=sunlightColor(p)*float3(1.188,1.105,1.047);
 const float ao=mix(.52,1.,smoothstep(-.8,.4,N.y))*(rock?mix(.62,1.,smoothstep(0.,5.,gap+3.*g1.z)):mix(.75,1.,smoothstep(0.,.8,gap)));
 float3 col=illuminate(dye,sky,blue,up,ao,1.,1.,solar*(E.sun*(rock?face:mix(face,saturate((dot(N,L)+.25)/1.25),.35))));
 col+=dye*float3(.10,.19,.20)*E.sun*exp(-.6*max(gap,0.))*saturate(.6-N.y);
 const float3 H=normalize(L+V);const float r2=mix(.30,.030,gloss),NH=saturate(dot(N,H)),den=NH*NH*(r2-1.)+1.,lobe=r2/(den*den)*face,graze=pow(1.-saturate(dot(N,V)),5.);
 col+=solar*E.sun*(.012+.040*gloss)*min(lobe,9.);col+=mix(blue*.6,sky*1.05,smoothstep(-.2,.35,reflect(-V,N).y))*ao*gloss*(.035+.42*graze);
 if(rock){                                        // 浪退下去，白水从石缝里挂下来
   const float wash=.5+.5*sin(1.25*p.t+.21*(R.x+R.z)),reach=1.1+3.4*wash+4.*g1.x,run=smoothstep(.05,.24,float(noise.sample(tile,float2(R.x*.21+R.z*.17,gap*.045+.10*p.t)).r)-.5+.35*g2.x);
   col=mix(col,whiteWater(E,.55,.8),saturate((1.-smoothstep(.55*reach,reach,gap))*(.35+.75*run))*.92);
 }else{const float lace=float(noise.sample(tile,in.world.xz/s*.9+.2*p.t).g);col=mix(col,whiteWater(E,.55,.8),.45*(1.-smoothstep(.02,.10+.14*lace,gap))*smoothstep(.35,.6,lace));}
 col=sceneLight(col,p);return half4(half3(shoulder(mix(col,shipVeil45(V,L,p),shipHaze45(length(in.world),in.world.y+p.eye,p.overcast,p)))),1.h);
}
// 飞沫。一处一处地喷：1 礁上拍起的浪 2 鲸的喷水 3 身子入水 4 龙卷风脚下的水雾 5 气泡破了
struct OmenJet {float4 at,how;};                       // at：xz、离海面多高、种类；how：强弱、过了几秒、水往后退的速度
constant int omenDrops=220;
struct OmenM {float4 screen [[position]];float2 uv,spin;half3 lit;half alpha,soft;};
vertex OmenM omenMistV(uint corner [[vertex_id]],uint id [[instance_id]],constant Params& p [[buffer(0)]],constant OmenJet* jets [[buffer(1)]],texture2d<half> light [[texture(0)]],texture2d_array<half> dis [[texture(1)]],texture2d<half> trail [[texture(2)]]){
 constant OmenJet& j=jets[id/omenDrops];const int k=int(id)%omenDrops;const int kind=int(j.at.w+.5);const float s=p.scale,power=j.how.x;float2 a=omenDice(float2(k,id/omenDrops)),b=omenDice(float2(k+91.,3.)),c=omenDice(float2(k*1.7+5.,11.));
 float3 P=float3(j.at.x,j.at.z,j.at.y);float size=1.,alpha=0.,age=0.;const float2 wind=normalize(p.windSea.xy-p.windSea.zw+1e-4);const float turn=6.2832*a.x;
 if(kind==1){                                     // 每一轮浪拍上来，迎着的那面先炸开
   const float ph=(1.25*j.how.y-1.4*turn)/6.2832+.02*b.x,f=fract(ph);const float2 e=omenDice(float2(floor(ph),k));age=f*5.03-.35*e.x;const float life=1.5+1.5*e.y,u=age/life;
   if(u>0.&&u<1.){const float v=4.+13.*e.x*e.x;P.xz+=float2(cos(turn),sin(turn))*(12.5-3.*e.y+age*(1.5+2.*b.y))+wind*age*2.2;P.y+=v*age-4.9*age*age+.4;size=.8+2.7*u+1.4*e.y;alpha=.62*(1.-u)*smoothstep(0.,.12,u);}
 }else if(kind==2){                                // 一口气喷上去，散成雾，顺风飘走
   age=j.how.y-1.25*a.x;const float life=2.6+2.2*b.x,u=age/life;if(u>0.&&u<1.){const float rise=(9.5+6.5*b.y)*(1.-exp(-2.1*age))/1.35;P.y+=rise-.55*age*age;P.xz+=float2(cos(turn),sin(turn))*(.10+.13*rise)*sqrt(b.y)+wind*(.9*age*age);size=.35+2.3*u+.12*rise;alpha=.060*smoothstep(0.,.05,u)*pow(1.-u,1.2)*(.5+c.y);}
 }else if(kind==3){
   age=j.how.y-.12*a.y;const float life=.55+.75*b.x,u=age/life;if(u>0.&&u<1.){const float v=1.2+4.6*b.y*b.y;P.y+=v*age-4.9*age*age;P.xz+=float2(cos(turn),sin(turn))*(.35+2.6*c.x*age);size=k%5?.030+.050*c.y:.16+.42*u;alpha=(k%5?.85:.20)*(1.-u);}
 }else if(kind==4){
   const float f=fract(j.how.y*(.16+.12*b.x)+a.y);age=0.;const float r=7.+19.*b.y*(.35+.65*f),t=turn+j.how.y*(2.6-1.1*b.y);P.xz+=float2(cos(t),sin(t))*r;P.y+=.5+(5.+17.*c.x*c.x)*f*(1.2-.7*b.y);size=k%4?.35+.9*c.y+1.1*f:1.6+3.6*f;alpha=(k%4?.42:.15)*smoothstep(0.,.18,f)*(1.-smoothstep(.45,1.,f));
 }else{
   const float ph=j.how.y*(.36+.05*(k%4))+(k%9)*.377-.955,beat=floor(ph),f=ph-beat;const int g=k%9;const float2 e=omenDice(float2(beat,g*7.+j.at.z*31.));age=f/.40-.10*a.y;const float2 at=30.*sqrt(e.x)*float2(cos(6.283*e.y),sin(6.283*e.y));const float life=1.1+1.1*b.x,u=age/life;P.y=0.;
   if(u>0.&&u<1.){const float v=3.+8.5*b.y*b.y;P.xz+=float2(j.how.z*at.x-j.how.w*at.y,j.how.w*at.x+j.how.z*at.y)+float2(cos(turn),sin(turn))*(2.8+3.5*c.x*age);P.y+=v*age-4.9*age*age+1.5;size=.45+1.9*u+.8*c.y;alpha=.55*(1.-u);}
 }
 if(kind!=5)P.xz+=j.how.zw*max(age,0.);
 OmenM o;const float2 uv=float2((corner&1u)?1.:-1.,(corner&2u)?1.:-1.);float3 w=float3(p.focus.x+P.x*s,P.y*s-p.eye,p.focus.y+P.z*s);
 if(alpha*power<=.004||P.y<-.4||w.z<11.){o.screen=float4(2.,2.,-1.,1.);o.uv=o.spin=0.;o.lit=0.h;o.alpha=o.soft=0.h;return o;}
 w.y+=level52(p.focus+j.at.xy*s,p,dis,trail);const float px=w.z*1.35/p.height;const float wide=max(size*s,px);alpha*=min(1.,size*s/px);
 Lighting E=incidentAt(light,w,p);const float3 V=normalize(-w);float3 col=whiteWater(E,.45+.45*b.x,.75)*(.86+.22*c.x);col*=1.+.55*E.sun*pow(saturate(dot(V,-sunDir(p))),6.);col=sceneLight(col,p);
 col=shoulder(mix(col,shipVeil45(V,sunDir(p),p),shipHaze45(length(w),w.y+p.eye,p.overcast,p)));
 o.screen=projectHull(w+float3(uv.x,uv.y,0.)*wide,p);o.uv=uv;o.spin=a*7.+uv*.17*(1.+b.x);o.lit=half3(col);o.alpha=half(alpha*power);o.soft=half(kind==3?.35:1.);return o;
}
fragment half4 omenMistF(OmenM in [[stage_in]],texture2d<half> noise [[texture(0)]]){
 const float r=length(in.uv);if(r>1.)discard_fragment();const float n=float(noise.sample(tile,in.spin).r)*.65+float(noise.sample(tile,in.spin*2.7+.3).g)*.55-.6;
 return half4(in.lit,half(saturate(1.-smoothstep(.15,1.,r+1.15*n*float(in.soft))))*in.alpha);
}
// 龙卷风：乌云垂下来一团转着的云墙，从它正中一根水柱直落到海面。云墙和水柱是同一团东西，沿视线一步步累起来，中间没有接缝
struct OmenSpout {float4 at,how;};                     // at：xz、粗细、强弱；how：钟、海图的方向
struct OmenS {float4 screen [[position]];float3 ray;float part [[flat]];};
constant float spoutTall=112.;                         // 云底离海面多高（船的单位，主桅的两倍半）
static float2 spoutLean(float y,float t){const float k=min(1.3,y/spoutTall);return float2(20.*k*k+6.*sin(k*5.+.45*t)*k*(1.2-k*.7),11.*k*sin(k*3.1-.32*t));}
vertex OmenS omenSpoutV(uint corner [[vertex_id]],uint part [[instance_id]],constant Params& p [[buffer(0)]],constant OmenSpout& g [[buffer(1)]]){
 const float s=p.scale;float3 c=float3(p.focus.x+g.at.x*s,-p.eye,p.focus.y+g.at.y*s);const float2 out=normalize(c.xz),side=float2(out.y,-out.x);
 const float front=max(12.,length(c.xz)-(part?30.:200.)*s)/max(1.,length(c.xz)),wide=330.*s/max(1.,length(c.xz)),half_=part?62.:wide<.96?330.*front/sqrt(1.-wide*wide):4000.;float3 w=c;w.xz=c.xz*front+side*((corner&1u)?1.:-1.)*half_*s;w.y=(part?((corner&2u)?spoutTall+26.:-3.):((corner&2u)?spoutTall+240.:spoutTall-40.))*s-p.eye;
 // 前移的薄片要盖住后面那团：上沿抬、下沿压，照着眼睛的高度
 if(!part)w.y=(corner&2u)?max(w.y,900.*s):min(w.y,(spoutTall-40.)*s*front-p.eye);OmenS o;o.screen=projectHull(w,p);o.ray=w;o.part=part;return o;
}
// 云墙：底面中间低、四周高，一圈圈往里卷；越往外越薄，化进天上的乌云
static float spoutCloud(float3 q,float2 lean,float t,texture2d<half> noise,thread float& lit){
 const float2 m=q.xz-lean*(1.-smoothstep(20.,150.,length(q.xz)));const float r=length(m);if(r>320.||q.y<spoutTall-34.)return 0.;
 const float turn=atan2(m.y,m.x)*(1./6.2831853),curl=.16*log(r+9.)-t*2.2/(r+34.);
 const float a=float(noise.sample(tile,float2(turn*2.+curl*2.,r*.0052+.010*t),level(0.)).r)-.5,b=float(noise.sample(tile,float2(turn*5.+curl*6.,r*.016-.013*t+q.y*.004),level(0.)).g)-.5,e=float(noise.sample(tile,m*.011+.03*t,level(0.)).b)-.5;
 const float base=spoutTall-17.*exp(-r*r/1500.)+34.*smoothstep(26.,210.,r)+95.*smoothstep(95.,300.,r)+15.*a+9.*b+7.*e,up=q.y-base,rim=1.-smoothstep(45.,300.,r+120.*a+70.*b);   // 四周越来越薄、越来越高，看不出边
 lit=.30+.75*a+.60*b+.35*e+.34*smoothstep(20.,200.,r)-.010*up;
 return smoothstep(-2.,15.+.12*r,up)*rim*rim*(1.-smoothstep(300.,318.,r))*(1.-smoothstep(60.,215.,up+50.*a));
}
fragment half4 omenSpoutF(OmenS in [[stage_in]],constant Params& p [[buffer(0)]],constant OmenSpout& g [[buffer(1)]],texture2d<half> noise [[texture(0)]],texture2d<half> light [[texture(1)]],texture2d<half> heaven [[texture(2)]]){
 const float s=p.scale;const float3 D=normalize(in.ray),L=sunDir(p),c=float3(p.focus.x+g.at.x*s,-p.eye,p.focus.y+g.at.y*s);const float t=g.how.x,far=length(c.xz),flat_=length(D.xz),jit=fract(52.98*fract(dot(floor(in.screen.xy),float2(.0671,.00584))));
 // 天上的云是什么颜色，云墙就从那颜色里压暗出来
 const float3 up=skyRay(in.screen.xy/float2(p.width,p.height),p);const float2 st=min(skyLook(up,p),float2(9.,.97));const float3 cloudy=float3(heaven.sample(skyRound,st,level(0.)).rgb);const float haze=shipHaze45(far,24.*s,p.overcast,p);
 const float3 dusk=mix(float3(.012,.020,.036),mix(float3(.070,.098,.128),float3(.30,.35,.385),.35*(1.-p.overcast)),p.skyTime.y);
 Lighting E=incidentAt(light,c+float3(0.,p.eye,0.),p);const float3 V=-D;
 if(in.part<.5){
   const float a=max(6.,(far-320.*s)/flat_),b=(far+320.*s)/flat_;const int N=40;const float step=(b-a)/N;float T=1.,sum=0.,top=0.;
   for(int i=0;i<N&&T>.02;i++){const float3 q=(D*(a+(i+jit)*step)-c)/s;float lit=0.;const float d=spoutCloud(q,spoutLean(spoutTall,t),t,noise,lit);if(d<=0.)continue;const float o=1.-exp(-d*step/s*.032);sum+=T*o*lit;top+=T*o;T*=1.-o;}
   if(top<.004)discard_fragment();const float lit=saturate(sum/top);float3 col=mix(dusk,cloudy,.30+.62*lit)*(.70+.62*lit);col=mix(col,cloudy,.45*haze);return half4(half3(col),half(top*g.at.w));
 }
 const float a=max(8.,(far-62.*s)/flat_),b=(far+62.*s)/flat_;const int N=56;const float step=(b-a)/N;float T=1.,sum=0.,top=0.,mean=0.;
 for(int i=0;i<N&&T>.02;i++){
   const float3 q=(D*(a+(i+jit)*step)-c)/s;if(q.y<-1.||q.y>spoutTall+24.)continue;const float2 m=q.xz-spoutLean(max(q.y,0.),t);const float r=length(m),k=saturate(q.y/spoutTall);if(r>60.)continue;
   const float turn=atan2(m.y,m.x)*(1./6.2831853);const float w=g.at.z*(4.4+6.*pow(k,1.3)+24.*pow(k,6.)+2.6*exp(-q.y/7.)),n1=float(noise.sample(tile,float2(turn*2.+.42*t+q.y*.011,q.y*.009-.09*t),level(1.)).r)-.5,n2=float(noise.sample(tile,float2(turn*5.+1.05*t+q.y*.034,q.y*.028-.21*t),level(1.)).g)-.5;
   const float edge=r/w+.55*n1+.34*n2;float d=1.05*(1.-smoothstep(.72,1.12,edge))*mix(.42+.58*smoothstep(.25,.95,edge),1.,smoothstep(.55,.9,k))*(1.-smoothstep(spoutTall-2.,spoutTall+22.,q.y));
   // 脚下甩开的水：一圈往外撩的裙边，被风撕成一缕一缕，不是一团
   const float n3=float(noise.sample(tile,float2(turn*7.+1.5*t-.045*r,q.y*.045-.030*r-.35*t),level(0.)).b)-.5,skirt=(2.2+11.*exp(-pow((r-9.)/7.5,2.))*(.55+1.7*n1+1.1*n3))*(1.-smoothstep(16.,30.,r+14.*n1));
   const float boil=(1.-smoothstep(.15,1.,q.y/max(.4,skirt)))*smoothstep(-.12,.30,n3+.6*n2+.10*(1.-r/26.));d+=.62*boil;d*=smoothstep(-1.,1.2,q.y);
   if(d<=0.)continue;const float o=1.-exp(-d*step/s*.27);const float3 nn=normalize(float3(m.x,.001,m.y));const float lit=.42+.36*dot(nn,L)+.9*n2+.45*n1+.38*boil;sum+=T*o*lit;mean+=T*o*q.y;top+=T*o;T*=1.-o;
 }
 if(top<.004)discard_fragment();const float lit=saturate(sum/top);mean/=top;
 float3 col=mix(float3(.150,.190,.225),float3(.560,.625,.665),lit)*(.40+.62*E.ambient)+float3(1.,.965,.90)*E.sun*.34*lit*lit;col=mix(whiteWater(E,.4+.4*lit,.7),col,smoothstep(3.,20.,mean));
 col=sceneLight(col,p);col=shoulder(mix(col,shipVeil45(V,L,p),.62*haze));
 // 天边亮，水柱逆着光：身子厚的地方暗，边上薄的地方透亮；夜里天是黑的，它反而比夜色浅一点
 col=mix(col,cloudy*(.34+.62*lit),.72*p.skyTime.y*smoothstep(6.,26.,mean)*smoothstep(.25,.95,top));col+=(1.-p.skyTime.y)*float3(.040,.060,.095)*(.35+lit)*(1.-smoothstep(.4*spoutTall,.95*spoutTall,mean));
 // 越往上越是云：颜色也从水的灰白转成云底的暗
 col=mix(col,mix(dusk,min(cloudy,float3(.30,.34,.39)),.22+.40*lit)*(.66+.50*lit),smoothstep(.30*spoutTall,.86*spoutTall,mean));return half4(half3(col),half(saturate(top*1.04)*g.at.w));
}
