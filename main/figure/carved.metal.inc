// 船首像的着色。顶点由 figure/carved.h 摆好：uv.x 是八面体法线（两个 12 位），uv.y 是 -9000 减去露出多少（0–255）。
constexpr constant float carvedMark=-8999.5;
inline half3 carvedNormal(float2 uv,uint m){
 if(m!=13||uv.y>carvedMark)return 0;
 float a=floor(uv.x/4096.);float2 e=float2(a,uv.x-4096.*a)/2047.5-1.;
 float3 n=float3(e,1.-abs(e.x)-abs(e.y));if(n.z<0.)n.xy=(1.-abs(n.yx))*select(float2(-1),float2(1),n.xy>=0.);
 return half3(normalize(n));
}
// 旧金漆：颜色（金、磨露的红棕木、点的彩）在顶点里，这里只管光。金的地方映天映海，木头和彩漆是哑的。
inline float3 oldGold(float3 base,float3 P,float3 N,float3 V,float3 L,float3 sky,float3 sea,float3 solar,Lighting E,float beam,float open,float3 grain){
 float leaf=smoothstep(.16,.36,base.r-base.b)*smoothstep(.34,.62,base.r)*smoothstep(.45,.62,base.g/max(base.r,.01f));
 float up=saturate(.5+.5*N.y),facing=saturate(dot(N,L)),rim=1.-saturate(dot(N,V));
 float3 dye=base*base;                                            // 顶点里是显示用的颜色，光在线性里算
 // 金子只认暖色：映进来的天和海先收成明暗，再染上金色，不会发灰发绿
 float3 ambient=mix(sea,sky,.12+.88*up)*(.46+.30*E.ambient);ambient=mix(ambient,dot(ambient,float3(.3,.5,.2))*float3(1.08,1.,.88),.75+.15*leaf);
 float3 lit=ambient*(.05+.95*open*open)*(.62+.55*saturate(.5+.5*dot(N,normalize(float3(-.35,.8,-.5)))))+solar*facing*beam*1.45*(.35+.65*open);
 float3 gold=mix(dye*1.25,float3(1.06,.70,.24)*dye.r,.5);
 float3 c=mix(dye,mix(dye,gold,.55),leaf)*lit*mix(1.06,.92,leaf);
 float3 ray=reflect(-V,N),H=normalize(V+L);float band=smoothstep(-.30,.42,ray.y+.18*(grain.x-.5));
 float rough=.55+.45*grain.y,glint=saturate(dot(N,H)),mirror=dot(mix(sea*.42,sky*.86,band),float3(.3,.5,.2));
 c+=leaf*open*gold*(mirror*(.52+.60*rim)*E.ambient+solar*beam*(.95*powr(glint,mix(26.,9.,rough))+.9*powr(glint,90.f)*(1.-rough))*step(.001,facing));
 c+=(1.-leaf)*open*(sky*.030*(.3+rim)+solar*beam*.10*powr(glint,22.f));
 return sqrt(max(c,0.f))*(.94+.12*grain.z);
}
// 船头上的那尊，凑近了和“得到”那一屏（figure/rite.metal）是同一件东西：凿子留下的小面、金叶的裂纹和磨薄的地方都在，只是换成露天的光。
// 金子不靠漫射，亮不亮全看映着什么：天边一圈最亮，头顶的天次之，底下的木头和水是暗的，所以一凹一凸就有明暗。离远了细处自己收掉
inline float chipAt(float2 q){return fract(sin(dot(q,float2(127.1,311.7)))*43758.5453);}
inline float chip(float2 p){const float2 i=floor(p);float2 f=fract(p);f=f*f*(3.-2.*f);return mix(mix(chipAt(i),chipAt(i+float2(1,0)),f.x),mix(chipAt(i+float2(0,1)),chipAt(i+1.),f.x),f.y);}
inline float patch_(float2 p){return .5*chip(p)+.3*chip(p*2.1+7.)+.2*chip(p*4.3+3.);}
inline float3 carvedSkin(float3 rgb,float3 P,float3 N,float3 V,float3 L,float3 sky,float3 sea,float3 solar,Lighting E,float beam,float open,float3 grain){
 const float3 q=P*1.14;const float px=max(length(dfdx(q)),length(dfdy(q))),near=1.-smoothstep(.012,.05,px);
 float worn=.5,crack=0.;
 if(near>0.){
  const float3 cut=float3(chip(q.yz*9.),chip(q.zx*9.+3.),chip(q.xy*9.+7.))+.6*float3(chip(q.yz*23.),chip(q.zx*23.),chip(q.xy*23.))-.8;N=normalize(N+cut*.30*near);
  worn=mix(.5,patch_(q.xy*2.6+q.z*2.1),near);crack=near*smoothstep(.035,.0,abs(chip(q.xy*13.+q.z*11.)-.5))*smoothstep(.45,.7,patch_(q.zy*1.7+q.x));
 }
 const float leaf=smoothstep(.16,.36,rgb.r-rgb.b),paint=(1.-smoothstep(.19,.28,rgb.r-rgb.b))*smoothstep(.12,.2,rgb.r);
 float3 dye=rgb*mix(.72+.40*worn,.94+.14*worn,paint);dye=mix(dye,float3(.42,.20,.11),(.55*smoothstep(.60,.78,worn)*step(.3,rgb.r)+.6*crack)*(1.-.75*paint));
 float3 plain=oldGold(dye,P,N,V,L,sky,sea,solar,E,beam,open,grain);
 plain*=paint*step(rgb.g,rgb.b)>.5?float3(.60,.50,.62):mix(float3(1.06,.90,.76),float3(1.),max(paint,leaf));      // 露天太亮，紫漆要压深；托座的木头别泛灰
 if(leaf<=0.)return plain;
 const float3 ray=reflect(-V,N),H=normalize(V+L);const float light=dot(solar,float3(.3,.5,.2)),air=dot(sky,float3(.3,.5,.2));
 const float y=ray.y+.10*(grain.x-.5),rim=pow(1.-saturate(dot(N,V)),3.);
 const float world=.045+.16*smoothstep(-.95,-.2,y)+.46*smoothstep(-.38,.22,y)*air+.50*exp(-pow((y-.16)/.27,2.f))*air+light*beam*.46*smoothstep(.30,.98,dot(ray,normalize(L-V*.35)));
 const float shine=light*beam*(1.25*powr(saturate(dot(N,H)),mix(26.f,9.f,worn))+.50*powr(saturate(dot(ray,L)),44.f));
 const float hollow=open*open*(.35+.65*open),face=saturate(dot(N,L))*beam*light;
 // 暗处透出红棕的底，亮处才是金：旧金箔和抛光黄铜的差别就在这里
 const float3 base=dye*dye;const float lum=(world*(.14+.86*hollow)*(1.+.45*rim)+.30*face*open)*1.02;
 const float3 tone=lum<.34?mix(float3(1.,.21,.018),float3(1.,.34,.036),smoothstep(.04,.34,lum)):mix(float3(1.,.34,.036),float3(1.,.60,.115),smoothstep(.34,.95,lum));
 float3 c=mix(tone*.62,tone*dye.r*1.12+base*.10,.6)*lum+float3(1.,.70,.24)*shine*open*(.22+.60*worn);
 return mix(plain,sqrt(max(c,0.)),leaf);
}
