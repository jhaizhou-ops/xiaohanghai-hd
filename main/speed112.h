// 航速，照原程序算，海战和赶路同一套。海战：玩家旗舰 d1fd0，别家旗舰和逃跑的船 dd060，僚舰跟自家旗舰（d3050）。
// 单位是原版的：每拍走多少个 1/128 格，1 格 2.325 米，1 拍 0.11 秒；角度一圈 256。不看耐久、载重。
// 期望值和原指令对拍在 qa/船速/speed.py，数值只照原版，不为手感调。
#include "model/stocktab.h"
struct Rig112 {int mast[3],flags,oars,guns;};               // 前主后桅、旗标字、桨舱、炮舱
constexpr Rig112 rigs112[34]=STOCK_RIGS;
constexpr int fine112[3]={0,4,10},berth112[3]={3,5,10};     // 按船大小：每组帆扣掉的、一处要几个人（41cc7c、41ccb4）
inline int cos112(int a){return int(lroundf(256*cosf(float(a&255)*float(M_PI)/128)));}      // 表 40ab6a
// 四组帆力：主桅斜帆、前后桅斜帆、主桅横帆、前后桅横帆（12e050、12e1a0、12e330、12e480）
struct Canvas112 {int a,b,c,d;};
constexpr Canvas112 canvas112(const Rig112 &r,int size){
 const int f=r.flags,cut=fine112[size]+(f>>2&1)+(f>>3&1)+(f>>3&2)+(f>>4&2);
 auto slant=[](int m){return ((m&3)==3?7:0)+(m&4?3:0);};auto square=[](int m){return ((m&3)==1?8:0)+(m&8?4:0);};auto net=[&](int x){return x>cut?x-cut:0;};
 return {net((slant(r.mast[1])+(f&1)*2)*8),net((slant(r.mast[0])+slant(r.mast[2]))*5),net((square(r.mast[1])+(f&2?3:0))*8),net((square(r.mast[0])+square(r.mast[2]))*6)};
}
constexpr int hands112(const Rig112 &r,int size){            // 除桨舱外要几个人（12e6f0、12e880）
 int n=berth112[size]+(r.flags&1)+(r.flags&2?4:0)+r.guns*20+(r.flags>>5&2)+(r.flags>>6&2);
 for(int m:r.mast)if(m&1)n+=berth112[size]+(m>>3&1)+(m&4?2:0);
 return n;
}
struct Air112 {int wind=0,force=4,flow=0,rate=0;};           // 吹去的方向和风力（含阵风），流去的方向和流速
inline int drift112(int v,int head,const Air112 &s){return int(sqrt(double(v*v+cos112(s.flow-head)*s.rate*v/256+s.rate*s.rate)));}
constexpr int oars112(const Rig112 &r,int size){return r.oars*10/berth112[size];}
constexpr int Best112=999;
inline int best112(int head,int wind){const int d=(wind-head)&255;return d<=128?d/2:-((256-d)/2);}      // 帆转到船头和风向正中间，是最好的（d1c80、d1fd0 自动时这么摆）
// 玩家旗舰在海图上赶路，每拍走多少个 1/128 格，一天 48 拍。yard 是帆对船头的角度，Best112 是自动。order 是帆令，1 全帆；eagle、cursed 是船队里有没有那两种船首像。
inline int cruise112(const Rig112 &r,int size,int head,const Air112 &s,int have,int need,float order=1,bool eagle=false,bool cursed=false,int yard=Best112,bool rowing=true){
 auto w=canvas112(r,size);const int off=abs(head-s.wind),trim=yard==Best112?best112(head,s.wind):yard,air=s.force+6;
 if(off<32){w.b=off*w.b/32;w.d=off*w.d/32;}
 w.d+=w.c;const int y=cos112(head+trim-s.wind);
 const long long push=(abs(trim)>42?1ll*cos112(trim)*air*w.d*y:1ll*y*air*(cos112(trim)*(w.a+w.b)+w.d*128))/(1<<17);
 int v=push<1?96:w.d+int(push)+192;v=int(v*order);
 v=drift112(v,head,s)+(rowing?oars112(r,size):0);
 if(have<need)v=v*(need+have)/(2*need);
 if(eagle)v+=v/10;if(cursed)v=v*4/5;
 return v;
}
template<class...A>int flagship112(A...a){return cruise112(a...)/3;}      // 海战里一拍只走三分之一
// 自动航行 57580，每拍走几整格。sails 是全队帆力，旗舰算两条，取平均；hands 是三名操帆手、舵手的驾驶加测量员的测量；off 是船头和风吹去的方向差多少，0–128。本事再差、风再顶，也有 4 格
inline int crewed112(const Canvas112 &sails,int masts,int hands,int off,int ships,int rowed,int have,int need){
 const bool ahead=off>=96;int v=int(1ll*hands*((sails.a+sails.b)/(ahead?40:8)+(sails.c+sails.d)/(ahead?24:16))/400)/(masts+2);
 if(rowed)v+=rowed*3/ships;
 if(have<need)v=v*(need+have)/need/2;
 return v<5?4:v;
}
inline int other112(const Rig112 &r,int size,int head,const Air112 &s){
 const auto w=canvas112(r,size);int g=w.a+w.b;if(abs(head-s.wind)<32)g/=4;
 return (oars112(r,size)+drift112(g+w.c+w.d,head,s))*8/30;
}
