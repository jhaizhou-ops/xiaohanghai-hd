// Pigment pairs are applied in ship space, before the reflection pass.
// Shipyard colours are restricted to the timber and trim.
constant float3 lacquer[]={
 { .105,.237,.394 },{ .051,.354,.352 },{ .561,.213,.104 },
 { .458,.071,.107 },{ .071,.132,.224 }
};
constant float3 silk[]={
 { .674,.142,.103 },{ .068,.379,.347 },{ .758,.352,.072 },
 { .575,.068,.101 },{ .142,.192,.37 }
};
float3 paint(uint kind,uint color,float3 base,uint rig){

 if(color==0x163954 || color==0x194654)return lacquer[rig];
 if(color==0x932e22)return silk[rig]*float3(.94,.84,.75);
 return base;
}
// Rough gold varies with exposure. Inlaid glass, worn lacquer and the
// ribs of the lantern have different reflection and diffuse responses.
float3 gilded(float3 base,float3 P,float3 N,float3 V,float3 L,
              float3 sky,float3 solar,Lighting E,float beam,float3 patina,float shelter){
 float up=saturate(.5+.5*N.y);
 float rim=1.-saturate(dot(N,V));
 float3 H=normalize(V+L);
 float3 ray=reflect(-V,N);
 float facing=saturate(dot(N,L));
 float glint=saturate(dot(N,H));
 float open=clamp(1.14-.52*shelter,.76,1.);
 float age=smoothstep(.21,.79,patina.x*.68+patina.y*.32);
 float3 c=base*(.68+.18*up+.09*E.ambient)*sqrt(.74+.26*E.ambient+.83*beam*facing);
 if(base.r>.99 && base.g>.71){
    // The muted amber is behind the brass ribs, not on the lamp housing.
    c=base*float3(1.,.925,.67)*(.69+.24*up+.22*beam)+.11*sky*rim;
 }else if(base.r>.63 && base.g>.41){
    float fine=smoothstep(.47,.72,patina.g+.14*(patina.b-.5));
    float recess=saturate(.67*shelter+.23*(1.-up)+.18*(1.-age));
    float wear=smoothstep(.35,.78,recess+.26*fine-.12);
    float3 gold=mix(base*float3(.89,.84,.79),float3(1.,.843,.515),.25*age+.16*fine);
    float3 bronze=mix(float3(.365,.218,.103),float3(.129,.312,.283),smoothstep(.50,.88,recess)*fine);
    float3 alloy=mix(gold,bronze,wear*.65);
    float skyBand=smoothstep(-.4,.58,ray.y+.15*(patina.g-.5));
    float3 indirect=mix(float3(.47,.55,.62),sky,skyBand);
    float rough=mix(79.,10.,wear);
    float3 spec=solar*beam*(.23*powr(glint,7.)+.58*powr(glint,rough))*(1.-.68*wear);
    float horizon=exp2(-18.*ray.y*ray.y);
    c=alloy*(.205+.195*up+.18*E.ambient+.41*beam*facing);
    c+=gold*(.085+.27*horizon)*sky*(1.-wear)*open;
    c+=gold*(.293*indirect+.185*rim+1.18*spec);
    c*=open*(.921+.108*age);
 }else if(distance(base,float3(.129,.278,.325))<.009){
    float skyline=smoothstep(-.4,.53,ray.y+.16*(patina.r-.5));
    c=mix(float3(.057,.104,.136),sky*(.44+.34*rim),skyline)*(.73+.23*up);
    c+=float3(.45,.268,.096)*(.23+.51*age)*smoothstep(.19,.91,1.-E.sun);
    c+=solar*powr(glint,31.f)*beam*.54;
 }else{
    c=c*(.83+.19*patina.r)*open+sky*(.061*rim+.018*up)+.16*beam*powr(glint,16.f);
 }
 return c;
}
// A woven stepped border. Screen-space filtering leaves the main stripe
// intact while suppressing the narrow keyline in the fleet camera.
float3 selvedge(float3 cloth,float2 v){
 float edge=min(min(v.x,1.-v.x),1.-v.y);
 float width=max(.001f,fwidth(edge)*.58);
 float bias=1.-smoothstep(.016,.042,width);
 float piping=1.-smoothstep(.006-width,.006+width,abs(edge-.026));
 float narrow=1.-smoothstep(.0025-width,.0025+width,abs(edge-.042));
 float2 c=float2(min(v.x,1.-v.x),1.-v.y);
 float corner=1.-smoothstep(.023-width,.023+width,abs(c.x-.055)+abs(c.y-.055));
 cloth=mix(cloth,float3(.44,.351,.245),bias*max(.52*piping,.62*corner)*smoothstep(.03,.10,v.y));
 cloth=mix(cloth,float3(.72,.627,.475),bias*narrow*.66);
 return cloth;
}
// 三艘终极船的涂装（play/lantern）：1 郑和宝船，朱漆描金、绛红帆；2 荷兰人号，褪成灰白的木头和旧帆；3 海上君王号，黑漆满金、墨色帆。
// 在顶点上换颜料，近的远的、倒影、船台上的都从这里过，平常的船一步都不走
float3 legendInk(uint which,uint m,float3 c,float3 P){
 const float lum=dot(c,float3(.30,.59,.11)),k=clamp(.55+1.1*lum,.5f,1.4f);const bool sail=m>=64u;const uint kind=m&15u;if(!sail&&m>=32u)return c;       // 船上的人不染
 if(sail||(kind>=4u&&kind<=6u))return which==1u?float3(.66,.115,.075)*k:which==2u?float3(.655,.71,.735)*(.6+.4*k):float3(.050,.054,.068)*k;
 if(kind==7u||kind==8u)return which==1u?float3(.80,.16,.07):which==2u?float3(.52,.53,.52):float3(.045,.045,.055);
 if(kind==13u)return which==2u?mix(c,lum>.45?float3(.42,.50,.50):float3(.13,.15,.15),.85f):c.r>.45&&c.g>.45*c.r?mix(c,float3(.98,.74,.30),.6f):which==1u?float3(.55,.075,.045)*k:float3(.055,.05,.055)*k;
 const bool light=lum>.46,under=P.y<-.6;if(which==3u&&light&&kind>=9u&&kind<=12u)return float3(.47,.052,.045);      // 炮门：深红漆
 if(which==2u)return mix(c,(kind>=9u&&kind<=12u?float3(.095,.158,.190):float3(.138,.160,.168))*(.42+1.25*lum),.97f);         // 泡黑的朽木，挂一层灰；炮门后面还要上一道暖色的木纹，先调冷
 if(kind==3u)return which==1u?c*.8:c*.7;                                              // 绳
 if(which==1u&&(kind==2u||kind==10u))return kind==10u||lum>.3?float3(.50,.33,.15)*k:c;      // 宝船的炮是铜的
 if(which==1u)return light?float3(.86,.61,.24):under?mix(c,float3(.30,.07,.05)*k,.6f):float3(.58,.085,.050)*k;
 return light?float3(.88,.64,.26):under?float3(.10,.095,.09)*k:float3(.070,.062,.066)*k;
}
float3 legendDye(uint which,uint m,float3 c,float3 P){
#if defined(PLAIN_SEA)&&!defined(FORGE_SHIP)
 return c;                                                 // 垫底版顶点上不染，缘故同 crest.inc 的 crestMark；像素段自己染（plainship.inc）
#endif
 return legendInk(which,m,c,P);
}
// 终极船的新船壳（model/legend.py）：颜色、法线、露出都在顶点里，uv.y 从 -9300 往下。按颜色认材料：金、朱漆、黑漆和朽木、冰、透光的窗
#include "model/nine.inc"
#include "model/shells.metal.inc"
// 船厂卖的新船是几号船壳（play/shells/shells.h），0 不是
#ifdef FORGE_SHIP
uint shellOf(constant Params& p){return forged(p)?8u:p.crest.x>>16&31u;}      // 玩家捏的各种表里没有，借一格新船的
#else
// 超出表的当 0：玩家捏的从 17 号起，这份不认得。读到表外的零头再拿去当下标，Windows 上显卡当场停（2026-12-29）
uint shellOf(constant Params& p){const uint s=p.crest.x>>16&31u;return s<sizeof(shellPlans)/sizeof(ShellPlan)?s:0u;}
#endif
float3 nineHome(float3 P,int k){const float4 a=nineSteps[2*k-2],b=nineSteps[2*k-1];return float3(b.z,b.w,0)+(P-float3(a.x,a.y,b.x))/float3(a.z,a.w,a.z);}
float3 nineAway(float3 P,int k){const float4 a=nineSteps[2*k-2],b=nineSteps[2*k-1];return float3(a.x,a.y,b.x)+(P-float3(b.z,b.w,0))*float3(a.z,a.w,a.z);}
// 荷兰人号的帆：下沿撕成长短不齐的布条，中间几处破洞。小于 0 是没布的地方
inline float ragAt(float2 q){return fract(sin(dot(q,float2(41.3,289.1)))*45758.5453);}
inline float rag(float2 p){const float2 i=floor(p);float2 f=fract(p);f=f*f*(3.-2.*f);return mix(mix(ragAt(i),ragAt(i+float2(1,0)),f.x),mix(ragAt(i+float2(0,1)),ragAt(i+1.),f.x),f.y);}
float ragged(float2 v,float seed){
 const float2 w=float2(v.x,v.y-8.*floor((v.y+2.5)/8.));const float s=seed*3.1;
 const float strip=rag(float2(w.x*11.+s,s))*.52+rag(float2(w.x*27.+s,3.+s))*.30+rag(float2(w.x*70.+s,w.y*3.))*.12,big=rag(float2(w.x*3.+s,9.+s));
 const float foot=1.-(.02+.70*strip*strip*(.45+1.1*big))-w.y+.010*sin(w.y*50.+w.x*9.);      // 下沿：一条条布，断得有长有短
 const float2 q=w*float2(9.,3.0)+s;const float hole=.86-rag(q)-.20*rag(w*float2(30.,8.)+s)+.09*rag(w*float2(75.,20.));      // 顺着经线裂开的长口子
 const float slit=abs(fract(w.x*5.+.13*s+.03*sin(w.y*7.+s))-.5)*.2+.55*smoothstep(.0,.55,1.-w.y)*rag(float2(floor(w.x*5.+.13*s+.5)+s,4.))-.012;      // 沿缝线从下往上撕
 return min(min(foot,hole),slit);
}
constexpr constant float legendMark=-9299.5;
float3 legendSkin(float3 rgb,float3 P,float3 N,float3 V,float3 L,float3 sky,float3 sea,float3 solar,Lighting E,float beam,float open,float3 grain,uint which){
 const float ratio=rgb.g/max(rgb.r,.01f),leaf=smoothstep(.16,.34,rgb.r-rgb.b)*smoothstep(.30,.55,rgb.r)*smoothstep(.50,.64,ratio)*(which==2u?0.:1.);
 
 const float up=saturate(.5+.5*N.y),facing=saturate(dot(N,L)),rim=1.-saturate(dot(N,V)),lum=dot(rgb,float3(.3,.59,.11));
 const float3 dye=rgb*rgb*mix(1.,.86+.28*grain.y,1.-leaf);
 const float3 air=mix(sea*.8,sky,.15+.85*up)*(.44+.30*E.ambient),H=normalize(V+L),ray=reflect(-V,N);
 float3 c=dye*(air*(.10+.90*open)*1.05+solar*facing*beam*1.38*(.4+.6*open));
 // 漆和湿木头的反光：朱漆亮一些，朽木几乎没有
 const float coat=which==1u?.55:which==3u?.42:.16,glint=saturate(dot(N,H));
 c+=(1.-leaf)*coat*open*(sky*.055*(.25+rim*rim*2.4)*smoothstep(-.2,.6,ray.y)+solar*beam*step(.001,facing)*(.10*powr(glint,18.f)+.16*powr(glint,70.f)));
 if(leaf>0.){                                                 // 描金：映天边一圈最亮，暗处透红棕
  const float day=dot(sky,float3(.3,.5,.2)),light=dot(solar,float3(.3,.5,.2))*beam,y=ray.y+.10*(grain.x-.5);
  const float world=.05+.17*smoothstep(-.95,-.2,y)+.46*smoothstep(-.38,.22,y)*day+.46*exp(-pow((y-.16)/.27,2.f))*day+light*.44*smoothstep(.30,.98,dot(ray,normalize(L-V*.35)));
  const float s=(world*(.18+.82*open*open)*(1.+.4*rim)+.34*facing*light*open);
  const float3 tone=s<.34?mix(float3(1.,.24,.022),float3(1.,.36,.04),smoothstep(.04,.34,s)):mix(float3(1.,.36,.04),float3(1.,.62,.13),smoothstep(.34,.95,s));
  c=mix(c,tone*(.35+.9*dye.r)*s+float3(1.,.70,.24)*light*open*(.9*powr(glint,20.f)+.4*powr(glint,60.f)),leaf);
 }
 return sqrt(max(c,0.f))*(.95+.10*grain.z);
}
// 冰（荷兰人号的船头、冰柱、船舷上的薄冰）。uv.y：-9600 往下是整块的冰，后面的数是露在外头多少（255 全露＝薄）；-9900 往下是贴着船板的薄冰，数是厚度
// 画法：先看表面映天映日，再顺着折射往里走三层，看见裂纹、白气和越深越青的颜色；朝天的面积雪；薄的地方透出底下的朽木
constexpr constant float iceMark=-9599.5,glazeMark=-9899.5;
inline float iceHash(float3 p){p=fract(p*.1031);p+=dot(p,p.zyx+31.32);return fract((p.x+p.y)*p.z);}
inline float iceAt(float3 p){const float3 i=floor(p);float3 f=fract(p);f=f*f*(3.-2.*f);
 return mix(mix(mix(iceHash(i),iceHash(i+float3(1,0,0)),f.x),mix(iceHash(i+float3(0,1,0)),iceHash(i+float3(1,1,0)),f.x),f.y),mix(mix(iceHash(i+float3(0,0,1)),iceHash(i+float3(1,0,1)),f.x),mix(iceHash(i+float3(0,1,1)),iceHash(i+1.),f.x),f.y),f.z);}
inline float iceSoft(float3 p){const float3x3 t=float3x3(float3(.36,.48,-.80),float3(-.80,.60,0),float3(.48,.64,.60));p=t*p;float a=.54*iceAt(p);p=t*p*2.13+3.7;a+=.30*iceAt(p);p=t*p*2.07+8.1;return a+.16*iceAt(p);}      // 几层转着叠，看不出格子
#if defined(DUEL_DAMAGE)
constant float icePixel=2.;      // 海战船多，裂纹和小坑早一倍收掉
#else
constant float icePixel=1.;
#endif
float3 iceSkin(float3 P,float3 N,float3 V,float3 L,float3 Up,float3 sky,float3 sea,float3 solar,Lighting E,float beam,float amount,bool glaze){      // 方向都在船身坐标里；Up 是天
 const float px=max(length(dfdx(P)),length(dfdy(P)))*icePixel,near=1.-smoothstep(.04,.16,px),fine=1.-smoothstep(.012,.05,px);
 // 表面：断开的小面，加一点融过又冻上的起伏
 float3 tilt=0.,dimple=0.;
 if(near>0.){const float3 w=P+.42*float3(iceAt(P*1.7),iceAt(P*1.7+9.),iceAt(P*1.7+21.)),cell=floor(w*float3(1.25,1.9,1.5));tilt=float3(iceHash(cell),iceHash(cell+7.),iceHash(cell+13.))-.5;}
 if(fine>0.){const float a0=iceAt(P*6.),e=.08;dimple=float3(iceAt((P+float3(e,0,0))*6.)-a0,iceAt((P+float3(0,e,0))*6.)-a0,iceAt((P+float3(0,0,e))*6.)-a0);}
 float3 n=normalize(N+tilt*(glaze?.18:.52)*near-dimple*(glaze?.22:.40)*fine);if(dot(n,V)<.02)n=normalize(n+(.02-dot(n,V)+.02)*V);
 const float NV=saturate(dot(n,V)),up=dot(n,Up),face=saturate(dot(n,L)),day=dot(sky,float3(.3,.5,.2));
 const float thick=glaze?amount*1.1:.16+2.5*(1.-amount)*(1.-amount)+.35*(1.-NV);
 const float3 air=mix(sea*.75,sky,.25+.75*saturate(.5+.5*up))*(.50+.32*E.ambient);
 // 往里走
 const float3 r=refract(-V,n,1./1.31);float veins=0.,mist_=0.,seen=1.;
 if(near>0.)for(int k=0;k<3;k++){
  const float d=(k==0?.07:k==1?.26:.62)*(glaze?.35:1.);const float3 q=P+r*d;const float f=k==0?2.6:k==1?1.7:1.1;
  // 断面：几组斜着的平面，只在局部裂开；不是一张网
  const float3 dir=k==0?float3(.62,.55,.56):k==1?float3(-.48,.70,.53):float3(.30,-.52,.80);const float h=dot(q,dir)*(k==0?1.05:.72)+.34*iceAt(q*.85)+.05*iceAt(q*5.),v=abs(fract(h)-.5),patch=smoothstep(.50,.66,iceAt(q*.62+float(k)*5.));
  const float line=(1.-smoothstep(.002,.012+.7*px,v))*patch,sheet=smoothstep(.13,.0,v)*patch*step(h-floor(h),.5)*.35;veins+=seen*(line+sheet);mist_+=seen*smoothstep(.40,.72,iceSoft(q*float3(.75,1.5,.85)+float(k)*17.));seen*=.62;
 }
 const float3 dark=exp(-float3(.98,.36,.24)*thick*1.55);                    // 红的先没，越厚越青
 if(near<1.)mist_=mix(1.5*smoothstep(.40,.72,iceAt(P*float3(.9,1.8,1.))),mist_,near);
 const float back=saturate(-dot(n,L)*.6+.4)*beam,through=powr(saturate(dot(-V,L)*.5+.5),4.f)*beam;
 float3 lit=air*1.05+solar*(.30*face*beam+.34*back*exp(-thick*.55)+.55*through*exp(-thick*.8));
 float3 c=lit*dark*(float3(.20,.235,.25)+float3(.30,.31,.31)*saturate(mist_)*mix(.6f,1.f,near))+lit*saturate(veins)*.30*near*mix(dark,float3(1),.6);
 if(glaze){const float edge=amount+.075*((near>0.?iceSoft(P*3.1):iceAt(P*2.6))-.5)*smoothstep(.0,.05,amount),cover=smoothstep(.012,.050,edge)*(.42+.58*(1.-exp(-amount*5.)));c=mix(float3(.030,.028,.026)*(air*1.4+solar*face*beam)*mix(float3(1),dark,.5),c,cover*.92);}
 // 表面的反光：天际一圈最亮
 const float3 ray=reflect(-V,n);const float y=dot(ray,Up),F=.035+.965*powr(1.-NV,5.f);
 const float3 env=mix(sea*.45,sky*(.62+.75*exp(-powr(max(y,0.f)/.30,2.f))),smoothstep(-.12,.10,y));
 const float s=saturate(dot(n,normalize(V+L)));c+=F*env*(.35+.65*amount)+solar*beam*step(.001,face)*(1.5*powr(s,420.f)+.12*powr(s,48.f));
 // 积雪和霜：朝天的面，边上参差
 const float drift=near>0.?iceSoft(P*1.6):.5+.7*(iceAt(P*1.9)-.5),snow=smoothstep(.44,.74,up+1.1*(drift-.5)+(glaze?-.10:0.))*(glaze?saturate(amount*5.):1.);
 const float3 powder=float3(.66,.71,.745)*(air*1.15+solar*(.14+.86*face)*beam*.92)*(near>0.?.93+.10*iceSoft(P*9.):.98);
 c=mix(c,powder,snow);
 return sqrt(max(c,0.f));
}
// 自己发光的：荷兰人号窗里炮口里的鬼火，宝船檐角的红灯笼。夜色压不住它们，越黑越亮；鬼火一明一暗像在喘气
float3 legendGlow(float3 lit,float3 base,float3 P,float tag,uint which,float night,constant Params& p){
 if(which==2u){
  const float g=tag<legendMark&&tag>iceMark?smoothstep(.06,.17,base.g-base.b)*smoothstep(.40,.60,base.g)*smoothstep(.04,.14,base.g-base.r):0.;if(g<=0.)return lit;
  const float breath=.82+.18*sin(p.t*1.7+floor(P.x*.9)*1.9+floor(P.y*.8)*2.6);return mix(lit,float3(.30,.86,.58)*breath*(.62+.42*night)*(.55+.75*base.g),g*(.45+.55*night));
 }
 const float red=step(.70,base.r)*step(base.g,.18)*step(P.x,-9.)*step(9.5,P.y);return red>0.?lit+night*float3(.62,.20,.07)*(.92+.08*sin(p.t*3.1+P.z*2.)):lit;
}
