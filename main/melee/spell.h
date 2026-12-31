// 奥义：读 tools/bake_spell.py 烘好的编排，换到眼下的站距，重算每一格的光点。
// 表里假定放招的人站在 0，每个数都是几个量（隔多远、远景漂到哪、贴图窗口在哪）的一次式。
#pragma once
#import <Foundation/Foundation.h>
#include <array>
#include <memory>
#include <string>
#include <vector>
#include <sys/mman.h>
namespace spell{
// 一笔：画哪种、在哪层、哪张图、摆在哪。和 melee.metal 的 Op 逐字段对齐
struct Op{uint32_t kind,layer,tex,tex2;float c[2],a[2],b[2],uv[4],tint[4],p[12];uint32_t first,count;};
enum{SPRITE,CREATURE,GHOST,RISE,SHADOW,TRIS,SHEEN,SAND,DOTS,ORB,RAYS,SHAFT,CLOUD,STEAM,WISP,MELT,SHARD,GLASS,WET,SWARM};
enum{AURA,UNDER,MID,FRONT,GLOW};
struct Dot{uint16_t x,y;uint32_t c;};                        // 贴图像素的 16 倍；颜色三样各 7 位，亮度 11 位、按倍数分档（一档 0.7%），见 melee.metal 的 lightOf
struct Tri{float x,y;uint8_t c[4];};
struct Mote{int16_t x,y,a;uint16_t s;uint8_t l,e;uint16_t z;};      // 成群的小图里的一张，见 fray/brush.py 的 MOTE
struct Pic{                                                  // 一张图从哪来
 enum{FILE,BODY,NOISE,RAYS,RISE,EACH}kind;std::string name;int n=0,w=0,h=0,box[4]={};bool own=true;std::vector<std::array<double,3>> noise;};      // BODY：name 动作（对手的不带后缀），第 n 格，box 在素材里的框；EACH：每个对手各有一张
struct Tune{double gap=344,sky=0,at=0;std::array<double,10> limb{};};      // 隔多远、远景中心、贴图窗口中心，都从放招的人量起，往右为正；limb：对手的头、手、膝（只有提线那段用）
struct Rule{                                                 // 走位和节拍，见各人的 art_*.py
 double land=0,room=0,reach=20;int end=0,stop=0,calm=0,kneel=0,cut=0;bool roam=false,limbs=false;std::vector<int> meet;};
template<class T>struct Pages{                              // 大块草稿直接向系统要，放掉当场就还。走 malloc 的话，放掉的几百兆会被它留着备用。小块照旧走 malloc
 typedef T value_type;Pages()=default;template<class U>Pages(const Pages<U>&){}template<class U>bool operator==(const Pages<U>&)const{return true;}template<class U>bool operator!=(const Pages<U>&)const{return false;}
 static bool big(size_t n){return n*sizeof(T)>=65536;}
 T*allocate(size_t n){if(!big(n))return (T*)::operator new(n*sizeof(T));void*p=mmap(nullptr,n*sizeof(T),PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);if(p==MAP_FAILED)throw std::bad_alloc();return (T*)p;}
 void deallocate(T*p,size_t n){if(big(n))munmap(p,n*sizeof(T));else ::operator delete(p);}};
typedef std::vector<uint16_t,Pages<uint16_t>> Grain;
typedef std::vector<Dot,Pages<Dot>> Dots;
struct Sheet{std::vector<Op> op;Dots dot;std::vector<Tri> tri;std::vector<Mote> mote;};      // 一格的全部；tex 是 pics 里的号，没有就是 ~0
struct Book;
std::shared_ptr<const Book> open(NSString*root,const std::string&who,std::string*why);
const Rule&rule(const Book&);
const std::vector<Pic>&pics(const Book&);
NSDictionary*lens(const Book&,int side,bool last,const Tune&);              // 镜头的关键格
NSDictionary*note(const Book&,int side,bool last,int k,const Tune&);        // 这一格人物、世界、字卡各怎样
std::vector<int> uses(const Book&,int side,bool last,int k);                // 这一格要用哪些图
Sheet paint(const Book&,int side,bool last,int k,const Tune&);
std::shared_ptr<const Grain> noise(int seed,double sy,double sx);      // 1500×1500 的乱流，四边接得上，0 到 65535 各占一样多
}
