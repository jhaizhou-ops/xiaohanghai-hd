// 竹骨硬帆的船上，船厂加装的帆也照它自己的主帆做：布色、竹条从 model/reedcloth.inc 按船查，方帆和尾帆画竹条、收成主帆那样的弧，前头的三角帆同色同料。
// 加装的帆在船模里贴图坐标加了 64（model/sails34.py），进来时已经减掉。记号放在 pleat：y=-2 有竹条，y=-3 没有；z 的整数是第几根桅，零头是几格（除以 32）
#include "model/reedcloth.inc"
inline constant ReedCloth& reedCloth(constant Params& p){const uint s=shellOf(p);return reedCloths[s?3u+s:uint(bambooOf[min(p.hull,34u)].y)];}
// 哪根桅上挂的是硬帆：日本的末次船只有后桅是
inline bool reedMast(uint hull,uint joint){return (hull>=7u&&hull<=9u)||(hull==17u&&(joint==2u||joint==3u||joint==5u||joint==6u));}
struct ReedCut{float bays,bars;int k;AtlasPanel panel;};
inline ReedCut reedPanel(float2 uv,uint joint,constant Params& p){
 const int k=liftOf(uv.y);const AtlasPanel t=atlasCuts[sailSlot(p.hull)][int(joint-1u)%3][k];
 return {k==6?(t.d.w==0.?3.:4.):k==4?5.:4.,t.d.w==3.?0.:1.,k,t};
}
// 照主帆裁形：帆尖收窄、斜挑，肚子鼓出来，两根竹条之间的布边往里凹一点。P 和 uv 一起挪，返回这一点该抬多高
inline float reedShape(thread float3& P,thread float2& uv,ReedCut c){
 const float kind=c.panel.d.w;if(kind==1.||kind==3.)return 0.;
 const float v=saturate(uv.y-8.*c.k),u=uv.x,arch=sin(3.14159265*v),nip=.030*abs(sin(3.14159265*v*c.bays));
 float du;if(kind==2.)du=u*(.16*arch-nip);else du=(u-.5)*(c.k==6?.10*arch-2.*nip:mix(.84,1.,smoothstep(0.,.5,v))-1.+.17*arch-2.*nip);
 P+=du*mix(c.panel.b.xyz-c.panel.a.xyz,c.panel.d.xyz-c.panel.c.xyz,v);uv.x+=du;
 const float drop=abs(c.panel.a.y-c.panel.c.y);return kind==2.||c.k==6?0.:.40*drop*(.5-u)*(1.-v);
}
// 亚齐、帕夏两条桨船的主帆是红白竖条，加装的方帆船模里已经染了，三角帆没有。颜色照船模里的 9c1c1e、eee3cc
inline bool stripedJib(uint shell,float2 uv,uint hull,uint joint){return (shell==12u||shell==13u)&&atlasCuts[sailSlot(hull)][int(joint-1u)][liftOf(uv.y)].d.w==3.;}
inline float3 stripes(float2 v){const float x=(v.x*(1.-v.y)+.05*v.y)*5.,w=max(fwidth(x),1e-4f),f=abs(fract(x*.5)-.5)*2.;return mix(float3(.612,.110,.118),float3(.933,.890,.800),smoothstep(.5-w,.5+w,f));}
