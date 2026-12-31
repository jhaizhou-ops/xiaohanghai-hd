#pragma once
// The other two that hang on one spine: the mouth, and the white whale. Same
// measures as sharkform.h, whose sheets and fins they are cut from.
#include "sharkform.h"
namespace Shark {
inline float noise1(float x){float i=std::floor(x),f=x-i;auto h=[](float n){float v=std::sin(n*127.1f+3.7f)*43758.547f;return v-std::floor(v);};f=f*f*(3-2*f);return h(i)+(h(i+1)-h(i))*f;}
inline simd_float3 hoop(const float (*g)[4],int n,float s,float a,float top,float low,float side){
 float c=std::cos(a),d=std::sin(a),y=std::copysign(std::pow(std::fabs(d),d>0?top:low),d),z=std::copysign(std::pow(std::fabs(c),side),c);
 return simd_make_float3(s,y*line(g,n,s,d>0?1:2),z*line(g,n,s,3));
}
// Turns the sheets laid since `from` right side out: each is a run of hoops of
// `n`+1 points, and on every hoop the skin looks away from the middle.
inline void outward(Form &o,unsigned from,int m,int n){
 float sum=0;for(int i=0;i<=m;i++){simd_float3 c{};auto at=[&](int j){auto &v=o.points[from+i*(n+1)+j];return simd_make_float3(v.s,v.y,v.z);};for(int j=0;j<n;j++)c+=at(j)/float(n);
   for(int j=0;j<n;j++){auto &v=o.points[from+i*(n+1)+j];sum+=simd_dot(simd_make_float3(v.ns,v.ny,v.nz),at(j)-c);}}
 if(sum<0)for(unsigned k=from;k<from+(m+1)*(n+1);k++){auto &v=o.points[k];v.ns=-v.ns;v.ny=-v.ny;v.nz=-v.nz;}
}
inline void ball(Form &o,simd_float3 c,float r,float flat,float h,unsigned part){
 sheet(o,10,14,part,false,[&](float u,float v,unsigned*){float a=u*3.14159f,b=v*6.2831853f;return c+simd_make_float3(r*std::sin(a)*std::cos(b),r*std::sin(a)*std::sin(b),r*std::cos(a)*flat-h*r*.2f);});
}
// A cone from a root to a point, bent on the way.
inline void thorn(Form &o,simd_float3 root,simd_float3 tip,simd_float3 bow,float r,unsigned part,int m=5,int n=7){
 simd_float3 w=simd_normalize(tip-root),x=simd_normalize(simd_cross(w,std::fabs(w.y)<.9f?simd_make_float3(0,1,0):simd_make_float3(1,0,0))),y=simd_cross(w,x);
 sheet(o,m,n,part,true,[&](float u,float v,unsigned*){float a=v*6.2831853f,k=r*std::pow(1-u,.75f)+r*.02f;return root+(tip-root)*u+bow*(4*u*(1-u))+(x*std::cos(a)+y*std::sin(a))*k;});
}

// ---- The mouth ----
inline const float maw[][4]={{0,.010f,.012f,.030f},{.018f,.042f,.036f,.074f},{.055f,.074f,.070f,.104f},{.12f,.102f,.100f,.124f},{.21f,.120f,.120f,.133f},{.30f,.126f,.120f,.128f},
 {.42f,.108f,.102f,.108f},{.55f,.080f,.076f,.078f},{.68f,.056f,.052f,.050f},{.79f,.039f,.037f,.030f},{.87f,.030f,.029f,.019f},{.925f,.029f,.028f,.012f},{.965f,.017f,.016f,.006f},{1,.002f,.002f,.001f}};
inline Form makeMaw(){
 Form o;const float tau=6.2831853f;const auto H=hinged(0xca);const float lip_=.010f;
 auto g=[&](float s,int c){return line(maw,14,s,c);};
 auto ring_=[&](float s,float a){
   auto q=hoop(maw,14,s,a,.90f,.90f,.88f);
   // Knobs and dents: no part of it is smooth.
   float k=1+.045f*(noise1(s*34+3*std::cos(a))-.5f)+.05f*(noise1(s*71+7*std::sin(a)+11)-.5f)*std::min(1.f,s*20);
   // A face: brows over sunken eyes, nostrils, the muscle that shuts the jaw, and
   // the free edge of the gill standing off behind it.
   const float w=std::atan2(std::sin(a),std::fabs(std::cos(a)));auto lump=[&](float s0,float ds,float w0,float dw){float x=(s-s0)/ds,y=(w-w0)/dw;return std::exp(-x*x-y*y);};
   k+=.20f*lump(.146f,.034f,1.04f,.15f)-.11f*lump(.148f,.018f,.78f,.13f)+.09f*lump(.190f,.040f,.72f,.20f)+.13f*lump(.030f,.016f,1.00f,.24f)-.07f*lump(.026f,.006f,1.02f,.10f)
     +.07f*lump(.265f,.050f,.15f,.50f)-.05f*lump(.215f,.022f,.35f,.4f)+.05f*lump(.085f,.050f,1.5708f,.16f);
   {const float g0=.372f+.018f*std::cos(2*w),x=s-g0,in=std::exp(-std::pow(w/.95f,6.f));k+=in*.060f*(x<0?std::exp(x*26):std::max(0.f,1-x*95));}q.y*=k;q.z*=k;return q;};
 auto T=[&](float s){return std::clamp((s-lip_)/(H.s-lip_),0.f,1.f);};
 auto edge=[&](float s){float t=T(s);return .010f+(H.y-.010f)*t*t;};
 // A deep U, but no wider than the head is at the height of the lips, or the floor would stand out through the cheek.
 auto wide=[&](float s){const float e=edge(s),r=e/g(s,e<0?2:1);return std::min(.945f*g(s,3)*std::pow(std::max(.05f,1-r*r),.44f),.93f*g(H.s,3)*std::pow(1-std::pow(1-T(s),2.2f),1/2.2f));};
 sheet(o,96,56,Skin,false,[&](float u,float v,unsigned*){return ring_(H.s+u*(1-H.s),v*tau);});
 // Each jaw is one sheet, hide without and flesh within. How far out of the
 // mouth a point lies goes along in u, and the line between them is drawn there.
 auto mark=[&](unsigned from){for(unsigned i=from;i<o.points.size();i++)o.points[i].v=2;};
 auto depth=[&](float s,float a,bool upper){if(s<lip_+.002f)return 2.f;auto q=ring_(s,a);const float m=edge(std::min(s,H.s)),h=upper?m-q.y:q.y-m;if(h<0)return std::min(2.f,1-h*24);return std::clamp(std::fabs(q.z)/std::max(wide(s),1e-4f)*(upper?1.f:.97f),0.f,2.f);};
 auto turn_=[&](float s,float v,bool upper){const float e=std::max(s,lip_+.004f);return lipped(v,edge(std::min(e,H.s)),wide(std::min(e,H.s))*(upper?1.f:1.03f),upper,[&](float a){return ring_(s,a);});};
 {const unsigned from=unsigned(o.points.size());
 sheet(o,60,120,Skin|Upper,false,[&](float u,float v,unsigned*){
   float s=H.s*u*u*(2-u);auto q=ring_(s,turn_(s,v,true));if(s<.0075f){float f=1-s/.0075f;f=std::sqrt(1-f*f);q.y*=f;q.z*=f;}   // the snout closes
   if(s>lip_){float m=edge(s),w=wide(s);if(q.y<m){float x=std::fabs(q.z)/std::max(w,1e-4f);
     q.y=x<1?std::max(m,std::min(m+.062f*std::sqrt(std::max(0.f,1-x*x))*std::min(1.f,(s-lip_)/.05f),.62f*g(s,1))):m+(q.y-m)*std::min(1.f,(x-1)*2.f);}}
   return q;});
 for(int i=0;i<=60;i++)for(int j=0;j<=120;j++){float u=i/60.f,s=H.s*u*u*(2-u);o.points[from+i*121+j].u=depth(s,turn_(s,j/120.f,true),true);}mark(from);}
 {const unsigned from=unsigned(o.points.size());auto along=[&](float u){float t=u*u*(3-2*u);return lip_+.003f+(H.s+.011f-lip_-.003f)*t;};     // it runs on a little under the hide of the neck, so that no seam opens

 sheet(o,44,120,Skin|Lower,false,[&](float u,float v,unsigned*){
   float t=u*u*(3-2*u),s=along(u),w=wide(s),m=edge(s);const float a_=turn_(s,v,false);auto q=ring_(s,a_);
   q.z*=w/std::max(g(s,3),1e-4f)*1.04f;float deep=std::min(1.f,std::sqrt(t*4.f)+.05f);
   if(q.y>m){float x=std::fabs(q.z)/std::max(w,1e-4f);q.y=m-.050f*std::sqrt(std::max(0.f,1-x*x))*std::min(1.f,t*4);}
   else q.y=m+(q.y-m)*deep*.92f;
   // At the back it lies flush with the body, or a step shows when it drops.
   {float f=std::max(0.f,(t-.70f)/.30f);f*=f*(3-2*f);auto e=ring_(s,a_);if(e.y<m)q+=(e-q)*f;}
   return q;});
 for(int i=0;i<=44;i++)for(int j=0;j<=120;j++)o.points[from+i*121+j].u=depth(along(i/44.f),turn_(along(i/44.f),j/120.f,false),false);mark(from);}
 // The gullet begins where palate and floor end, on the same line, and narrows into the dark.
 sheet(o,18,48,Gullet,true,[&](float u,float v,unsigned*){const float a=v*tau,k=std::pow(u,.6f);
   return simd_make_float3(H.s+.150f*(1-u*u),H.y+(std::sin(a)>0?.062f:.050f)*std::sin(a)*k,wide(H.s)*std::cos(a)*k);});
 // Cheeks: skin of the flank that lies folded behind the lips and is drawn out
 // between them as they part. It bends as the body does, so it cannot tear.
 for(float h:{-1.f,1.f})for(int in=0;in<2;in++)
   sheet(o,20,24,in?Gullet:Sinew,(h>0)==(in==0),[&](float u,float v,unsigned*){
     const float hollow=std::pow(std::fabs(2*v-1),2.2f),from=H.s*(.80f-.30f*hollow),s=from+(H.s+.030f-from)*u,y=-.018f-.068f*v,r=y/g(s,2);
     return simd_make_float3(s,y,h*g(s,3)*std::pow(1-r*r,.46f)*(std::min(.962f,wide(std::min(s,H.s))/g(s,3)*(1.01f-.17f*v*(1-u))+(y>edge(std::min(s,H.s))?.1f:0.f))+(in?-.032f:0.f)+.030f*u*u*u));});
 // A tongue, thick as a longboat.
 sheet(o,26,18,Gullet|Lower,false,[&](float u,float v,unsigned*){float s=.085f+(H.s-.110f)*u,a=v*tau,k=std::sqrt(std::max(0.f,1-std::pow(1-std::min(1.f,u*3.2f),2.f)));
   return simd_make_float3(s,edge(std::min(s,H.s))-.030f+(.030f+.018f*u)*k*std::sin(a)*(std::sin(a)<0?.2f:1.f),.52f*wide(std::min(s,H.s))*k*std::cos(a));});
 for(float h:{-1.f,1.f}){
   const float a=h>0?.80f:3.14159f-.80f;auto c=ring_(.150f,a);const simd_float3 n=simd_normalize(simd_make_float3(-.34f,.55f*std::sin(a),std::cos(a))),x=simd_normalize(simd_cross(n,simd_make_float3(0,1,0))),y=simd_cross(x,n);
   const float R=.0150f;c-=n*(.30f*R);
   {const unsigned base=unsigned(o.points.size());sheet(o,16,24,Eye|Upper,h<0,[&](float u,float v,unsigned*){float t=u*3.14159f,b=v*tau;return c+(n*std::cos(t)+(x*std::cos(b)+y*std::sin(b))*std::sin(t))*R;});outward(o,base,16,24);}
   for(int k=0;k<2;k++){const unsigned base=unsigned(o.points.size());sheet(o,30,10,Skin|Upper,h<0,[&](float u,float v,unsigned*){float t=u*tau,b=v*tau,r=R*(.98f+.30f*k),g=R*(.30f-.05f*k)*(std::sin(t)>0?1.35f:1.f);auto e=x*std::cos(t)+y*(std::sin(t)*(.72f+.12f*k));return c+n*(R*(.36f-.30f*k))+e*(r+g*std::cos(b))+n*(g*std::sin(b));});outward(o,base,30,10);}}
 // Fangs of every length, none of them straight. The great ones stand outside
 // the lip and lie over the other jaw when the mouth is shut.
 for(int jaw=0;jaw<2;jaw++)for(int row=0;row<2;row++){
   int n=row?21:jaw?20:23;
   for(int i=0;i<n;i++){
     float t=(i+.5f)/n*2-1,a=std::fabs(t);if(jaw&&!row&&a>.86f)continue;const float r1=noise1(i*3.1f+7*jaw+31*row),r2=noise1(i*5.7f+13*jaw+17*row),r3=noise1(i*9.3f+3*jaw+5*row);
     float s=lip_+.012f+(H.s-.061f-lip_)*(1-std::cos(a*1.5708f))+.016f*row,z=std::copysign(wide(s)*(row?.80f:1.03f),t)*std::min(1.f,a*7);
     float dir=jaw?1.f:-1.f,tall=(row?.018f+.016f*r1:.034f+.022f*r1+(r2>.74f?.026f:0))*(1.12f-.55f*a)*(jaw?.88f:1.f);
     simd_float3 root=simd_make_float3(s,edge(s)-dir*.010f,z),tip=root+simd_make_float3((.08f+.24f*a)*tall+.016f*(r2-.5f),dir*tall,(row?-.10f:.16f)*z+.018f*(r3-.5f));
     thorn(o,root,tip,simd_make_float3(-.12f*tall,0,.12f*std::copysign(tall,t)),.0050f+.085f*tall,Tooth|(jaw?Lower:Upper),6,9);
   }}
 auto v3=[](float s,float y,float z){return simd_make_float3(s,y,z);};
 // A torn sail down its back, on spines.
 fin(o,64,8,.004f,[&](float v,simd_float3&a,simd_float3&b,simd_float3&n){
   // here v runs along the back, and the fin stands from a up to b
   float s=.300f+.560f*v,y=g(s,1)*.90f,rib=v*15;float sag=std::fabs(rib-std::round(rib))*2,tall=.070f*std::sin(std::min(1.f,v*1.6f+.18f)*2.4f)*(1-.62f*v)*(1-.42f*sag)*(.72f+.5f*noise1(rib*.7f+2));
   a=v3(s,y,0);b=v3(s+.55f*tall+.010f,y+tall,0);n=v3(0,0,1);});
 for(int i=0;i<15;i++){float v=(i+.0f)/15.f+.001f,s=.300f+.560f*v,y=g(s,1)*.88f,tall=.076f*std::sin(std::min(1.f,v*1.6f+.18f)*2.4f)*(1-.62f*v)*(.80f+.5f*noise1(i*.7f+2));
   thorn(o,v3(s-.004f,y,0),v3(s+.62f*tall+.010f,y+tall*1.12f,0),v3(-.10f*tall,0,0),.0050f*(1-.5f*v),Skin);}
 for(float h:{-1.f,1.f}){
   // Wings with rays that stand out past the skin between them.
   fin(o,44,12,.010f,[&](float v,simd_float3&a,simd_float3&b,simd_float3&n){float out=.095f+.165f*v,y=-.062f-.058f*v;a=v3(.355f+.120f*v*v,y,h*out);
     float ray=v*7,rag=.026f*(1-std::fabs(2*(ray-std::floor(ray))-1))*(.25f+v),chord=.112f*std::sqrt(std::max(0.f,1-std::pow(v,3.2f)))*(1-.30f*v);b=v3(a.x+chord+rag*(v<.97f),y-.008f,h*(out-.030f*v));n=simd_normalize(v3(0,1,h*.42f));});
   fin(o,12,6,.005f,[&](float v,simd_float3&a,simd_float3&b,simd_float3&n){float out=.045f+.050f*v,y=-.045f-.030f*v;a=v3(.62f+.03f*v,y,h*out);b=v3(a.x+.004f+.050f*std::sqrt(std::max(0.f,1-v*v*v)),y,h*(out-.008f*v));n=simd_normalize(v3(0,1,h*.6f));});
 }
 // Its tail: a ragged vertical fan.
 fin(o,40,10,.005f,[&](float w,simd_float3&a,simd_float3&b,simd_float3&n){float v=w*2-1,h=std::fabs(v),y=v*.092f,rag=std::fabs(std::sin(v*14));a=v3(.925f+.050f*h*h,y,0);b=v3(1.045f-.030f*h-.022f*rag*(.4f+noise1(v*7+9)),y*1.06f,0);n=v3(0,0,1);});
 return o;
}

// ---- The white whale ----
inline const float whale[][4]={{0,.0002f,.0002f,.0002f},{.0018f,.034f,.024f,.026f},{.009f,.058f,.040f,.043f},{.032f,.075f,.050f,.056f},{.09f,.084f,.057f,.065f},{.17f,.088f,.068f,.073f},{.26f,.090f,.080f,.081f},
 {.36f,.088f,.087f,.083f},{.47f,.077f,.080f,.074f},{.60f,.056f,.058f,.053f},{.72f,.041f,.043f,.036f},{.82f,.031f,.032f,.0215f},{.895f,.0225f,.0225f,.0125f},{.945f,.0125f,.0125f,.0085f},{.988f,.0025f,.0025f,.0030f}};
// Back, belly and half the breadth at a station, in spans, of those with a spine.
simd_float3 section(int kin,float s){const float (*t)[4]=kin==0xcd?whale:kin==0xca?maw:girth;const int n=kin==0xcd?15:kin==0xca?14:17;return simd_make_float3(line(t,n,s,1),line(t,n,s,2),line(t,n,s,3));}
inline Form makeWhale(){
 Form o;const float tau=6.2831853f;const auto H=hinged(0xcd);const float lip_=.046f;
 auto g=[&](float s,int c){return line(whale,15,s,c);};
 auto ring_=[&](float s,float a){
   // The head is a box with its edges worn round.
   float box=1-std::clamp((s-.18f)/.14f,0.f,1.f);auto q=hoop(whale,15,s,a,.94f-.16f*box,.90f-.10f*box,.94f-.20f*box);
   float k=1+.012f*(noise1(s*52+4*std::sin(a))-.5f)*std::clamp((s-.24f)*8,0.f,1.f);q.y*=k;
   // No fin on its back: a low hump that rises by degrees and ends short, and knuckles from there to the tail.
   if(const float d=std::sin(a);d>0&&s>.42f){
     const float ridge=std::pow(d,9.f),wide_=std::pow(d,2.6f),up=std::clamp((s-.42f)/.225f,0.f,1.f),off=std::clamp((s-.648f)/.046f,0.f,1.f);
     float tall=.0160f*up*up*(3-2*up)*(1-off*off*(3-2*off));q.y+=tall*wide_;
     if(s>.685f&&s<.905f){const float x=(s-.685f)/.0367f;q.y+=.0072f*(1-.10f*x)*std::pow(std::fabs(std::sin(3.14159f*x)),.75f)*ridge;}}
   return q;};
 auto T=[&](float s){return std::clamp((s-lip_)/(H.s-lip_),0.f,1.f);};
 auto wide=[&](float s){float t=T(s);return (.0135f+.0020f*t+.0290f*std::pow(t,2.6f))*std::sqrt(std::min(1.f,t*18));};
 auto edge=[&](float s){float t=T(s);return -.0425f+(H.y+.0425f)*t;};
 sheet(o,190,72,Skin,false,[&](float u,float v,unsigned*){return ring_(H.s+u*(.988f-H.s),v*tau);});
 sheet(o,46,72,Skin|Upper,false,[&](float u,float v,unsigned *k){
   float s=H.s*u*u*(2-u);auto q=ring_(s,v*tau);
   if(s>lip_){float m=edge(s),w=wide(s),t=T(s),x=std::fabs(q.z)/std::max(w,1e-4f);if(q.y<m){
     // The under side of the head is flat, with a groove the jaw lies in.
     float flat_=m+(q.y-m)*(.10f+.90f*std::pow(t,3.f));q.y=x<1?m+.007f*(1-x*x):flat_+(m-flat_)*std::max(0.f,1-(x-1)*2.5f);if(k&&x<1.02f)*k=Gullet|Upper;}}
   return q;});
 sheet(o,40,40,Skin|Lower,false,[&](float u,float v,unsigned *k){
   float t=u*u*(3-2*u),s=lip_+.002f+(H.s+.014f-lip_-.002f)*t,w=wide(s),m=edge(std::min(s,H.s)),a=v*tau,c=std::cos(a),d=std::sin(a);
   float deep=(.0135f+.004f*t+(g(H.s,2)+H.y-.0175f)*std::pow(t,3.2f))*std::min(1.f,std::sqrt(t*14)+.1f);
   simd_float3 q=simd_make_float3(s,d>0?m-.004f*(1-c*c):m+deep*d,1.05f*std::max(w,.0012f)*std::copysign(std::pow(std::fabs(c),.8f),c));
   // Toward the hinge it widens into the throat, so that open or shut it is one skin.
   float f=std::clamp((t-.58f)/.36f,0.f,1.f);f*=f*(3-2*f);
   // The head is not at its widest where the lips are: the corner is sewn to the cheek at the height of the lip.
   const float at=std::min(s,.985f);float cheek=0;for(int i=0;i<=48;i++){auto e=ring_(at,-tau*.25f*i/48);if(e.y<=m){cheek=std::fabs(e.z);break;}}
   if(d<0){auto e=ring_(at,a);if(e.y>m){e.y=m;e.z=std::copysign(cheek,c);}e.y*=1.004f;e.z*=1.004f;q+=(e-q)*f;}else q.z+=(.96f*cheek*std::copysign(std::pow(std::fabs(c),.8f),c)-q.z)*f;
   if(k&&d>.02f&&std::fabs(c)<.96f)*k=Gullet|Lower;
   if(k&&u>.999f)*k&=7u;
   return q;});
 sheet(o,8,32,Gullet,true,[&](float u,float v,unsigned*){auto q=ring_(H.s+.003f,v*tau);q.x+=.03f*(1-u*u);q.y*=.93f*u;q.z*=.93f*u;return q;});
 for(float h:{-1.f,1.f}){auto c=ring_(.246f,h>0?-.36f:3.14159f+.36f);const simd_float3 n=simd_normalize(simd_make_float3(-.10f,-.10f,h)),x=simd_normalize(simd_cross(n,simd_make_float3(0,1,0))),y=simd_cross(x,n);const float R=.0050f;
   {const unsigned base=unsigned(o.points.size());sheet(o,12,16,Eye,h<0,[&](float u,float v,unsigned*){float t=u*3.14159f,b=v*tau;return c-n*(.45f*R)+(n*std::cos(t)+(x*std::cos(b)+y*std::sin(b))*std::sin(t))*R;});outward(o,base,12,16);}
   // Heavy lids all round it, sunk into the cheek.
   for(int k=0;k<2;k++){const unsigned base=unsigned(o.points.size());sheet(o,28,10,Skin,h<0,[&](float u,float v,unsigned*){float t=u*tau,b=v*tau,r=R*(1.02f+.62f*k),g=R*(.42f-.10f*k);auto e=x*(1.25f*std::cos(t))+y*(std::sin(t)*(.72f+.10f*k));return c+n*(R*(.10f-.24f*k))+e*(r+g*std::cos(b))+n*(g*std::sin(b));});outward(o,base,28,10);}}
 // Teeth in the lower jaw only: pegs, some worn down.
 for(int side=0;side<2;side++)for(int i=0;i<21;i++){float t=(i+.6f)/22,s=lip_+.006f+(H.s-.050f-lip_)*t,h=side?1.f:-1.f,tall=(.0125f+.003f*noise1(i*2.3f+side*9))*(1-.45f*t)*(noise1(i*4.1f+side*3)>.86f?.45f:1.f);
   simd_float3 root=simd_make_float3(s,edge(s)-.003f,h*.78f*wide(s));thorn(o,root,root+simd_make_float3(.0025f,tall,h*.0030f),simd_make_float3(0,0,h*.0006f),.0030f,Tooth|Lower,5,8);}
 auto v3=[](float s,float y,float z){return simd_make_float3(s,y,z);};
 // Flukes: broad triangles, the back edge all but straight, with a deep notch between.
 fin(o,72,12,.0100f,[&](float w,simd_float3&a,simd_float3&b,simd_float3&n){float v=w*2-1;v=std::copysign(1-std::pow(1-std::fabs(v),1.7f)*(1),v);const float h=std::fabs(v),z=v*.138f,end=std::sqrt(std::max(0.f,1-std::pow(h,9.f)));
   const float lead=.905f+.080f*std::pow(h,1.22f)+.012f*std::pow(h,7.f),trail=1.012f-.030f*std::exp(-std::pow(h/.055f,1.6f))+.004f*std::sin(3.1416f*h)-.010f*h*h;
   a=v3(lead,0,z);b=v3(lead+std::max(.0012f,(trail-lead)*end),0,z);n=v3(0,1,0);});
 // Flippers: short square paddles with a round end.
 for(float h:{-1.f,1.f})fin(o,26,12,.0130f,[&](float v,simd_float3&a,simd_float3&b,simd_float3&n){v=1-std::pow(1-v,1.8f);const float out=.062f+.078f*v,y=-.052f-.044f*v,mid=.318f+.040f*v,half=.0235f*(.86f+.24f*std::sin(2.6f*v))*std::sqrt(std::max(0.f,1-std::pow(v,5.f)));
   a=v3(mid-std::max(.0008f,half),y,h*out);b=v3(mid+std::max(.0008f,half),y-.003f,h*(out-.006f*v));n=simd_normalize(v3(0,1,h*.55f));});
 return o;
}
// ---- The great squid ----
enum {Cup=5};
inline const float mantle[][4]={{0,.050f,.050f,.060f},{.05f,.105f,.105f,.118f},{.13f,.176f,.160f,.206f},{.22f,.218f,.190f,.250f},{.31f,.236f,.196f,.256f},{.43f,.268f,.215f,.282f},{.57f,.298f,.240f,.312f},{.73f,.288f,.235f,.300f},{.87f,.210f,.175f,.220f},{.96f,.112f,.095f,.118f},{1,.004f,.004f,.004f}};
inline Form makeKraken(){
 Form o;const float tau=6.2831853f;
 auto warts=[&](float s,float a){return .020f*(noise1(s*19+3*std::cos(a))-.5f)+.030f*(noise1(s*7+3*std::sin(a)+5)-.5f)+.010f*(noise1(s*47+9*std::cos(a+1))-.5f);};
 auto ring_=[&](float s,float a){auto q=hoop(mantle,11,s,a,.96f,.94f,.96f);float k=1+2.2f*warts(s,a)*std::min(1.f,s*12)*std::min(1.f,(1-s)*8);
   // Slack skin: folds that run round the neck and sag between the eyes and the sac.
   float d=std::sin(a),w=noise1(s*25+2.6f*std::cos(a)+1.7f*std::sin(2*a)+3),r=1-std::fabs(2*w-1),slack=std::exp(-std::pow((s-.36f)/.20f,4.f)),w2=noise1(6*std::cos(a)+s*7+20),sac=std::clamp((s-.45f)/.2f,0.f,1.f)*std::min(1.f,(1-s)*5);
   k+=.075f*slack*(r*r-.35f)+.055f*sac*(w2-.5f)+.05f*std::exp(-std::pow((s-.30f)/.07f,2.f)-std::pow((std::fabs(std::cos(a))-.81f)/.28f,2.f))*std::clamp(d*5,0.f,1.f);
   q.y*=k;q.z*=k;return q;};
 sheet(o,170,130,Skin,false,[&](float u,float v,unsigned*){return ring_(u,v*tau);});
 for(float h:{-1.f,1.f}){
   const float a=h>0?.62f:3.14159f-.62f;auto c=ring_(.300f,a),c0=ring_(.300f,a)*.90f;c0.x=.300f;simd_float3 n=simd_normalize(simd_make_float3(-.06f,.75f*c.y,c.z)),x=simd_normalize(simd_cross(n,simd_make_float3(0,1,0))),y=simd_cross(x,n);
   // The ball, and heavy lids round it.
   {const unsigned base=unsigned(o.points.size());sheet(o,20,28,Eye,h<0,[&](float u,float v,unsigned*){float t=u*3.14159f,b=v*tau;return c0+(n*std::cos(t)+(x*std::cos(b)+y*std::sin(b))*std::sin(t))*.066f;});outward(o,base,20,28);}
   for(int k=0;k<3;k++){const unsigned base=unsigned(o.points.size());sheet(o,36,14,Skin,h<0,[&](float u,float v,unsigned*){float t=u*tau,b=v*tau,R=.060f+.021f*k+.0025f*std::sin(3*t+k),g=.0160f-.0028f*k;auto e=x*std::cos(t)+y*(std::sin(t)*(.80f+.08f*k));return c0+n*(.036f-.016f*k)+e*(R+g*std::cos(b))+n*(g*std::sin(b));});outward(o,base,36,14);}
 }
 // Between the arms the skin runs on as a web, a sixth of the way up them and
 // hollowed at its edge. A point of it hangs between two arms: which, and how far
 // from the one to the other, is packed in spare (see beastPoint).
 for(int i=0;i<8;i++)for(float h:{-1.f,1.f}){
   const unsigned base=unsigned(o.points.size());constexpr int m=16,n=14;
   for(int a=0;a<=m;a++)for(int b=0;b<=n;b++){const float u=float(a)/m,v=float(b)/n,reach=.185f*(1-.40f*std::sin(3.14159f*v));
     o.points.push_back({.022f+u*reach,h*.0016f*(1-.6f*u),0,0,h,0,u,v,unsigned(Web),unsigned(i+1)|unsigned((i+1)%8+1)<<4|unsigned(v*255+.5f)<<8});}
   for(int a=0;a<m;a++)for(int b=0;b<n;b++){const unsigned c=base+a*(n+1)+b,d=c+n+1;for(unsigned x:{c,d,c+1,c+1,d,d+1})o.faces.push_back(x);}
 }
 // The funnel under its neck, through which it drives itself backward.
 {const unsigned base=unsigned(o.points.size());static const float pipe[7][2]={{0,.052f},{.35f,.050f},{.70f,.040f},{1.f,.034f},{1.03f,.027f},{.90f,.021f},{.45f,.020f}};
  sheet(o,18,20,Skin,false,[&](float u,float v,unsigned*){float t=u*6;const int j=std::min(5,int(t));t-=j;const float x=pipe[j][0]+(pipe[j+1][0]-pipe[j][0])*t,r=pipe[j][1]+(pipe[j+1][1]-pipe[j][1])*t,b=v*tau;
    return simd_make_float3(.330f-.215f*x,-.168f-.022f*x+r*std::sin(b)*.85f,r*1.15f*std::cos(b));});
  outward(o,base,18,20);}
 for(int i=0;i<8;i++){
   const unsigned from=unsigned(o.points.size());
   auto r=[&](float u){return .0400f*std::pow(1-u,.85f)+.0030f;};
   sheet(o,110,18,Skin,false,[&](float u,float v,unsigned*){float a=v*tau,g=r(u)*(u>.995f?.1f:1)*(1+1.6f*(.05f*(noise1(u*60+i*7+2*std::cos(a))-.5f)+.05f*(noise1(u*23+i*3+3*std::sin(a))-.5f)));
     float d=std::sin(a),c=std::cos(a);return simd_make_float3(u,g*(d<0?.80f*d:d),g*c);});
   // Suckers, two rows, each a cup with a thick rim.
   for(int k=0;k<66;k++){const float u=.10f+.875f*std::pow((k+.5f)/66,.86f),h=(k&1)?1.f:-1.f,g=r(u),q=g*.44f;const simd_float3 c=simd_make_float3(u,-.70f*g,h*.46f*g),n=simd_normalize(simd_make_float3(0,-1,h*.34f)),y=simd_make_float3(1,0,0),x=simd_cross(n,y);
     static const float rim[7][2]={{.62f,-.25f},{.92f,.10f},{1.f,.38f},{.88f,.55f},{.66f,.46f},{.42f,.14f},{.02f,.02f}};
     sheet(o,6,10,Cup,false,[&](float w,float v,unsigned*){float t=w*6;int j=std::min(5,int(t));t-=j;float R=rim[j][0]+(rim[j+1][0]-rim[j][0])*t,H=rim[j][1]+(rim[j+1][1]-rim[j][1])*t,b=v*tau;return c+(x*std::cos(b)+y*std::sin(b))*(q*R)+n*(q*H);});}
   for(unsigned k=from;k<o.points.size();k++)o.points[k].spare=unsigned(i+1);
 }
 return o;
}
}
