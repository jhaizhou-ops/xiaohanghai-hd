#pragma once
#include <CoreFoundation/CoreFoundation.h>
#include "../../play/homeport/ranks.h"
// 账本：船、水手、钱、粮水、疲劳只在原程序的内存里这一份。海面拿的是快照（app/link.h 的 CoreBooks），想改账只能递单子，在这里照原函数办。
// 船装标志是原程序的那个字：第 2、3 位装甲，6、7 位艏炮艉炮，8 位撞角。桅：1 有桅 2 横帆 4 上帆 8 斜帆。
// 存三份，都是原版格式，附属的东西一律不写进去：眼下（第 51 格）、上次出海（第 52 格，全军覆没从它重来，页上看不见）、上次进港时（第 53 格）。
// 上次进港时：船一靠上港就留，和“眼下”那份同一回落盘。港里自动存多少回都不动它，出了海也还在，到下一座港才换，所以港里的事没办好（遗迹里答错题）退得回去。
// 只按“最近两回”轮着留不行：城里买样东西、进出一家店就存一回，两份很快都是答错以后的了（内测 某位玩家）
// 格号加 1 去查原程序那张文件名表（71b30、71ce0），简体的五十格后头接着繁体的，所以是 tc_slot00、tc_slot01、tc_slot02。选档那一页把 51 当“没选”（73840），第 52 格只能直接按格号读，见 again
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
enum{SLOT_OLDSAILED=1,SLOT_NOW=50,SLOT_SAILED=51,SLOT_PORT=52};      // SLOT_OLDSAILED：2026-12-25 以前“上次出海”占着玩家的第 2 格
static int dice(int n);
#ifndef MAX
#define MAX(a,b) ((a)>(b)?(a):(b))
#endif
#ifndef MIN
#define MIN(a,b) ((a)<(b)?(a):(b))
#endif
static uint64_t *ledgerGold(void){return (uint64_t*)(CALL(uint8_t*,0x177ca0,void)()+meHouse()*0x60+0x18);}
static uint8_t *ledgerHouse(int i){return CALL(uint8_t*,0x177ca0,void)()+i*0x60+8;}
static void utf8(char *d,size_t n,const char *gbk){CFStringRef s=CFStringCreateWithCString(NULL,gbk?gbk:"",kCFStringEncodingGB_18030_2000);*d=0;if(s){CFStringGetCString(s,d,n,kCFStringEncodingUTF8);CFRelease(s);}}
static int abilityOf(void *p,int what){return p?CALL(int,0xe6630,void*,int)(p,what):0;}      // 5 剑术 6 命中力，含随身物和伤病
static uint8_t *captainOf(int ship){return CALL(uint8_t*,0x123410,void*)(SHIP(ship));}   // 僚舰的船长，没派就是空
static CoreBooks bookNow;static pthread_mutex_t bookGate=PTHREAD_MUTEX_INITIALIZER;
void core_books(CoreBooks *to){pthread_mutex_lock(&bookGate);*to=bookNow;pthread_mutex_unlock(&bookGate);}
static void shipBook(RulesShip *r,int id,int first){       // 管这条船的人照原函数取：旗舰的炮术、运气看炮手（96910、ddea0），剑术是主角；僚舰看船长（123410）
    LBShip s;readShip(&s,id,0);uint8_t *o=SHIP(id),*p=first?0:captainOf(id),*lead=CALL(uint8_t*,0x177c40,void)()+0x3530;
    *r=(RulesShip){.id=id,.type=s.type,.order=orderOf(id),.hp=s.dur,.hpMax=s.durMax,.crew=s.crew,.need=s.need,.cap=s.cap,.water=s.water,.food=s.food,.stores=s.stores,.gun=s.gun,
        .banks=CALL(int,0x12da70,void*,int)(o,8),.flags=VT(int,o,7,void*)(o)&0xffff,.figure=VT(int,o,10,void*)(o),.captain=first?hero():p?CALL(int,0xe3d90,void*)(p):-1,
        .gunnery=first?CALL(int,0xf3750,void*,int,int,int)(POSTS,9,6,0):abilityOf(p,6),.fight=abilityOf(first?lead:p,5),.luck=first?CALL(int,0xf3800,void*,int,int)(POSTS,9,5):p?p[0x14]:0,.steer=first?CALL(int,0xf3750,void*,int,int,int)(POSTS,6,2,0):0,.lead=abilityOf(p,1)};
    utf8(r->name,sizeof r->name,VT(const char*,o,3,void*)(o));const int legend=id<100?lamp_which(id):0;r->flags|=shellBits(craftSeat(id)?:shellNo(o));if(first)r->flags|=lamp_flags(legend);      // 终极船和七件宝贝写在标志字高位，海面和海战照它算
    if(first){const int mate=CALL(int,0xf32e0,void*,int)(POSTS,0)&255;r->lead=abilityOf(mate==noOne()?lead:person(mate),1);}      // 掌舵的那一职，转弯快慢看它（cb780）
    mastsOf(r->mast,o);
}
static void hpTell(CoreBooks *b);static void wonderTell(CoreBooks *b);static int hpSite(void);                                   // play/homeport/swap.h
static void hpSpin(void);                                   // play/homeport/swaptest.h
int lb_reach(void);                                         // hunt.h
static void dueTell(void),dueCome(void),dueOpen(void);                 // duerules.h
static void bookOut(const char *why){                      // 换一份快照。why 写进日志，测试照它对账
    if(!why||!strcmp(why,"当值"))hpSpin();courseMet();
    CoreBooks b={.life=atomic_load(&lifeNow),.home=hpSite(),.date=*(int*)(W(0)+0x10),.gold=(int64_t)*ledgerGold(),.fatigue=FLEET(meFleet())[0x79],.port=CALL(int,0xf26f0,void*)(POSTS),.x=*(int64_t*)(FLEET(meFleet())+0x68),.y=*(int64_t*)(FLEET(meFleet())+0x70)};uint8_t *q=FLEET(meFleet()),*p=CALL(uint8_t*,0x4cf50,void*)(q);
    {const int chart=CALL(int,0xf3750,void*,int,int,int)(POSTS,4,3,-1);int64_t at[2]={(int64_t)b.x,(int64_t)b.y};b.blind=chart<0?1:chart>200||(chart>0&&CALL(int,0x111230,void*)(at)!=8)?0:2;b.helm=CALL(int,0xf3940,void*,int)(POSTS,2)+CALL(int,0xf3750,void*,int,int,int)(POSTS,6,2,0)+MAX(chart,0);}
    b.reach=lb_reach();b.stars=lamp_tier(GD_STARS,0)>0;b.far=lamp_book()->far;b.deep=lamp_book()->deep;if(p){b.bust=p[0x30];utf8(b.name,sizeof b.name,CALL(const char*,0xe3dc0,void*)(p));}utf8(b.house,sizeof b.house,CALL(const char*,0x657c0,void*)(ledgerHouse(meHouse())));
    for(int k=0;k<5;k++)if(q[0x20+k*0x10]!=NOSHIP){shipBook(&b.ship[b.nShips],q[0x20+k*0x10],!b.nShips);b.nShips++;}
    for(int i=0;i<100;i++)if(SHIP(i)[0x51]!=0x28&&*(int16_t*)(SHIP(i)+0x4e)<0){if(b.nTows<2)shipBook(b.tow+b.nTows,i,0);b.nTows++;}      // 标志字最高位：正拖着
    const int eye=CALL(int,0xf31e0,void*,int)(POSTS,1);b.lookout=eye!=noOne()&&(CALL(int,0xe70c0,void*)(person(eye))&255)?CALL(int,0xe64c0,void*,int,int)(person(eye),6,1):0;   // 狙击：四个人不能当（e70c0），d3b10–d3b94
    for(int i=0;i<97;i++){uint8_t *o=TOWN(i);b.town[i].open=(VT(int,o,4,void*)(o)&255)!=0;b.town[i].met=CALL(int,0x143410,void*)(o)&1;b.town[i].big=CALL(int,0x143120,void*)(o)&1;b.town[i].sea=CALL(int,0x147490,void*)(o)&255;b.town[i].grown=CALL(int,0x146c80,void*,int)(o,0)&0xffff;b.town[i].arms=CALL(int,0x146c80,void*,int)(o,1)&0xffff;b.town[i].ours=(CALL(int,0x144270,void*,int)(o,meHouse())&255)>0;const int r=CALL(int,0x143310,void*)(o)&255;b.town[i].ruin=r<25&&r!=1&&(b.stars||CALL(uint8_t*,0x177c80,void)()[r*0x10+0x10]&1)?r:-1;}
    b.duels=duelBk.n;b.cheats=0;for(int k=0;k<CH_SWITCH;k++)b.cheats|=(unsigned)(cheatOn(k)>0)<<k;
    wonderTell(&b);hpTell(&b);if(b.home&&HPORT[b.home-1]>=RULES_SITES)siteSeen|=1u<<(HPORT[b.home-1]-RULES_SITES);b.known=siteKnown();      // 家安在我们加的站上，当然到过：有这份记录以前买下的，海图上照样在
    pthread_mutex_lock(&bookGate);b.seq=bookNow.seq+1;bookNow=b;pthread_mutex_unlock(&bookGate);
    static int dueDay=-1;if(why||b.date/48!=dueDay)dueDay=b.date/48,dueTell();
    if(!why)return;LOG("[账] %s date %d",why,b.date);LOG("[账] %s gold %lld",why,(long long)b.gold);LOG("[账] %s fatigue %d",why,b.fatigue);
    for(int k=0;k<b.nShips;k++){const RulesShip *s=b.ship+k;LOG("[账] %s ship %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",why,s->id,s->type,s->hp,s->hpMax,s->crew,s->need,s->cap,s->water,s->food,s->stores,s->gun,s->banks,s->flags,s->figure,s->mast[0],s->mast[1],s->mast[2]);LOG("[账] %s 灭火 %d %d",why,s->id,s->lead);}
}
// 存的时候、读回来的时候各写一行，两行要一样：人在哪、哪天、钱、水粮、船型。出了事拿日志就能对，载入那条检查也照它对（qa/长跑/城里存.py）
static void bookLine(const char *why){
    uint8_t *q=FLEET(meFleet());int w=0,f=0,n=0;char t[80]="";for(int k=0;k<5;k++)if(q[0x20+k*0x10]!=NOSHIP){LBShip s;readShip(&s,q[0x20+k*0x10],0);w+=s.water;f+=s.food;n+=snprintf(t+n,sizeof t-n," %d",s.type);}
    LOG("[账本] %s 主角 %d 停 %d 海上 %d 位 %lld,%lld 第 %d 格 钱 %lld 水 %d 粮 %d 船%s",why,hero(),q[0x78],q[0x98]>>3&1,*(long long*)(q+0x68),*(long long*)(q+0x70),*(int*)(W(0)+0x10),(long long)*ledgerGold(),w,f,t);
}
static int ledgerBuild(int type){                          // 照标准图纸造一艘，返回船号。0 到 7 号原程序留给剧情写死船号用，自己找空号（125050）也从 8 号起；占了那几号，剧情一演就把船写没了（内测 某位玩家）。剧本只写 1 到 4，后头全满了才用 5、6、7
    for(int k=8;k<103;k++){const int i=k<100?k:k-95;uint8_t *o=SHIP(i);if(VT(int,o,2,void*)(o)&255)continue;
        for(int j=100;j<=0xce;j++)if(SHIP(j)[0x51]==type){CALL(int,0x124c80,void*,int,int)(o,j,0x62);return i;}
        return NOSHIP;}
    return NOSHIP;
}
static void reorder(uint8_t *q,const int *id){int same=1;for(int k=0;k<5;k++)same&=id[k]==q[0x20+k*0x10];if(!same){lay(q,id);CALL(void,0x4e450,void*)(q);}flagshipMine(q);}
static void lampLost(int hull);static void strikeOff(uint8_t *q,int j){uint8_t *slot=q+0x18+j*0x10;lampLost(q[0x20+j*0x10]);CALL(void,0x4ca60,void*)(slot);*(uint16_t*)(slot+8)=0x15d0;}   // 没回来的船，照原程序沉船那几步除名
static void setShip(int id,int hp,int crew){uint8_t *o=SHIP(id);VT(void,o,15,void*,int)(o,hp);VT(void,o,17,void*,int)(o,crew);}
// 自家另一支船队助战受的伤，写回它的真船（原函数 93300）。100 号以上是各家共用的船型样板，写了就全世界都坏；别家的船原版每次露面都重新配满（93360），打伤了不记
static void hurtShip(int id,int hp,int crew){if(id>=100)return;LBShip v;readShip(&v,id,0);setShip(id,MIN(v.dur,MAX(1,hp)),MIN(v.crew,MAX(1,crew)));LOG("[账] 船 %d 带伤走：耐久 %d→%d，水手 %d→%d",id,v.dur,MIN(v.dur,MAX(1,hp)),v.crew,MIN(v.crew,MAX(1,crew)));}
static int bookFleet(const int *types,int n){               // 新航程的船队
    uint8_t *q=FLEET(meFleet());int id[5];for(int k=0;k<5;k++)id[k]=NOSHIP;
    for(int k=0;k<n&&k<5;k++)if((id[k]=ledgerBuild(types[k]))==NOSHIP)return 0;
    for(int j=0;j<5;j++)if(q[0x20+j*0x10]!=NOSHIP)strikeOff(q,j);
    reorder(q,id);for(int k=0;k<n&&k<5;k++){uint8_t *o=SHIP(id[k]);LBShip s;readShip(&s,id[k],0);if(k)o[0x50]=noOne();VT(void,o,17,void*,int)(o,s.need);*(uint16_t*)(o+0x46)=*(uint16_t*)(o+0x48)=50*s.stores;}
    LOG("[账] 新航程，%d 艘",n);return 1;
}
static int prize[5],nPrize;                                // 这一仗我们被俘去的船，各是什么船型：海盗赢了要编进它队里，见 watch.h 的 parted
static struct{int ship;uint8_t *who;}gone[5];              // 刚沉的那几条是谁管的：战功随后才记，那时船已经除名
static void lootHolds(int foe,const RulesOutcome *q);        // loot.h：俘来的船上有什么货
static int nTow,towLost;static int64_t nationPaid;         // 这一仗拖走几条；拖着的丢了；国家赔了多少。话由 watch.h 的 towSay 说
static int keelRoll(int,int,int,int,int*);static void keelTow(uint8_t*,int);      // play/shells/door.h
static int towing(void){return CALL(int,0x73810,void*)(*AT(void**,0x549698))&255;}      // 会把俘来的船拖回家的只有两位主角：赫德拉姆、佐伯
// 原函数 fd680：俘来的船照原样在自家船籍上写一条，耐久照剩下的，标志字最高位是“拖航中”。不进船队，所以和满没满五条无关；船籍没有空号就到此为止。友军俘下的不归我们拖。
// 之后进有造船厂的城，原程序自己停进船坞（150f2c、125120）
static int towPrizes(int foe,const RulesOutcome *q){      // 还回敌方第几条拖走了，按位
    const uint8_t *f=FLEET(foe);const int port=f[0x78]<97?f[0x78]:0;int had=0,took=0;if(!towing())return 0;
    for(int j=0,k=0;j<5;j++){const int s=f[0x20+j*0x10];if(s==NOSHIP)continue;const int kind=keelRoll(s,foe,j,port,&had);const RulesEnd *e=&q->foe[k++];if(e->fate!=SHIP_TAKEN||e->aided)continue;
        uint8_t *o=CALL(uint8_t*,0x125050,void*)(W(0x14238));if(!o)break;if(kind)keelTow(o,kind);else CALL(int,0x124c80,void*,int,int)(o,s,0x62);
        *(uint16_t*)(o+0x4e)|=0x8000;VT(void,o,15,void*,int)(o,MAX(1,MIN(e->hp,CALL(int,0x12d750,void*)(o))));nTow++;took|=1<<(k-1);LOG("[账] 拖走一条，型 %d，耐久 %d",o[0x51],e->hp);}
    return took;
}
// 原函数 dff90：主角是赫德拉姆，打赢以后国家照击沉、俘获的敌船赔他船价的十分之一，凑不到十块不给
static void nationPays(int foe,const RulesOutcome *q){
    const uint8_t *f=FLEET(foe);int64_t worth=0;nationPaid=0;if(hero()!=1)return;
    for(int j=0,k=0;j<5;j++){const int s=f[0x20+j*0x10];if(s==NOSHIP)continue;const int fate=q->foe[k++].fate;if(fate==SHIP_SUNK||fate==SHIP_TAKEN)worth+=VT(int,SHIP(s),5,void*)(SHIP(s));}
    if(worth>10)nationPaid=worth/10,*ledgerGold()+=nationPaid,LOG("[账] 国家赔偿 %lld",(long long)nationPaid);
}
static void kingWon(int won);                              // play/lantern/door.h：太平洋正中那一仗
static void hurtBook(const RulesHurt *h){                  // 这一仗伤着的人，记回原程序那条。记的是眼下还剩多少，报几遍都一样：打着仗开甲板先报一回，打完再报
    if(h->id<0||h->id>201||h->hp<0||h->health<0||h->health>5)return;uint8_t *p=person(h->id);const int was=*(uint16_t*)(p+0x28);p[0xd]=h->health;if(h->dazed)p[0xe]=5;if(h->hp!=was)CALL(void,0xe55d0,void*,int)(p,h->hp-was);   // 扣到 0 时原函数自己记濒死和经验
    LOG("[账] 人物 %d 单挑：生命 %d→%d，伤病 %d",h->id,was,*(uint16_t*)(p+0x28),p[0xd]);
}
// 开战换上“战斗”那套编制，打完换回来（作者 2026-12-30 点头的第 21 条）。存过“战斗”、又另外存过至少一套的才换：只存过一套的人，没有把平时和打仗分开。
// 换回来的是开战前眼下的安排，不是哪一套存好的：玩家存完以后又挪过人，照挪过的。原程序的编制（POSTS+0x38，一套 0x3e 字节，每个舱位记着是谁、干哪一岗）正好能记这个：
// 借“自定义”那一格记下，用完原样放回。换上战斗那套走原函数 f5130，和玩家自己按一样；换回来走 rosterSeat
enum{PLAN_WAR=1,PLAN_OWN=3,PLAN_SIZE=0x3e};static uint8_t rosterPeace[PLAN_SIZE];static int rosterOut;      // rosterOut：眼下是战斗那套，rosterPeace 里是开战前的
static void rosterTake(uint8_t *to){uint8_t *s=(uint8_t*)POSTS+0x38+PLAN_OWN*PLAN_SIZE,was[PLAN_SIZE];memcpy(was,s,sizeof was);CALL(void,0xf53f0,void*,unsigned)(POSTS,PLAN_OWN);memcpy(to,s,PLAN_SIZE);memcpy(s,was,sizeof was);}
// 照记下的坐回去。不用原函数 f5130：它要查够不够格，仗里受了重伤的人本事打折，会被挡在外头，打完就丢了岗；原版不换编制，伤了也照旧在岗上。
// 先坐回原来那个舱位，旗舰换了就找同一岗的空位。人已经不在船队里的，他那个位子空着，不找别人顶
static int gather(int kind,int *out),dutyOf(int slot),holder(int slot);static uint8_t *flagship(void);
static void rosterSeat(const uint8_t *from){
    void(*set)(void*,unsigned,int)=CALL(void,0xf2670,void*,unsigned,int);int all[512],free_[31],done[31]={0};CALL(void,0xf1a40,void*)(POSTS);CALL(void,0xf26b0,void*,unsigned)(POSTS,0xe);const int n=gather(0xf,all);
    for(int i=0;i<31;i++)free_[i]=dutyOf(i);
    for(int pass=0;pass<2;pass++)for(int i=0;i<31;i++){const int who=from[2*i],duty=from[2*i+1];int mine=0,at=-1;if(done[i]||who>=0xec||duty>=0x18)continue;for(int k=0;k<n;k++)mine|=all[k]==who;if(!mine)continue;
        if(!pass)at=free_[i]==duty?i:-1;else for(int k=0;k<31&&at<0;k++)if(free_[k]==duty)at=k;if(at<0)continue;set(POSTS,at,who);free_[at]=-1;done[i]=1;}
}
int lb_roster_on(void){int n=0;for(int k=0;k<4;k++)n+=CALL(int,0xf4c90,void*,unsigned)(POSTS,k)&1;return n>1&&(CALL(int,0xf4c90,void*,unsigned)(POSTS,PLAN_WAR)&1);}
static int rosterFight(void){                              // 开战了。真换了人才回 1
    uint8_t now[PLAN_SIZE];if(rosterOut||!lb_roster_on())return 0;rosterTake(rosterPeace);CALL(void,0xf5130,void*,unsigned)(POSTS,PLAN_WAR);rosterTake(now);rosterOut=memcmp(now,rosterPeace,PLAN_SIZE)!=0;LOG("[编制] 开战，%s",rosterOut?"换成战斗那套":"本来就是战斗那套");return rosterOut;
}
static int rosterBack(void){if(!rosterOut)return 0;rosterOut=0;rosterSeat(rosterPeace);LOG("[编制] 打完了，换回开战前的安排");return 1;}
static void bookSettle(int foe,const RulesOutcome *q,CoreSpoils *to){
    uint8_t *own=FLEET(meFleet());int id[5],keep[5],n=0;memset(to,0,sizeof *to);for(int k=0;k<5;k++)id[k]=NOSHIP,gone[k].ship=-1;nPrize=nTow=0;nationPaid=0;
    for(int j=0,k=0;j<5;j++){const int s=own[0x20+j*0x10];if(s==NOSHIP)continue;if(q->mine[k].order)orderPut(s,q->mine[k].order);if(q->mine[k].fate==SHIP_AFLOAT){keep[n]=k;id[n++]=s;}else{gone[k].ship=s,gone[k].who=k?captainOf(s):person(hero());if(q->mine[k].fate==SHIP_TAKEN)prize[nPrize++]=VT(int,SHIP(s),4,void*)(SHIP(s));}k++;}
    if(!n){to->wiped=true;LOG("[账] 全军覆没");return;}
    duelBk.n+=q->duels;for(int i=0;i<q->nHurts;i++)hurtBook(q->hurt+i);
    if(q->tired[0]&&gem(GEM_BOWL)<2&&!cheatOn(CH_TIRED))CALL(void,0x54d80,void*,int)(own,q->tired[0]);if(foe>=0&&foe<=61&&q->tired[1])CALL(void,0x54d80,void*,int)(FLEET(foe),q->tired[1]);
    // 旗舰没了，换到别的船上：岗位表按舱位号记，两条船的舱不一样，不重排的话有人落在没有舱的号上，既不在岗也不在待命名单里。照原程序在港里换旗舰的办法（9e650）按岗位重新坐
    const int flag_=own[0x20];uint8_t crew_[PLAN_SIZE];rosterTake(crew_);
    for(int j=0,k=0;j<5;j++){if(own[0x20+j*0x10]==NOSHIP)continue;if(q->mine[k].fate!=SHIP_AFLOAT)strikeOff(own,j);k++;}
    reorder(own,id);if(own[0x20]!=flag_)rosterSeat(crew_),LOG("[编制] 换了旗舰，照岗位重新坐");for(int k=0;k<n;k++){LBShip s;readShip(&s,id[k],0);const RulesEnd *e=&q->mine[keep[k]];const int back=to->saved[keep[k]]=gemSaved(s.crew-MAX(1,e->crew));if(back)LOG("[珍宝] 手镯：第 %d 条 %d→%d 人，保下 %d",k,s.crew,e->crew,back);setShip(id[k],e->hp,MAX(1,e->crew)+back);}
    if((q->result==FIGHT_LOST||q->result==FIGHT_LEFT)&&towing()&&CALL(int,0x1250a0,void*)(W(0x14238))&255)towLost=1,LOG("[账] 拖着的船丢了");      // 原函数 d71e0：旗舰没了、或者脱离，拖着的都丢
    if(foe>=LAMP_FOE){kingWon(q->result==FIGHT_WON);return;}      // 不在船队表里，没有商会、没有舱单
    if(foe==62)return;                                     // 幽灵船：打完就没了，什么也不留
    if(q->result!=FIGHT_WON||foe<0)return;lootHolds(foe,q);
    // 战利品：俘来的船每缺一点耐久值一百；敌旗舰也在里头，再加那家商会现金的五十分之一，主舰队二十分之一；钱从那家扣，没有商会就没有钱。水粮每个储备舱二十桶加零头，装得下多少算多少
    nationPays(foe,q);to->paid=nationPaid;to->towed=towPrizes(foe,q);
    uint8_t *f=FLEET(foe);const int house=CALL(int,0x4d2d0,void*)(f);int rooms=0,flag=0;int64_t worth=0;
    for(int j=0,k=0;j<5;j++){const int s=f[0x20+j*0x10];if(s==NOSHIP)continue;const RulesEnd *e=&q->foe[k];if(e->fate==SHIP_TAKEN){LBShip v;readShip(&v,s,0);rooms+=v.stores;worth+=100*(e->hpMax-e->hp);flag|=!k;}k++;}
    if(!rooms)return;
    if(house>=0&&house<25){uint8_t *h=ledgerHouse(house);const int64_t purse=*(int64_t*)(h+0x10);if(flag)worth+=purse/(CALL(int,0x51070,void*)(f)?50:20);to->extra=gemSpoils(worth);to->gold=worth+to->extra;*ledgerGold()+=to->gold;CALL(void,0x665a0,void*,int64_t)(h,-MIN(worth,purse));}
    int water=dice(10)+20*rooms,food=dice(10)+20*rooms;
    for(int k=0;k<n;k++){LBShip s;readShip(&s,id[k],0);uint8_t *o=SHIP(id[k]);const int half=50*s.stores,full=100*s.stores,w=s.water+water,b=s.food+food;
        const int nw=w>half?MIN(w,MAX(half,full-b)):w,nb=b>half?MIN(b,full-nw):b;water=w-nw;food=b-nb;to->casks+=nw-s.water+nb-s.food;*(uint16_t*)(o+0x46)=nw;*(uint16_t*)(o+0x48)=nb;}
    // 俘来的水手：缺人的船先补，旗舰在前；都够了就往最空的去
    LBShip a[5];for(int k=0;k<n;k++)readShip(&a[k],id[k],0);
    for(int i=0;i<q->prisoners;i++){int at=-1;double least=2;for(int k=0;k<n;k++){if(a[k].crew>=a[k].cap)continue;if(a[k].crew<a[k].need){at=k;break;}const double v=1+(double)(a[k].crew-a[k].need)/MAX(1,a[k].cap-a[k].need);if(v<least)least=v,at=k;}if(at<0)break;a[at].crew++;to->joined++;}
    for(int k=0;k<n;k++)VT(void,SHIP(id[k]),17,void*,int)(SHIP(id[k]),a[k].crew);
    LOG("[账] 战利品：钱 %lld（珍宝多带来 %lld）（商会 %d），水粮 %d 桶，入伙 %d 人",(long long)to->gold,(long long)to->extra,house,to->casks,to->joined);
}
static int bookSupply(int port){                            // 没进城直接离港：水粮各补到半舱，钱不够就按比例少买。水价照原版价目，粮一桶 2
    static const char spring[]="0000000000000000000000000122210022122212220000000000000000000000000000002222200000000000000020000";
    uint8_t *q=FLEET(meFleet());if(gem(GEM_PAIZA))return gemStores()?0:-1;LBShip s[5];int id[5],n=0,room=0,water=0,food=0;for(int k=0;k<5;k++)if(q[0x20+k*0x10]!=NOSHIP){readShip(&s[n],id[n]=q[0x20+k*0x10],0);room+=s[n].stores*100;water+=s[n].water;food+=s[n].food;n++;}
    const int want=room/2,price=port>=0&&port<97?spring[port]-'0':0;if(!n||(water>=want&&food>=want))return -1;
    const int64_t gold=(int64_t)*ledgerGold(),full=(int64_t)MAX(0,want-water)*price+MAX(0,want-food)*2;const double part=full>gold?(double)gold/full:1;
    const int w=water>=want?water:water+(price?(int)((want-water)*part):want-water),b=food>=want?food:food+(int)((want-food)*part),paid=(int)MIN(gold,(int64_t)MAX(0,w-water)*price+MAX(0,b-food)*2);
    int lw=w,lb_=b;for(int k=n-1;k>=0;k--){uint8_t *o=SHIP(id[k]);const int a=k?w*s[k].stores*100/MAX(1,room):lw,c=k?b*s[k].stores*100/MAX(1,room):lb_;lw-=a;lb_-=c;*(uint16_t*)(o+0x46)=a;*(uint16_t*)(o+0x48)=c;}
    *ledgerGold()-=paid;LOG("[账] 离港补给：水 %d→%d 粮 %d→%d，付 %d",water,w,food,b,paid);return paid;
}
// 日子一到，各商会的消息照样会播，等人点一下。船还在海上，城的画面没起来：话要交给海面那一层，不然藏在后面谁也点不到
extern _Atomic int lbGlass;
static void bookDays(int ticks,int port){                  // 只走日子，不起事。port≥0 停在这座港里：原函数自己让人歇着，不耗水粮；-1 在海上
    uint8_t *own=FLEET(meFleet()),*world=W(0);const uint8_t flag=own[0x98],dock=own[0x78];own[0x98]=port>=0?flag&~8:flag|8;own[0x78]=port>=0?port:0x62;const int sea=atomic_load(&lbGlass);if(sea)atomic_store(&lbGlass,2);
    for(int i=0;i<ticks&&running();i++)CALL(int,0x177b60,void*)(world);own[0x98]=flag;own[0x78]=dock;if(sea)atomic_store(&lbGlass,1),coreAir.up=0;
}
static int aboardNow;                                      // 正在海上翻着页：这时存的档，抬头写海域，读回来船还在海上
static uint64_t worldBytes(void*,void*);                    // 接着往里走，见 play/homeport/swap.h
static uint64_t saveHead(void *stage,void *o){uint8_t *own=FLEET(meFleet());const uint8_t was=own[0x98];if(aboardNow)own[0x98]|=8;const uint64_t r=worldBytes(stage,o);own[0x98]=was;return r;}      // 原函数 72dc0 看船队的“在海上”标志（503d0）；正文照自动存的那份，不带这个标志
// ---------- 自动航行的门槛和走法 ----------
// 原函数 116800 判断，102fa0 在自家有份额的城之间找路；走哪几站也用它找出来的那条，海图上的航线表是同一张（3770128，一条 0x20 字节，两头是哪座城在 +8 和 +0x1c）
#include "../../play/landmark/canal.h"
static void bookRoutes(int from,CoreRoutes *to){
    memset(to,0,sizeof *to);static uint8_t none[0x200];{int who[64];to->crew=CALL(int,0xf2840,void*,int,int*)(POSTS,3,who)<1?ROUTE_NO_SURVEYOR:CALL(int,0xf2840,void*,int,int*)(POSTS,5,who)<1?ROUTE_NO_CAPTAIN:0;}const int house=meHouse();if(from<0||from>96){memset(to->code,ROUTE_NONE,sizeof to->code);from=-1;}
    long long reach[97];unsigned char come[97],cut[97];const int canal=from>=0&&(wonderDug(7)||wonderDug(8));if(canal)laneAll(from,house,reach,come,cut);
    for(int i=0;i<97&&from>=0;i++){
        if(i==from){to->code[i]=ROUTE_NONE;continue;}to->code[i]=(signed char)CALL(int,0x116800,void*,int,int)(none,from,i);if(to->code[i]>ROUTE_NONE)continue;
        long long far=INT64_MAX;if(to->code[i]==ROUTE_OPEN){to->n[i]=MAX(0,laneFind(from,i,house,to->leg[i],&far));if(!to->n[i])to->code[i]=ROUTE_NONE,far=INT64_MAX;}
        if(canal){unsigned char leg[28];const int n=laneCut(i,far,reach,come,cut,leg);if(n>0){memcpy(to->leg[i],leg,n);to->n[i]=n;to->code[i]=ROUTE_OPEN;}}      // 运河通了、走那边更近（play/landmark/canal.h）
    }
    static const struct{int post,table;}S[4]={{0,0},{4,0x54ac10},{4,0x54ac18},{1,0x54ac20}};      // 116c18 那几句
    for(int k=1;k<4;k++){void *who=person(CALL(int,0xf33e0,void*,int)(POSTS,S[k].post)&255);utf8(to->say[k],sizeof to->say[k],CALL(const char*,0x8e9c0,int)(CALL(int,0x8fd50,void*,void*)(who,*AT(void**,S[k].table))));}
}
static int saveSoon;                                       // 账变了，等手上没有单子的时候存一份
int dm_fs_save_remove(int slot,int (*mine)(const char *name));void dm_fs_save_revive(void);      // kernel/host/hle_save.c
static void bookHead(int slot){                            // 存档页上那一格的标题跟着换
    uint8_t *stage=*AT(uint8_t**,0x549698);_Alignas(16) uint8_t h[0x140]={0};uint8_t *used=stage+0x9d+slot;*used=0;CALL(void,0x7c030,void*)(h);
    if(CALL(int,0x7c230,void*,int)(h,slot)&255){*used=1;memcpy(stage+0xd8+slot*0x100,h+0x20,0x100);CALL(void,0x7c450,void*)(h);}CALL(void,0x7c070,void*)(h);
}
// 存成了没有。原程序存一份要提交两回（这一格、系统记录），bookSave 用 dm_fs_save_batch 并成一回；写失败，front.m 都会报到 logbook_unsaved；存档夹一开始就没挂成可写的，不报，但提交次数不涨
uint64_t dm_fs_commit_count(void);void dm_fs_save_revive(void);void dm_fs_save_batch(int on);void dm_fs_save_settle(void);int dm_fs_save_busy(void);
static _Atomic int lostTimes,lostWhy;void logbook_unsaved(int why){atomic_store(&lostWhy,why);atomic_fetch_add(&lostTimes,1);}
static uint64_t keptWas,saveLater;static int lostWas;      // saveLater：没存成，过了这个时刻再试
static void saveLanded(int wait);
static void saveMark(void){saveLanded(1);dm_fs_save_revive();keptWas=dm_fs_commit_count();lostWas=atomic_load(&lostTimes);}      // 动笔之前，见 slotStore
static int saveHeld(void){return dm_fs_commit_count()>keptWas&&atomic_load(&lostTimes)==lostWas;}
static int lostRoom(void){const int e=atomic_load(&lostWhy);return e==ENOSPC||e==EDQUOT;}
static void gbk(char *d,size_t n,const char *u);           // watch.h
static void saveLost(void){                                 // 玩家自己盖的章没存上：当场说
    LOG("[RED] 自己存的这一格没存上");    LBSay q={.bust=-1};gbk(q.text,sizeof q.text,lostRoom()?"没存上：空间满了。腾出一点空间，再存一次。":"没存上。先别退出，过一会儿再存一次。");logbook_say(&q,NULL,NULL,NULL);
}
static int bookHeld(int slot,int held){                    // 存成没有：该记的记，该说的说
    static uint64_t told;if(held)LOG("[账] 存在第 %d 格",slot+1);else LOG("[RED] 第 %d 格没存上",slot+1);
    const uint64_t now=mach_absolute_time();saveLater=held?0:now+20*24000000ull;if(!held)saveSoon=1;if(held?told:!told||now-told>300*24000000ull)told=held?0:now,logbook_tell(CORE_UNSAVED,held?0:lostRoom()?2:1);return held;
}
static uint64_t restSum;static int landing_=-1;            // landing_：交给后台存的是哪一格，还没问过结果
static void saveLanded(int wait){if(landing_<0)return;if(wait)dm_fs_save_settle();else if(dm_fs_save_busy())return;const int slot=landing_;landing_=-1;if(!bookHeld(slot,saveHeld()))restSum=0;}      // 没存成的，账当作没存过，过二十秒再来
// 照 73a80 选好格之后的步骤，不出窗口。没存成还回 0：海面上说一声（一直存不上，五分钟才再说一回），过二十秒再试。later：等硬盘那段交给后台，先回成，结果由 saveLanded 收
static int bookStored(int slot,int later);
static int bookStore(int slot,int later){uint8_t war[PLAN_SIZE];if(!rosterOut)return bookStored(slot,later);rosterTake(war);rosterSeat(rosterPeace);const int held=bookStored(slot,later);rosterSeat(war);return held;}      // 打着仗存的，档里也是开战前的安排：半路关掉再读回来，不会一直停在战斗那套。账当场就抄走，交给后台的只是等硬盘
static int portWas;                                        // 上回靠港写了“上次进港时”没有，走查看
static int bookStored(int slot,int later){
    int held=1;uint8_t *stage=*AT(uint8_t**,0x549698);_Alignas(16) uint8_t o[0x140]={0};CALL(void,0x7c030,void*)(o);if(slot==SLOT_NOW)saveSoon=0;
    if(CALL(int,0x7c1a0,void*)(o)&255){*(uint64_t*)(stage+0x90)+=1;CALL(void,0x72dc0,void*,void*)(stage,o);*(uint32_t*)(o+0x34)=*(uint32_t*)(o+0x10)+0x100;*(uint32_t*)(o+0x38)=*(uint32_t*)(o+0x18);
        dm_fs_save_batch(1);if(portToo&&slot==SLOT_NOW)portToo=0,CALL(void,0x7c170,void*)(o),CALL(void,0x71e10,void*)(CALL(void*,0x71b30,int)(SLOT_PORT)),LOG("[账] 上次进港时那份也写了");CALL(void,0x7c170,void*)(o);CALL(void,0x71e10,void*)(CALL(void*,0x71b30,int)(slot));void *p=*AT(void**,0x549f38);CALL(void,0x177e10,void*)(p);CALL(void,0x7bbd0,void*)(p);dm_fs_save_batch(later?-1:0);
        if(later)landing_=slot,bookLine("存");else{held=saveHeld();if(slot<SLOT_NOW)bookHead(slot);bookHeld(slot,held);if(held)bookLine("存");}}
    CALL(void,0x7c070,void*)(o);return held;
}
static int bookSave(int slot){return bookStore(slot,0);}   // 当场存完、知道成没成：玩家自己盖的章、切后台、退出
static int bookSoon(int slot){return bookStore(slot,1);}   // 自动存的
static int topDate;                                        // 刚看的那一格，游戏里是哪天的哪半小时：正文头一样就是
static int bookTop(int slot,uint8_t *to){                  // 这一格的抬头，0x100 字节；没有这一份是 0
    _Alignas(16) uint8_t h[0x140]={0};CALL(void,0x7c030,void*)(h);const int ok=(CALL(int,0x7c230,void*,int)(h,slot)&255)!=0;if(ok){memcpy(to,h+0x20,0x100);topDate=*(int*)(*AT(uint8_t**,0x549ab8)+0x100);CALL(void,0x7c450,void*)(h);}CALL(void,0x7c070,void*)(h);return ok;
}
// 刚靠上港。出去转一圈又折回同一座港的，七天内、中间没进过别的港，不换：多半正是为了那件没办好的事回来，换了就退不回去了。再久就换，不然读回去白丢好些天。
// 读过档就看盘上那份是哪座港、哪天的；读的是玩家自己存的格（portKin 是 0），盘上那份是另一段航程的，直接换
static void bookPort(int port){
    static unsigned life;static int at=-1,day;const int now=*(int*)(W(0)+0x10)/48;uint8_t h[0x100];
    if(life!=(unsigned)atomic_load(&lifeNow)){life=(unsigned)atomic_load(&lifeNow);at=-1;if(portKin&&bookTop(SLOT_PORT,h))at=*(uint16_t*)(h+0x2e),day=topDate/48;}
    if(at!=port||now<day||now-day>7)at=port,day=now,portToo=1;portWas=portToo;bookSoon(SLOT_NOW);
}
static int64_t bookWhen(int slot){uint8_t h[0x100];return bookTop(slot,h)?*(int64_t*)(h+0x78):-1;}      // 这一份是什么时候存的，没有是 -1
// 自动存的只有一份（SLOT_NOW，另有上次出海那格 SLOT_SAILED）。标题里另开一局、或者读别的格，头一次出海就把它盖掉，所以先抄进一个空格，「载入进度」里照常读得回来。
// 不问、不出声。存档格式两边一样，原样抄；旁边按格号放的几本小账（奇观、赌场、灯、纹章、感情、补给站，都叫 名字_格号）一起抄；大本营的账按存档内容找，不用动。
// 标题上没有人在存盘，宿主的正本（save）和副本（save.work）各抄一份，下回存盘怎么换都在。玩家自己存过、比它新的就不抄；五十格全满就抄到 save.kept 里，不盖玩家的
static int keepFile(const char *from,const char *to){
    char tmp[1300];snprintf(tmp,sizeof tmp,"%s.new",to);unlink(tmp);FILE *i=fopen(from,"rb"),*o=i?fopen(tmp,"wb"):NULL;int ok=i&&o;char b[16384];size_t n;while(ok&&(n=fread(b,1,sizeof b,i))>0)ok=fwrite(b,1,n,o)==n;
    ok=ok&&!ferror(i)&&!fflush(o)&&!fsync(fileno(o));if(i)fclose(i);if(o&&fclose(o))ok=0;if(!ok||rename(tmp,to)){unlink(tmp);return 0;}return 1;
}
static void slotPath(char *d,size_t n,const char *dir,int slot){snprintf(d,n,slot<SLOT_NOW?"%s/sc_slot%02d":"%s/tc_slot%02d",dir,slot<SLOT_NOW?slot:slot-SLOT_NOW);}
static int keepIn(const char *dir,int from,const char *to,int slot){      // 一个夹子里抄一套：小账在前，存档最后，断在半路也不会有缺账的存档
    char tail[8],a[1200],b[1200];snprintf(tail,sizeof tail,"_%02d",from);DIR *d=opendir(dir);if(!d)return 0;
    for(struct dirent *e;(e=readdir(d));){const size_t n=strlen(e->d_name);if(n<4||!strncmp(e->d_name,"sc_",3)||!strncmp(e->d_name,"tc_",3)||strcmp(e->d_name+n-3,tail))continue;
        snprintf(a,sizeof a,"%s/%s",dir,e->d_name);snprintf(b,sizeof b,"%s/%.*s_%02d",to,(int)(n-3),e->d_name,slot);if(!keepFile(a,b)){closedir(d);return 0;}}
    closedir(d);slotPath(a,sizeof a,dir,from);slotPath(b,sizeof b,to,slot);return keepFile(a,b);
}
// 玩家在存档页上删一格：原档和这一格名下所有小账一起走，不挑名字，往后添的小账也不会落下。大本营的账按存档内容找，留着碍不着谁。
// 自动存的那一份连同“上次出海”一起删：那格玩家看不见，留着的话，标题里换别的档时 keepVoyage 会把它抄回空格里，删掉的又冒出来。人在海上时不动它，全军覆没要从它重来
static int dropSlot[2];
static int dropMine(const char *name){
    const size_t n=strlen(name);for(int i=0;i<2;i++){const int k=dropSlot[i];if(k<0)continue;char f[32],tail[8];slotPath(f,sizeof f,"",k);if(!strcmp(name,f+1))return 1;
        snprintf(tail,sizeof tail,"_%02d",k);if(n>3&&strncmp(name,"sc_",3)&&strncmp(name,"tc_",3)&&!strcmp(name+n-3,tail))return 1;}
    return 0;
}
int lb_slot_drop(int slot){                                // 回 0 删掉了，1 没删掉
    if(slot<0||(slot>SLOT_NOW&&slot!=SLOT_PORT))return 1;dropSlot[0]=slot;dropSlot[1]=slot==SLOT_NOW&&!logbook_afloat()?SLOT_SAILED:-1;
    dm_fs_save_revive();if(dm_fs_save_remove(slot,dropMine))return 1;
    if(slot<SLOT_NOW){uint8_t *stage=*AT(uint8_t**,0x549698);stage[0x9d+slot]=0;memset(stage+0xd8+slot*0x100,0,0x100);}
    LOG("[存档] 删掉第 %d 格",slot+1);return 0;
}
// 老存档头一回用新程序打开：把第 2 格抄进看不见的那格，第 2 格留着不动，还给玩家。内核起来之前办，存档夹这时只有一份。
// 只认 2026-12-26 以前存的：往后第 2 格都是玩家自己的，抄了，玩家删掉它、去读别的格，它又从这一份里冒出来
static int slotRaw(const char *file,uint8_t *b){FILE *f=fopen(file,"rb");const int ok=f&&fread(b,1,107520,f)==107520;if(f)fclose(f);return ok;}
void logbook_moved(const char *save){
    static uint8_t b[107520];char a[1200];struct stat s;slotPath(a,sizeof a,save,SLOT_SAILED);if(!stat(a,&s))return;slotPath(a,sizeof a,save,SLOT_OLDSAILED);if(!slotRaw(a,b)||*(int64_t*)(b+0x78)>=1798214400)return;
    if(keepIn(save,SLOT_OLDSAILED,save,SLOT_SAILED))LOG("[留档] 上次出海那份挪到第 %d 格，第 %d 格还给玩家",SLOT_SAILED+1,SLOT_OLDSAILED+1);else LOG("[RED] 上次出海那份没挪成");
}
// 玩家自己存一格，自动存的那份紧跟着也存一遍，两份只差抬头里的第几回存（+0x68）和时刻（+0x78）。玩家把自己那格删了，自动存的这份就是他删掉的那一趟：
// 不能再抄进空格里，看着就是删掉的又活了（内测 某位玩家）。删掉的都留着底（hle_save.c），拿来一比就认得出，关了再开也认得。just：这份存完以后删过哪几格，抄的时候让开
static int binned(const char *save,int from,int64_t when,uint8_t *just){
    static uint8_t a[107520],b[107520];char bin[1100],p[1300],f[1400];slotPath(p,sizeof p,save,from);snprintf(bin,sizeof bin,"%s.gone",save);DIR *d=slotRaw(p,a)?opendir(bin):NULL;if(!d)return 0;int same=0;
    for(struct dirent *e;(e=readdir(d));){long long ms;int k;if(sscanf(e->d_name,"%lld-%d",&ms,&k)!=2||k<1||k>SLOT_NOW)continue;if(ms/1000>=when)just[k-1]=1;
        snprintf(p,sizeof p,"%s/%s",bin,e->d_name);slotPath(f,sizeof f,p,k-1);if(!slotRaw(f,b))continue;memcpy(b+0x68,a+0x68,8);memcpy(b+0x78,a+0x78,8);same|=!memcmp(a,b,sizeof a);}
    closedir(d);return same;
}
static void keepVoyage(void){
    const char *save=getenv("DM_SAVE");if(!save||!*save)return;uint8_t *stage=*AT(uint8_t**,0x549698);const int64_t now=bookWhen(SLOT_NOW),out=bookWhen(SLOT_SAILED),when=now>=out?now:out;const int from=now>=out?SLOT_NOW:SLOT_SAILED;if(when<0)return;
    uint8_t just[SLOT_NOW]={0};const int dropped=binned(save,from,when,just);int slot=-1;for(int i=0;i<SLOT_NOW;i++){if(!stage[0x9d+i]){if(slot<0||(just[slot]&&!just[i]))slot=i;}else if(*(int64_t*)(stage+0xd8+i*0x100+0x78)>=when)return;}      // 玩家自己存过更新的，或者上回已经抄过
    char work[1100];snprintf(work,sizeof work,"%s.work",save);struct stat s;
    if(slot<0||dropped){char kept[1200];snprintf(kept,sizeof kept,"%s.kept",save);mkdir(kept,0755);snprintf(kept,sizeof kept,"%s.kept/%lld",save,(long long)when);mkdir(kept,0755);LOG("[留档] %s，抄到 %s：%s",dropped?"玩家刚删掉的就是这一趟":"五十格全满",kept,keepIn(save,from,kept,from%50)?"好了":"没抄成");return;}
    int ok=keepIn(save,from,save,slot);if(ok&&!stat(work,&s)&&S_ISDIR(s.st_mode))ok=keepIn(save,from,work,slot);
    if(ok){bookHead(slot);LOG("[留档] 眼下这趟抄进第 %d 格",slot+1);}else LOG("[RED] 眼下这趟没抄进第 %d 格",slot+1);
}
// ---------- 人在城里时自动存 ----------
// 停着等玩家点选、手上没有半截的事，才存：街上那个小循环（151380，streetBeat）、广场（waitBeat）、各家店的主选单（lb_pump 看 atCounter），每帧到这里一次。
// 刚停到这儿、账和上次存的不一样，过 0.2 秒存一份（正翻页，别挤在一起）；刚停到，由停的那一处自己报（restCome）：签约、买船从点下去到回来不到 0.1 秒，拿两拍隔多久来猜会漏；退后台、退出时海面那边来问（logbook_wish），当场存。
// 说着话、讲着价、挑着货都走不到这儿，不存：最近一份就是上回停着时的。教堂、遗迹、城门只有对话，没有停的地方
static _Atomic uint64_t restAt,artAt;static _Atomic int saveWish,artSoon;
_Atomic int pinchOn;void (*pinchKeep)(void);              // 捏船台开着；把台上眼下的样子记进账（pinch.h）
static uint64_t worldSum(void){const uint64_t *q=(const uint64_t*)W(0),*e=q+0x20390/8;uint64_t h=0xcbf29ce484222325ull;while(q<e)h=(h^*q++)*0x100000001b3ull,h^=h>>29;return h;}      // 整份账：钱、船、人、物、城、委托、日子
int crest_page_on(void);                                   // 画架开着（play/crest/page.h）
static uint64_t restDue;static void restCome(void){restDue=mach_absolute_time()+24000000/5;}
static void restBeat(void){
    saveLanded(0);
    const uint64_t now=mach_absolute_time(),was=atomic_exchange(&restAt,now);if(!logbook_atsea()||logbook_afloat()||ledgerBoot||!running())return;
    if(atomic_load(&saveWish)&&atomic_load(&pinchOn))pinchKeep();
    // 画了纹章、捏了船：账没变，也当刚停到这儿，存一份。存一份手机上要四五十毫秒，一笔一存画着画着就顿一下：画架、捏船台还开着，等停笔五秒；收了、退后台不等
    if(atomic_load(&artSoon)&&((!crest_page_on()&&!atomic_load(&pinchOn))||atomic_load(&saveWish)||now-atomic_load(&artAt)>5*24000000ull))atomic_store(&artSoon,0),saveSoon=1,restDue=atomic_load(&artAt)?now+24000000/5:now;
    if(now-was>24000000/5*2)restCome();                      // 街上没有“进来”可报，只能看隔了多久：底条那几页翻开到合上总有半秒多；街上自己走着最长隔过 0.15 秒
    const int wish=atomic_load(&saveWish);if(!wish&&!(restDue&&now>=restDue)&&!(saveSoon&&saveLater&&now>saveLater))return;
    if(!wish&&dm_fs_save_busy())return;                    // 上一份还在落盘：下一帧再来，别站着等它
    restDue=0;dueTell();
    if((worldSum()!=restSum||saveSoon)&&(!saveLater||now>saveLater)){const int ok=wish?bookSave(SLOT_NOW):bookSoon(SLOT_NOW);restSum=ok?worldSum():0;const double ms=(mach_absolute_time()-now)/24000.;if(ms>8||getenv("STREAM_LOG"))LOG("[账] 停着时存一份用了 %.1f 毫秒",ms);}
    if(atomic_exchange(&saveWish,0))saveLanded(1),logbook_wished(!saveSoon);
}
static int craftTell;static void craftSay(void);            // play/shells/craft.h：捏的船画不动，街上站稳了说一声
_Atomic unsigned long long streetAt;static void streetBeat(void *m){atomic_store(&streetAt,mach_absolute_time());if(hpIdle)hpTest();CALL(void,0x171a00,void*)(m);if(craftTell)craftSay();dueCome();restBeat();}
void logbook_dirty(void){atomic_store(&artAt,mach_absolute_time());atomic_store(&artSoon,1);}
void logbook_dirty_now(void){atomic_store(&artAt,0);atomic_store(&artSoon,1);}      // 一帧也不等：捏完离开、换了一条
int logbook_wish(void){if(mach_absolute_time()-atomic_load(&restAt)>24000000/2)return 0;atomic_store(&saveWish,1);return 1;}      // 这会儿不是停着的就回 0，别等
// 续航和头一次进城：读完档不管落在哪座城的街上，都从码头直接出海，再由 ashore 进该进的港。
static int (*oldDock)(void*,void*);static int ledgerBoot,turning,quayBack,plotOut;  // plotOut：这一回是点“自动移动”出去的；起来或重来：读完档船还在海上；在海上读了港里存的档
static int dockPage(void *o,void *scene){if(!ledgerBoot)return oldDock(o,scene);ledgerBoot=0;return 0;}   // 原函数 b33a0：0 是出海
extern _Atomic int lbTurn;                                  // 路上装过一次标题图，“留着旧画等新画”起了头没人收，街景会被它按成一秒半的黑
static void ledgerStreet(void){logbook_street();if(quayBack)quayBack=0,*(int*)(*AT(uint8_t**,0x549698)+0x18)=3;      // 没走，又回来了：还在码头那一页
    if(ledgerBoot)*(int*)(*AT(uint8_t**,0x549698)+0x18)=3;else if(turning)turning=0,atomic_store(&lbTurn,0),logbook_knock(0),logbook_landfall();if(!ledgerBoot){if(bookNow.life!=atomic_load(&lifeNow))bookOut("上街");bookLine("上街");}}                  // 城镇主循环开跑之前：3 是码头
// 2026-12-26 以前有过一项「继续航程」：没出过海的人一点，就被送到别处的海上，自动存的那份跟着记错。认得出来：出过海必有“上次出海”那一格，它没有；停过的港没被改掉，读完把舰队摆回去。
// 只看那一格不够：导入别人的档、换电脑只搬了一格手动存的，也没有它，读海上的档再退出，会被错摆回港（2026-12-28）。旁边那页船位（course.h）和那天的修正是同一笔加的，有它就不是送错的
// 一开局就在海上的佐伯不算
// 从前旗舰没了，岗位表不跟着换，存下来的档里有人还坐在新旗舰没有的舱上：队里有他，岗上没他，待命名单也没他。读档时只撤这几个舱位（f26b0，一个写一字节），人自己就回到待命
static void rosterStranded(void){if(!flagship())return;for(int i=0;i<31;i++)if(holder(i)>=0&&dutyOf(i)>=0x17)LOG("[编制] 旧档：%d 坐在没有的 %d 号舱，放回待命",holder(i),i),CALL(void,0xf26b0,void*,unsigned)(POSTS,i);}
static int strayed;
static void strayHome(void){if(!strayed)return;strayed=0;uint8_t *own=FLEET(meFleet());const int port=own[0x78];if(port<0x61)LOG("[存档] 这一局没出过海，船却在海上：摆回 %d 号港",port),CALL(void,0x5dee0,void*,int)(own,port);}
static int ledgerPick(const LBSlot *s,int n){              // 起来时读最近存的那一份，藏着的也算
    int best=-1;for(int i=0;i<n;i++)if(s[i].used&&(best<0||s[i].when>s[best].when))best=i;
    const int64_t now=bookWhen(SLOT_NOW);return now>=0&&(best<0||now>=s[best].when)?SLOT_NOW:best;
}
