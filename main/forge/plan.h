// 一条船的图纸：几条控制线、动力、桅、舱、炮口、捏出来的装饰、各处材质。只用标准库，五个平台都能编。
// 尺寸一律是米，y=0 是设计水线；沿船长的位置 t：0 船尾，1 船头。网格不存，每次从图纸长出来（build.cpp）。
#pragma once
#include <string>
#include <vector>
#include <array>
#include <cstdint>
namespace forge {
constexpr int VERSION=1,RIBS=7;                                  // RIBS：可以拖的肋骨有几道，均分在船长上
enum Mat{OAK,PINE,TEAK,EBONY,WHITE,RED,GREEN,NAVY,IRON,COPPER,GOLD,STEEL,SILVER,JADE,ICE,BONE,GLASSY,LAVA,GHOST,PITCH,PAINT,MATS};   // 材质和漆。号写进图纸，只许往后加。PAINT 是玩家自己调的颜色，颜色另记
enum Part{HULL,BOTTOM,WALE,BAND,RAIL,DECK,SPAR,GUN,LAMP,OARP,SAIL,FLAG,HOUSE0,TRIM0=HOUSE0+5,CLAY0=TRIM0+5,STACKP=CLAY0+12,WHEELP,BONEP,SKINP,PARTS};      // 船上能单独换的部位
struct Twin{int kind=0;float gap=1,size=1;};                       // 0 单体 1 双体（船身架在两条窄船上） 2 三体（两边各一条小船）；gap 离得多开
struct Hull{
  float length=34;                                               // 甲板那一层从船尾到船头
  float half[RIBS]{2.7f,3.9f,4.5f,4.6f,4.4f,3.3f,.12f};           // 每道肋骨最宽处离中线
  float top[RIBS]{4.3f,3.6f,3.1f,2.9f,3.0f,3.5f,4.4f};            // 每道肋骨顶（舷墙上沿）离水线
  float depth=3.6f;                                              // 龙骨在水线下多深
  float bow=5.5f,stern=2.2f;                                     // 船头、船尾从龙骨往外伸出多少
  Twin twin;
  float full=.55f,tumble=.22f;                                   // 肚子：0 尖底 1 平底；上头往里收多少
};
struct Mast{float t=.5f,height=24,rake=0,wide=1;int rig=0,tiers=3;float taper=.76f;int bare=0;};   // bare：哪几层帆不画徽，最低一层是 1、往上 2、4、8，没有就是每面都画； rig：0 横帆 1 三角帆 2 硬帆（竹骨） 3 扇帆 4 蝠翼帆；height 从甲板起；taper 往上一层收成几成
struct Cabin{float t0=0,t1=.25f,rise=2.2f,wide=1,lean=0,reach=0;int levels=1,roof=0,windows=1;Mat mat=OAK,trim=GOLD;uint32_t ink=0x7f6a52,ink2=0xd0b070;};   // wide 占船宽几成；lean 往上收（负）放（正）；reach 往船外伸几米；roof 0 甲板 1 坡顶 2 翘檐
struct Port{int face=0;float t=.5f,v=.5f;int size=1;};            // face：0 两舷 1 船头 2 船尾；t 沿船长（船头船尾是横着 -1..1），v 在水线到舷顶之间
struct Lump{float x,y,z,r;};                                      // 泥上的一点：船身坐标（米，x 从船中起朝船头），粗细
struct Clay{std::vector<Lump> at;int pattern=0;float relief=.5f;Mat mat=GOLD;bool mirror=true;float blend=.5f;uint32_t ink=0xb06a3a;};      // pattern：0 光 1 鳞 2 竖槽 3 绳
struct Sprit{float length=9,angle=24;int jibs=2,bare=0;};          // bare：船头哪几面三角帆不画徽，同上
struct Oars{int banks=0,pairs=14;float t0=.2f,t1=.78f;};
struct Stack{float t=.5f,height=6,wide=.55f,rake=6;};               // 烟囱，自己会冒烟
struct Wheel{int kind=0;float t=.46f,size=3.2f;};                   // 明轮：1 两舷 2 船尾；size 半径
struct Wing{float t=.5f,v=.8f,span=10,sweep=.5f;int kind=0;};      // 两舷对称的一对。kind：0 蝠翼 1 鳍；v 在水线到舷顶之间；sweep 往后掠多少
struct Flare{float x,y,z,dx,dy,dz;int kind=0;float size=1;uint32_t ink=0xff8a2a;};      // 光和烟（米）。kind：0 火把 1 喷火 2 烟 3 流萤 4 拖光
struct Stroke{int kind=0;uint32_t ink=0;float wide=.05f;std::string word;std::vector<std::pair<float,float>> at;};      // 帆上的一笔，画布是 0..1 见方。kind：0 笔 1 橡皮 2 印（word 是哪个印） 3 字
struct Art{int mode=0;bool flag=true;std::vector<Stroke> marks;};     // mode：0 每帆一幅居中 1 每帆铺满 2 整根桅拼成一幅
constexpr size_t ART_MARKS=80,ART_DOTS=2400;                            // 帆上最多几笔、所有笔画合起来最多几个点。tidy 照它截，所以画的时候先问 roomy，别等截了才知道
bool roomy(const Art&,const std::vector<Stroke>&);                       // 再添这几笔放不放得下
struct Works{Mat stack=IRON,wheel=OAK,bone=BONE;uint32_t ink[3]{0x505a60,0x7d4c2e,0xe2d6b6},skin=0x7a2f2a;};
struct Look{Mat hull=OAK,wale=EBONY,band=NAVY,rail=GOLD,deck=PINE,spar=PINE;uint32_t sail=0xece0c8,stripe=0;int stripes=0;uint32_t flag=0xa8301f;float gilt=.5f;bool plate=false;Mat bottom=PITCH,gun=IRON,lamp=GOLD,oar=PINE;uint32_t ink[12]{0x7d4c2e,0x3a2c24,0x2e2622,0x1f3654,0xd0a050,0xb08150,0xb08150,0x505a60,0xd0a050,0xb98a58,0xece0c8,0xa8301f};float rag=0;uint32_t glow=0xffb347;};      // rag 帆破成什么样；glow 灯色；ink：各部位自己调的颜色，次序同 Part 头十二个
struct Plan{
  std::string name="无名";Hull hull;Look look;Sprit sprit;Oars oars;bool sails=true;
  std::vector<Mast> masts;std::vector<Cabin> cabins;std::vector<Port> ports;std::vector<Clay> clay;
  Wheel wheel;Works works;std::vector<Stack> stacks;std::vector<Wing> wings;std::vector<Flare> flares;Art art;
};
std::string write(const Plan&);bool read(const std::string&,Plan&);   // 一行一项的文字；认不得的项跳过，数出了界就夹回来
void tidy(Plan&);                                                     // 限位：每一项都夹在真船说得过去的范围里，桅不挤桅，舱不压舱
int mainMast(const Plan&);bool onlyMain(const Plan&);void artOn(Plan&,bool every);   // 主桅是哪根（最高的）；是不是只有主帆画着徽；每面都画／只画主帆
Mat *matOf(Plan&,int part);uint32_t *inkOf(Plan&,int part);              // 某个部位的材质、颜色在哪儿；帆和旗只有颜色，材质回空
void dressAll(Plan&,Mat,uint32_t ink);                                   // 整条船换成一种材质
Plan starter(int);                                                    // 起手的几条船
constexpr int STARTERS=4;const char *starterName(int);
}
