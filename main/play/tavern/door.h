// 爱情线和原程序接的地方，由 bridge.c 引入，跟在 tavernrules.h 后面。只读原程序的数，不写它一个字节。
// LOVE=0 关着时：酒馆不多那一行，码头不停，日志没有“托付”，存档旁边不放东西。
#pragma once
#include "../../ui/logbook/retold.h"      // reprint：剧本里印错的字
#include "love.c"
#include "ending.inc"
// 测试要跳着走：git apply main/play/tavern/qa/整条.patch，编完用 qa/看页.py、qa/整条.py，走完 git apply -R
static int lovePlayed(int e){uint8_t *c=*AT(uint8_t**,0x5496f8);if(!c||!*(void**)(c+0x40))return 0;uint32_t *q=CALL(uint32_t*,0x3cfa0,void*,int)(c+8,e);return q&&*q>>30&1;}      // 原版第几件剧情演过没有；剧本还没装进来就当没有
static int loveWith(int id){return CALL(int,0xe55a0,void*)(person(id))&255;}      // 这位伙伴在不在船队里
static int loveTurned(int id){return id==6?lovePlayed(78)||lovePlayed(143):id==5?loveWith(32)&&loveWith(33)&&loveWith(34):0;}      // 蒂雅：埃斯康特倒了，国要重建；伍丁：阿米娜、德尼雅、法娣玛都在船上
static LoveNow loveNowOf(int place,int line){              // W(0x10)：从开局数起的半小时数
    LoveNow w={.hero=hero(),.line=line,.town=place?CALL(int,0x14ef40,void)():-1,.place=place,.day=*(uint32_t*)W(0x10)/48,.home=home_level(),.site=home_site(),.gems=casino_have()};w.years=w.day/365;
    {const LoveLine *l=love_line(love_id(w.hero,line));if(l){w.ready=!l->story||lovePlayed(l->story)||(l->also&&lovePlayed(l->also));w.away=l->who&&!loveWith(l->who);}uint8_t *g=l&&l->bust>=0?CALL(uint8_t*,0x5660,int)(l->town):NULL;if(g)w.tier=person(g[0])[0x2a],w.held=CALL(int,0x7fe90,void*)(ITEM(l->wish.item))&255;}return w;
}
static LoveNow loveNow(int place){return loveNowOf(place,place==LP_HOME&&love_mate()>6);}      // 酒馆里问的是头一条；大本营里问的是定下的那一条
static int loveSite(void){return home_site();}              // 大本营在哪一处，没有是 -1
static int loveScenes(int place){                           // 把此时此地该演的都演完，返回演了几幕
    if(!love_on())return 0;int n=0,s;
    for(int i=0;i<2;i++)for(LoveNow w=loveNowOf(place,i);running()&&(s=love_next(&w))>=0;n++){const int id=love_id(w.hero,i);LOG("[爱情线] %d 号 第 %d 天 城 %d 演第 %d 幕",id,w.day,w.town,s);loveTurn=loveTurned(id);logbook_love(id,s,s==LS_WED?loveSite():roomOf(w.town),NULL);if(!running())break;love_done(&w,s);}   // 演到一半退出游戏的，下回重演
    return n;
}
static int loveLeft(void){const LoveLine *l=love_line(love_mate());return l&&l->bust>=0&&CALL(int,0x14ef40,void)()==l->town;}   // 她已经在船上，这家酒馆就没有她了；掌柜那杯照旧有消息
static int loveAway(uint8_t *who,const char *s){return (loveLeft()||tavern.act==TV_DRINK)&&tHerId>=0&&(who==person(tHerId)||(tavern.herName[0]&&strstr(s,tavern.herName)));}   // 原程序喝完掌柜那杯会接着喊她、问要不要再来一杯：喊她的、她说的都收掉。请她另有一项，只选了掌柜就到此为止（2026-12-27 内测：选五枚的，跳到了十五枚那位）
static void loveRow(LBTavern *t){                           // 酒馆纸上最前头那一行
    t->shown[TV_LOVE]=0;if(!love_on())return;const LoveNow w=loveNow(LP_TAVERN);const LoveLine *l=love_line(w.hero);const int s=love_next(&w),host=love_host(&w);static int own;if(host>=0){if(t->keeper<300)own=t->keeper;t->keeper=host;}else if(t->keeper>=300)t->keeper=own;
    if(loveLeft())t->her=-1,t->shown[TV_HER]=0;
    const LoveWish *wish=love_wish(&w);if(wish&&s<0){t->shown[TV_LOVE]=t->on[TV_LOVE]=1;t->pay[TV_LOVE]=0;snprintf(t->love,sizeof t->love,"%s想要的东西",l->mate);cp(t->loveAside,sizeof t->loveAside,w.held?"已经在手里了":"去哪儿拿");return;}      // 翻开“托付”那一页
    if(s<0&&!love_again(&w))return;t->shown[TV_LOVE]=s>=0?2:1;t->on[TV_LOVE]=1;   // 2：有新戏，进门光标先指它；1：只是能再问一遍，不抢“人手不够”
    t->pay[TV_LOVE]=0;
    snprintf(t->love,sizeof t->love,s>=0?"找%s":"再问问%s",l->mate);cp(t->loveAside,sizeof t->loveAside,s==LS_OPEN?"像是有话想说":s>=0?"有话要说":"去哪儿、找什么");
}
static void loveBook(void);
static void loveTalk(void){                                 // 选了那一行
    const LoveNow w=loveNow(LP_TAVERN);if(love_next(&w)<0&&love_wish(&w)){loveBook();lb_read();atomic_store(&lbOpen,1);return;}
    const char *again=love_again(&w);if(again)logbook_love(w.hero,-1,roomOf(w.town),again);else loveScenes(LP_TAVERN);
    lb_read();atomic_store(&lbOpen,1);
}
int lb_love_ok(void){LoveTodo t[3];char s[LOVE_NEXT];for(int i=0;i<2&&love_on();i++){const LoveNow w=loveNowOf(0,i);if(love_todo(&w,t,s)>=0)return 1;}return 0;}
static LBSpot loveShoreAt(int k){                           // 能买下做大本营的岸在海图上的位置。五处是原版的村庄，没到过也问得出来；海南是我们加的，照 ports.tsv 的 S24
    LBSpot s;memset(&s,0,sizeof s);const int port=HPORT[k];s.id=0x100+port;s.area=7;if(port>=RULES_SITES){s.x=2008*16;s.y=496*16;gbk(s.name,sizeof s.name,loveShore[k]);return s;}
    uint8_t *o=CALL(uint8_t*,0x1721b0,void*,unsigned)(CALL(void*,0x177d60,void)(),port-RULES_PORTS);spotOf(o,7,&s.x,&s.y);cp(s.name,48,VT(const char*,o,2,void*)(o));return s;
}
static void loveBook(void){                                 // 日志里的“托付”：一位一段，两条都在走就上下两段
    static LBLove all[2];memset(all,0,sizeof all);int k=0;lb_read();lb_chart_read();
    for(int i=0;i<2;i++){
        LBLove *q=&all[k];const LoveNow w=loveNowOf(0,i);LoveTodo t[3];const int n=love_todo(&w,t,q->next),id=love_id(w.hero,i);if(n<0)continue;const LoveLine *l=love_line(id);k++;
        if(casino_on()&&love_mate()==id){const size_t at=strlen(q->next);snprintf(q->next+at,sizeof q->next-at,"送出%s以后，%s。",GEM_NAME[love_gift()],gem_says(love_gift(),1));}      // 珍宝送给伴侣，作用加大一档：加大成什么样，说法在 play/casino/gems.h
        q->n=n;q->wed=love_wed()&&love_mate()==id;cp(q->mate,sizeof q->mate,l->mate);cp(q->title,sizeof q->title,l->title);q->home=spotTown(l->town);
        for(int j=0;j<n;j++){q->to[j]=spotTown(t[j].town);cp(q->town[j],sizeof *q->town,love_town(t[j].town));cp(q->place[j],sizeof *q->place,t[j].place);cp(q->what[j],sizeof *q->what,t[j].what);q->done[j]=t[j].done;}
        if(!w.away&&love_mate()==id&&!love_wed()){q->own=w.home>0;if(q->own)q->shore[q->nShore++]=loveShoreAt(w.site);else for(int j=0;j<6;j++)q->shore[q->nShore++]=loveShoreAt(j);}      // 等着办婚礼：岸在哪儿，图上插出来
        LOG("[爱情线] 托付 %d 号：%s",id,q->next);for(int j=0;j<q->nShore;j++){char s[64];utf8(s,sizeof s,q->shore[j].name);LOG("[爱情线] 图上的岸 %s %.0f %.0f",s,q->shore[j].x/16,q->shore[j].y/16);}
    }
    if(k)logbook_love_book(all,k);
}
// 求过婚以后，原版剧本里前后矛盾的几句换掉（ending.inc）：多半在大结局里。原函数 3e740：剧情里每一句话都从这里过，不管写在纸上还是印在画上。
// 认的是原文，每句在那位主角的剧本里都只出现一次；句首的空行和“＜塞拉＞”“（研究生）”照留，那是排版。不改原版的剧本文件
static const char *loveEnding(const char *s){
    static char to[256];const int m=love_mate(),wed=m<0?0:love_wed(),own=10+hero();const char *t=s;while(*t=='\n')t++;for(int k=0;k<2;k++)if(!strncmp(t,k?"\xa3\xa8":"\xa3\xbc",2)){const char *e=strstr(t,k?"\xa3\xa9\n":"\xa3\xbe\n");if(e&&e-t<60)t=e+3;}
    for(unsigned i=0;i<sizeof loveEnd/sizeof *loveEnd;i++){const char *w=loveEnd[i].to;char was[256],now[256];if(loveEnd[i].mate!=own&&(m<0||loveEnd[i].mate!=m||loveEnd[i].when==(wed?2:1)))continue;gbk(was,sizeof was,loveEnd[i].was);if(strcmp(was,t))continue;
        gbk(now,sizeof now,w);LOG("[剧情] 第 %d 句换了",i);snprintf(to,sizeof to,"%.*s%s",(int)(t-s),s,now);return to;}
    return s;
}
static int lovePicture(int i){const int m=love_mate();return i==52&&m==1?51:i==309&&m==4?308:i;}      // 结局里塞拉靠在赫德拉姆肩上、佐伯搂着塞西莉雅的两幅，全剧都只用这一回。定下了弗兰西斯卡、樱子的就不放，停在前一幅码头远景上
static void (*oldLine)(unsigned,int,unsigned,const char*);static int taleLine(unsigned,int,unsigned,const char*);static void taleSaid(const char*);      // ui/logbook/tale.h
static void storyLine(unsigned who,int kind,unsigned side,const char *s){if(taleLine(who,kind,side,s))return;oldLine(who,kind,side,loveEnding(reprint(s)));taleSaid(s);}
