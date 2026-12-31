#pragma once
#include "../../app/sidebook.h"
// 补给站发现过没有。原版的 24 处内核自己记着（172080）；我们加在海图上的（rules.h 的 RULES_SITES 往后）它不认识，
// 记在这儿，跟着存档走，做法同纹章、爱情线：原版第几格旁边放一个 site_几，原版存档一个字节不动，旧档没有就算没到过
static uint32_t siteSeen;                                  // 第 k 位：第 RULES_SITES+k 处
static void siteSaved(int slot){side_save("site",slot,&siteSeen,siteSeen?4:0);}      // 没到过就不留前一位的
static void siteLoaded(int slot){
    siteSeen=0;const long n=side_load("site",slot,&siteSeen,4);if(n>=0&&n!=4)siteSeen=0,fprintf(stderr,"[补给站] 第 %d 格的记录坏了，当作没到过\n",slot+1);
}
// 从第 RULES_PORTS 处起一处一位，给海面画航线图用
static uint32_t siteKnown(void){
    uint32_t m=siteSeen<<(RULES_SITES-RULES_PORTS);void *book=CALL(void*,0x177d60,void)();
    for(int i=0;i<RULES_SITES-RULES_PORTS;i++)m|=(uint32_t)(CALL(int,0x172080,void*)(CALL(uint8_t*,0x1721b0,void*,unsigned)(book,i))&255?1:0)<<i;return m;
}
// 没找到、可听人说起过的村庄（作者 2026-12-30 点头，内测 某位玩家）：海图上圈个大概，不给准地方。三样算听过：剧情里有人说过，行会托你去找、你接下了，酒馆里有人报过经纬度。
// 记在自己的小账里，跟着存档走；旧档没有这一本，剧情那样照原版“演过没有”补得回来
static uint32_t villTold[2];                               // 第 k 位：听过；听过名字
static int lovePlayed(int e);
static void villSaved(int slot){side_save("told",slot,villTold,villTold[0]?sizeof villTold:0);}
static void villLoaded(int slot){
    memset(villTold,0,sizeof villTold);const long n=side_load("told",slot,villTold,sizeof villTold);if(n>=0&&n!=sizeof villTold)memset(villTold,0,sizeof villTold),fprintf(stderr,"[村庄] 第 %d 格的记录坏了，当作没听过\n",slot+1);
}
static void villHear(int k,int named,const char *from){
    if(k<0||k>=24)return;const uint32_t b=1u<<k;if(!(villTold[0]&b)||(named&&!(villTold[1]&b)))LOG("[村庄] 听说了第 %d 处，%s，%s",k,named?"报了名字":"没报名字",from);villTold[0]|=b;if(named)villTold[1]|=b;
}
// 哪位主角的第几段剧情说起过哪一处，报没报名字。照原版剧本一段段翻的（交接/未完/城镇/剧本.py 主角 0-9999，找“村庄”“村子”和各村的名字）
static const struct{uint8_t lead,site,named;uint16_t tale;}VILL_TALE[]={
    {0,22,0,121},{1,22,0,309},{2,22,0,312},{3,22,0,95},    // “中国东北方，靠近冰海的小村庄”
    {0,6,0,337},{1,6,0,321},{2,6,0,328},{3,6,0,296},       // “新大陆最北边的那个村庄”
    {4,18,0,187},{5,18,0,243},{6,18,0,189},                // “行久在北方练剑”，东北方那座岛
    {1,2,1,250},{2,16,1,249},{3,20,1,112},                 // 行会、码头托的：里约热内卢、雷巴求、关岛
    {3,17,0,126},{6,17,0,78},                              // “新大陆的西岸”
};
static uint32_t villAsk(void){                             // 眼下听过、还没找到的
    for(unsigned i=0;i<sizeof VILL_TALE/sizeof *VILL_TALE;i++)if(VILL_TALE[i].lead==hero()&&lovePlayed(VILL_TALE[i].tale))villHear(VILL_TALE[i].site,VILL_TALE[i].named,"剧情");
    const uint8_t *job=CALL(uint8_t*,0x177d80,void)()+8+0x45*0x18;if(job[9]==11&&job[0x10]<24)villHear(job[0x10],1,"行会托的");
    return villTold[0]&~siteKnown();
}
static void villSaid(const char *s){                       // 酒馆请全场喝酒的末一句（9ae10）只报经纬度：拿每一处没找到的去问原函数怎么写，对上的就是它
    void *book=CALL(void*,0x177d60,void)();const uint32_t known=siteKnown();
    for(int k=0;k<24;k++)if(!(known>>k&1)){uint8_t *v=CALL(uint8_t*,0x1721b0,void*,unsigned)(book,k);typedef struct{int64_t x,y;}At;At p=VT(At,v+8,0,void*)(v+8);const char *w=CALL(const char*,0x8bc10,At*)(&p);if(w&&*w&&strstr(s,w)){villHear(k,0,"酒馆");return;}}
}
#define VILL_WIDE 720.                                      // 圈的半径，世界坐标：约六度半。真地方在圈里，不在圈心，偏多少由第几处定，回回一样
static void villRing(int k,float x,float y,float *hx,float *hy){const double a=k*2.39996+.7,r=VILL_WIDE*(.38+.27*(k*7%5)/4.);*hx=x+r*cos(a);*hy=y+r*sin(a);}
