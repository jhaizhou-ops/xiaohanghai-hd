// 垫底的海水：有的手机驱动编不动正经那份（waterColor），用这份顶上，水还是水，只是少了细节。只给安卓编（port/android/shade.py）
// 要的是哪家驱动都编得过：没有循环，不用 8 位、16 位整数，只取几张图。有起伏、深浅、天的倒影、日光和月光、浪沫和船的尾流；没有礁石浅滩、倒影里的船和城、灯影
template<bool daylight,bool blackout> inline half4 plainSea(WaterV v,constant Params& p,texture2d_array<half> w,texture2d<half> history,texture2d<half> wake,texture2d<half> clouds,texture2d<half> noise){
 const float3 V=normalize(-v.pos3),L=sunDir(p);const float2 uv=v.uv;const float dist=v.pos3.z;
 const float px=max(length(dfdx(uv)),length(dfdy(uv)));
 const float4 a=float4(w.sample(tile,spectralUV(uv,0,p),0)),b=float4(w.sample(aniso,spectralUV(uv,1,p),1)),c=float4(w.sample(aniso,spectralUV(uv,2,p),2))*(1.-smoothstep(.63,1.44,px));
 const float2 slope=seaBasis(a.xy+b.xy+c.xy,p.world.zw);
 const float3 n=normalize(float3(-slope.x,1.,-slope.y)),R=reflect(-V,n);
 const float up=saturate(dot(n,V)),gl=saturate(dot(V,-L)),height=v.pos3.y+p.eye;
 const float sun=blackout?0.:float(v.irradiance.x),ambient=float(v.irradiance.y),veil=blackout?1.:float(v.irradiance.z);
 const float open=p.skyTime.y*(1.-.8*p.skyTime.z)*(1.-p.overcast),lift=a.w+.74*b.w+.33*c.w;
 // 水自己的颜色，底数照正经那份（sea68.inc）
 const float through=saturate(.43+.18*height-.61*n.z);
 float3 sea=mix(mix(float3(.034,.126,.198),float3(.054,.231,.332),through),mix(float3(.019,.108,.191),float3(.043,.256,.363),through),open);
#ifdef VOYAGE97
 sea*=p.waterTone.xyz;
#endif
 sea*=.74+.21*ambient+.34*sun*saturate(.43+.58*dot(n,L));
 sea+=float3(.028,.092,.084)*smoothstep(.14,.72,lift+.09*height)*(.47*ambient+.42*sun);
 const float3 haze=mix(float3(.725,.81,.91),float3(.44,.532,.61),veil),vault=mix(float3(.284,.493,.747),float3(.198,.277,.361),veil);
 const float3 sky=mix(haze,vault,saturate(abs(R.y)*1.53))*(1.-float3(.32,.21,.17)*open);
 const float gf=1.-up,fres=.026+.94*gf*gf*gf*gf*(.26+.74*gf);
 float3 col=mix(sea,sky,saturate(mix(.077+.71*fres+.088*gf,.39+.12*gl*sun,.43*smoothstep(.085,.51,px)+.43*smoothstep(135.,540.,dist))));
 col*=.845+.155*ambient;
 // 日光
 const float3 H=normalize(V+L);const float2 off=n.xz/max(n.y,.12f)-H.xz/max(H.y,.08f);const float r2=dot(off,off),wide=.0022+.016*smoothstep(.04,.67,px);
 const float glint=exp(-r2/wide)*.0030/wide+.15*exp(-r2/(.031+wide));
 if(!blackout)col+=mix(float3(1.,.979,.937),float3(1.214,.876,.629),p.skyTime.z)*glint*sun*(.68+.4*gl);
 // 浪沫和船后的白水
 const float2 st=(uv-float2(-95.,-11.)-floor(p.cam/.1875)*.1875)/192.;
 const float mem=float(history.sample(lin,st,level(0)).r)*(1.-smoothstep(.42,.465,max(abs(st.x-.5),abs(st.y-.5))));
 const float2 trail=onSheet((v.pos3.xz-p.focus)/p.scale,p);
 const float froth=saturate(sampleTrail(wake,clamp(trail,-95.f,95.f)).z*sheetEdge(trail));
 // 平涂就是一块块白斑，只在船周围一圈里有（内测 某位玩家，退到第 2 档）：照 foam86.inc 的道理打碎，厚的地方成团，薄的地方只剩网眼的边
 const float crest=.74*smoothstep(.20,1.06,.80*max(mem,a.z)+.40*smoothstep(.31,.76,a.w+b.w+.45*c.w));
 const float3 mid=float3(noise.sample(tile,uv*.071+.31).xyz),fine=float3(noise.sample(tile,uv*.213+.67).xyz);
 const float grain=.80*(mid.y-.5)+.60*(fine.x-.5),mass=smoothstep(.56,1.02,crest+1.05*grain),skin=.055+.24*crest;
 const float net=(1.-smoothstep(.35*skin,skin,mid.z+.07*(fine.x-.5)))*(.45+.55*fine.y)*smoothstep(.05,.38,crest+.34*grain);
 const float caps=mix(saturate(mass*(.80+.34*fine.y)+(1.-mass)*.78*net),.62*crest,smoothstep(.10,.55,px));
 col=mix(col,float3(.80,.86,.88)*(.42+.38*ambient+.30*sun)*(.72+.28*fine.y+.20*mid.x),saturate(max(caps,.85*froth*(.55+.9*fine.y)))*(.55+.45*smoothstep(-.2,.35,lift)));
 if(!daylight){
   col=sceneLight(col,p);
   const float moon=(1.-p.skyTime.y)*p.skyTime.w,aside=V.x*L.z-V.z*L.x,spread=.05+.04*p.rough;
   if(!blackout)col+=(moon*float3(.19,.289,.398)+p.skyTime.z*(1.-p.overcast)*float3(.42,.23,.08))*(exp(-aside*aside/(spread*spread))*.35*smoothstep(0.,.4,-dot(V.xz,L.xz))+glint*sun)*(1.-p.overcast);
   col+=float3(.168,.242,.336)*p.climate.w*smoothstep(.13,.64,1.-up);
 }
 // 远处化进天边
 const float3 far=daylight?mist(p):horizonVeil(p,gl);
 col=mix(col,far,saturate(float(v.irradiance.w)*(.87+.13*smoothstep(530.,1600.,dist))));
 col=mix(far,col,smoothstep(0.f,2.4f,v.pos.y-p.height*skyline(p)));
 return half4(half3(shoulder(col)),1.h);
}
