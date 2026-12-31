// 见 lamp.h
#include "lamp.h"
#include "../../app/sidebook.h"
#include <string.h>
#include "words.inc"
enum{LAMP_VERSION=5,LAMP_MONTH=30,LAMP_BACK=20};           // BACK：沉了的终极船，二十天以后回来
static const LampBook lampNone={.version=LAMP_VERSION};static LampBook lampBk={.version=LAMP_VERSION};static uint8_t lampArea[97];static int lampTalk;
int lamp_on(void){static int on=-1;if(on<0){const char *s=getenv("LAMP");on=!(s&&*s=='0');}return on;}
void lamp_seas(const uint8_t area[97]){memcpy(lampArea,area,97);}
static char lampMap[25][32];void lamp_maps(int r,const char *t){snprintf(lampMap[r],sizeof lampMap[r],"%s",t?t:"");}
static const char *hearWay(int ruin){static char t[400];const char *s=HEAR_WAY[ruin],*in=s?strstr(s,"%s"):NULL;if(!in)return s;if(!*lampMap[ruin])return NULL;snprintf(t,sizeof t,"%.*s%s%s",(int)(in-s),s,lampMap[ruin],in+2);return t;}
int lamp_sea(int town){return lampArea[town<0||town>96?11:town]%7;}
int lamp_sky(int town,int sky){return !lamp_on()||town<0||town>96||lampBk.bought>>lamp_sea(town)&1?-1:sky==2||sky==4;}
int lamp_hour(double h){return h>=LAMP_FROM&&h<LAMP_TILL;}
int lamp_scene(void){return lampTalk;}
int lamp_count(void){return __builtin_popcount(lampBk.bought);}
static int lampPut(LampSay *to,int n,const LampSay *s){for(;s->say&&n<LAMP_SAY;s++)to[n++]=*s;return n;}
int lamp_say(int part,int town,LampSay to[LAMP_SAY]){
    const int s=lampTalk=lamp_sea(town);if(part==LL_WHOLE)return lampPut(to,0,WHOLE);if(part>LL_WHOLE)return lampPut(to,0,TALES[part-LL_GHOST]);if(part==LL_BYE)return lampPut(to,0,NOT_YET);
    if(part==LL_NIGHT)return lampBk.met>>s&1?lampPut(to,0,AGAIN):lampPut(to,lampBk.first?0:lampPut(to,0,FIRST),MEET[s]);
    int n=0;to[n++]=(LampSay){"M",SOLD[s],PIC_NEAR};const int c=lamp_count();if(c<7){if(COUNT[c])to[n++]=(LampSay){"M",COUNT[c],PIC_NEAR};to[n++]=(LampSay){"","灯灭了。雨也小了。",PIC_DARK};}return n;
}
void lamp_met(int town){lampBk.met|=1<<lamp_sea(town);lampBk.first=1;}
long long lamp_price(int town){return GOOD[lamp_sea(town)].cost;}
int lamp_buy(int town,long long gold){const int s=lamp_sea(town);if(lampBk.bought>>s&1||gold<GOOD[s].cost)return 0;lampBk.bought|=1<<s;return 1;}
int lamp_tier(int good,int flag){return !lamp_on()||!(lampBk.bought>>good&1)?0:flag==LG_RETURN&&!lampBk.owed?2:1;}
int lamp_pct(int good,int flag){const int t=lamp_tier(good,flag);return t?GOOD[good].pct[t-1]:0;}
int lamp_flags(int flag){int f=0;for(int k=0;k<=GD_OAK;k++)f|=lamp_tier(k,flag)<<(GD_BIT+2*k);return f;}
// ---------- 三艘船 ----------
void lamp_ship(int which,int hull,int day){if(which==LG_RETURN&&!(lampBk.ships>>which&1))lampBk.since=day,lampBk.owed=0;lampBk.ships|=1<<which;lampBk.hull[which]=hull+1;lampBk.back[which]=0;}
int lamp_which(int hull){if(hull>=0)for(int k=1;k<=LG_SHIPS;k++)if(lampBk.hull[k]==hull+1)return k;return 0;}
void lamp_sunk(int hull,int day){const int k=lamp_which(hull);if(k)lampBk.hull[k]=0,lampBk.back[k]=day+LAMP_BACK;}
int lamp_home(int day){for(int k=1;k<=LG_SHIPS;k++)if(lampBk.ships>>k&1&&!lampBk.hull[k]&&day>=lampBk.back[k])return k;return 0;}
int lamp_owed(void){return lampBk.owed;}
int lamp_month(int day,long long gold,long long *pay){
    *pay=0;if(!lamp_on()||!(lampBk.ships>>LG_RETURN&1))return 0;const long long each=LEGEND[LG_RETURN].month;
    if(day-lampBk.since>=LAMP_MONTH){lampBk.since+=LAMP_MONTH;if(!lampBk.owed&&gold>=each){*pay=each;return 1;}lampBk.owed++;if(gold<each*lampBk.owed)return 2;}
    if(lampBk.owed&&gold>=each*lampBk.owed){*pay=each*lampBk.owed;lampBk.owed=0;return 3;}return 0;
}
// ---------- 海上该演哪一段 ----------
int lamp_next(const LampSeen *s,int open){
    if(!lamp_on())return -1;const int n=lamp_places(s),kills=__builtin_popcount(s->beasts&15);if(kills>lampBk.forks&&kills<4)return LL_FORK1+kills-1;      // 第四支等进了城再说
    if(!open)return -1;if(lampBk.far==FAR_NONE&&n>=13)return LL_GHOST;if(lampBk.far==FAR_ONCE&&n>=26)return LL_CLOSE;if(lampBk.far==FAR_TWICE&&n>=LAMP_PLACES)return LL_LETTER;return -1;
}
// ---------- 闲话 ----------
int lamp_places(const LampSeen *s){return __builtin_popcount(s->sights&0x7fff)+__builtin_popcount(s->ruins&0x1fffffd);}
static const char *const *hearList(int what,int *n){
    #define LIST(a) (*n=sizeof a/sizeof *a,a)
    if(what==HK_LAMP)return LIST(HEAR_LAMP);if(what<HK_RETURN)return *n=1,HEAR_GOOD+what-HK_GOOD;if(what==HK_RETURN)return LIST(HEAR_RETURN);if(what==HK_DUTCH)return LIST(HEAR_DUTCH);if(what==HK_BEAST)return LIST(HEAR_BEAST);if(what==HK_KING)return LIST(HEAR_KING);
    #undef LIST
    *n=1;if(what<HK_RUIN)return HEAR_SIGHT+what-HK_SIGHT;static const char *two[2];two[0]=HEAR_RUIN[what-HK_RUIN];two[1]=hearWay(what-HK_RUIN);*n=1+!!two[1];return two;
}
// 这会儿这件事说到第几句为止：太深的话要等玩家自己走到那一步
static int hearDepth(int what,int town,const LampSeen *s){
    const int c=lamp_count(),far=lamp_places(s),kills=__builtin_popcount(s->beasts&15);
    if(what==HK_LAMP)return c?0:3;if(what<HK_RETURN)return what-HK_GOOD==lamp_sea(town)&&!(lampBk.bought>>(what-HK_GOOD)&1)&&(c||lampBk.heard[HK_LAMP]>1);
    if(what==HK_RETURN)return c>=7?0:c>=4?2:c>=1;if(what==HK_DUTCH)return lampBk.far>=FAR_TOLD?0:far>=30?5:far>=22?4:far>=13?3:far>=6?2:far>=2;
    if(what==HK_BEAST)return lampBk.deep>=DEEP_TOLD?0:2+(kills>3?3:kills);if(what==HK_KING)return lampBk.deep>=DEEP_DONE?0:lampBk.deep==DEEP_TOLD?4:kills>=2?3:kills?2:1;
    if(what<HK_RUIN)return !(s->sights>>(what-HK_SIGHT)&1);return what==HK_RUIN+1||s->ruins>>(what-HK_RUIN)&1?0:1+!!hearWay(what-HK_RUIN);
}
static int hearNear(int what,int sea,const LampSeen *s){return what>=HK_SIGHT&&(what<HK_RUIN?s->sight[what-HK_SIGHT]:s->ruin[what-HK_RUIN])==sea;}      // 当地的先说
const char *lamp_hear(int town,int day,const LampSeen *s,int *what){
    if(!lamp_on())return NULL;const int sea=lamp_sea(town);int pick=-1,best=1<<30;
    for(int k=0;k<HK_ALL;k++){                              // 没听过的先说；都听过了，隔些日子换着重讲
        const int d=hearDepth(k,town,s),h=lampBk.heard[k];if(d<=0)continue;
        const int kind=k==HK_LAMP?day%2*3:k<HK_RETURN?1:k<HK_SIGHT?2:hearNear(k,sea,s)?2:6,score=(h<d?0:100)+kind*10+(k>=HK_RUIN&&h?30:0)+(k*7+day*3+town*5)%20+(lampBk.last==k+1?200:0);if(score<best)best=score,pick=k;}
    if(pick<0)return NULL;int n;const char *const *l=hearList(pick,&n);const int d=hearDepth(pick,town,s),h=lampBk.heard[pick],at=h<d?h:day%d;if(h<d)lampBk.heard[pick]++;lampBk.last=pick+1;*what=pick;return l[at];
}
const char *lamp_heard(int what,int nth){if(what<0||what>=HK_ALL||nth<0||nth>=lampBk.heard[what])return NULL;int n;const char *const *l=hearList(what,&n);return nth<n?l[nth]:NULL;}
// 贝鲁特、波托韦洛、梅里达、加尔各答、吉阿丁那五座，前四位主角的剧情从来不开：听人说起就开。别的先让剧情开；走过二十处还关着的（十五处名胜加这五座，谁都走得到），也是听过就开
uint32_t lamp_doors(const LampSeen *s){const uint32_t never=1u<<4|1u<<21|1u<<22|1u<<23|1u<<24,may=lamp_places(s)>=20?0x1fffffd:never;uint32_t d=0;if(!lamp_on())return 0;for(int i=0;i<25;i++)d|=(uint32_t)(lampBk.heard[HK_RUIN+i]>0)<<i;return d&may;}
// 原程序六回里有两回没守卫，四种海怪各一回，二十张挖完也有一成的局凑不齐。还差哪种就先抽哪种，挖四张一定凑齐；都打赢过了就随它
int lamp_guard(int have,int beasts,int dice){const int left=~beasts&15;if(!lamp_on()||!left||(have>=0&&left>>have&1))return -1;int n=(unsigned)dice%__builtin_popcount(left);for(int k=0;k<4;k++)if(left>>k&1&&!n--)return k;return -1;}
LampBook *lamp_book(void){return &lampBk;}
// ---------- 随档（app/sidebook.h）----------
void lamp_slot_none(void){lampBk=lampNone;}
void lamp_slot_saved(int slot){if(lamp_on())side_save("lamp",slot,&lampBk,memcmp(&lampBk,&lampNone,sizeof lampBk)?sizeof lampBk:0);}      // 什么都没碰过，就不留前一局的
void lamp_slot_loaded(int slot){
    LampBook b;lamp_slot_none();if(lamp_on()&&side_load("lamp",slot,&b,sizeof b)==sizeof b&&b.version==LAMP_VERSION)lampBk=b;
}
