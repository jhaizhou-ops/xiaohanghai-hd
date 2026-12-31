#pragma once
#include "model/stockrig.h"
#include "model/sails34.h"
#include <cstdlib>
#include <cstdio>
#include <string>
#include <cstring>
namespace Yard {
using Bits=unsigned;
// Three 4-bit mast cells, the original end bits and the ram.
// No control bits share the game's armour / cargo positions.
constexpr Bits bow=0x141000, stern=0x82000;
constexpr int choices[]={1,3,5,7,11,15};
constexpr bool iberian(unsigned h){return h==5||h==0;}
constexpr bool enabled(unsigned h){return h==29||h==30||iberian(h);}
constexpr int code(unsigned h){return h==5?5:h==0?6:int(h)-15;}
constexpr int key(unsigned h){return h==5?2:h==0?3:int(h)-29;}
constexpr bool medium(unsigned h){return h==5||h==29;}
constexpr int mast(Bits b,int j){return (b>>(4*j))&15;}
constexpr Bits source(int row){
 auto &v=yardRecords[row];
 return v.mast[0]|(v.mast[1]<<4)|(v.mast[2]<<8)|((v.flags&195)<<12)|(v.ram<<20);
}
constexpr Bits stock(unsigned h){return source(code(h));}
constexpr int guns(Bits b){return ((b>>18)&7);}
inline bool legal(unsigned h,Bits b){
 if(!enabled(h)||(b&~(0xfffu|bow|stern)))return false;
 for(int j=0;j<3;j++){
  int f=mast(b,j);if(f!=1&&f!=3&&f!=5&&f!=7&&f!=11&&f!=15)return false;
 }
 if(medium(h)&&(b&0x2000))return false;
 // An unedited historical NPC end can survive changes to other slots.
 for(auto m:{bow,stern})if(__builtin_popcount(b&m)>1){
  bool seen=false;
  for(int i=34;i<102;i++)if(yardRecords[i].id==code(h)&&(source(i)&m)==(b&m))seen=true;
  if(!seen)return false;
 }
 return true;
}
inline Bits preset(unsigned h,int i){
 switch(i){
  case 1:return 0x113;                         // square, lateen, lateen
  case 2:return 0x555;                         // all fore-and-aft with tops
  case 3:return 0x777|0xc0000;        // both chase pieces
  case 4:return 0xfff|(medium(h)?0x1000:0x3000);
  case 6:return source(h==5?69:h==0?70:h==29?78:79);           // captured ship
  default:return stock(h);
 }
}
inline bool visible(Bits b,int group){
 if(group==-1)return true;
 if(group==34)return !(b&0x80000u);
 if(group==35)return !(b&0x40000u);
 if(group==32||group==33)return mast(b,group-32)&2;
 int j=group/8,k=group%8,cell=mast(b,j);
 switch(k){
  case 0:return bool(cell&2)==(j!=2);
  case 4:return bool(cell&2)==(j==2);
  case 1:case 2:return cell&4;
  case 3:case 5:return cell&8;
  case 6:return b&(j==0?0x1000:0x2000);
  default:return false;
 }
}
inline int group(const char *tag){
 if(!strncmp(tag,"Caravel Removable stern ",24))return 34;
 if(!strncmp(tag,"Caravel Removable bow ",22))return 35;
 int m,k;
 for(auto pattern:{"Caravel Course %d.%d","Caravel Upper %d.%d","Caravel Haul %d.%d"})
  if(sscanf(tag,pattern,&m,&k)==2 && m>=0&&m<3&&k>=0&&k<=6)return m*8+k;
 if(sscanf(tag,"Caravel Standing gear starboard %d",&m)==1)return 32+m;
 return -1;
}
// Visual simulator only. Standard complement is calibrated to the standard rig.
// A host-supplied required/capacity still takes precedence in manifest.h.
inline int work(Bits b){
 int n=0;for(int j=0;j<3;j++)n+=__builtin_popcount(mast(b,j)&14);
 return n+__builtin_popcount(b&0x3000);
}
inline int hands(unsigned h,Bits b){
 return work(b)-work(stock(h))-2*__builtin_popcount(guns(stock(h))&3);
}
inline Bits ends(Bits b,int code){
 return (b&~(bow|stern))|(unsigned(code)<<18);
}
inline bool parse(unsigned h,const char* s,Bits& out){
 if(!s)return false;
 int idx=-1;
 for(auto name:{"stock","plain","wind","guns","speed","show","captured"}){
  idx++;if(!strcmp(s,name)){out=preset(h,idx);return true;}
 }
 if(strlen(s)!=6||strspn(s,"0123456789abcdefABCDEF")!=6)return false;
 unsigned value=strtoul(s,nullptr,16);
 if(!legal(h,value))return false;
 out=value;return true;
}
constexpr Bits legacyGalleon(int type){
 constexpr Bits presets[]={0x081577,0x0035ff,0x003577,0x0c0577,0x0c0577};
 return presets[type];
}
struct Locker{
 Bits item[crowd97][4]{};
 Locker(){
  for(unsigned h:{29u,30u,5u,0u})for(int i=0;i<crowd97;i++){
   auto &b=item[i][Yard::key(h)];b=stock(h);
   std::string key=i?"RIG_MATE"+std::to_string(i):"RIG_"+std::to_string(code(h));
   const char* v=getenv(key.c_str());
   if(!v&&!i&&iberian(h))v=getenv(h==5?"RIG_05":"RIG_06");
   if(v&&!parse(h,v,b)){
    // A mate override may be specific to the other class.
    if(!i){fprintf(stderr,"Invalid %s\n",key.c_str());exit(2);}
    b=stock(h);
   }
   if(!v&&!i&&getenv("LATINA_ENDS")){
    constexpr int ports[]={0,1,2,3,4,6};
    int k=atoi(getenv("LATINA_ENDS"));if(k>=0&&k<6)b=ends(b,ports[k]);
   }
  }
 }
 Bits get(unsigned h,int slot)const{return enabled(h)?item[slot][Yard::key(h)]:0;}
};
}
// 其余船型的帆。装配就是原版那几位：每根桅 1 有桅 2 横帆 4 上帆 8 斜帆，flags 1 船首帆 2 船尾帆。哪张帆什么时候露面由 model/sails34.py 定
namespace Sails{
constexpr Yard::Bits of(const int *mast,int flags){return unsigned(mast[0]|mast[1]<<4|mast[2]<<8)|unsigned(flags&3)<<12;}
inline Yard::Bits stock(unsigned code){auto &r=yardRecords[code];return of(r.mast,r.flags);}
inline int group(unsigned code,const char *tag){
 if(!sailSet[code])return -1;const int g=Yard::group(tag);if(g>=0)return g;if(strncmp(tag,"Caravel ",8))return -1;
 for(auto &q:sailTags)if(q.code==int(code)&&!strncmp(tag+8,q.tag,strlen(q.tag)))return q.group;
 return -1;
}
// 船模第 j 行的帆换过没有：出厂是横帆的换了三角帆，或者反过来。老船原来那张帆归它自己的调帆管，换过的才按下面的算
constexpr bool square(unsigned code,Yard::Bits b,int j){return b>>(4*sailRules[code][j*8].mast)&2;}
constexpr bool swapped(unsigned code,Yard::Bits b,int j){const auto r=sailRules[code][j*8];return sailSet[code]&&(r.need==1||r.need==2)&&square(code,b,j)!=(r.need==1);}
// 给着色器的记号：16–18 位，第 j 行接高了桅、挂着新上帆，旗跟着升；20–22 位，第 j 行原来的帆换掉了，吊它的绳子收起来；14、15、19 位，第 j 行新上帆底下是顺着船的帆
constexpr Yard::Bits marked(unsigned code,Yard::Bits b){
 b&=0x3fff;if(!sailSet[code])return b;
 for(int j=0;j<3;j++){if(topAdded[code]>>j&1&&b>>(4*sailRules[code][j*8+1].mast)&4)b|=1u<<(16+j)|(square(code,b,j)?0:1u<<(j<2?14+j:19));if(swapped(code,b,j))b|=1u<<(20+j);}
 return b;
}
constexpr bool shown(unsigned code,Yard::Bits b,int group){
 if(!sailSet[code]||group<0||group>23)return true;const auto r=sailRules[code][group];const unsigned cell=b>>(4*r.mast);
 return r.need==0||(r.need==1&&cell&2)||(r.need==2&&!(cell&2))||(r.need==3&&cell&4)||(r.need==4&&cell&8)||(r.need==5&&b&0x1000)||(r.need==6&&b&0x2000);
}
}
