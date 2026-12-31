// 七位黑市商人的七件宝贝，三艘终极船。数和说法只写在这里；内核、海面、页面都看它。次序就是七片海的次序，进了存档，不许改
#pragma once
#include "../shells/shells.h"
enum{GD_WIND,GD_RULER,GD_DRUM,GD_BLADE,GD_OAK,GD_STARS,GD_MIRROR,GD_ALL};      // 北海、地中海、非洲、印度洋、东南亚、东亚、新大陆
enum{LG_NONE,LG_RETURN,LG_DUTCH,LG_KING,LG_SHIPS=LG_KING};                       // 郑和宝船、飞翔的荷兰人号、海上君王号
static const struct{const char *name,*say[2];int pct[2];long long cost;}GOOD[GD_ALL]={      // say、pct：平时；坐镇郑和宝船时
    {"三结风绳",{"全船队的航速快两成","全船队的航速快四成"},{20,40},2000000},
    {"威尼斯炮规",{"全船队装炮的时间少两成","全船队装炮的时间少四成"},{20,40},3000000},
    {"女王的战鼓",{"接舷时，我方战力多四分之一","接舷时，我方战力多一半"},{25,50},1000000},
    {"乌兹钢刀",{"主角的剑术多两成","主角的剑术多四成"},{20,40},4000000},
    {"铁木",{"全船队挨炮，损伤少两成","全船队挨炮，损伤少四成"},{20,40},6000000},
    {"牵星板",{"海图标出名胜和遗迹，寻宝看得远一倍","海图标出名胜和遗迹，寻宝看得远两倍"},{100,200},1500000},
    {"黑曜石镜",{"所有伙伴的能力多一成","所有伙伴的能力多两成"},{10,20},8000000}};
static const char *const GOOD_SEA[GD_ALL]={"北海","地中海","非洲","印度洋","东南亚","东亚","新大陆"};
// hull 用哪一型的船身；stout 满耐久；month 每月吞多少
static const struct{const char *name,*feat,*art;int hull,stout;long long month;const char *gift[2];}LEGEND[LG_SHIPS+1]={{0},
    {"郑和宝船","千金散尽","return",29,260,150000,{"当旗舰，七件宝贝作用翻倍","每月要花十五万枚金币养船"}},
    {"飞翔的荷兰人号","踏遍天涯","dutch",5,200,0,{"当旗舰时，顶风也走满帆",""}},
    {"海上君王号","独步沧海","king",15,300,0,{"这条船的炮，一轮顶两轮",""}}};
// 内核交给海面的船上标志字：低 16 位是原程序的，往上是我们的。哪副船壳见 shells.h；18 位起宝贝，两位一样（0 没有 1 平时 2 翻倍），只有旗舰带
enum{LG_BIT=16,GD_BIT=18};
static inline float goodBy(int pct){return pct?1+pct*.01f:1.f;}                 // 没有宝贝就是乘整一，和原来一个数不差
static inline int goodPct(int flags,int good){const int t=good<=GD_OAK?flags>>(GD_BIT+2*good)&3:0;return t?GOOD[good].pct[t>1]:0;}
