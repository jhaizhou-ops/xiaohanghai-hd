// 图纸 → 网格。顶点格式和游戏船模一样（24 字节：位置、颜色|材质<<24|关节<<28、贴图坐标），所以直接用游戏的着色。
#pragma once
#include "plan.h"
#include <cmath>
namespace forge {
struct V3{float x=0,y=0,z=0;};
inline V3 operator+(V3 a,V3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};}inline V3 operator-(V3 a,V3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}inline V3 operator*(V3 a,float k){return{a.x*k,a.y*k,a.z*k};}
inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}inline V3 cross(V3 a,V3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}inline float len(V3 a){return std::sqrt(dot(a,a));}inline V3 norm(V3 a){return a*(1/std::fmax(1e-9f,len(a)));}inline V3 mix(V3 a,V3 b,float t){return a+(b-a)*t;}
struct Vertex{float x,y,z;uint32_t shade;float u,v;};static_assert(sizeof(Vertex)==24);
struct Range{int start,count,stuff=0,gem=0;};                        // 排在最后头的：先 stuff 个是金属、漆、木头，再 gem 个是玉、冰、熔岩这些，各一种画法
struct Puff{V3 at,dir;int kind;float size;uint32_t ink;};               // 冒烟喷火的地方（格）。kind 同 Flare
// 一张布：帆、翅膀。平铺时一点在哪儿，着色器里有一模一样的一份（forge.metal 的 forgeFlat）
struct Sheet{V3 a,b,c,d;int kind=0;float e1=0,e2=0;V3 flat(float u,float v)const;};
// 船身的形状：给一处（沿船长 t、离水线多高 y），答离中线多远。长度单位是“格”，一条船总是 35 格长，metre 是一格几米
struct Shape{
  Hull h;float metre=1,keel=-3,x0=-17.5f,x1=17.5f;
  explicit Shape(const Hull&);
  float plan(float t)const,top(float t)const,deck(float t)const;        // 最宽处、舷墙上沿、甲板
  float stern(float y)const,bow(float y)const;                          // 这一高度的船尾、船头在哪
  float half(float t,float y)const;V3 at(float t,float y,float side,float out=0)const;V3 normal(float t,float y,float side)const;
  float tOf(float x,float y)const;
  float low()const;                                                     // 炮口、桨口最低开在多高
  float apart()const,slim()const;                                       // 双体、三体：两边的船离中线多远，半宽多少
};
enum Step{BONES,PLANKED,WHOLE};                                       // 只有骨架；蒙了板、铺了甲板；全船
struct Muzzle{V3 at,out;int face;};                                    // 炮口（格）、朝哪边、开在哪面（同 Port）
struct Built{
  std::vector<Vertex> v;std::vector<uint32_t> i;Range bones,shell,solid,live,cloth;      // 龙骨肋骨；船板（从龙骨往上排，画到哪儿算蒙到哪儿）；其余不动的；会动的硬件（桨、舵、帆桁、索）；布
  int table=0;                                                          // 顶点最前头这么多个不是点，是帆、桨、旗的表，着色器查
  float metre=1;std::array<float,240> form{};                           // 交给水面和船身着色器的船形表，见 forge.metal
  std::array<float,37*99> rows{};                                      // 从水下 4 格到水上 5 格，每四分之一格一行：船尾、船头、97 处半宽。水面贴着船身那一圈用
  std::vector<uint8_t> who;                                             // 每个三角是哪个部位（Part），点哪儿换哪儿用
  std::vector<uint8_t> shade;                                           // 256×128×96，各处被挡住多少天光
  float sink=0,trim=0,heel=0,tons=0,gm=0,height=20,longest=16.5f,widest=6.5f,crown=4,broad=4;                      // 下水以后：多沉几格，前后斜多少，往一边歪多少（弧度）
  int triangles=0;std::vector<Puff> puffs;std::vector<Muzzle> muzzles;std::vector<V3> masts;                // 每根桅：在哪（x）、甲板多高（y）、桅顶多高（z）
  std::array<std::array<short,3>,37> stand{};                           // 甲板上从船尾到船头每格一站：多高、站到多靠外、船舷顶多高，都乘一百，站不了人是 0。和 model/decks114.inc 一个写法
  // 交给显卡的那几份：海上、海战用同一份，不各拷一份。spare：交出去以后这边的点、面、遮挡就放掉（船厂台上那条还要点哪儿换哪儿，留着）
  struct Owner{short mast=-2,tier=0;};std::vector<Owner> sails;               // 第几张布是哪根桅第几层的帆；-1 船头的三角帆，-2 不是帆
  mutable std::shared_ptr<void> gpuV,gpuI,gpuShade;bool spare=false;float peak=0;      // peak：帆尖、桅顶最高到哪儿
};
Sheet wingSheet(const Shape&,const Wing&,float side);                      // 翅膀那张布，side 哪一舷
Built build(const Plan&,Step,int far=0,bool shade=true);         // far：0 近看，1 远看，2 只剩一两百个像素长时用的
}
