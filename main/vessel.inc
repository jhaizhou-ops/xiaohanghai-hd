// Signed, damped wave equation in a ship-centred moving window. R = elevation,
// G = vertical velocity, B = aerated surface, A = entrained bubbles. A texel
// spans 0.25 hull units. Old waves remain in world coordinates through turns.
#include "loft.inc"
#include "model/atlas41.inc"
float caravelDeck(float x,uint hull){
 if(hull>=18)return atlasFloor(x,hull);
 if(hull==17)return abs(x)>10.50?2.42:1.38;
 if(hull==16)return abs(x)>10.50?2.36:1.32;
 if(hull==15)return abs(x)>10.50?2.30:1.30;
 if(hull==14)return abs(x)>10.30?1.95:1.1;
 if(hull==13)return abs(x)>10.65?2.32:1.58;
 if(hull==11)return abs(x)>9.45?1.60:.90;
 if(hull==12)return abs(x)>11.35?1.85:.90;
 if(hull==10)return abs(x)>10.7?1.60:.90;
 if(hull==9){float t=(x+2.)/18.;return 1.53*t*t+.244*max(0.f,-13.-x)+(x< -12.6?8.72:x< -7.8?6.68:x>9.8?6.08:4.6);}
 if(hull==7){float t=(x+2.8)/18.;return 1.93*t*t+.365*max(0.f,-12.-x)+(x< -8.8?5.74:3.55);}
 if(hull==8){float t=(x-.15)/18.;return .895*t*t+.155*max(0.f,-13.-x)+2.84;}
 if(hull==5){float t=(x-1.5)/18.;return .62*t*t+.15*max(0.f,-13.-x)+(x< -8.?5.65:x>10.7?4.52:3.64);}
 if(hull==6){float t=(x-.55)/18.;return 1.08*t*t+.188*max(0.f,-13.-x)+(x< -12.6?8.93:x< -7.6?6.93:x>9.2?7.45:4.70);}
 if(hull==4){float t=(x-1.)/18.;return .91*t*t+.16*max(0.f,-13.-x)+(x< -8.4?6.35:x>12.85?5.15:3.85);}
 if(hull==3){float t=(x-1.5)/18.;return .68*t*t+.142*max(0.f,-13.-x)+(x< -9.?4.66:2.92);}
 if(hull==2){float t=(x-1.5)/18.;return 2.86+.68*t*t+.142*max(0.f,-13.-x)+(x< -9.?1.8:0.);}
 float u=(x-2.)/18.;return 3.15+.82*u*u+.22*max(0.f,-12.f-x)+(x< -8.?2.4:0.);}
#include "hydro.inc"
float4 sampleTrail(texture2d<half> wake,float2 pos){
 return float4(wake.sample(lin,pos/192.+.5,level(0)));
}
// The sheet of living water lies round the flagship, in a fight round the fight.
// Its last strip belongs to the open sea.
inline float2 onSheet(float2 at,constant Params& p){return (at-p.sheetAt)/p.link45.z;}
inline float sheetEdge(float2 s){return 1.-smoothstep(80.,93.,max(abs(s.x),abs(s.y)));}
float4 localTrail(texture2d<half> wake,float2 pos,constant Params& p){
 return sampleTrail(wake,onSheet(pos*p.wing.z+p.wing.xy,p))/float4(p.wing.zz,1,1);
}
// Displacement at slow headway precedes planing-speed spray. Blend the
// two regimes in water-relative units, including the coast down to rest.
float displacementBand(float speed){
 return smoothstep(.07,3.6,speed)*(1.-smoothstep(4.2,10.2,speed));
}
#include "canvas.inc"
#include "wash.inc"
#include "ports.inc"
#include "crew.inc"
#include "surface.inc"
#include "repairs.inc"
#include "livery.inc"

struct HullPoint {packed_float3 pos;uint shade;float2 uv;};
struct HullV {float4 screen [[position]];float3 local,rel,rgb;float2 uv;uint kind [[flat]];half3 soft;half3 canvasNormal;
#ifdef FORGE_SHIP
 float2 art;                                                // 手绘那幅画的位置
#endif
};
#include "stroke.inc"
#include "pennant.inc"
#if defined(DUEL_DAMAGE)
// Cloth that touches the sea has to know where the sea is.
#define TIDE88 ,texture2d_array<half> tide88
#define SEA88 ,tide88
#else
#define TIDE88
#define SEA88
#endif
#include "figure/carved.metal.inc"
#include "crest.inc"
#include "caravel.inc"
#include "insignia.inc"
// Use the ocean's actual sun for the shadow atlas and all materials.
float3 lightSpace(float3 pos,float3 L){
 float3 X=normalize(cross(L,float3(0,1,0)));
 float3 Y=cross(X,L);
 float3 P=pos-float3(0,14,0);
 return float3(dot(P,X)/30,dot(P,Y)/31,.5-dot(P,L)/170);
}
HullV object(HullPoint h,constant Params& p,device const Pose& q,device const ClothNode *cloth,device const float4* marks,device const Bone* crew TIDE88){
 if(kin108==1u||(kin108!=2u&&(h.shade>>28)<13)){
    HullV out=caravelObject(h,p,q,marks SEA88);
    if(const uint fame=p.crest.x>>4&3u;fame&&h.uv.y>-6999.)out.rgb=legendDye(fame,out.kind&127u,out.rgb,out.local);      // 终极船的涂装，见 livery.inc
#if defined(DUEL_DAMAGE)
    uint j=kin108==1u?0u:h.shade>>28,mat=(h.shade>>24)&15u;
    if(p.battery50.w>0. && j>=1u && j<=6u){
       uint mast=(j-1u)%3u;
       uint lift=uint(floor((h.uv.y+2.5)/8.));
       if(lift==4u||(p.hull<18&&!isGalleon(p.hull)))lift=0u;
       if(p.hull==4&&mast==2u)mast=0u;
       if(mat==5u || mat==14u || j>=4u){
          out.kind|=(1u+mast+3u*lift)<<10u;
          if(j>=4u)out.kind|=0x10000u;
       }
    }
#endif
    return out;
 }
 float3 P=h.pos;
 uint m=(h.shade>>24)&15,joint=h.shade>>28;
 float2 v=h.uv;half3 pleat=0;
 if(kin108==2u||joint>=13){                                 // 值班的人那几份模型，部位号全是 13 到 15
    uint index=min(uint(keyOf(floor(v.x),7))*joints+uint(round(fract(v.x)*32.)),8u*joints-1u);      // 骨头那块缓冲只有八个人
    Bone B=crew[index];
    if(p.scale>1.6 || m==10)P=tailor(P,index/joints,index%joints,m,p);
    float3 n=boneNormal(v.y);
    float3 N=normalize(n.x*B.x+n.y*normalize(B.y)+n.z*B.z);
    float3 point=worldAt(B,P.x,P.y,P.z);
#if defined(DUEL_DAMAGE)
    // A crew member belongs to one section at the pelvis. This avoids
    // bisecting limbs or warping rope triangles near a bulkhead.
    if(p.fracture52.y>.42)point=section52(point,hullBand52(crew[(index/joints)*joints].o.x,p.fracture52),p);
#endif
    float3 R=q.a*point.x+q.b*point.y+q.c*point.z;
    float3 color=float3((h.shade>>16)&255,(h.shade>>8)&255,h.shade&255)/255.;
    return {float4(0),point,R,color,P.xy,32+m,half3(q.a*N.x+q.b*N.y+q.c*N.z)};
 }
 if(joint>=10&&joint<=12){
   int number=keyOf(v.x,59);
   if(v.y<.5)P=stow(P,mountOrigin[number],marks[portBase+number].x,joint);
   m+=16;
 }
 if(m==15){
   P+=cloth[lineStart+keyOf(v.y,33)*13+keyOf(v.x,12)].pos.xyz;
   m=3;
 }
 if(m==4||m==6||m==11||m==12){
   int piece=joint==1?(P.y>20.?1:0):joint==2?(P.y>32.6?4:P.y>22.?3:2):joint==3?5:6;
   if(m==12){
     float loose=v.y-1.;
     P.x+=loose*(.085*p.flow.x+.054*sin(7.1*p.t+v.x*43.));
     P.z+=loose*(.096*p.flow.y+.063*cos(5.3*p.t+v.x*53.));
     P.y+=loose*.035*sin(10.*p.t+70.*v.x);
     v.y=1.;m=11;
   }
   float set=exposed(piece,p);
   float2 size=sizesOfCloth[piece];
   bool roll=v.y<0.;
   float run=roll?0.:v.y;
   float u=v.x;
   TakeUp wrap=takeUp(u,1.-set,size.y,roll?-1.-v.y:0.,float3(0,-1,0),float3(1,0,0));
   pleat=half3(float3(u,roll?-1.-v.y:-run-.01,wrap.radial));
   if(roll)P.y-=.024*v.y;
   else{
     P+=squareShift(piece,v,set)+clothOffset(cloth,piece,v)*set;
     P.x+=.096*(1.-set)*sin(3.141593*run)*sin(run*21.+.7*sin(u*21.));
     P.y-=(1.-set)*run*(1.-run)*(.18-.18*cos(37.69911*u));
   }
   P+=wrap.offset*(1.-smoothstep(0.,.32,run));
   v.y=roll?wrap.feed:1.-set+run*set;
   if(m==11)m=0;
   else if(piece==0 || piece==2)m+=64;
 }
 if(joint>0&&joint<=4){
   float x=joint==1?9.25:joint==2?-.58:joint==3?-10.92:23.42;
   float angle=joint==1?p.brace.x:joint==2?p.brace.y:joint==3?p.brace.z:.74*p.brace.x;
   P.xz=float2(x,0)+swing(P.xz-float2(x,0),angle);
 }
 if(m==5||m==14){
   int piece=joint==5?7:joint+1;
   int i=(piece-7)*3;
   float set=exposed(piece,p);
   float3 a=triAnchors[i],b=triAnchors[i+1],c=triAnchors[i+2];
   SailPoint sheet=triangularFurl(P,v,a,b,c,set);
   pleat=sheet.layer;
   P=sheet.pos;
   if(v.y>=0.){
      float3 pattern=float3(.64*sin(v.x*3.141593),0,.97*(1.-.76*v.x))*sin(v.y*3.141593);
      P+=pattern*(triangleDrop(set)-1.)+clothOffset(cloth,piece,v)*triangleDrop(set);
   }
   v=sheet.tex;
   if(m==14)m=0;
   else if(piece==7)m=69;
 }
 if(joint==5||joint==7){
   float pivot=joint==5?-10.92:-16.05;
   P.xz=float2(pivot,0)+swing(P.xz-float2(pivot,0),-.62*p.brace.z);
 }
 if(joint==6)P=turnRudder(P,-p.brace.w,p.hull);
 if(m==7||m==8){
   int panel=P.y<18.?(P.z<0?14:15):P.x>3.?11:P.x< -6.?13:12;
   float span=panel==12?5.25:panel==11?4.05:panel==13?2.71:1.96;
   float height=panel==12?1.39:panel==11?1.08:panel==13?.95:.97;
   float reach=span*v.x*(1.-.13*(1.-abs(2.*v.y-1.))*powr(v.x,3.f));
   float3 top=P+float3(reach,height*v.y+.27*v.x-.16*sin(v.x*6.3),-.35*sin(v.x*7.3));
   float3 off=clothOffset(cloth,panel,v);
   float2 ripple=float2(1.62*off.z,2.8*off.y+sin(p.t*9.-6.*v.x));
   P=flyClear(top,v,span,height,panel>=14?.83:.58,.13,ripple,p,panel==12);
 }
 float3 color=float3((h.shade>>16)&255,(h.shade>>8)&255,h.shade&255)/255.;
 uint pigment=h.shade&0xffffff;
 if(P.y>4.4 && P.y<12. && !joint && (pigment==0xc99e5f || pigment==0xa7824a || pigment==0x194654) && m==0)m=13;
 color=paint(m,pigment,color,p.outfit);if(const uint fame=p.crest.x>>4&3u)color=legendDye(fame,m,color,P);
 if(joint==11 && m==29){m=16;color=mix(float3(.36,.173,.109),color,.52);}
 if(P.y>9. && joint<10 && m!=7 && m!=8)P=loadedRig(P,p);
 float3 R=q.a*P.x+q.b*P.y+q.c*P.z;
 return {float4(0),P,R,color,v,m,pleat};
}
float4 projectHull(float3 P,constant Params& p){
 return float4(2*focal*P.x*p.height/p.width,(1-2*skyline(p))*P.z+2*focal*P.y,P.z-10,P.z);
}
#include "lantern.inc"
#ifdef PLAIN_SEAT
#define SEAT_IN ,device const packed_float3* seat [[buffer(13)]]
#else
#define SEAT_IN
#endif
#if defined(DUEL_DAMAGE)
#define INPUT texture2d_array<half> tide88 [[texture(9)]],uint id [[vertex_id]],constant Params& p [[buffer(0)]],device const HullPoint* h [[buffer(1)]],device const Pose& q [[buffer(2)]],device const ClothNode* cloth [[buffer(4)]],device const float4* marks [[buffer(7)]],device const Bone* crew [[buffer(8)]] SEAT_IN
#else
#define INPUT uint id [[vertex_id]],constant Params& p [[buffer(0)]],device const HullPoint* h [[buffer(1)]],device const Pose& q [[buffer(2)]],device const ClothNode* cloth [[buffer(4)]],device const float4* marks [[buffer(7)]],device const Bone* crew [[buffer(8)]] SEAT_IN
#endif
// 船的位置先算好存下、几遍都只读（骁龙 8 至尊、8s 四代，见 port/gpu/mtl.mm 的 seatAll）：显卡先粗算一遍位置分块、再正式画，两遍算出来不一样，船会在块边上断开。平常不带，一个字不多
#ifdef PLAIN_SEAT
HullV seated(HullV o,float3 at){o.rel=at;return o;}
#define HULL seated(object(h[id],p,q,cloth,marks,crew SEA88),float3(seat[id]))
#else
#define HULL object(h[id],p,q,cloth,marks,crew SEA88)
#endif
// Differentiate the actual moving surface at the vertex, independently of
// triangle winding and LOD. This only runs for unfurled atlas panels in the
// main colour pass. Clamp the stencil at the yard and the foot.
float3 clothStation(float2 st,uint joint,int k,AtlasPanel panel,constant Params& p){
 float3 A=mix(panel.a.xyz,panel.b.xyz,st.x);
 float3 B=mix(panel.c.xyz,panel.d.xyz,st.x);
 float3 rest=mix(A,B,st.y);
 uint kind=5;
 half3 dummy=0;
 float2 uv=float2(st.x,st.y+float(k)*8.);
 float3 point=atlasRig(rest,uv,joint,kind,dummy,p);
 return point.y>9.?loadedRig(point,p):point;
}
#if defined(DUEL_DAMAGE)
#include "rig54.inc"
#include "patinaDamage.inc"
#endif
half3 canvasNormal43(HullPoint h,constant Params& p,device const Pose& q){
#ifdef PLAIN_SEA
 return 0;                                                 // 垫底版：这一项要把索具再算四遍，见 plainship.inc
#endif
#if defined(DUEL_DAMAGE)
 // Once the ship founders, the actual rendered triangles include the
 // hinge, separated hull section and water load missing in clothStation.
 if(p.damage51.w>=1.65)return 0;
#endif
 if(kin108==1u||kin108==2u)return 0;                       // 不动的船身、人：没有帆布，不必带上这一大段
 uint joint=h.shade>>28;
 if((p.hull<18&&!isGalleon(p.hull))||joint<1||joint>3||((h.shade>>24)&15)!=5)return 0;
 int k=liftOf(h.uv.y);
 float2 st=h.uv-float2(0,float(k)*8.);
 if(st.y<0.||st.y>1.)return 0;
 AtlasPanel panel=atlasCuts[sailSlot(p.hull)][joint-1][k];
 float2 s=float2(.033,0);
 float3 u=clothStation(saturate(st+s),joint,k,panel,p)-clothStation(saturate(st-s),joint,k,panel,p);
 float3 v=clothStation(saturate(st+s.yx),joint,k,panel,p)-clothStation(saturate(st-s.yx),joint,k,panel,p);
 float3 n=cross(u,v);
 float len2=dot(n,n);
 if(len2<1.e-10)return 0;
 return half3((q.a*n.x+q.b*n.y+q.c*n.z)*rsqrt(len2));
}
vertex HullV shipV(INPUT){
 HullV o=HULL;o.canvasNormal=canvasNormal43(h[id],p,q);o.screen=projectHull(q.o+o.rel*p.scale,p);return o;
}
vertex HullV mirrorV(INPUT){
 HullV o=HULL;
 float3 pt=q.o+o.rel*p.scale;
 pt.y=-2*p.eye-pt.y;o.screen=projectHull(pt,p);return o;
}
vertex float4 castV(INPUT){return float4(lightSpace(HULL.rel,sunDir(p)),1.);}
// The bench/oar batch never evaluates canvas, equipment or rig deformation.
vertex HullV benchV(INPUT){
 HullV o=rowObject(h[id],p,q,crew);
 o.screen=projectHull(q.o+o.rel*p.scale,p);
 return o;
}
vertex HullV benchReflectionV(INPUT){
 HullV o=rowObject(h[id],p,q,crew);
 float3 pt=q.o+o.rel*p.scale;
 pt.y=-2*p.eye-pt.y;
 o.screen=projectHull(pt,p);
 return o;
}
vertex float4 benchShadowV(INPUT){
 return float4(lightSpace(rowObject(h[id],p,q,crew).rel,sunDir(p)),1.);
}
fragment void castF(){}
#if defined(PLAIN_SEAT)&&!defined(FORGE_SHIP)
kernel void hullSeat(constant Params& p [[buffer(0)]],device const HullPoint* h [[buffer(1)]],device const Pose& q [[buffer(2)]],device const ClothNode* cloth [[buffer(4)]],
 device const float4* marks [[buffer(7)]],device const Bone* crew [[buffer(8)]],device packed_float3* seat [[buffer(13)]],
#if defined(DUEL_DAMAGE)
 texture2d_array<half> tide88 [[texture(9)]],
#endif
 uint id [[thread_position_in_grid]]){seat[id]=object(h[id],p,q,cloth,marks,crew SEA88).rel;}
#endif
#if defined(DUEL_DAMAGE)
#include "wreck51.inc"
#include "submerged83.inc"
vertex HullV castV51(INPUT){
 HullV o=HULL;
 o.screen=float4(lightSpace(o.rel,sunDir(p)),1.);return o;
}
fragment void castF51(HullV in [[stage_in]],constant Params& p [[buffer(0)]]){
 if(void51(in.uv,in.kind,p) || dot(in.rel,float3(0,1,0))<p.damage51.x-.9)discard_fragment();
}
#endif
#include "shadow44.inc"
// 影子图隔几张才重画一回，图里的船还在那一刻的船位上。船一转一晃，这块板子自己的旧样子可能比眼前更靠近太阳，
// 就把自己当成了遮挡，一张亮一张暗。这里算它的旧面顺着太阳方向靠前了多少（船身单位），比深浅时放宽这么多。
// 只放宽，不挪找的地方：帆朝着风，对海面几乎不动，帆影照眼前的位置找才对。没抄过船位的（船台上张张都画）不放宽。
// face 是这块面的朝向，长短正反都不要紧
inline float slack(float3 face,float3 P,float3 L,device const Pose& q){
 device const Pose& s=(&q)[2];
 if(dot(s.a,s.a)<.5)return 0.;
 const float3 d=(s.a-q.a)*P.x+(s.b-q.b)*P.y+(s.c-q.c)*P.z;
 const float n=dot(face,L),t=dot(face,d)*n,k=n*n;
 return min(max(t/max(k,.01*dot(face,face)),0.f)+.6*length(d),.6f);      // 后一半是紧挨着的邻居：隔壁那片瓦、旁边那根压条也一起挪了
}
float glance126(depth2d<float> sh,float3 P,float3 sun,float ease=0.){
 float3 clip=lightSpace(P,sun);constexpr sampler samp(coord::normalized,address::clamp_to_edge,filter::linear,compare_func::less_equal);
 if(any(abs(clip.xy)>1.)||clip.z>.998||clip.z<=0.)return 1.;
 return sh.sample_compare(samp,.5+clip.xy*float2(.5,-.5),clip.z-.0009-ease/170.);
}
float visibility(depth2d<float> sh,float3 P,float3 sun,float width,float ease=0.){
 float3 clip=lightSpace(P,sun);
 float2 st=.5+clip.xy*float2(.5,-.5);
 if(any(st<0.)||any(st>1.)||clip.z>.998||clip.z<=0.)return 1.;
 constexpr sampler samp(coord::normalized,address::clamp_to_edge,filter::linear,compare_func::less_equal);
 float2 dx=width*float2(.83,.41)/float(sh.get_width()),dy=float2(-dx.y,dx.x);
 float z=clip.z-.0007-ease/170.;
 return .25*(sh.sample_compare(samp,st+dx,z)+sh.sample_compare(samp,st-dx,z)+sh.sample_compare(samp,st+dy,z)+sh.sample_compare(samp,st-dy,z));
}
float lineAt(float x,float halfWidth){
 float aa=max(.0002f,fwidth(x)*.61);
 return 1.-smoothstep(halfWidth-aa,halfWidth+aa,abs(x));
}
float3 illuminate(float3 albedo,float3 sky,float3 ocean,float up,float ao,float beam,float diffuse,float3 solar){
 float3 ambient=mix(ocean,sky,.16+.84*up);
 float3 energy=(.70*ambient+.101)*ao+solar*diffuse*beam;
 return sqrt(max(float3(0),albedo*albedo*energy));
}
// Slope-distorted at 720p. Preserve real light, sail markings and shadow,
 // omit subpixel threads, wet specular and wood relief in the reflection.
fragment half4 mirrorF(HullV in [[stage_in]],texture2d<half> lion [[texture(8)]],constant Params &p [[buffer(0)]],
 depth2d<float> sh [[texture(0)]],texture2d<half> lights [[texture(1)]],device const Pose& q [[buffer(1)]]){
 float3 world=q.o+p.scale*in.rel;
#if defined(DUEL_DAMAGE)
 if(p.battery50.w>0. && (world.y< -p.eye-.15 || void51(in.uv,in.kind,p)))discard_fragment();

#endif
 float3 L=sunDir(p);
 Lighting E=incidentAt(lights,world,p);
 if(in.rgb.r<0.)in.rgb=stripes(in.uv);
 float3 base=in.rgb;
 uint m=in.kind&15;
#ifdef FORGE_SHIP
 if(crested(in.kind))base=forgePaint(base,in.rgb,in.art,p,lion);
#else
 if(crested(in.kind))base=crestPaint(base,in.rgb,in.uv,in.kind,p,lion);
#endif
 else if((in.kind&127u)>=68 && (in.kind&127u)<=70&&!(p.crest.x>>4&3u))base=sailInsignia(base,frontPigment(in.uv,m,p,q),p.identity,m,p.hull,(in.kind>>7)&7u,p.rigFit?!(p.rigFit&32u):p.liftStock>.5,command46(p),lion);
 else if((m==7||m==8)&&!(p.crest.x>>4&3u)){const uint2 e=ensign104(p);base=e.x>=7u&&e.x<=9u&&e.y!=0u?eastPennant(in.uv,m):flagInsignia(frontPigment(in.uv,m,p,q),e.y,m,e.x,command46(p)&&!(p.crest.x&64u),lion);}
 if((m==7||m==8)&&warSide(p)&&!crested(in.kind))base=warCloth(base,in.uv,m,p);
 float shade=p.overcast>=.98?1.:visibility(sh,in.rel,L,2.);
 shade=mix(shade,1.f,smoothstep(.76,.98,p.overcast));
 float cloth=float(m>=4&&m<=8);
 float3 geometric=cross(dfdx(in.rel),dfdy(in.rel));
 float cosine=saturate(abs(dot(geometric,L))*rsqrt(max(1.e-14f,dot(geometric,geometric))));
 float energy=.213+.39*E.ambient+.115*cloth+E.sun*(.113+shade*(.29+.43*cosine));
 base*=1.-.23*cloth*p.skyTime.z*(1.-p.overcast);
 return half4(half3(shoulder(cabinLight(base*sqrt(energy)*(.79+.12*cloth),in.local,in.rgb,m,p))),1.h);
}
#include "europe.inc"
#include "reeds.inc"
// Timber, lacquer and metal all cross the same moving foam line.
// Depth tints the submerged portion. Thin water leaves a broken contour,
// and the exposed face stays dark while the last beads run off.
float3 railContact(float3 col,float3 P,float3 grain,Lighting E,
                   device const float4* marks,constant Params& p){
#ifdef FORGE_SHIP
 return col;                                              // 往下淌的水照原来那些船的船舷裁边，捏的矮船舷对不上，会露出一块硬边
#else
 if(p.drydock || P.y<.32 || P.y>10. || abs(P.x)>19.)return col;
#endif
 float3 rail=plankAt(p,P.x);
 if(P.y<rail.x-1.35 || P.y>rail.x+1.29 ||
    (abs(P.z)<rail.y-.29 && P.x<17.88) || abs(P.z)>rail.y+.42)return col;
 float4 inlet=contactLine(marks+inletBase,P.x,P.z);
 float4 pat=contactLine(marks+rimBase,P.x,P.z);
 if(max(pat.y,pat.w)<.003 && inlet.x< -1.93)return col;
 float line=rail.x+rail.z+inlet.x;
 float rise=smoothstep(.08,3.5,inlet.y);
 float jitter=.19*(grain.x-.5)+.075*sin(8.*P.x+4.9*p.t+grain.y*3.);
 float head=max(line,mix(rail.x-1.68,rail.x+rail.z+.095+.26*rise,inlet.z));
 float distance=head-P.y+jitter;
 float cover=smoothstep(-.16,.25,distance);
 float rim=(1.-smoothstep(.008,.22,abs(distance)))*pat.w;
 float streak=smoothstep(.42,.73,grain.y+.22*(grain.x-.5));
 float absorb=1.-exp(-1.37*max(0.f,distance));
 float wet=pat.y*smoothstep(-.52,.11,rail.x+rail.z-P.y+.24*(grain.y-.5));
 col*=1.-wet*(.32+.17*streak);
 float3 water=mix(float3(.068,.296,.356),float3(.035,.142,.21),absorb)*(.55+.56*E.ambient);
 col=mix(col,water,cover*(.54+.39*absorb));
 col+=float3(.11,.15,.16)*streak*wet*(1.-cover)*(.44+.56*E.sun);
 float bubbles=pat.w*cover*(.08+.17*grain.x+.09*rise);
 return mix(col,whiteWater(E,.62,.62),saturate(bubbles+rim*(.19+.37*grain.g)));
}
#include "weather15.inc"
#include "finishD.inc"
#if defined(DUEL_DAMAGE)
// 炮口的火、炮弹炸开、火药库炸开照在船上的那一下。白天直接添一层橙；夜里没有日光压着，直接添会涂成平平一块亮红，
// 所以越黑越改成照在木头上的光：乘底色、分明暗，亮到头就压住，木纹和炮窗透得出来
inline float3 flash126(float3 col,float lit,float3 tint,constant Params &p){
    return mix((2.1*col+.022)*tint*(3.2*lit/sqrt(1.+1.5*lit*lit)),tint*lit,p.skyTime.y);
}
inline float3 wound34(float3 col,float mark,uint m,bool cutouts,float slash55,float burn55,float2 v,uint rigTag54,constant Params &p,bool actor,float3 P,float opening55,float3 salt,float direct,float ambient,float a,float b,float3 world){
    col*=1.-mark*(.21+.15*sin(P.x*1.31));
    if(m>=4&&m<=6){
       float slash=cutouts?slash55:tearField51(v,m,p);
       col*=.48+.52*smoothstep(.0,.047,slash);
       col=burnedCanvas(col,v,rigTag54,p);
       col=emberEdge54(col,v,rigTag54,cutouts?burn55:scorch54(v,rigTag54,p),p);
    }else if(!actor&&P.y<7.&&!(rigTag54&endCap55)){
       float d=(cutouts&&(rigTag54&63u)<16u)?opening55:breachField51(P,p);
       if(d<2.45){
          float grain=.5+.24*sin(P.x*4.17+P.y*31.+salt.g*5.)+.19*(salt.r-.5);
          float rough=d+.23*(salt.g-.5)+.14*(grain-.5);
          float charred=(1.-smoothstep(.78,1.84,rough))*.95;
          bool plate=m==9u;
          float3 scorch=plate?float3(.09,.077,.067):float3(.07,.027,.009);
          col=mix(col,col*float3(.19,.119,.08)+scorch*grain,charred);
          float splinter=(1.-smoothstep(.014,.146,abs(d-.84)))*smoothstep(.29,.79,grain);
          float3 fibre=plate?float3(.74,.716,.64):float3(.40,.29,.185);
          col+=fibre*splinter*(plate?1.:.62)*(.18+.63*direct+.29*ambient);
          float split=abs(fract(P.y*3.28+.013*sin(P.x*14.)+.12*salt.x)-.5);
          col*=1.-.55*(1.-smoothstep(.012,.046,split))*(1.-smoothstep(.96,2.3,d));
       }
    }
    float light53=0.,black53=0.,heat=0.,cast84=0.;
    if(P.y<19. && (p.rig51.w>0.||p.draft53.w>.01)){
       // The bulwarks keep the light of a deck fire off the planking outside them.
       float3 own107=plankAt(p,P.x);
       float shell107=mix(1.,.16,smoothstep(.84,.95,abs(P.z)/max(.1,own107.y))*(1.-smoothstep(own107.x-.1,own107.x+.9,P.y)));
       for(uint i=0;i<6;i++){
          float4 fire=p.hearth53[i];
          if(fire.y+fire.z<.001)continue;
          float dx=P.x-fire.x;
          if(abs(dx)>17.)continue;
          float3 deck=plankAt(p,fire.x);
          float3 delta=float3(dx,P.y-(deck.x+.86),P.z-(i<3?-1.:1.)*.71*deck.y);
          float glow=.87+.19*sin(p.draft53.z*8.73+i*4.)+.12*sin(p.draft53.z*13.+i*7.);
          float upward=max(0.,delta.y);
          delta.y*=.73;
          float d2=dot(delta,delta);
          float overlap=1.;
          if(p.fracture52.y>.42){
             int a=hullBand52(P.x,p.fracture52),b=hullBand52(fire.x,p.fracture52);
             if(a!=b)overlap=1.-smoothstep(0.,1.85,max(separation52(p.fracture52,float(a)),separation52(p.fracture52,float(b))));
          }
          float lit=fire.y*glow*overlap*shell107;
          light53+=lit*saturate(1.-d2*.011)/(1.+.34*d2);
          // The far reach of the blaze warms masts and canvas high above.
          cast84+=lit*saturate(1.-d2*.0034)/(1.+(P.y>deck.x+1.6?.030:.075)*d2);
          float soot=fire.z*(.83+.67*salt.y)*overlap;
          black53+=soot*exp(-d2*.136);
          heat=max(heat,lit*exp(-.42*d2));
          if(P.y>deck.x)black53+=.46*soot*exp(-.12*abs(upward)-.21*(delta.x*delta.x+delta.z*delta.z));
       }
    }
    float scorch=saturate(black53*1.26);
    col*=1.-float3(.87,.92,.94)*scorch;
    // Firelight falls on the planks and cloth, so their grain survives it.
    // Eyes open up after dark, and the same fire reaches much further.
    float open85=mix(2.3,1.,p.skyTime.y);
    // By day the sun drowns most of it. Six beds at once must not add up to one
    // flat colour from stem to stern: rolling off, never clipped, it keeps its fall.
    float sun107=p.skyTime.y;bool cloth107=m>=4&&m<=6;
    float near107=mix(1.15,.62,sun107)*light53*open85,far107=cast84*open85*(cloth107?mix(.95,.42,sun107):mix(.45,.20,sun107));
    float3 blaze84=flash126(col,a*1.33+b*.91,float3(1.06,.415,.081),p);
    blaze84+=(1.35*col+.050)*float3(1.08,.56,.14)*near107/sqrt(1.+.62*near107*near107);
    blaze84+=(col+.030)*float3(1.22,.64,.17)*far107/sqrt(1.+.78*far107*far107);
    blaze84+=float3(.92,.300,.035)*heat*(.05+.62*salt.x*salt.x);
    col+=ownLight(blaze84,p);
    if(rigTag54&endCap55){
       float fibre=fract(P.z*2.91+sin(24.*P.y)*.043);
       float diff=.45+.31*salt.x+.22*sin(49.*P.y+sin(P.z*7.));
       col*=diff+.48*(1.-smoothstep(.002,.034,fibre));
       col+=float3(.32,.115,.027)*smoothstep(.78,1.6,abs(P.x-station52(p.fracture52,closest52(P.x,p.fracture52))))*diff;
    }
    if(rigTag54&0x10000u){
       uint tag=rigTag54&0xffffu;
       float4 fire=p.fuse54[mast54(tag)];
       if(lift54(tag)==0u && fire.y>.002 && fire.x<1.4){
          float endpoint=v.y;
          bool lit=fire.z>0.?endpoint>2.5:endpoint<2.5;
          float distance=abs(1.-v.x-fire.x);
          if(lit)col+=ownLight(float3(3.8,1.3,.17)*saturate(fire.y*5.)*(1.-smoothstep(.05,.35,distance)),p);
       }
    }
    if(p.blastInfo54.y>.001){
       float3 delta=P-p.blastLocal54.xyz;
       col+=ownLight(flash126(col,p.blastInfo54.y*2.6/(1.+.045*dot(delta,delta)),float3(1.,.56,.19),p),p);
    }
    // Fibre tips split before the two rigid hull ends part. Follow the
    // existing fracture clock without moving the water surface or the camera.
    if(p.fracture52.y>.05&&P.y<deck34[p.hull]+3.&&!(rigTag54&endCap55)){
       float dx=abs(P.x-station52(p.fracture52,closest52(P.x,p.fracture52)));
       float lag=closest52(P.x,p.fracture52)==first52(p.fracture52)?0.:1.22;
       float age=p.fracture52.y-lag;
       float seam=1.-smoothstep(.035,.56,dx+.2*(salt.g-.5));
       col*=1.-.76*seam*smoothstep(.06,.68,age);
       float wood=1.-smoothstep(.015,.12,dx+.09*(salt.x-.45));
       col+=float3(.51,.236,.071)*wood*salt.y*smoothstep(.54,1.25,age);
    }
    col*=1.-.69*smoothstep(.2,2.6,-world.y-p.eye);
 return col;
}
#endif
#if defined(DUEL_DAMAGE)
#include "far126.inc"
#endif
inline float3 shipVeil45(float3 V,float3 L,constant Params& p){return p.wing.w>0.?horizonVeil(p,saturate(dot(V,-L))):mist(p);}
// 远船（farF、farSailF）：木纹、铆钉、布纹、风化的斑缩到一个点里只剩平均色，就直接给平均色，不去取图；后面照这个常数算的一大串编译时自己折掉。
// 四层的平均值从 model/craft.rgba 量的；噪声图平均是一半
struct Plain126{template<class S> half4 sample(S,float2)const{return half4(.5h);}
 template<class S> half4 sample(S,float2,level)const{return half4(.5h);}
 template<class S> half4 sample(S s,float2 at,uint layer,gradient2d)const{return sample(s,at,layer);}
 template<class S> half4 sample(S,float2,uint layer)const{constexpr half2 mean[4]={half2(.500h,.572h),half2(.530h,.371h),half2(.492h,.234h),half2(.524h,.360h)};return half4(mean[layer&3u],.5h,.5h);}};
#ifdef FORGE_SHIP
#include "forge/stuff.metal.inc"
#endif
#ifdef FORGE_SHIP
// stuff：玩家换的金属、玉、冰这些料，单编一种画法，只画那几块。和木头漆面写在一起的话，草稿纸一个像素要一大块：五条船多占 1.1 GB、慢六倍
template<bool cutouts,bool sail34=false,bool pit124=false,bool remote=false,class Craft=texture2d_array<half>,class Grain=texture2d<half>,int stuff=0> inline half4 finishHull(
#else
template<bool cutouts,bool sail34=false,bool pit124=false,bool remote=false,class Craft=texture2d_array<half>,class Grain=texture2d<half>> inline half4 finishHull(
#endif
texture2d<half> sheets,texture2d<half> solids,HullV in,texture2d<half> lion,constant Params &p,depth2d<float> sh,texture2d<half> lightMap,Grain noise,texture2d_array<half> d,texture3d<half> shelter,texture2d<half> skyView,texture2d<half> wake,Craft craft,device const Bone* crew,device const float4* marks,device const Pose& q){
 float3 D=cross(dfdx(in.rel),dfdy(in.rel));
 float3 N=D*rsqrt(max(dot(D,D),1.e-15f));
 float3 world=q.o+p.scale*in.rel;
 float3 V=normalize(-world);
 if(dot(N,V)<0)N=-N;
 if(in.rgb.r<0.)in.rgb=stripes(in.uv);
 float3 base=in.rgb;float2 v=in.uv;uint m=in.kind&127u;float3 P=in.local;
#ifdef FORGE_SHIP
 if(const float rag=formRow(p,49).z;cutouts&&rag>.01&&(in.kind&63u)>=4u&&(in.kind&63u)<=6u&&ragged(v,float(in.kind>>7&7u)*2.3+step(P.x,4.5)*5.+step(P.x,-6.)*7.)<.02-.20*(1.-rag))discard_fragment();
#else
 if(cutouts&&(p.crest.x>>4&3u)==2u&&(in.kind&63u)>=4u&&(in.kind&63u)<=6u&&ragged(v,float(in.kind>>7&7u)*2.3+step(P.x,4.5)*5.+step(P.x,-6.)*7.)<0.)discard_fragment();      // 荷兰人号的破帆。只有带镂空的画法才有这一句
#endif
#if defined(DUEL_DAMAGE)
 uint rigTag54=in.kind;
 float opening55=8.,slash55=2.,burn55=4.;
 if(cutouts && p.battery50.w>0. && !(rigTag54&endCap55)){
    uint material=rigTag54&63u;
    if(material>=4u&&material<=6u){
       slash55=tearField51(v,material,p);
       burn55=scorch54(v,rigTag54,p);
       if(slash55<0.||burn55<0.||canvasFault(v,rigTag54,p)<0.)discard_fragment();      // 海战里只有帆布会漏
    }
 }
 // 弹孔不挖穿：洞里涂黑，照视线斜着衬几根肋木，看着有深浅。炸断的船舷栏杆也不挖，涂成烧焦的黑。整条船始终不透光，显卡才能先剔掉被挡住的面
 if(pit124 && p.battery50.w>0. && !(rigTag54&endCap55)){
    uint material=rigTag54&63u;
    if(material<4u||(material>6u&&material<16u)){
       const bool burnt=(material==0u||material==13u)&&snapRail55(P,p);
       if(p.rig51.w>0)opening55=remote?hole126(P,p):breachField51(P,p);
       if(burnt||opening55<lip51){
          const float3 look=float3(dot(V,q.a),dot(V,q.b),dot(V,q.c));
          const float2 far=P.xy-look.xy*(1.05/max(.28,abs(look.z)));
          const float rib=smoothstep(.34,.43,abs(fract(far.x*.83)-.5)),beam=smoothstep(.40,.47,abs(fract(far.y*.46+.2)-.5));
          const float3 dark=mix(float3(.012,.009,.008),float3(.070,.044,.027),max(rib,.8*beam));
          const float3 hollow=mix(float3(.115,.066,.036),dark,burnt?.8f:smoothstep(0.f,.34f,lip51-opening55))*(.35+.65*float(p.skyTime.y));
          return half4(half3(shoulder(mix(hollow,shipVeil45(V,sunDir(p),p),shipHaze45(length(world),world.y+p.eye,p.overcast,p)))),1.h);
       }
    }
 }
 in.kind&=0x7f003ffu;                                          // 20 位以上是纹章的，留着
#endif
 if(cutouts && p.drydock==2 && P.z<.79){
    float lower=p.hull==17?-1.07:p.hull==16?-.86:p.hull==15?-.86:p.hull==14?-.99:p.hull==13?-1.20:p.hull==11?-.935:p.hull==12?-.94:p.hull==10?-.92:p.hull==9?-1.42:p.hull==7?-.74:p.hull==8?.20:p.hull==5?-.48:p.hull==6?-1.72:p.hull==0?-1.52:p.hull==4?-.56:p.hull==3?.36:p.hull==2?.26:.82;
    float upper=p.hull==17?(abs(P.x)>10.5?2.42:1.38):p.hull==16?(abs(P.x)>10.5?2.36:1.32):p.hull==15?(abs(P.x)>10.5?2.30:1.30):p.hull==14?(abs(P.x)>10.3?1.95:1.10):p.hull==13?(abs(P.x)>10.65?2.32:1.58):p.hull==11?(abs(P.x)>9.45?1.6:.90):p.hull==12?(abs(P.x)>11.35?1.85:.90):p.hull==10?(abs(P.x)>10.7?1.60:.9):p.hull==9?4.6:p.hull==7?3.55:p.hull==8?2.84:p.hull==5?3.64:p.hull==6?4.70:p.hull==0?4.52:p.hull==4?3.85:p.hull==3?2.92:p.hull==2?2.86:3.15;
    float step=p.hull==17?4.38:p.hull==16?4.42:p.hull==15?4.28:p.hull==14?1.95:p.hull==13?4.16:p.hull==12?3.55:p.hull==11?1.60:p.hull==10?3.46:p.hull==9?6.68:p.hull==7?5.74:p.hull==8?4.87:p.hull==5?5.65:p.hull==6?6.93:p.hull==0?6.12:p.hull==4?6.35:p.hull==1?5.55:4.66;
    float stop=p.hull==17?-17.f:p.hull==16?-17.f:p.hull==15?-17.f:p.hull==14?-17.f:p.hull==13?-12.8:p.hull==12?-12.:p.hull==11?-17.:p.hull==10?-12.9:p.hull==9?-7.8:p.hull==7?-8.8:p.hull==8?-7.85:p.hull==5?-8.:p.hull==6?-7.6:p.hull==0?-7.:p.hull==4?-8.4:p.hull==1?-8.:-9.;
    float end=p.hull==13?-16.10:p.hull>=10?-16.:p.hull==9?-16.:p.hull==8?-12.15:p.hull==0||p.hull==6?-16.:-15.;
    float extent=p.hull==17?15.1:p.hull==16?15.1:p.hull==15?15.1:p.hull==14?14.4:p.hull==13?14.90:p.hull==11?13.45:p.hull==12?14.70:p.hull==10?14.4:(p.hull==9&&P.y<.58)||(p.hull==7&&P.y<1.41)||(p.hull==6&&P.y<.46)||(p.hull==5&&P.y<1.58)||(p.hull==0&&P.y<.62)||(p.hull==4&&P.y<1.64)?12.:13.;
    if(p.hull>=18){
       constant AtlasStations& a=atlasDecks[p.hull-18];
       lower=a.rooms.x;upper=a.rooms.z;step=a.rooms.y;
       stop=a.cuts.y;end=-15.f;extent=12.61;
    }
    if((abs(P.x)<extent && P.y>lower && P.y<upper) ||
       (P.x>end && P.x<stop && P.y>=upper && P.y<step)) discard_fragment();
 }
 bool course=m>=64;
 if(course)m-=64;
 bool actor=m>=32;
 if(actor)N=normalize(float3(in.soft));
 bool fitting=m>=16&&!actor;
 if(fitting)m-=16;
 if(remote)fitting=false;
 float3 L=sunDir(p);
 float3 local=world+float3(0,p.eye,0);
 float2 xz=world.xz+p.cam;
 // Reproject the elevated sample down the sun ray onto the sea light map.
 Lighting E=incidentAt(lightMap,world,p);
 float direct=E.sun;
 // The stationary deck over the scullers blocks skylight, even at the
 // coarse shadow LOD. Leave a shallow gradient of light through each port.
 float covered=0.;
 if(p.hull>=15 && p.hull<=17 && !p.drydock && P.y<(p.hull==17?4.16:p.hull==16?4.20:4.06) && P.y>1.19){
    covered=(1.-smoothstep(10.,10.53,abs(P.x)))*(1.-smoothstep(2.65,3.42,abs(P.z)-(p.hull==17?.21:p.hull==16?.31:0.)));
 }
 float softness=(p.wing.w==1?.64:1.)*(1.+.40*E.veil);
 SailShade44 shade44={1.,0.,0.};
 bool layerReceiver=m==1||(m>=4&&m<=6);
 if(p.overcast<.98){
   // 远船的船身只比一次深度，落在帆影里的当漏下来三成光
#if defined(DUEL_DAMAGE)
   const bool wood=!sail34;
#else
   const bool wood=m<4||m>8;                                   // 航行里帆和船身同一份画法，帆照旧细算
#endif
   const float ease=slack(D,P,L,q);
   if(remote&&wood){shade44.light=glance126(sh,in.rel,L,ease);shade44.through=.3*(1.-shade44.light);shade44.layers=1.;}
   else if(layerReceiver)shade44=sailShade44(sheets,solids,in.rel,L,E.veil,m!=1,ease);
   else shade44.light=visibility(sh,in.rel,L,softness*1.72,ease);
 }
 float cloudFade=smoothstep(.76,.98,p.overcast);
 shade44.through*=(1.-cloudFade)*(1.-.94*covered);
 shade44.light=mix(shade44.light,1.f,cloudFade)*(1.-.94*covered);
 float light=shade44.light;
 if(p.clay && rebated(p.hull)){
    // One constant material: no paint, diffuse maps, normal maps, procedural
    // wear or simulated joints. The normals come from the transformed faces.
    float3 n=normalize(float3(dot(N,q.a),dot(N,q.b),dot(N,q.c)));
    float3 r=normalize(float3(.42,.78,-.41));
    if(n.z>0.)r.z=-r.z;
    float key=saturate(dot(n,r));
    float ambient=saturate(.57+.39*n.y);
    float o=float(shelter.sample(lin,(P+float3(22,4,9)+n*.19)/float3(48,24,18),level(0)).x);
    float occlusion=clamp(1.06-1.70*o,.46,1.);
    float specular=powr(saturate(dot(N,normalize(q.a*r.x+q.b*r.y+q.c*r.z+V))),24.f);
    float value=occlusion*(.15+.334*ambient+(.55*key+.17*specular)*(.48+.52*light));
    return half4(half3(value),1.h);
 }
 float beam=direct*light;
 float diffuse=saturate(dot(N,L));
 float3 col;
 float up=saturate(.5+.5*N.y);
 float3 sky=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.48+.59*E.ambient);
 float3 blue=mix(float3(.102,.367,.451),float3(.095,.182,.252),E.veil);
 float3 solar=sunlightColor(p)*float3(1.188,1.105,1.047);
 // A cap strip is about .075 hull units wide. Limit contrast as it
 // approaches a pixel, including when a 4K frame is viewed at half size.
 float pitch60=world.z/(p.scale*focal*min(1260.f,p.height));
 float fine60=remote?1.:p.drydock?0.:smoothstep(.014,.061,pitch60);
#ifdef FORGE_SHIP
 if(stuff>0)m=13u;
#endif
 if(m==13){
    float2 fixedUV=P.xy+float2(.64,-.38)*P.z;
    float3 patina=float3(noise.sample(tile,fixedUV*.29).rgb);
#ifdef FORGE_SHIP
    float3 glow=0.;                                         // 熔岩、鬼火自己亮
#endif
    const bool carved112=v.y<carvedMark;                       // 船头的雕像：法线、露出多少随顶点来
#ifdef FORGE_SHIP
    if(carved112&&length_squared(float3(in.soft))>.1){N=normalize(float3(in.soft));if(dot(N,V)<0&&in.uv.y>=forgeMark)N=normalize(N-1.02*dot(N,V)*V);}      // 捏船的料自己翻面，别先掰平
#else
    if(carved112){N=normalize(float3(in.soft));if(dot(N,V)<0)N=normalize(N-1.02*dot(N,V)*V);}
#endif
    float3 axis=float3(dot(N,q.a),dot(N,q.b),dot(N,q.c));
    float cover=0.;float3 carved=0.;
#ifdef FORGE_SHIP
    if(stuff==0)
#endif
    if(!carved112){                                             // 雕像和终极船的新船壳自己有材质，旧的描金漆不用算
    cover=float(shelter.sample(lin,(P+axis*.22+float3(22,4,9))/float3(48,24,18),level(0)).x);
    carved=gilded(base,P,N,V,L,sky,solar,E,beam,patina,cover);
    if(fittedRig(p.hull))carved=gild15(carved,base,P,axis,N,V,L,beam,sky,cover,noise,craft);
    if(p.hull<7 && p.hull!=1)carved=yardCarving(carved,base,patina,p);
    }
#ifdef FORGE_SHIP
    if(stuff>0)carved=forgeSkin<stuff>(v.y,base,P,N,V,L,float3(0,1,0),transpose(float3x3(float3(q.a),float3(q.b),float3(q.c))),sky,blue,solar,E,beam,patina,p,glow);else
#endif
#ifdef FORGE_SHIP
    if(stuff==0)
#endif
    if(v.y<iceMark){const bool glaze=v.y<glazeMark;const float3x3 own=transpose(float3x3(float3(q.a),float3(q.b),float3(q.c)));carved=iceSkin(P,own*N,own*V,own*L,own*float3(0,1,0),sky,blue,solar,E,beam,saturate(((glaze?-9900.:-9600.)-v.y)/255.),glaze);}
    else if(v.y<legendMark){const float open=saturate((-9300.-v.y)/255.);carved=legendSkin(base,P,N,V,L,sky,blue,solar,E,beam,open,patina,p.crest.x>>4&3u);}
    else if(carved112)carved=carvedSkin(base,P,N,V,L,sky,blue,solar,E,beam,saturate((-9000.-v.y)/255.),patina);
    if(!carved112 && base.r>.63 && base.r<.99 && base.g>.41){
       // A distant gilded bead reflects a span of sky and sea in one
       // pixel. Retain its alloy colour, shaped by the same local shadow.
       float3 fill=mix(blue,sky,.43+.24*up)*E.ambient;
       float3 broad=base*(.27+.43*fill+.19*solar*beam)*saturate(1.08-.43*cover);
       carved=mix(carved,broad,.43*fine60);
    }
    carved=railContact(carved,P,patina,E,marks,p);
    carved=cabinLight(sceneLight(carved,p),P,base,m,p);
#ifdef FORGE_SHIP
    if(any(glow>0.))carved=max(carved,mix(carved,glow,saturate(max(glow.r,glow.g))*lampsOn(p)));      // 自己发光的，夜色压不住
#endif
    if(const uint fame=p.crest.x>>4&3u;fame==1u||fame==2u)carved=legendGlow(carved,base,P,v.y,fame,lampsOn(p),p);
    carved=mix(carved,mist(p),1.-exp(-length(world)*THIN*(1.-.62*saturate(p.blastInfo54.w))*(.001+.0016*p.overcast+.005*p.climate.z)));      // 镜头推远了雾照没退时算，和 shipHaze45 一个规矩
    // On the flagship the quarterlights and painted rails must also pick
    // up gun flashes, local smoke shadows and the embers of the gun deck.
    if(p.battery50.w<=0.)return half4(half3(shoulder(carved)),1.h);
    col=carved;
 }
 if(actor){
    uint part=m-32;
    float wrap=saturate((dot(N,L)+.38)/1.38);
    float3 ambient=mix(float3(.194,.156,.134),sky,up)*(.72+.23*E.ambient);
    float fill=saturate(.5+.5*dot(N,normalize(float3(-.48,.78,-.54))));
    ambient*=.69+.43*fill;
    float3 key=solar*beam*mix(diffuse,wrap,part==1?.72:.26);
    float3 tone=base*sqrt(max(.045f,ambient+key));
    if(p.scale<1.){
       tone+=sky*.045*(1.-saturate(abs(dot(N,V))));
       tone*=1.-.39*covered;
    tone=mix(cabinLight(sceneLight(tone,p),P,base,m,p),shipVeil45(V,L,p),shipHaze45(length(world),world.y+p.eye,p.overcast,p));
    return half4(half3(shoulder(tone)),1.h);
    }
    float4 fabricSample=float4(craft.sample(aniso,v*float2(.81,1.45),3));
    if(part==0)tone*=.94+.32*(fabricSample.r-.5)+.14*(fabricSample.g-.32);
    if(part==2)tone*=.85+.28*float(craft.sample(aniso,v,0).r);
    float underHat=part==1?smoothstep(.135,.18,v.y)*(1.-smoothstep(.22,.31,v.y)):0.;
    tone*=1.-.34*underHat;
    if(part==1)tone*=mix(float3(.82,.74,.73),float3(1.09,1.03,.96),fill);
    if(part==0){
       float fold=sin(v.y*36.+v.x*19.+fabricSample.g*3.9);
       tone*=(.936+.125*fill)*(.99+.026*fold);
    }
    if(part==1){
       float blush=exp(-abs(v.y-.098)*39.)*smoothstep(.071,.105,v.x);
       tone=mix(tone,tone*float3(1.12,.87,.82),.57*blush);
    }
    tone+=float3(.032,.014,.006)*(part==1?1.:0.)*up;
    float rim=powr(1.-saturate(abs(dot(N,V))),3.f);
    float spec=powr(saturate(dot(N,normalize(V+L))),part==3?32.f:16.f);
    tone+=beam*solar*spec*(part==3?.52:part==2?.123:part==1?.058:.018);
    tone+=rim*sky*(part==4?.055:.09);
    if(part==1)tone+=float3(.083,.034,.016)*direct*(1.-wrap);

    tone*=1.-.39*covered;
    tone=mix(cabinLight(sceneLight(tone,p),P,base,m,p),shipVeil45(V,L,p),shipHaze45(length(world),world.y+p.eye,p.overcast,p));
    return half4(half3(shoulder(tone)),1.h);
 }
 // Canvas uses one displacement band for low-frequency sea bounce.
 // Save the second band, hull history, volume lookup and grit for solid surfaces.
#if defined(DUEL_DAMAGE)
 bool textile=sail34;
#else
 bool textile=m>=4&&m<=8;
#endif
 const bool paint=m==13&&!fitting;                                          // 描金漆自己有一套，底下这些海浪、水线、反光都用不上，一张图都不取
 float3 waterN=remote||paint?float3(0):seaVector(float3(d.sample(tile,spectralUV(xz,1,p),1,level(.65)).xyz),p);
 float3 swell=textile||remote||paint?float3(0):seaVector(float3(d.sample(tile,spectralUV(xz,0,p),0,level(.28)).xyz),p);
 float h=local.y-swell.y-waterN.y;
 float4 tide=textile||paint?float4(0):contactLine(marks,P.x,P.z);
 if(fitting && !p.drydock){
   float2 base=xz-swell.xz;
   float waterHeight=float(d.sample(tile,spectralUV(base,0,p),0,level(0)).y)+float(d.sample(tile,spectralUV(base,1,p),1,level(0)).y)+float(d.sample(tile,spectralUV(base,2,p),2,level(0)).y);
   h=local.y-waterHeight-p.scale*localTrail(wake,(world.xz-p.focus)/p.scale,p).x;
#if !defined(DUEL_DAMAGE)
   if(cutouts&&h<-.012*p.scale)discard_fragment();      // 不透光的画法里不许有挖掉：有一句，显卡就不敢先剔被挡住的面，整条船每层都白上一遍色
#endif
 }
 if(remote&&!textile)h=(P.y-tide.x)*p.scale;                    // 远船不看浪，照船边记下的水线
 if(p.drydock){h=25.;waterN=0;swell=0;tide=float4(-24,0,-24,0);}
 float wet=1.-smoothstep(-.12,1.22*p.scale,h);
 float caustic=saturate(.49+.72*waterN.y+1.45*waterN.x+.31*swell.z);
 float3 bounce=blue*(.41+.58*E.ambient+.51*caustic*direct);
 float3 salt=float3(noise.sample(tile,(P.xy+float2(.67*P.z,.28*P.z))/6.7).rgb);
 
 float dist=length(world);
 float3 localN=float3(dot(N,q.a),dot(N,q.b),dot(N,q.c));
 
 
 if(m!=13){
 if(textile){
    #include "canvas43.inc"
 }else{
    #include "oak43.inc"
    #include "relight62.inc"
 }
 col=cabinLight(sceneLight(col,p),P,base,m,p);
 #include "haze45.inc"
 }
 if(p.battery50.w>0.){
    // The transient lighting follows the firing carriage in local space.
    float3 gun=P-p.gun50.xyz;
    float3 hit=P-p.impact50.xyz;
    float a=exp(-dot(gun,gun)*.037)*p.gun50.w;
    float b=exp(-dot(hit,hit)*.061)*powr(p.impact50.w,3.f);
    if(p.battery50.w>0.){
       float3 src=normalize(-gun+float3(.001,0.,0.));
       float face15=.26+.74*saturate(dot(N,src));
       a*=face15*(.14+.48*exp(-dot(gun,gun)*.135));
    }
    float mark=p.battery50.x*exp(-.075*(P.y-4.)*(P.y-4.));
#if defined(DUEL_DAMAGE)
    if(remote&&!sail34)col=wound126(col,mark,m,rigTag54,p,actor,P,opening55,a,b,world);
    else col=wound34(col,mark,m,cutouts||pit124,slash55,burn55,v,rigTag54,p,actor,P,opening55,salt,direct,E.ambient,a,b,world);
#else
    col*=1.-mark*(.25+.19*sin(P.x*1.31));
    col+=float3(1.14,.422,.072)*(a*.97+b*.75);
    if(p.battery50.y>.12 && m>=4 && m<=6){
       float2 grid=v*float2(7.,4.)+float2(.24,.13);
       float2 uv=fract(grid);
       float2 seed=fract(sin(float2(dot(floor(grid),float2(97.11,31.7)),dot(floor(grid),float2(41.71,61.3))))*745.31);
       float rip=abs(uv.x-.26-.48*seed.x+.035*sin(uv.y*34.+seed.y*7.)+.27*(seed.x-.45)*(uv.y-.5));
       float slash=(1.-smoothstep(.018,.105,rip))*(1.-smoothstep(.04,.26,abs(uv.y-.24-.5*seed.y)));
       col*=1.-.86*slash*smoothstep(.02,.15,p.battery50.y*.57-seed.y);
    }
#endif
 }
 if(m<4||m==9)col+=.011*float3(.69,.82,.94);
 return half4(float4(shoulder(col),1));
}
// The cutaway and water-clipped guns or blades must be allowed to
// discard pixels. All other solid batches can reject hidden surfaces first.
#define FINISH_INPUT texture2d<half> sheets [[texture(9)]],texture2d<half> solids [[texture(10)]],HullV in [[stage_in]],texture2d<half> lion [[texture(8)]],constant Params &p [[buffer(0)]],depth2d<float> sh [[texture(0)]],texture2d<half> lightMap [[texture(1)]],texture2d<half> noise [[texture(2)]],texture2d_array<half> d [[texture(3)]],texture3d<half> shelter [[texture(4)]],texture2d<half> skyView [[texture(5)]],texture2d<half> wake [[texture(6)]],texture2d_array<half> craft [[texture(7)]],device const Bone* crew [[buffer(8)]],device const float4* marks [[buffer(2)]],device const Pose& q [[buffer(1)]]
#define FINISH_ARGS sheets,solids,in,lion,p,sh,lightMap,noise,d,shelter,skyView,wake,craft,crew,marks,q
#define FINISH_FAR sheets,solids,in,lion,p,sh,lightMap,Plain126(),d,shelter,skyView,wake,Plain126(),crew,marks,q
#if defined(DUEL_DAMAGE)
// Wet the visible side of the interface as well. Follow the short waves
// and the local sheet of aerated water. No change to silhouette depth.
inline half4 waterline83(half4 base,bool cloth,float3 world,constant Params& p,texture2d_array<half> wave,texture2d<half> trail, texture2d<half> noise){
 float y=world.y+p.eye;
 if(p.damage51.w<=0. || y>(cloth?9.:5.9)*p.scale || y< -3.)return base;
 float2 at=(world.xz-p.focus)/p.scale;
 float4 wake=localTrail(trail,at,p);
 float2 uv=world.xz+p.cam;
 uv-=seaBasis(float2(wave.sample(tile,spectralUV(uv,0,p),0,level(.0)).xz),p.world.zw);
 float level83=float(wave.sample(tile,spectralUV(uv,0,p),0,level(0)).y)+float(wave.sample(tile,spectralUV(uv,1,p),1,level(0)).y);
 float gap=(y-level83)/p.scale-wake.x;
 float stage=smoothstep(.0,1.1,p.damage51.w);
 half damp=half(stage*(1.-smoothstep(.12,2.6,gap)));
 if(cloth){
    // Canvas drinks: the wet climbs the weave far above the waves, in tongues.
    float2 weave=float2(noise.sample(tile,world.xz*.05/p.scale+world.y*.03/p.scale,level(1)).rg);
    damp=max(damp,half(stage*(1.-smoothstep(1.2,5.6,gap+5.*(weave.x-.5)))));
 }
 base.rgb*=mix(half3(1),half3(.55,.69,.74),damp);
 if(gap<1.55){
    float2 grain=float2(noise.sample(tile,uv*.47+.04*p.t,level(.76)).rg)-.5;
    float broken=saturate(.67*wake.z+.34*wake.w+.18*abs(wake.y));
    float reach=.12+broken*(.59+.87*grain.x+.63*grain.y);
    float film=stage*(1.-smoothstep(-.04,max(.12f,reach),gap));
    float3 tint=mix(float3(.062,.24,.29),float3(.74,.86,.91),broken*saturate(.67+grain.x+.43*grain.y));
    base.rgb=mix(base.rgb,half3(tint)*half(.48+.52*p.skyTime.y),half(.81*film));
 }
 return base;
}
#define FINISH82(value) waterline83(value,(in.kind&63u)>=4u&&(in.kind&63u)<=8u,q.o+p.scale*in.rel,p,d,wake,noise)
#else
#define FINISH82(value) value
#endif
// 会漏的只有一条：海战是帆布，航行是帆布、炮和索具
#if defined(DUEL_DAMAGE)
// 帆还整着：没有一处要漏，就当不透光的画，前后几层只上最前面那层的色。什么时候算整着，见 sea.h 的 whole34，条件和 tearField51、scorch54、canvasFault 一一对着
[[early_fragment_tests]] fragment half4 canvasWholeF(FINISH_INPUT){return FINISH82((finishHull<false,true>(FINISH_ARGS)));}
fragment half4 canvasF34(FINISH_INPUT){return FINISH82((finishHull<true,true>(FINISH_ARGS)));}
#else
#ifdef FORGE_SHIP
[[early_fragment_tests]] fragment half4 stuffF(FINISH_INPUT){return FINISH82((finishHull<false,false,false,false,texture2d_array<half>,texture2d<half>,1>(FINISH_ARGS)));}      // 玩家换的金属、漆、木头
[[early_fragment_tests]] fragment half4 gemF(FINISH_INPUT){return FINISH82((finishHull<false,false,false,false,texture2d_array<half>,texture2d<half>,2>(FINISH_ARGS)));}      // 玉、冰、骨、琉璃、熔岩、鬼火
#endif
fragment half4 shipF(FINISH_INPUT){return FINISH82((finishHull<true>(FINISH_ARGS)));}
#endif
[[early_fragment_tests]] fragment half4 opaqueF(FINISH_INPUT){return FINISH82((finishHull<false>(FINISH_ARGS)));}
#if defined(DUEL_DAMAGE)
#ifdef FORGE_SHIP
[[early_fragment_tests]] fragment half4 stuffF(FINISH_INPUT){return FINISH82((finishHull<false,false,true,false,texture2d_array<half>,texture2d<half>,1>(FINISH_ARGS)));}      // 玩家换的金属、漆、木头
[[early_fragment_tests]] fragment half4 gemF(FINISH_INPUT){return FINISH82((finishHull<false,false,true,false,texture2d_array<half>,texture2d<half>,2>(FINISH_ARGS)));}      // 玉、冰、骨、琉璃、熔岩、鬼火
#endif
[[early_fragment_tests]] fragment half4 pitF(FINISH_INPUT){return FINISH82((finishHull<false,false,true>(FINISH_ARGS)));}
// 海战里一个船身单位不到六七个像素的船：船身一律用 farF（弹孔照涂黑），帆布用 farSailF
[[early_fragment_tests]] fragment half4 farF(FINISH_INPUT){return FINISH82((finishHull<false,false,true,true>(FINISH_FAR)));}
// 最远一档：一个船身单位不到 3.6 个像素的船身。只留底色、明暗、影子、弹孔、火光、夜里的灯和雾，颜色照 farF 对过（tint126、flank126）。
// 在下沉的船不用它：没有水没到哪儿的那层水膜
[[early_fragment_tests]] fragment half4 tinyF(FINISH_INPUT){
 const float3 D=cross(dfdx(in.rel),dfdy(in.rel)),world=q.o+p.scale*in.rel,V=normalize(-world),P=in.local,L=sunDir(p);
 float3 N=D*rsqrt(max(dot(D,D),1.e-15f));if(dot(N,V)<0)N=-N;
 uint m=in.kind&63u;const bool actor=m>=32;if(actor)N=normalize(float3(in.soft));else m&=15u;
 float hole=8.;
 if(p.rig51.w>0&&!(in.kind&endCap55)&&!actor&&(m<4||m>6))hole=hole126(P,p);
 float3 col;const float3 mistC=shipVeil45(V,L,p);const float haze=shipHaze45(length(world),world.y+p.eye,p.overcast,p);
 if(hole<lip51)col=mix(float3(.05,.033,.022)*(.35+.65*p.skyTime.y),mistC,haze);
 else{
    const Lighting E=incidentAt(lightMap,world,p);const float up=saturate(.5+.5*N.y),light=p.overcast<.98?glance126(sh,in.rel,L):1.,beam=E.sun*light,diffuse=saturate(dot(N,L));
    const float3 sky=mix(float3(.786,.906,1.06),float3(.523,.659,.787),E.veil)*(.48+.59*E.ambient),blue=mix(float3(.102,.367,.451),float3(.095,.182,.252),E.veil)*(.41+.58*E.ambient);
    const float3 solar=sunlightColor(p)*float3(1.188,1.105,1.047);
    const bool flat=abs(dot(N,q.b))>.73;const uint kind=actor?14u:m==0u&&in.rgb.r>.64&&in.rgb.b<.53&&in.rgb.g>.41?15u:m==13u&&in.rgb.r>.63&&in.rgb.g>.41?5u:m;
    const float3 base=in.rgb*(m==13u||actor?1.:mix(1.2,1.,p.skyTime.y))*float3(m==1u&&!flat?flank126[16u*p.hull+uint(clamp(2.f*P.y+2.f,0.f,15.f))]:tint126[2u*kind+uint(flat)]);
    col=illuminate(base,sky,blue,up,.8,1.,1.,solar*(beam*diffuse));
    if(m<=2u||m==9u){                                          // 晴天向阳的暖、背阴的冷，同 relight62
       const float key=saturate(beam*(.12+1.46*diffuse)),shade=(1.-key)*(1.13-.21*up*E.ambient);
       col*=1.+clearDay59(p)*(key*float3(.225,.121,.020)-shade*float3(.305,.27,.185));
    }
    if(m==1u){                                                 // 晴天甲板和栏杆往木板上返的暖光，同 oak43 的 returnDay。单独加，不能算进颜色表，不然阴雨天船也发红
       const float upper=flat?0.:smoothstep(.64,1.94,P.y)*(1.-abs(dot(N,q.b)))*.8,back=clearDay59(p)*smoothstep(0.,.125,base.r-base.b)*(.36+.64*E.sun)*.86;
       col+=base*mix(float3(1.29,1.17,.68),sky*E.ambient,.24)*back*(.17+upper*(1.-.73*beam*diffuse));
    }
    if(!actor&&m!=3u){                                         // 浪打湿到哪儿：发暗，映一点天。风浪小时只有贴水一线，暴雨天半边船舷都是
       const float wet=.74*(1.-smoothstep(-.26,.45,P.y-contactLine(marks,P.x,P.z).z))*smoothstep(.48,1.,abs(P.z)+max(0.,P.x-16.));
       const float graze=1.-saturate(dot(N,V));
       col=col*(1.-wet*(m==1u?float3(.51,.418,.361):float3(.29,.24,.21)))+wet*(.14+.29*graze*graze*graze*graze)*.8*mix(blue,sky,up);
    }
    col+=float3(.030,.041,.054)*(1.-beam*.71)*.8*(.51+.49*E.ambient);
    col=mix(cabinLight(sceneLight(col,p),P,m==13u?in.rgb:base,m,p),mistC,haze);      // 先罩雾再熏黑，和 farF 一个顺序
    float3 gun=P-p.gun50.xyz,hit=P-p.impact50.xyz;const float mark=p.battery50.x*exp(-.075*(P.y-4.)*(P.y-4.));
    if(p.battery50.w>0.)col=wound126(col,mark,m,in.kind,p,actor,P,hole,exp(-dot(gun,gun)*.037)*p.gun50.w*.3,exp(-dot(hit,hit)*.061)*powr(p.impact50.w,3.f),world);
 }
 return half4(half3(shoulder(col)),1.h);
}
[[early_fragment_tests]] fragment half4 farSailWholeF(FINISH_INPUT){return FINISH82((finishHull<false,true,false,true>(FINISH_FAR)));}
fragment half4 farSailF(FINISH_INPUT){return FINISH82((finishHull<true,true,false,true>(FINISH_FAR)));}
#else
// 航行里一个船身单位不到 10.5 个像素的船：船身、帆、炮、人都走这份。没在水里的炮不挖掉，水面自会盖住
[[early_fragment_tests]] fragment half4 farF(FINISH_INPUT){return FINISH82((finishHull<false,false,false,true>(FINISH_FAR)));}
#endif
#ifdef PLAIN_SEA
#include "plainship.inc"
#endif
#undef FINISH_INPUT
#undef FINISH_ARGS
#undef FINISH_FAR
#undef FINISH82
// Broad reflection support varies slowly across a water triangle. The
// actual timber contact and occlusion are still evaluated at the pixel.
half nearest47(float2 rel,constant Params& p){
 float nearest=64.;
 for(int j=0;j<int(p.wing.w);j++){
#if defined(DUEL_DAMAGE)
   if(p.wake51[j+1].w>3.||(j==0&&p.beast[0].w>0.))continue; // under water, or no ship
#endif
   float4 a=p.escorts[j];
   float2 q=(rel-a.xy)/p.vesselSize[j];
   float X=dot(q,a.zw),Z=abs(dot(q,float2(-a.w,a.z)));
   nearest=min(nearest,max(Z-3.8,abs(X)-14.));
 }
 return half(nearest);
}
float3 hullWater(KIN_PARAM float escortRange,float3 col,float3 sky,constant Params& p,device const Pose& q,float3 point,texture2d<half> noise,texture2d<half> mir,depth2d<float> cast,float2 slope,Lighting E,float2 grad,float agitation,float shadow,constant HullRow *flagRows){
 float3 rel=(point-q.o)/p.scale;
 float2 fwd=float2(cos(p.yaw),sin(p.yaw)),crosswise=float2(-fwd.y,fwd.x);
 float x=dot(rel.xz,fwd),s=abs(dot(rel.xz,crosswise));
#if defined(DUEL_DAMAGE)
 if(p.damage51.x>4.){if(p.wing.w<1.5)return col;s=1e3;}
#endif
 if(escortRange>=36. && (s>=39.8 || abs(x)>=50.) && agitation==0.)return col*(1.-.116*shadow);
 float2 screen=float2(.5+point.x*focal*p.height/(point.z*p.width),skyline(p)-point.y*focal/point.z);
 // Use distance from the nearest hull, including all four escorts.
 float nearestHull=min(escortRange,max(s-3.8,abs(x)-14.));
 // The reflected footprint widens with distance, wind chop and disturbed
 // water. Cloud cover changes contrast, not the wave slope distribution.
 if(nearestHull<36.){
   float reach=saturate(nearestHull*.064);
   float rough=saturate(.64*p.rough+.19*min(1.f,p.breeze.z)+.49*agitation);
   float cone=.9+1.88*rough+(3.6+rough)*reach;
   // What is seen farther out stood higher above the water: every facet
   // throws it wider, and up and down much more than sideways.
   float2 tilt=(slope+grad*.28)*float2(.052,.093)*(.68+.57*rough+2.6*reach)*min(1.f,p.scale*2.8f);
   constexpr sampler filterMirror(coord::normalized,address::clamp_to_zero,filter::linear,mip_filter::linear);
   float2 spread=float2(.005,.034)*(.3+reach)*(.5+rough)*min(1.f,p.scale*2.8f);
   float4 reflected=.5*(float4(mir.sample(filterMirror,screen+tilt*.78-spread*.62,level(cone)))
                      +float4(mir.sample(filterMirror,screen+tilt*1.22+spread*.62,level(cone))));
   float grazing=1.-saturate(-point.y/length(point));
   float refl=(.119+.272*grazing*grazing)*(1.-.38*E.veil)*(1.-.58*rough)
              *(1.-.69*agitation)*(1.-smoothstep(3.,36.,nearestHull));
   // It only takes the place of the sky that lay on the water there. The
   // light from below comes up as before.
   col+=refl*(reflected.rgb-reflected.a*sky);
 }
 // The hull darkens the water along its nearest waterline.
 if(agitation<.009 && nearestHull>6.)return col*(1.-.116*shadow);
 float2 lane=float2(x,s);
 Keel hull61=KEEL_OF(p.hull,0);
 bool escort61=false;int seat97=0;
 float attached76=1.;
 if(p.wing.w>0.){
    float nearest=8.3,second=8.3;
    // Stations are in each vessel's own units. Support ends 8.3
    // units from the outer waterline and rounds off past the ends.
    int count=0;
    if(escortRange<12.)count=int(p.wing.w);
    for(int j=-1;j<count;++j){
       Keel hull=KEEL_OF(p.hull,0);
       float2 axis=fwd,offset=rel.xz;
       if(j>=0){
          if(j==0&&p.beast[0].w>0.)continue;
          float4 ship=p.escorts[j];
          axis=ship.zw;offset=(offset-ship.xy)/p.vesselSize[j];
          hull=KEEL_OF((p.escortHulls>>(6*j))&63u,j+1);
       }
       float2 beamAxis=float2(-axis.y,axis.x);
       float y=dot(offset,beamAxis),u=dot(offset,axis),z=abs(y);
       if(abs(u)>25.6 || z>14.6)continue;
       float tip=max(sternWater(hull)-u,u-foreWater(hull));
       float2 outside=max(float2(tip,z-halfBeam(u,hull)),0.f);
       float d=length(outside);
       if(d>=8.3)continue;
       if(d<nearest){
          second=nearest;nearest=d;
          lane=float2(u,z);hull61=hull;escort61=j>=0;seat97=j+1;
       }else second=min(second,d);
    }
    float support=1.-smoothstep(2.4,8.3,nearest);
    // Fade it out before the nearest hull can switch.
    attached76=support*smoothstep(0.,2.55,second-nearest);
    #if defined(DUEL_DAMAGE)
    // This line is painted from the plan of the hull at rest. A foundering
    // ship lifts an end clear of it, and the pool draws her real edge.
    attached76*=1.-smoothstep(0.,.35,p.wake51[seat97].x);
    #endif
 }
 float gap=8.,bank=0.;
 if(attached76>0. && abs(lane.x)<19. && lane.y<12.){
    gap=abs(lane.y-halfBeam(lane.x,hull61));
    bank=smoothstep(sternWater(hull61)-1.,sternWater(hull61)+.5,lane.x)
        *(1.-smoothstep(foreWater(hull61)-.4,foreWater(hull61)+.7,lane.x));
    if(!escort61 && lane.y<8.){
       float heeled=abs(abs(dot(rel,q.c))-widthOf(dot(rel,q.a),dot(rel,q.b),flagRows));      // 只有旗舰走到这里
       gap=mix(heeled,gap,smoothstep(6.,8.,lane.y));
    }
    float close76=(1.-smoothstep(8.,12.,lane.y))*(1.-smoothstep(17.9,19.,abs(lane.x)));
    gap=mix(8.f,gap,close76);
    bank*=attached76*close76;
 }
 float contact=bank*exp(-gap*1.28);
 col*=1.-.43*contact;
 col*=1.-.116*shadow;
 return col;
}
