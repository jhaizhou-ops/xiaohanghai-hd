#include "dm.h"
#include "bridge.h"
#include "dm_input.h"
#include "hookbase.h"
#include "../../app/screen.h"
#include "../../app/input.h"
#include <math.h>
#include <sys/mman.h>
#include <mach/mach_time.h>
uint8_t *lbBase; LBState lb; LBPost lbPost[21]; _Atomic int lbOpen,lbStay,lbBrief,lbPainting,lbStolen;
__attribute__((weak)) void lb_seed(void){}
#define W(off) AT(uint8_t*,WORLD+(off))
#define FLEET(i) (W(0x28)+(i)*0xd8)
#define ITEM(i) (W(0x7778)+(i)*0x50)
#define SHIP(i) (W(0x14240)+(i)*0xa8)
#define TOWN(i) (W(0xf570)+(i)*0x88)
enum{NOSHIP=0xd0};
static int hero(void){return CALL(int,0xe7350,void)();}
typedef struct{void *vt;int kind,who;void *pad;}Owner;       // 原函数经 x8 回传；多留 8 字节，编译器才会走 x8
static Owner ownerOf(int i){return CALL(Owner,0x7ffe0,void*)(ITEM(i));}   // kind 0 仓库 2 人物 3 船
static uint8_t *person(int i){return i==hero()?W(0xbfb0+0x3530):W(0xbfb8)+i*0x38;}
static int meFleet(void){return CALL(int,0x5e5a0,void)();}
static void cp(char *d,size_t n,const char *s){snprintf(d,n,"%s",s?s:"");}
static const char *townName(int t){return t<0x61?VT(const char*,TOWN(t),2,void*)(TOWN(t)):"\xba\xa3\xc9\xcf";}      // 不在城里：海上（国标码）
static const char *postName(int cabin){const char **n=CALL(const char**,0xfdda0,unsigned)(CALL(unsigned,0x11c60,unsigned)(cabin));return n?n[0]:"";}
static void readPerson(LBPerson *p,int id){
    uint8_t *o=person(id);memset(p,0,sizeof *p);
    p->id=id;p->sex=o[8];p->bust=o[0x30];p->hp=*(uint16_t*)(o+0x28);p->health=o[0xd];p->mood=o[0xe];p->sign=o[0xb];
    cp(p->name,sizeof p->name,VT(const char*,o,2,void*)(o));
    cp(p->post,sizeof p->post,CALL(const char*,0xe6ad0,void*,int)(o,1));
    cp(p->healthName,sizeof p->healthName,CALL(const char*,0xe5cd0,void*)(o));
    cp(p->moodName,sizeof p->moodName,CALL(const char*,0xe5fb0,void*)(o));
    p->level=CALL(int,0xe4bf0,void*)(o);
    for(int k=0;k<6;k++)p->st[k]=o[0xf+k];
    for(int k=0;k<10;k++){p->skill[k]=CALL(int,0xe6630,void*,int)(o,k);p->base[k]=CALL(int,0xe6250,void*,int,int)(o,k,1);}
    p->hpmax=CALL(int,0xe6250,void*,int,int)(o,0,0);      // 原程序的人物页也是问这个：不随伤病打折。原先拿“生命力”当上限，受伤的人写成 125 / 25、条是满的
    const char *const*sign=CALL(const char*const*,0x17b520,unsigned)(p->sign);cp(p->signName,sizeof p->signName,sign?sign[0]:"");
    for(int j=0;j<21;j++){
        uint8_t *k=CALL(uint8_t*,0x11ca0,unsigned)(j);lbPost[j].skill=k[0x10];lbPost[j].need=*(uint16_t*)(k+0x12);cp(lbPost[j].name,32,k[0x10]<10?postName(j):"");cp(lbPost[j].cabin,32,*(const char**)(k+8));
        if(k[0x10]<10&&CALL(int,0xe64c0,void*,int,int)(o,k[0x10],j)>=lbPost[j].need)p->able|=1u<<j;   // 门槛与原程序派任时同一算法
    }
    for(int k=0;k<5;k++)p->item[k]=o[0x2b+k];
    p->own=CALL(uint8_t,0xe55a0,void*)(o)&1;p->fleet=-1;
}
static void shipFrom(LBShip *s,uint8_t *o);
static void readShip(LBShip *s,int id,int group){shipFrom(s,SHIP(id));s->id=id;s->group=group;}
static int shellNo(void *o),keelAt(void *o);static int faceNo(void *o){const int k=keelAt(o);return k?100+k:VT(int,o,4,void*)(o);}      // 页面上配哪张船图：船厂卖的新船从 100 起，见 pages.m 的 shipArt
static void shipFrom(LBShip *s,uint8_t *o){
    uint8_t *m=o;memset(s,0,sizeof *s);
    int key=VT(int,o,18,void*)(o);
    for(int i=0;i<20;i++){                                 // 在航的船以航行表里的实时值为准
        uint8_t *q=CALL(uint8_t*,0x954e0,void*,unsigned)(W(0x3cc8),i);
        if(q&&(VT(int,q,2,void*)(q)&255)&&VT(int,q,18,void*)(q)==key){m=q;break;}
    }
    cp(s->name,sizeof s->name,VT(const char*,o,3,void*)(o));
    s->type=VT(int,o,4,void*)(o);s->face=faceNo(o);        // type 按它算数，face 按它配图：船厂卖的新船两样不同
    uint8_t *t=CALL(uint8_t*,0x12d6c0,void*)(o);cp(s->typeName,sizeof s->typeName,VT(const char*,t,3,void*)(t));
    s->water=*(uint16_t*)(o+0x46);s->food=*(uint16_t*)(o+0x48);
    int(*room)(void*,int)=CALL(int,0x12da70,void*,int);
    s->marines=room(o,7);s->guns=room(o,8);s->stores=room(o,9);s->cargo=room(o,10);
    s->crew=VT(int,m,12,void*)(m);s->dur=VT(int,m,11,void*)(m);
    s->need=CALL(int,0x12e880,void*)(o);s->cap=CALL(int,0x12e960,void*)(o);s->durMax=CALL(int,0x12d750,void*)(o);
    s->sailA[0]=CALL(int,0x12e050,void*)(o);s->sailA[1]=CALL(int,0x12e1a0,void*)(o);
    s->sailB[0]=CALL(int,0x12e330,void*)(o);s->sailB[1]=CALL(int,0x12e480,void*)(o);
    s->gun=VT(int,o,9,void*)(o);
    if(s->gun<6){cp(s->gunName,sizeof s->gunName,CALL(const char*,0x7c5d0,unsigned)(s->gun));s->gunCount=CALL(int,0x12df80,void*)(o);}
    int f=VT(int,o,10,void*)(o);s->figure=f==13?NOITEM:CALL(int,0x7f820,unsigned)(f);if(s->figure<LB_ITEMS)cp(s->figureName,sizeof s->figureName,(const char*)ITEM(s->figure)+0x10);
    if(s->cargo>5)s->cargo=5;
    for(int k=0;k<s->cargo;k++){uint8_t *g=o+0x58+k*0x10;s->goods[k].id=g[0];if(g[0]<0x69){uint8_t *t=W(0x1df80)+g[0]*0x48;cp(s->goods[k].name,32,VT(const char*,t,2,void*)(t));}}
    cp(s->where,sizeof s->where,o[0x54]<0x61?townName(o[0x54]):"");
}
static int mapUsed(int id,const char **at);                // hunt.h
static int fleetOn(uint8_t *f);
static int ledBy(int who){const int mine=meFleet();for(int i=0;i<LB_FLEETS;i++)if(i!=mine&&FLEET(i)[0x10]==who&&fleetOn(FLEET(i)))return i;return -1;}      // 这个人正领着自家第几支船队在外，-1 没有
static int sailsIn(int ship){for(int i=0;i<LB_FLEETS;i++){uint8_t *f=FLEET(i);if(i!=(int)meFleet()&&!fleetOn(f))continue;for(int k=0;k<5;k++)if(f[0x20+k*16]==ship)return i;}return -1;}      // 这条船编在自家哪支船队里，-1 没编
static void readItem(LBItem *t,int id){
    uint8_t *o=ITEM(id);memset(t,0,sizeof *t);t->id=id;t->kind=o[0x2b];t->value=*(uint64_t*)(o+0x30);
    cp(t->name,sizeof t->name,(const char*)o+0x10);
    cp(t->kindName,sizeof t->kindName,CALL(const char*,0x7f2c0,unsigned)(t->kind));
    t->skill=0x18;t->bonus=o[0x4a];
    if(t->kind==2||t->kind==3){t->skill=5;cp(t->skillName,sizeof t->skillName,CALL(const char*,0xe3880,unsigned)(5));}   // 武器防具一律加剑术
    else if(o[0x49]!=0x18){uint8_t *k=CALL(uint8_t*,0x11ca0,unsigned)(o[0x49]);if(k){t->skill=k[0x10];if(t->skill<10)cp(t->skillName,sizeof t->skillName,CALL(const char*,0xe3880,unsigned)(t->skill));}}
    {const char *at="";t->used=mapUsed(id,&at);snprintf(t->usedAt,sizeof t->usedAt,"%s",at);}
    Owner w=ownerOf(id);t->owner=-1;t->ship=w.kind==3?w.who:-1;
    if(w.kind==2){t->owner=w.who;uint8_t *p=person(w.who);cp(t->holder,sizeof t->holder,VT(const char*,p,2,void*)(p));const int led=ledBy(w.who);if(led>=0)cp(t->fleet,sizeof t->fleet,VT(const char*,FLEET(led),2,void*)(FLEET(led)));}
    if(w.kind==3){uint8_t *s=SHIP(w.who);cp(t->holder,sizeof t->holder,VT(const char*,s,3,void*)(s));
        const int in=sailsIn(w.who);if(in>=0&&in!=(int)meFleet())cp(t->fleet,sizeof t->fleet,VT(const char*,FLEET(in),2,void*)(FLEET(in)));else if(in<0&&s[0x54]<0x61)cp(t->dock,sizeof t->dock,townName(s[0x54]));}
    if(id==191){int at=CALL(uint8_t*,0x177c40,void)()[0x35b1];char s[640];snprintf(s,sizeof s,CALL(const char*,0x8e9c0,int)(0xdc5+id),at<0xe7?VT(const char*,ITEM(at),2,void*)(ITEM(at)):(const char*)lbBase+0x3f50c0);cp(t->text,sizeof t->text,s);}   // 藏宝图：说明里填上它指的那件，照原函数 823e0
    else cp(t->text,sizeof t->text,CALL(const char*,0x8e9c0,int)(0xdc5+id));
    if(id==192){char *w=strstr(t->text,"\xb0\xc4\xb4\xf3\xc0\xfb\xd1\xc7");if(w){memcpy(w,"\xb0\xc2\xb5\xd8\xc0\xfb",6);memmove(w+6,w+8,strlen(w+8)+1);}}      // 哈尔舒塔的供品车：原文把奥地利写成了澳大利亚，作者 2026-12-25 说改正
    if(o[0x49]!=0x18)cp(t->post,sizeof t->post,postName(o[0x49]));
}
void lb_item(LBItem *t,int id){readItem(t,id);}
static int fleetOn(uint8_t *f){return (VT(int,f,4,void*)(f)&255)&&(CALL(int,0x4d240,void*)(f)&255);}
static void readFleet(LBFleet *t,int i){
    uint8_t *f=FLEET(i);memset(t,0,sizeof *t);t->id=i;t->mine=i==meFleet();t->leader=f[0x10];
    uint8_t *p=CALL(uint8_t*,0x4cf50,void*)(f);cp(t->leaderName,sizeof t->leaderName,p?VT(const char*,p,2,void*)(p):"");
    cp(t->name,sizeof t->name,VT(const char*,f,2,void*)(f));
    cp(t->where,sizeof t->where,townName(CALL(uint8_t,0x503d0,void*)(f)));
    int s[100];t->ships=CALL(int,0x4d7a0,void*,int*,int,int)(f,s,0,1);t->bust=p?p[0x30]:-1;
    for(int k=0;k<t->ships&&k<10;k++){LBShip q;readShip(&q,s[k],0);t->ship[k].type=q.face;t->ship[k].dur=q.dur;t->ship[k].durMax=q.durMax;t->ship[k].crew=q.crew;t->ship[k].cap=q.cap;cp(t->ship[k].name,48,q.name);cp(t->ship[k].typeName,48,q.typeName);}
}
static void lampShelf(void);      // play/lantern/door.h
static void heirs(void);          // play/homeport/have.h
// 原程序手边有一圈小格子，一百二十八格，数、人名、经纬度、拼好的短句都轮着往里写，谁要用就取下一格。它把词备在这儿，过一会儿才拼成话：这中间我们要是去取几十个人名，它备好的就给冲掉了
// （内测 某位玩家：“发现了梨花·薛桶水”“好像在尤里安·罗佩斯”）。所以要成批取名字的地方，先整圈存好，用完一字不差还回去。可以套着用，只有最外头那层真存真还
static void slotsKeep(int back){static uint8_t was[0x8004];static int deep;uint8_t *b=*AT(uint8_t**,0x5496a0)+0xc;if(back){if(!--deep)memcpy(b,was,sizeof was);}else if(!deep++)memcpy(was,b,sizeof was);}
// 原函数 7b830 只收眼下能换装备的人身上的东西，领着船队在外的不算，他那几件就像没了（内测 某位玩家）。补进来，排在别的海员那些后头；还是换不了，页上写明在谁身上
static int withLeaders(int *id,int n){
    int at=0;while(at<n&&ownerOf(id[at]).kind==2)at++;const int mine=meFleet();
    for(int i=0;i<LB_FLEETS;i++){uint8_t *f=FLEET(i),*p;if(i==mine||!fleetOn(f)||f[0x10]>=0xec||(CALL(int,0xe67b0,void*)(p=person(f[0x10]))&255))continue;
        for(int k=0;k<5;k++)if(p[0x2b+k]<LB_ITEMS&&n<LB_ITEMS){memmove(id+at+1,id+at,(n-at)*sizeof *id);id[at++]=p[0x2b+k];n++;}}
    // 船首像也只收随行五条船上的。停在船坞的、编在地方舰队里的船装着什么，接在后头（作者 2026-12-31：玩家找不着东西，头一个翻的就是宝物页）
    while(at<n&&ownerOf(id[at]).kind==3)at++;
    for(int i=0;i<100&&n<LB_ITEMS;i++){uint8_t *s=SHIP(i);if(!(VT(int,s,2,void*)(s)&255))continue;const int g=VT(int,s,10,void*)(s),in=sailsIn(i);if(g==13||in==mine||(in<0&&s[0x54]>=0x61))continue;
        const int it=CALL(int,0x7f820,unsigned)(g);if(it<0||it>=LB_ITEMS)continue;const Owner w=ownerOf(it);if(w.kind!=3||w.who!=i)continue;memmove(id+at+1,id+at,(n-at)*sizeof *id);id[at++]=it;n++;}
    return n;
}
static void worn(const LBPerson *p){for(int k=0;k<5;k++){const int id=p->item[k];if(id<0||id>=LB_ITEMS)continue;int have=0;for(int i=0;i<lb.nItems;i++)have|=lb.items[i].id==id;for(int i=0;i<lb.nWorn;i++)have|=lb.worn[i].id==id;if(!have)readItem(&lb.worn[lb.nWorn++],id);}}
void lb_read(void){
    lb_seed();slotsKeep(0);
    int ids[256];lb.nPeople=lb.nShips=lb.nItems=lb.nFleets=lb.nWorn=0;
    {uint8_t *o=CALL(uint8_t*,0x177d80,void)()+0x680;lb.owed=NOITEM;if((VT(int,o,4,void*)(o)&255)&&(o[9]==8||o[9]==9))lb.owed=o[0xe],cp(lb.owedTo,sizeof lb.owedTo,townName(o[8]));}
    int n=CALL(int,0xf30f0,void*,unsigned,int*)(W(0x20+0x3a50),0x1f,ids);
    for(int i=0;i<n&&lb.nPeople<LB_PEOPLE;i++){int k=0;while(k<i&&ids[k]!=ids[i])k++;if(k==i)readPerson(&lb.people[lb.nPeople++],ids[i]);}
    int mine=meFleet();
    for(int i=0;i<LB_FLEETS;i++){
        uint8_t *f=FLEET(i);if(!fleetOn(f))continue;
        LBFleet *t=&lb.fleets[lb.nFleets++];readFleet(t,i);
        if(i!=mine){if(lb.nPeople<LB_PEOPLE){readPerson(&lb.people[lb.nPeople],t->leader);lb.people[lb.nPeople++].fleet=i;}}
    }
    n=CALL(int,0x4d7a0,void*,int*,int,int)(FLEET(mine),ids,0,1);
    for(int i=0;i<n&&lb.nShips<LB_SHIPS;i++)readShip(&lb.ships[lb.nShips++],ids[i],0);
    for(int t=0;t<0x61;t++){                                // 船坞里的船
        uint8_t *o=TOWN(t);if(!(VT(int,o,4,void*)(o)&255)||!(CALL(int,0x143410,void*)(o)&255))continue;
        for(int i=0;i<100&&lb.nShips<LB_SHIPS;i++)if((VT(int,SHIP(i),2,void*)(SHIP(i))&255)&&SHIP(i)[0x54]==t)readShip(&lb.ships[lb.nShips++],i,1);
    }
    for(int i=0;i<100&&lb.nShips<LB_SHIPS;i++)if((VT(int,SHIP(i),2,void*)(SHIP(i))&255)&&*(int16_t*)(SHIP(i)+0x4e)<0)readShip(&lb.ships[lb.nShips++],i,2);
    uint8_t a[4]={0},b[4]={0};int items[LB_ITEMS+8];
    n=withLeaders(items,CALL(int,0x7b830,int*,void*,void*)(items,a,b));CALL(void,0x80c80,int*,int*)(items,&n);
    heirs();for(int i=0;i<n&&lb.nItems<LB_ITEMS;i++)readItem(&lb.items[lb.nItems++],items[i]);for(int i=0;i<lb.nPeople;i++)worn(&lb.people[i]);
    lb.gold=*(uint64_t*)(W(0x12aa8)+CALL(int,0x659c0,void)()*0x60+0x10);
    int64_t date[8]={0};CALL(void,0x1781c0,void*,uint64_t)(date,*(uint32_t*)W(0x10));
    lb_rumors();lampShelf();
    lb.year=((int*)date)[2]+1;lb.month=((int*)date)[3]+1;lb.day=((int*)date)[4]+1;slotsKeep(1);
}
int lb_equip_list(int id,int slot,int *out){
    int n=0,want=slot==0?2:slot==1?3:4;
    for(int pass=0;pass<2;pass++)for(int i=0;i<LB_ITEMS;i++){
        uint8_t *o=ITEM(i);if(o[0x2b]!=want)continue;
        Owner w=ownerOf(i);
        if(!pass){if(w.kind==0)out[n++]=i;continue;}
        if(w.kind==2&&w.who!=id&&(CALL(int,0xe67b0,void*)(person(w.who))&255))out[n++]=i;
    }
    CALL(void,0x80c80,int*,int*)(out,&n);return n;
}
static int jobOf(int id){return CALL(int,0xf3080,void*,int)(W(0x20+0x3a50),id);}
static int canRelease(int id,int slot){                   // 与原函数 75220 同一判断，只是不弹原来的对白框
    int job=jobOf(id);if(job==0x18)return 1;
    uint8_t *k=CALL(uint8_t*,0x11ca0,unsigned)(job);if(k&&k[0x10]==11)return 1;
    return CALL(int,0xe6720,void*,int,int)(person(id),job,slot)&255;
}
static void own(int item,int kind,int who){                // kind 0 仓库 2 人物 3 船（只有船首像）
    struct{void *vt;int kind,who;}o={*AT(uint8_t**,0x54a0d0)+0x10,kind,who};
    CALL(int,0x7fc70,void*,void*,int,int)(ITEM(item),&o,6,0);
}
int lb_can_change(int id){return CALL(int,0xe67b0,void*)(person(id))&255;}
int lb_slot_for(int id,int item){return CALL(int,0xe6990,void*,unsigned,int)(person(id),item,ITEM(item)[0x2b]!=4);}
int lb_unequip(int id,int slot){
    int item=person(id)[0x2b+slot];if(item==NOITEM)return 0;
    if(!canRelease(id,slot))return 2;own(item,0,0);return 0;
}
int lb_equip(int id,int slot,int item){
    Owner o=ownerOf(item);
    if(o.kind==2&&!canRelease(o.who,CALL(int,0xe6920,void*,unsigned)(person(o.who),item)))return 1;
    int r=lb_unequip(id,slot);if(r)return r;
    struct{void *vt;int kind,who;}n={*AT(uint8_t**,0x54a0d0)+0x10,2,id};
    CALL(int,0x7fc70,void*,void*,int,int)(ITEM(item),&n,slot,0);return 0;
}
int lb_can_take(int item){const Owner o=ownerOf(item);return o.kind!=2||canRelease(o.who,CALL(int,0xe6920,void*,unsigned)(person(o.who),item));}      // 拿不拿得来：在别人身上、那人又靠它才胜任现职的，换不过来
void lb_preview(int id,int slot,int item,int *skill){
    uint8_t *o=person(id),old=o[0x2b+slot];o[0x2b+slot]=item;
    for(int k=0;k<10;k++)skill[k]=CALL(int,0xe6630,void*,int)(o,k);
    o[0x2b+slot]=old;
}
int lb_active(int id,int slot,int item){
    uint8_t *o=person(id),old=o[0x2b+slot],*t=ITEM(item);int skill=5;if(t[0x2b]==4){if(t[0x49]==0x18)return 1;skill=CALL(uint8_t*,0x11ca0,unsigned)(t[0x49])[0x10];}
    o[0x2b+slot]=item;int v=CALL(int,0xe63c0,void*,int,int,int)(o,skill,jobOf(id),slot);o[0x2b+slot]=old;return v&255;
}
static uint8_t *questBook(void){return *AT(uint8_t**,0x549fd0);}
int lb_original_ok(int which){
    if(which==LB_LOVE)return lb_love_ok();
    if(which==LB_QUEST){uint8_t *q=CALL(uint8_t*,0x177d80,void)()+0x680;return VT(int,q,4,void*)(q)&255;}   // 手上没有委托时，原窗口会读空指针
    if(which==LB_ROUTE){for(int i=0;i<0x69;i++)if(*(int*)(W(0x1df98)+i*0x48)>=4)return 1;return 0;}
    if(which==LB_OLDMAP){uint8_t *q=questBook();int i=*(int*)(q+0x198);return i>=0&&CALL(int,0xb71b0,void*)(q+i*0x14)>0;}
    return 1;
}
static void oldMapPage(int id,int fresh);static int quest(int accept,int id,int64_t z,int64_t layer);static void roads(void);static void fleetPage(int id,int full,int64_t z,int64_t layer);static void loveBook(void),dueBook(void);
void lb_original(int which,int index){
    if(which==LB_QUEST)quest(0,0x45,0,0x191);if(which==LB_ROUTE)roads();if(which==LB_LOVE)loveBook();if(which==LB_DUES)dueBook();
    if(which==LB_OLDMAP){
        oldMapPage(*(int*)(questBook()+0x198),-1);
    }
    if(which==LB_FLEET)fleetPage(lb.fleets[index].id,1,0,0x191);
}
static int yOn,yYes,yPick=-1,yHull=-1;static const char *yName;     // 造船厂页：正开着；问话照答；选好的船；起好的名
static int running(void){return *AT(int*,0x374f7b0+0x88)!=5;}   // 与原模态循环同一条件：5 是整个程序要退出
static int atCounter;static void restBeat(void),restCome(void);static void counterOn(void){atCounter++;restCome();}static void counterOff(void){atCounter--;restCome();}      // 停在一家店的主选单上，等玩家点选：各家的 *rules.h 在等的那一句前后各叫一下
// 走帧的工夫里原程序要是又开了别的页，那一页合上会把 lbOpen 清掉，等在外头的这页就再也收不到按键。手指已经不会漏下去（hle_touch.c），这里兜底：接回来，叫外头那页重画
struct LBSpent lbSpent;_Atomic uint64_t lbUpAt;
static void saveLanded(int wait);
int lb_pump(void){const int was=atomic_load(&lbOpen);const uint64_t t0=now_ns();CALL(uint64_t,0x171a00,void*)(*AT(void**,0x5499e0));lbSpent.wait+=now_ns()-t0;lbSpent.beats++;if(was&&!atomic_load(&lbOpen)&&running()){atomic_store(&lbOpen,was);atomic_store(&lbStolen,1);LOG("[套页] %s 还在等，里头又开合了一页，接回来",lbWho);}saveLanded(0);if(atCounter)restBeat();return running();}      // 后台那份落完盘没有，说着话、讲着价也问：没存上要早说

// 手柄：日志打开时按键只归日志，原程序读到的是空手柄
static _Atomic unsigned lbHits,lbHeld;_Atomic unsigned lbDown,lbFake;      // lbDown：手里正按着的，不管有没有页开着；lbFake：对账用，装作按着
static _Atomic uint64_t lbTouch,lbTouchAt;
static _Atomic float lbStickY;static _Atomic int lbBack,lbQuit;static _Atomic int lbNext;extern _Atomic int lbGlass;                                 // 点了一下画面，还要当几拍确认键
void lb_levels(void);                                      // score.h
void lb_filter(uint64_t *buttons,int32_t *stick){
    lb_levels();
    static unsigned held;static int locked;
    if(atomic_load(&lbNext)>0){atomic_fetch_sub(&lbNext,1);*buttons|=1;}if(atomic_load(&lbQuit)>0){atomic_fetch_sub(&lbQuit,1);if(!atomic_load(&lbOpen))*buttons|=2;}*buttons|=atomic_load(&lbFake);unsigned b=(unsigned)*buttons;
    if(b>>16&15){static const unsigned d[4]={1u<<12,1u<<13,1u<<14,1u<<15};for(int i=0;i<4;i++)if(b>>(16+i)&1)b|=d[i];}
    if(atomic_load(&lbOpen)||atomic_load(&lbPainting)){atomic_fetch_or(&lbHits,b&~held);locked=1;}      // 正在画、还没翻开的那几帧，按键也归它
    held=b;atomic_store(&lbDown,b);if(!(b&4)&&!(atomic_load(&lbPen)>>63))atomic_store(&lbTaleLift,0);atomic_store(&lbHeld,atomic_load(&lbOpen)?b:0);atomic_store(&lbStickY,atomic_load(&lbOpen)?stick[3]/(float)DM_STICK_MAX:0);
    if(locked){if(!atomic_load(&lbOpen)&&!b)locked=0;*buttons=0;for(int i=0;i<4;i++)stick[i]=0;}   // 关闭时要松手，才把手柄交还
}
_Atomic uint64_t lbPen;unsigned lb_held(void){return atomic_load(&lbHeld);}
// 手指在整页上做什么。默认一按下就算点中，和鼠标一样；从左边缘往右滑是返回，每页都有。
// 页面开了 lb_gesture 的：1 竖着拖是滚列表，2 横着甩是上一页、下一页。开了的页要等手指抬起、又没怎么动过，才算点了一下
extern const Screen *shell_screen(void);
static _Atomic int lbGest,lbRow=68,lbRolled;
static LBMap lbMap={.grow=1};static pthread_mutex_t lbMapLock=PTHREAD_MUTEX_INITIALIZER;static _Atomic float lbMapEdge;static _Atomic int lbLet;
void lb_gesture(int kinds,int row){atomic_store(&lbRow,row>8?row:68);const int was=atomic_exchange(&lbGest,kinds);if((was^kinds)&~4)atomic_store(&lbRolled,0);if(!(was&kinds&8)){pthread_mutex_lock(&lbMapLock);lbMap=(LBMap){.grow=1};pthread_mutex_unlock(&lbMapLock);}}      // 可以每一圈都说一遍
int lb_rolled(void){return atomic_exchange(&lbRolled,0);}   // 列表该往下走几行，负数往上
void lb_roll(int rows){atomic_fetch_add(&lbRolled,rows);}    // 滚轮
void lb_map_room(float right){atomic_store(&lbMapEdge,right);}
int lb_map_over(float x){return atomic_load(&lbOpen)&&atomic_load(&lbGest)&8&&x<atomic_load(&lbMapEdge);}
void lb_map_grow(float by,float x,float y){pthread_mutex_lock(&lbMapLock);lbMap.grow*=by;lbMap.x=x;lbMap.y=y;pthread_mutex_unlock(&lbMapLock);}
void lb_map_drag(float dx,float dy){pthread_mutex_lock(&lbMapLock);lbMap.dx+=dx;lbMap.dy+=dy;pthread_mutex_unlock(&lbMapLock);}
int lb_map_take(LBMap *to){
    static uint64_t last;const uint64_t t=now_ns();const float dt=fminf(.05f,(t-last)/1e9f),y=atomic_load(&lbStickY);last=t;pthread_mutex_lock(&lbMapLock);*to=lbMap;lbMap=(LBMap){.grow=1};pthread_mutex_unlock(&lbMapLock);
    if(fabsf(y)>.2f){if(to->grow==1)to->x=-1;to->grow*=CHART_STICK(y,dt);}return to->grow!=1||to->dx!=0||to->dy!=0;
}
static _Atomic int lbUsed;void lb_spent(void){atomic_store(&lbUsed,1);}
void lb_let(void){atomic_store(&lbLet,1);}
int lb_holds(void){static int leak=-1;if(leak<0)leak=getenv("TOUCH_LEAK")!=NULL;return !leak&&(atomic_load(&lbOpen)||atomic_load(&lbPainting));}      // TOUCH_LEAK：走查用，放开这一道，看 lb_pump 的兜底接不接得住
int lb_touch(float x,float y,int down){
    static uint64_t at;if(down)at=(uint64_t)(x*65535)<<16|(uint64_t)(y*65535);atomic_store(&lbPen,at|(uint64_t)(down!=0)<<63);
    static int was;const int hit=down&&!was,off=was&&!down;was=down;static float x0,y0,y1,xl,yl;static int way,map;      // way：0 还没定 1 滚着 2 这一下已经用掉了 3 拖着图；map：起手在图上。有图的页，从哪儿起手都拖得动它，起手在纸上、竖着拖才是滚纸上那一列
    if(!atomic_load(&lbOpen)&&atomic_load(&lbPainting)){way=2;return 1;}      // 页正画着、还没翻开：点一下也归它，不许漏给底下的原程序。漏过去会在这家店里头又套开一家，里头那家合上时把“有页开着”清掉，外头那家再也等不到按键（内测 某位玩家：广场出不来，机器越慢越容易中）
    if(!atomic_load(&lbOpen)){way=2;if(hit&&atomic_load(&lbGlass)==2)atomic_store(&lbNext,5);return 0;}   // 海上说话：点画面任何地方翻下一句
    const Screen *s=shell_screen();const float W=s->w,H=s->h,pt=s->tap>0?s->tap/44:1;const int can=atomic_load(&lbGest);   // 都换成画布单位；pt 是一点有多长
    if(hit){x0=xl=x*W;y0=y1=yl=y*H;way=0;atomic_store(&lbUsed,0);map=can&8&&x<atomic_load(&lbMapEdge);atomic_store(&lbLet,0);if(!can&&x0>fmaxf(30*pt,s->left*.7f)){way=2;atomic_store(&lbTouchAt,mach_absolute_time());atomic_store(&lbTouch,(uint64_t)1<<63|at);}return 1;}
    if(atomic_load(&lbUsed))way=2;
    if(down&&way!=2){const float dx=x*W-x0,dy=y*H-y0,ax=fabsf(dx),ay=fabsf(dy);
        if(!way&&!(can&4)&&x0<=fmaxf(30*pt,s->left*.7f)&&dx>56*pt&&ax>1.5f*ay){way=2;atomic_fetch_or(&lbHits,2);}
        else if(!way&&can&2&&ax>70*pt&&ax>1.7f*ay){way=2;atomic_fetch_or(&lbHits,dx<0?128:64);}
        else if(!way&&can&1&&!map&&ay>12*pt&&ay>ax)way=1;
        else if(!way&&can&8&&hypotf(dx,dy)>12*pt&&(map||!(can&1)||ax>=ay)&&(can&4||x0>fmaxf(30*pt,s->left*.7f)))way=3;
        if(way==3){if(!map){pthread_mutex_lock(&lbMapLock);lbMap.side=1;pthread_mutex_unlock(&lbMapLock);}lb_map_drag(x-xl/W,y-yl/H);xl=x*W;yl=y*H;}
        if(way==1){const float row=atomic_load(&lbRow);const int n=(int)((y1-y*H)/row);if(n){y1-=n*row;atomic_fetch_add(&lbRolled,n);}}
    }
    if(off&&!way&&!atomic_load(&lbLet)&&hypotf((at>>16&0xffff)/65535.f*W-x0,(at&0xffff)/65535.f*H-y0)<14*pt){atomic_store(&lbTouchAt,mach_absolute_time());atomic_store(&lbTouch,(uint64_t)1<<63|(uint64_t)(x0/W*65535)<<16|(uint64_t)(y0/H*65535));}
    return 1;
}
// 鼠标右键：退一层。翻开着页，就是这一页的返回；广场没有页，是原程序自己的“离开广场”；街上、剧情、标题没有返回，不动。lbBack：等着这一页来取；lbQuit：还要给原程序当几拍返回键
_Atomic int lbStroll;static void (*oldStroll)(void*,int);static void stroll(void *scene,int what){lbStroll++;LOG("[遗迹] 看过了，又走进第 %d 种",what);oldStroll(scene,what);lbStroll--;}      // 原函数 b3740：看过的遗迹、教堂、城门再走进去，只有掌故一两句话。这时右键能翻话（say.h）；日子碰巧对上、先问一句是或否的，右键就是“否”（内测 某位玩家）
void lb_back(void){LBPlaza z;if(atomic_load(&lbOpen))atomic_store(&lbBack,1);else if(!atomic_load(&lbPainting)&&!atomic_load(&lbGlass)&&lb_plaza(&z)&&!z.talk)atomic_store(&lbQuit,5);}
unsigned lb_pad(void){return lb_pad_as(2);}
unsigned lb_pad_as(unsigned back){                         // 方向键按住会连动。back：右键在这一页算哪个键，0 是这一页没有返回（确定、返回都是“接着往下”的那种）
    static unsigned last;static int n;unsigned hit=atomic_exchange(&lbHits,0)|(atomic_exchange(&lbBack,0)?back:0),d=atomic_load(&lbHeld)&0xf000;
    if(d&&d==last){if(++n>12&&n%3==0)hit|=d;}else n=0;
    last=d;return hit;
}
void lb_untap(float x,float y){atomic_store(&lbTouch,(uint64_t)1<<63|(uint64_t)(x*65535)<<16|(uint64_t)(y*65535));}   // 这一下没用掉，留给下一页
uint64_t lb_tap_at(void){return atomic_load(&lbTouchAt);}
int lb_tap(float *x,float *y){uint64_t t=atomic_exchange(&lbTouch,0);if(!t)return 0;*x=(t>>16&0xffff)/65535.f;*y=(t&0xffff)/65535.f;return 1;}

void lb_sound(int id){uint8_t *bank=*AT(uint8_t**,0x549900);if(!bank[100])CALL(void,0x130430,float,void*,int,int,int)(0,bank,id,2,1);}
static int tOn,pOn,hOn,yPass;static int hallTalk(int64_t,uint8_t*,const char*,void*,int*),hallMenu(LBMenu*),hEntry(void),hallItem(int*,int,int*,int);static int64_t hallPurse(int64_t,int64_t);static void hallNight(void);static int courtMenu(LBMenu*),courtItem(void),courtTalk(int64_t,uint8_t*,const char*,void*,int*);static int64_t courtPurse(int64_t,int64_t);static int under(uint32_t,uint32_t),tavernMenu(LBMenu*),tavernPick(LBMenu*),tavernTalk(int64_t,uint8_t*,const char*,void*,int*);
static int fOn,slotSure,crewSure,askSide=-1;static int funcMenu(const LBMenu*);static uint8_t *person(int);static int hero(void);
#include "../../play/crest/shelf.h"
#include "../../play/tavern/love.h"
#include "../../play/casino/book.h"
#include "../../play/lantern/lamp.h"
#include "village.h"
#include "../../play/landmark/wonderbook.h"
#include "../../play/cheat/book.h"
#include "course.h"
#include "heard.h"
static int64_t gemSale(int64_t);static void gemPort(void);static uint64_t *ledgerGold(void);      // play/casino/gemwork.h
// 原程序写第几格（71b30）、读第几格（73890，格号在 +80）：纹章跟着一起
static void craft_slot_saved(int),craft_slot_loaded(int),craft_slot_none(void);static int lampShipNo(void *o);static int craftSeat(int id);static void craftSlip(SlipAsk *q,int id);      // play/shells/craft.h
static void keel_slot_saved(int),keel_slot_loaded(int),keel_slot_none(void);      // play/shells/door.h
#include "../../play/shells/orders.h"
#include "owed.h"
#include "duels.h"
#include "scraps.h"
static void saveMark(void);static void (*oldStore)(int);static void proof_slot_none(void),proof_slot_saved(int),proof_slot_loaded(int);static void slotStore(int slot){saveMark();proof_slot_saved(slot);crest_slot_saved(slot);love_slot_saved(slot);casino_slot_saved(slot);lamp_slot_saved(slot);keel_slot_saved(slot);order_slot_saved(slot);craft_slot_saved(slot);owed_slot_saved(slot);siteSaved(slot);villSaved(slot);wonder_slot_saved(slot);cheat_slot_saved(slot);course_slot_saved(slot);mine_slot_saved(slot);heard_slot_saved(slot);duel_slot_saved(slot);scrap_slot_saved(slot);oldStore(slot);}
static int fetching;static void hpLoaded(void);static void strayHome(void);static void lampSwapped(void);static void rosterStranded(void);static void beastStale(void);static int64_t (*oldFetch)(uint8_t*);static int rosterOut;static int portSlot,portToo,portKin;      // portToo：下一回自动存，连“上次进港时”一起写。另开一局没靠过港，头一份就算
static void taleBackfill(void);static int64_t slotFetch(uint8_t *stage){rosterOut=0;portToo=0;if(portSlot)portSlot=0,*(int*)(stage+0x80)=52;portKin=*(int*)(stage+0x80)>=50;crest_slot_loaded(*(int*)(stage+0x80));love_slot_loaded(*(int*)(stage+0x80));casino_slot_loaded(*(int*)(stage+0x80));lamp_slot_loaded(*(int*)(stage+0x80));keel_slot_loaded(*(int*)(stage+0x80));order_slot_loaded(*(int*)(stage+0x80));craft_slot_loaded(*(int*)(stage+0x80));owed_slot_loaded(*(int*)(stage+0x80));siteLoaded(*(int*)(stage+0x80));villLoaded(*(int*)(stage+0x80));wonder_slot_loaded(*(int*)(stage+0x80));cheat_slot_loaded(*(int*)(stage+0x80));fetching=1;const int64_t r=oldFetch(stage);fetching=0;hpLoaded();strayHome();lampSwapped();rosterStranded();beastStale();proof_slot_loaded(*(int*)(stage+0x80));course_slot_loaded(*(int*)(stage+0x80));mine_slot_loaded(*(int*)(stage+0x80));heard_slot_loaded(*(int*)(stage+0x80));taleBackfill();duel_slot_loaded(*(int*)(stage+0x80));scrap_slot_loaded(*(int*)(stage+0x80));return r;}      // 末两本放在后头：读档的半路上原程序把世界清过一遍
#include "merge.h"
static int titleMenu(LBMenu*);static int uttering,mooring,utter(void**,int,uint8_t*,const char*);   // 正要问话：菜单画在那张纸上。mooring：停在我们加的站，菜单是 watch.h 的 station 开的
static int menu(void **d){
    // 沿调用链找是谁开的菜单，定标题
    static const struct{uint32_t lo,hi;const char *title;}W[]={{0x9b420,0x9c140,"计划"},{0x9c140,0x9c4b0,"酒馆"},{0x9e010,0x9e5d0,"舰队编组"},{0x9f160,0x9f800,"外交"},{0xa31c0,0xa45b0,"接受委托"},{0xa45b0,0xa4920,"同业公会"},
        {0xa51b0,0xa5700,"住几天"},{0xa6cd0,0xa7290,"旅馆"},{0xa8580,0xa8ae0,"王宫"},{0xb26a0,0xb33a0,"出海"},{0xb33a0,0xb3900,"码头"},{0xd12d0,0xd1c80,"靠港"},{0x106790,0x107400,"舰队命令"},
        {0x158530,0x159000,"交易所"},{0x76520,0x76900,"选项"},{0x76900,0x76d00,"功能"},{0xb6ce0,0xb7030,"造船厂"}};
    static LBMenu m;memset(&m,0,sizeof m);int k=0;
    for(uint64_t *f=__builtin_frame_address(0);f&&!((uintptr_t)f&7)&&k<24;f=(uint64_t*)f[0],k++){
        uint64_t a=f[1]-(uint64_t)lbBase;
        if((a>=0x8f3f0&&a<0x8f600)||(a>=0x8f900&&a<0x8fae0))m.talk=1;
        for(int i=0;i<(int)(sizeof W/sizeof*W)&&!m.title&&k<4;i++)if(a>=W[i].lo&&a<W[i].hi)m.title=W[i].title;
        if((uint64_t*)f[0]<=f)break;
    }
    if(uttering){m.talk=1;uttering=0;}if(mooring)m.title="靠港";
    int n=VT(int,d,0,void*)(d);
    for(int i=0;i<n&&m.n<64;i++)if(VT(int,d,2,void*,int)(d,i)&255&&strcmp(VT(const char*,d,1,void*,int)(d,i),"\xd4\xda\xcf\xdf\xcb\xb5\xc3\xf7\xca\xe9")){m.item[m.n].id=i;m.item[m.n].on=VT(int,d,3,void*,int)(d,i)&255;cp(m.item[m.n].text,128,VT(const char*,d,1,void*,int)(d,i));m.n++;}
    if(!m.n)return -1;                                    // 「在线说明书」只会打开厂商网页，标题和功能里都不列（作者 定）
    int64_t c=-1;m.cancel=(VT(int,d,7,void*,int64_t,int64_t*)(d,0,&c)&255)?(int)c:-1;
    m.dim=VT(int,d,9,void*)(d)&255;int at=d[1]?((int*)d[1])[1]:0;m.at=-1;
    m.mid=m.dim||m.talk||*AT(int*,0x374f7b0+0x88)!=1||*(uint8_t**)d==lbBase+0x4b34f0;   // 标题画面与剧情选项
    for(int i=0;i<m.n;i++)if(m.item[i].on&&(m.at<0||m.item[i].id==at))m.at=i;
    if(m.at<0)m.at=0;
    if(under(0x73c20,0x74260)&&m.item[0].id==0)return titleMenu(&m);
    if(m.dim||m.talk)m.title=NULL;                        // 是/否由下方对话框说明
    if(pOn&&!yPass&&!m.talk)return courtMenu(&m);if(hOn&&!yPass&&!m.talk&&!hEntry())return hallMenu(&m);
    if(tOn&&!yPass&&!under(0x9c4d8,0x9c4dc)&&!m.talk)return m.title&&!strcmp(m.title,"酒馆")?tavernMenu(&m):tavernPick(&m);
    if(m.title&&!strcmp(m.title,"功能"))return funcMenu(&m);
    static int own;m.side=m.talk?askSide:-1;m.own=own;       // 剧情多选：借原来的对话框，头像换成主角，几句话由他开口
    if(!own&&!m.talk&&*(uint8_t**)d==lbBase+0x4b34f0&&m.n<5){own=1;askSide=0;const int r=utter(d,0,person(hero()),"");own=0;return r;}own=0;
    int r=logbook_menu(&m);LOG("[菜单] %s %d 项 → %d",m.title?m.title:"",m.n,r);return r;
}
static int askMenu(void *d){uttering=1;return menu(d);}
static unsigned picWhat(uint8_t *s);static int onArt(void){uint8_t *scene=*AT(uint8_t**,0x5496f8),*d=scene?*(uint8_t**)(scene+0xd8):NULL;return d&&picWhat(d)==(LB_STORY<<8|1);}   // 剧情的画布上铺着一张有人的插图
static int facing(uint8_t *who);                            // 小游戏的画面里，他就坐在对面
static void gbk(char *d,size_t n,const char *u);            // watch.h
_Atomic int lbMing;                                         // 眼下这座城：1 中国的，街上的招牌和名牌换那一套；2 朝鲜的，只有衙门那一块换（towns/host/watch.inc）
static int hpLike(int town);static int ming(int town){const int c=town>=0&&town<0x61?CALL(uint8_t*,0x179480,int)(hpLike(town))[0x39]:0;return c==16?1:c==17?2:0;}      // 1 中国，2 朝鲜：两样都是县令坐堂，都叫衙门
static uint8_t *mingLord(uint8_t *who,int *bust){           // 原版中国、朝鲜的王宫里坐的是县令，总督府里却是个洋总督：换成县令。中国的用我们画的那位，朝鲜的（釜山）和汉城同一位
    const int town=CALL(int,0x14ef40,void)();if(!who||who[0x30]!=152||!ming(town))return who;uint8_t *k=CALL(uint8_t*,0x1495d0,void*,int)(TOWN(town),6);if(!k)return who;*bust=ming(town)==1?BUST_YAMEN:k[0x30];return k;
}
static int under(uint32_t lo,uint32_t hi);
static int utter(void **ask,int side,uint8_t *who,const char *s){   // 说一句；ask 不空就等答话，还回选了哪一项
    if(!ask&&under(0x9ae10,0x9b000))villSaid(s);
    int face=who?who[0x30]:-1;who=mingLord(who,&face);LBSay q={.bust=face,.side=side==1||side==3,.art=onArt()||facing(who)};cp(q.who,64,who?CALL(const char*,0xe3ed0,void*)(who):"");const char *e;
    if(!who&&!strncmp(s,"\xa3\xbc",2)&&(e=strstr(s,"\xa3\xbe\n"))&&e-s<60){cp(q.who,e-s-1,s+2);s=e+3;}      // 插图上说话的人已经画在图里，原文把名字写在头一行，挪到纸上写名字的地方
    cp(q.text,512,s);if((e=strstr(s,"\xc7\xeb\xb3\xa2\xca\xd4\xb0\xb4\xcf\xc2\xa3\xd9\xbc\xfc"))){      // 博物学者上船那段的提示：“请尝试按下Ｙ键”。用手指的没有键，手柄照它自己印的字
        char u[120],g[120];const char *k=hand_word(ACT_SIDE);if(*k)snprintf(u,sizeof u,"请尝试按下 %s 键。",k);else strcpy(u,"请点那件宝物的图。");gbk(g,sizeof g,u);snprintf(q.text,512,"%.*s%s",(int)(e-s),s,g);}
    int got=0;logbook_say(&q,ask?askMenu:NULL,ask,&got);if(!ask)mergeSaid(s);return got;
}
#include "brawl.h"
// 广场视图：主循环 aeef0 期间有效。+0x158 店数，+0x130 店铺按钮（+0x98 货物号），+0x58 焦点，焦点 +0x38 是按钮号
// 广场的等待走原程序通用的那个循环 16c530，讲价、答话也走它，另起一层：只有最里头那层正是广场自己，才算停着等人
static uint8_t *waitNow;static uint64_t (*oldWait)(uint8_t*,int64_t);static uint64_t waitIn(uint8_t *o,int64_t v){uint8_t *was=waitNow;waitNow=o;restCome();const uint64_t r=oldWait(o,v);waitNow=was;restCome();return r;}
static uint8_t *volatile plazaView;static void waitBeat(void *m){CALL(void,0x171a00,void*)(m);if(plazaView&&waitNow==plazaView)restBeat();}
static int plazaPort;static void (*oldPlaza)(void*,void*);
static void plaza(void *v,void *scene){
    plazaPort=CALL(int,0x503d0,void*)(CALL(uint8_t*,0x177bd0,void)()+(unsigned)CALL(int,0x5e5a0,void)()*0xd8+8);
    plazaView=v;oldPlaza(v,scene);plazaView=NULL;pass.on=0;
}
unsigned lb_top(void){
    if(!lbBase)return 0;
    uint8_t *m=*AT(uint8_t**,0x5499e0),*top=m?*(uint8_t**)(m+0x58):NULL;return top?(unsigned)(*(uint8_t**)top-lbBase):0;
}
// 城镇主循环 150f10 的控制器：+8 是街景视图（+0x40 正等玩家选，+0x48 选中的项，+0x58 焦点，焦点 +0x38 是项号），+0x40 是所在建筑
#include "games/den.h"
static int facing(uint8_t *who){return who&&atomic_load(&denOn)&&(den.game==DEN_NIM||den.game==DEN_COINS)&&who!=person(hero());}      // 猜硬币、拿硬币的对手画在桌对面，脸印在纸上，不再站出来一个
#include "veil.h"
static uint8_t *volatile townCtl;static uint64_t (*oldStreet)(uint8_t*,uint64_t,uint64_t);
static void hpTest(void),hpLanded(int port);static int hpIdle,aheadTown;static void hallAhead(void);static uint64_t street(uint8_t *c,uint64_t a,uint64_t b){hpTest();gemPort();hallAhead();uint8_t *was=townCtl;townCtl=c;veilOn();uint64_t r=oldStreet(c,a,b);veilOff();townCtl=was;return r;}
// 返回街上的焦点：0～11 是招牌、12～16 是底条，不在街上是 -1。place 是最后去过的建筑，街景就停在它那一处；gone 是选中了一座、正在里面
int lb_street(int *place,int *gone){
    uint8_t *c=townCtl,*v=c?*(uint8_t**)(c+8):NULL;*place=-1;*gone=0;if(!v)return -1;*place=*(int*)(c+0x40);
    if(!v[0x40]){*gone=*(unsigned*)(v+0x48)<12;return -1;}
    uint8_t *f=*(uint8_t**)(v+0x58);return f?*(int*)(f+0x38):-1;
}
int lb_hero(void){return hero();}
static const int stallOrder[5]={1,4,0,2,3};               // 原程序的店位编号 → 从左到右（378 那一格只有第五家店才有）
// 广场进门时现定摆什么：发展度分档定几家（aa2f0），每格什么货由 aaa40 照城、日期、发展度算，不掷骰子也不写东西。刚进城先照样问一遍，画面那边好在后台备图
static LBPlaza soonShops;static _Atomic int soonNew;
static void plazaSoon(int town){
    LBPlaza p={.port=town};const int grown=CALL(int,0x146c80,void*,int)(CALL(void*,0x14f030,void)(),0),n=grown<2000?1:grown<3000?2:grown<5000?3:grown<7000?4:5;uint8_t *goods=W(0x1df78);
    for(int j=0;j<5;j++){const int i=stallOrder[j];if(i>=n)continue;const int g=CALL(int,0xaaa40,int,int)(i,grown);if(g<0||g>0x6a)return;p.goods[p.count]=g;p.kind[p.count++]=g<0x6a?goods[g*0x48+0x1c]:-1;}
    atomic_store(&soonNew,0);soonShops=p;atomic_store(&soonNew,1);
}
int lb_plaza_soon(LBPlaza *p){if(!atomic_load(&soonNew))return 0;*p=soonShops;return atomic_exchange(&soonNew,0);}
int lb_plaza(LBPlaza *p){
    uint8_t *v=plazaView,*top;if(!v)return 0;
    int n=*(int*)(v+0x158);uint8_t *f=*(uint8_t**)(v+0x58);if(n<1||n>5||!f)return 0;
    uint8_t *goods=*AT(uint8_t**,0x549d20)+0x1df78;int id=*(int*)(f+0x38),k=0;memset(p,0,sizeof *p);p->port=plazaPort;p->focus=id==1?5:id==10?8:id==2?9:id==3?10:6;
    for(int i=0;i<2;i++){uint8_t *b=*(uint8_t**)(v+0x160+i*8);if(b&&(b+*(int64_t*)(*(uint8_t**)b-0x20))[0x50])p->errand|=1<<i;}   // 船员里有人能办、又有货时才有
    for(int j=0;j<5;j++){int i=stallOrder[j];if(i>=n)continue;uint8_t *b=*(uint8_t**)(v+0x130+i*8);if(!b)return 0;int g=*(int*)(b+0x98);if(g<0||g>0x6a)return 0;
        p->goods[k]=g;p->kind[k]=g<0x6a?goods[g*0x48+0x1c]:-1;k++;if(id==i+4)p->focus=k==5?7:k;}
    p->count=k;top=*(uint8_t**)(*AT(uint8_t**,0x5499e0)+0x58);p->talk=top&&top!=v;return 1;
}
// ---- 交易 ----
LBTrade tr;static uint8_t *tradeView,*tradeDeal;static int tradeTown;static uint64_t tradeAt;
static void readGood(LBHold *h,const uint8_t *g,int fresh){
    memset(h,0,sizeof *h);h->id=g[0];if(h->id>=NOGOODS)return;
    uint8_t *t=W(0x1df80)+h->id*0x48;cp(h->name,sizeof h->name,VT(const char*,t,2,void*)(t));cp(h->kindName,sizeof h->kindName,CALL(const char*,0x165e70,unsigned)(t[0x14]));
    h->grade=g[1];h->fresh=fresh;h->cost=*(int64_t*)(g+8);h->price=fresh?h->cost:CALL(int64_t,0x156d30,unsigned,int,int)(tradeTown,h->id,h->grade);
}
// 卖了就评得上黄金航线的货（内测 某位玩家）。评不评由原函数 167690 说：有进价、有产地、这样货还没评过、卖价到进价的五倍。它在成交以后才看价钱（1550e0 末尾的 157040），
// 那时行情已经给这一笔压低了（1486f0：一类货掉 1 到 13），流行也往前走了一截（148c80），所以照原函数先压一遍再问，问完把城里那几个数还回去。
// 只卖这一舱、船上的全卖掉，两头都评得上才标：玩家怎么凑着卖，标了的都算数
static int tradeAims(const LBHold *h,const uint8_t *g){return CALL(int,0x167690,void*,unsigned,int,uint64_t,uint64_t)(W(0x1df78),h->id,g[2],h->cost,CALL(int64_t,0x156d30,unsigned,int,int)(tradeTown,h->id,h->grade))&255;}
static void tradePress(LBHold *const *h,int n){             // 这几舱一起卖掉，城里的行情和流行变成什么样
    uint8_t *o=TOWN(tradeTown);int kinds[19]={0},vogue[2]={0};int64_t sum[19]={0};for(int i=0;i<n;i++){const int k=(W(0x1df80)+h[i]->id*0x48)[0x14];if(k<19)kinds[k]++,sum[k]+=h[i]->price;for(int j=0;j<2;j++)vogue[j]+=o[0x7c+j*2]==h[i]->id;}
    for(int k=0;k<19;k++)if(kinds[k])CALL(void,0x1486f0,void*,unsigned,int,int64_t)(o,k,kinds[k],sum[k]/kinds[k]);for(int j=1;j>=0;j--)if(vogue[j])CALL(void,0x148c80,void*,uint64_t,int)(o,j,vogue[j]);
}
static void tradeGold(uint8_t *d){
    LBHold *h[25];const uint8_t *raw[25];int n=0;for(int s=0;s<tr.nShips;s++)for(int k=0;k<5;k++){LBHold *q[2]={&tr.ship[s].hold[k],&tr.ship[s].tray[k]};const uint8_t *g[2]={d+0x110+s*0x78+k*0x18,d+0x368+s*0x50+k*0x10};for(int i=0;i<2;i++)if(q[i]->id<NOGOODS&&!q[i]->fresh&&n<25)h[n]=q[i],raw[n++]=g[i];}
    uint8_t *o=TOWN(tradeTown)+0x56,was[42];memcpy(was,o,42);tradePress(h,n);for(int i=0;i<n;i++)h[i]->gold=tradeAims(h[i],raw[i]);memcpy(o,was,42);
    for(int i=0;i<n;i++)if(h[i]->gold){tradePress(h+i,1);h[i]->gold=tradeAims(h[i],raw[i]);memcpy(o,was,42);}
}
void lb_trade_read(void){
    uint8_t *d=tradeDeal,*o=CALL(uint8_t*,0x14f030,void)();memset(&tr,0,sizeof tr);
    tr.buy=*(int64_t*)(d+0x18);tr.sell=*(int64_t*)(d+0x20);tr.bonus=gemSale(tr.sell);tr.gold=lb.gold;cp(tr.town,sizeof tr.town,townName(tradeTown));
    tr.clerk=CALL(int,0xf32e0,void*,int)(W(0x20+0x3a50),3)!=0xec;
    for(int i=0;i<5;i++){
        int *r=(int*)(d+0x4f8+i*16);if(r[1]>=NOGOODS)continue;
        LBWare *w=&tr.ware[tr.nWares++];uint8_t *t=W(0x1df80)+r[1]*0x48;
        w->id=r[1];w->grade=r[2];w->left=r[3];w->price=*(int64_t*)(d+0x70+r[0]*0x20);w->dear=w->price>0&&w->price==*(int64_t*)(d+0x78+r[0]*0x20);      // 这一格旁边记着加倍以后的价，两个数一样就是到那一档了
        w->rate=*(uint16_t*)(o+0x56+t[0x14]*2);w->star=w->grade==1&&w->id==W(0x1df78)[0x1d90];
        cp(w->name,sizeof w->name,VT(const char*,t,2,void*)(t));cp(w->kindName,sizeof w->kindName,CALL(const char*,0x165e70,unsigned)(t[0x14]));
    }
    for(int s=0;s<5;s++){
        uint8_t *b=CALL(uint8_t*,0x4c950,void*)(CALL(uint8_t*,0x177bd0,void)()+(unsigned)meFleet()*0xd8+s*0x10+0x20);if(!b)break;
        LBTradeShip *q=&tr.ship[tr.nShips++];q->type=faceNo(b);cp(q->name,sizeof q->name,VT(const char*,b,3,void*)(b));
        uint8_t *t=CALL(uint8_t*,0x12d6c0,void*)(b);cp(q->typeName,sizeof q->typeName,VT(const char*,t,3,void*)(t));
        q->cargo=CALL(int,0x12da70,void*,int)(b,10);if(q->cargo>5)q->cargo=5;
        for(int k=0;k<5;k++){uint8_t *g=d+0x110+s*0x78+k*0x18;readGood(&q->hold[k],g,g[0x10]!=0);readGood(&q->tray[k],d+0x368+s*0x50+k*0x10,0);}
    }
    if(tr.clerk)tradeGold(d);
}
// 原窗口记着眼下选中的是哪一格（底座 +0x58），那一格上盖着一块忽明忽暗的亮片。每做一笔，格子整批拆掉重搭：不放开，它就指着已经拆掉的格子，下回一碰就停机；
// 光抹成空也不行，亮片没人关，窗口拆了还留在街上闪，贴图被别人占了就成了一块粉的（内测 某位玩家）。所以格子刚搭好、还活着的时候，照原程序挪开光标那样关灯（虚表第 27 个），再放开
static void tradeBlur(void){uint8_t **at=(uint8_t**)(tradeView+*(int64_t*)(*(uint8_t**)tradeView-0x20)+0x58),*w=*at;if(w){*at=NULL;VT(void,w,27,void*,int)(w,0);}}
// 原窗口的零件一建好就会上屏，所以等我们的页面完全盖住了、真要买卖时才建；放对话框出来之前先拆掉
static void tradeOpen(void){
    if(tradeView)return;while(mach_absolute_time()-tradeAt<24000000/4&&lb_pump());
    uint8_t *v=CALL(uint8_t*,0x6efb0,size_t)(0xe00);CALL(void,0x158c30,void*)(v);
    CALL(uint64_t,0x15ddc0,void*,void*,int,int,void*,int64_t,int64_t)(v,tradeDeal,tradeTown,0x17,lbBase+0x41e880,-1,0);tradeView=v;tradeBlur();
}
static void tradeShut(void){uint8_t *v=tradeView;if(!v)return;tradeView=NULL;VT(void,v,5,void*)(v);VT(void,v,1,void*)(v);}
static void tradeCmd(int c){
    tradeOpen();
    CALL(void,0x15c980,void*,int64_t,uint64_t)(tradeView,0,c);tradeBlur();
}
void lb_trade_do(int ship,int cmd){tradeCmd(ship);tradeCmd(cmd);lb_trade_read();}
void lb_trade_reset(void){tradeOpen();CALL(void,0x15c6f0,void*,int)(tradeView,0);tradeBlur();lb_trade_read();}
static void hwBefore(void),hwAfter(void);                 // play/homeport/roads.h
int lb_trade_close(int deal){                             // 与原按钮“决定 / 取消”做的事相同
    if(!deal){if(tradeView)CALL(void,0x15c6f0,void*,int)(tradeView,1);tradeShut();atomic_store(&lbOpen,0);return 1;}
    const int64_t sold=tr.sell;tradeShut();atomic_store(&lbOpen,0);
    hwBefore();const int more_=CALL(int,0x1550e0,void*)(tradeDeal)&255;hwAfter();
    if(!more_||!running()){const int64_t more=running()?gemSale(sold):0;if(more){*ledgerGold()+=more;LOG("[珍宝] 金块：卖出 %lld，多得 %lld",(long long)sold,(long long)more);}return 1;}      // 成交了返回 0，没谈拢返回 1
    lb_read();lb_trade_read();tradeAt=mach_absolute_time();return 0;
}
static int hpHaggle;static void hpDeal(void),hpAims(void);               // 走查替玩家买卖：swaptest.h 的 haggle
static void trade(void *deal){                            // 原函数 1572d0：建窗口、等按钮、拆窗口
    lb_read();CALL(void,0x154650,void*)(deal);
    if(CALL(int,0x1573e0,void)()&255)CALL(void,0x902e0,int,void*)(3,*AT(void**,0x54af38));
    tradeTown=CALL(int,0x14ef40,void)();tradeDeal=deal;tradeAt=mach_absolute_time();lb_trade_read();if(hpHaggle==5)hpAims();else if(hpHaggle)hpDeal();else logbook_trade();tradeShut();tradeDeal=NULL;
}
static int meHouse(void);static int noOne(void);static void lay(uint8_t *f,const int *id);static void flagshipMine(uint8_t *f);
#define FORCE CALL(uint8_t*,0x177bd0,void)()
#define POSTS (FORCE+0x3a50)
static void mastsOf(int *m,uint8_t *o){for(int i=0;i<3;i++){static const int part[]={0x12d940,0x12d970,0x12d9a0,0x12d9d0};m[i]=0;if(CALL(int,0x12d940,void*,unsigned)(o,i)&255)for(int j=0;j<4;j++)m[i]|=((CALL(int,part[j],void*,unsigned)(o,i)&255)!=0)<<j;}}
static int rfLegend,rfKeel;      // play/shells/door.h：是哪副船壳；正在改造的是哪艘终极船、哪种新船
static void slipOf(SlipAsk *q,uint8_t *o,int figure){memset(q,0,sizeof *q);q->type=VT(int,o,4,void*)(o);q->gun=VT(int,o,9,void*)(o);q->banks=CALL(int,0x12da70,void*,int)(o,8);q->flags=(VT(int,o,7,void*)(o)&0xffff)|shellBits(shellNo(o));q->figure=figure;mastsOf(q->mast,o);}   // 船台上照这样画
#include "../../play/casino/gemwork.h"
#include "ledger.h"
#include "../../play/cheat/rules.h"
#include "../../play/homeport/swap.h"
#include <signal.h>
static void slotRead(LBSlot *q,const uint8_t *h,int slot){      // 一格的抬头
    q->slot=slot;q->used=1;q->cheat=cheat_slot_used(slot);q->hero=*(int*)(h+0x20);q->power=*(int*)(h+0x28);q->level=*(int*)(h+0x70);q->when=*(int64_t*)(h+0x78);cp(q->name,64,(char*)h+0x30);cp(q->family,64,(char*)h+0x58);
    const int town=*(uint16_t*)(h+0x2e),sea=*(uint16_t*)(h+0x2c);if(town<0x61)cp(q->where,48,CALL(const char*,0x17a120,unsigned)(town));else if(sea<7)cp(q->where,48,*CALL(const char**,0x1110d0,unsigned)(sea));      // 与原确认框同一取法：在港写港名，否则写海域
}
// portSlot：选的是“上次进港时”。原函数手里的表只有五十来格，先照“自动存档”那一格报上去，真读的时候（slotFetch）换过来
static void slotDay(LBSlot *q){int64_t d[8]={0};CALL(void,0x1781c0,void*,uint64_t)(d,(uint32_t)topDate);q->year=((int*)d)[2]+1;q->month=((int*)d)[3]+1;q->day=((int*)d)[4]+1;}
static int slots(uint8_t *head,char *used,int n,int load,int64_t parent,int at){   // 原函数 119cb0。载入时头两行是自动存的那两份，它们不在原程序的五十格里
    static LBSlot s[64];static uint8_t now[0x100],port[0x100];(void)parent;const int saving=!(load&255);int own=0;if(n>50)n=50;memset(s,0,sizeof s);
    if(!saving&&!ledgerBoot){if(bookTop(SLOT_NOW,now))slotRead(s+own,now,SLOT_NOW),slotDay(s+own++);if(bookTop(SLOT_PORT,port))slotRead(s+own,port,SLOT_PORT),slotDay(s+own++);}
    for(int i=0;i<n;i++)if(used[i])slotRead(s+own+i,head+i*0x100,i);else s[own+i].slot=i;
    int r;if(ledgerBoot&&!saving)r=ledgerPick(s,n);else{while((r=logbook_slots(s,n+own,saving,saving?at:-1))==-2)logbook_keep(1);char left[50]={0};for(int i=0;i<n+own;i++)if(s[i].slot<50)left[s[i].slot]|=s[i].used;for(int i=0;i<n;i++)if(used[i]&&!left[i])used[i]=0,memset(head+i*0x100,0,0x100);if(r>=0)r=s[r].slot;}      // 页上删掉的，原函数手里那张表也勾掉
    portSlot=r==SLOT_PORT;const uint8_t *top=portSlot?port:now;if(portSlot)r=SLOT_NOW;
    slotSure=r>=0&&!ledgerBoot;
    if(slotSure&&!saving&&logbook_atsea()){                 // 海上存的档：读完船还在海上，和起来时同一条路
        const uint8_t *h=r==SLOT_NOW?top:head+r*0x100;int afloat=*(uint16_t*)(h+0x2e)>=0x61;if(afloat&&r==SLOT_NOW&&!portSlot&&*(int*)(h+0x20)!=4&&bookWhen(SLOT_SAILED)<0&&!course_slot_there(SLOT_NOW))strayed=1,afloat=0;
        ledgerBoot=afloat;if(afloat&&!atomic_load(&lbGlass))logbook_boot();LOG("[存档] 这一格是在%s存的",afloat?"海上":"港里");}
    if(r>=0&&(r!=SLOT_NOW||portSlot)&&!saving&&!fOn&&logbook_atsea()&&!atomic_load(&lbGlass)&&slotSure)keepVoyage();      // 标题里读了别的格
    if(r==SLOT_NOW){used[r]=1;memcpy(head+r*0x100,own?top:head,0x100);}      // 原函数的本地表里没有它，补上才肯认
    if(fOn){if(!saving&&r>=0)fOn=0;atomic_store(&lbOpen,fOn);}LOG("[存档] %s 第 %d 格",saving?"储存":"载入",(portSlot?SLOT_PORT:r)+1);return r;
}
// 回主菜单：问一句要不要存档。1 可以走了，0 不走。没存上就说一声，留在原地
static int leaveAsk(int over,int quit){
    const int to=mineTo(),k=logbook_part(to,over,quit);LOG("[%s] %s，第 %d 格",quit?"退出游戏":"回主菜单",k<0?"不走了":k?"存":"不存",to+1);if(k<1)return !k;
    int slot=to;if(slot<0){static LBSlot s[50];const uint8_t *stage=*AT(uint8_t**,0x549698);memset(s,0,sizeof s);for(int i=0;i<50;i++)if(stage[0x9d+i])slotRead(s+i,stage+0xd8+i*0x100,i);else s[i].slot=i;if((slot=logbook_slots(s,50,1,-1))<0)return 0;}
    if(bookSave(slot)){bookSave(SLOT_NOW);return 1;}saveLost();return 0;
}
// 退出游戏（只有电脑上有，作者 2026-12-27）：同一句问法。存好了、或者不存，才叫外壳照平常那样关；这边空转着等它关
static void leaveGame(int over){if(!leaveAsk(over,1))return;logbook_quit();while(lb_pump());}
static int64_t gemPay(int64_t paid){const int64_t b=gemBack(paid);if(b){*ledgerGold()+=b;LOG("[珍宝] 三兄弟：付 %lld，退回 %lld",(long long)paid,(long long)b);}return paid;}   // 原函数随后照全价扣，先把退的放进钱袋
static void stakePut(int town,int64_t gold);      // play/shells/door.h
static int64_t investIn(int64_t unit,int64_t max,int64_t parent){       // 原函数 169270：出多少钱。签约、军事投资在王宫那一屏定好了几袋，商业投资在交易所那一屏，问到这里照着答
    (void)parent;if(unit<1||max<unit)return 0;if(pOn&&!yPass)return gemPay(courtPurse(unit,max));if(hOn&&!yPass)return gemPay(hallPurse(unit,max));LOG("[RED] 投资：不在王宫也不在交易所，当作没投");return 0;
}
static int64_t invest(int64_t unit,int64_t max,int64_t parent){const int64_t paid=investIn(unit,max,parent);stakePut(CALL(int,0x14ef40,void)(),paid);return paid;}      // 投过资的港，发展到数才卖我们自己那十三条船
// ---- 物价情报 ----
LBMarket mk;static uint8_t *purseOf(void){return CALL(uint8_t*,0x177ca0,void)()+(unsigned)CALL(int,0x659c0,void)()*0x60+8;}
static uint8_t *goodOf(int id){return W(0x1df80)+id*0x48;}
static void marketPorts(void){
    int at=CALL(int,0x503d0,void*)(CALL(uint8_t*,0x177bd0,void)()+(unsigned)meFleet()*0xd8+8)&255,home=hpShop();memset(&mk,0,sizeof mk);mk.town=-1;static int fee[0x61];
    if(home){mk.area=CALL(int,0x147490,void*)(TOWN(at))&255;for(int t=0;t<0x61;t++)fee[t]=CALL(int,0x157560,unsigned,unsigned)(t==at?59:t,at);hpOff();}   // 在大本营里看：路费按家在哪片海算（借来的那座自己按大阪算），再把真江户换回台上看，market 看完换回来
    for(int a=0;a<7;a++)cp(mk.areaName[a],32,*CALL(const char**,0x1110d0,unsigned)(a));
    for(int t=0;t<0x61;t++){
        uint8_t *o=TOWN(t);if(!(CALL(int,0x143410,void*)(o)&1))continue;   // 到过或打听过的城市
        LBPort *p=&mk.port[mk.nPorts++];p->id=t;p->area=CALL(int,0x147490,void*)(o)&255;p->fee=home?fee[t]:CALL(int,0x157560,unsigned,unsigned)(t,at);for(int k=0;k<2;k++){const int g=o[0x7c+k*2];p->hot+=g<0x69&&goodOf(g)[0x16]&1;}p->here=!home&&t==at;cp(p->name,48,townName(t));
        if(p->here)mk.area=p->area;
    }
    if(home){int edo=0,here=-1;for(int i=0;i<mk.nPorts;i++){edo|=mk.port[i].id==at;if(mk.port[i].here)here=mk.port[i].id;}LOG("[物价] 大本营里看：%d 座，江户 %d（%s），在这里 %d，海区 %d",mk.nPorts,edo,townName(at),here,mk.area);}
}
int lb_market_open(int t){
    int fee=-1,*paid=NULL;for(int i=0;i<mk.nPorts;i++)if(mk.port[i].id==t)paid=&mk.port[i].paid,fee=*paid?0:mk.port[i].fee;
    if(fee<0||CALL(int64_t,0x66590,void*)(purseOf())<fee)return 0;
    CALL(void,0x665a0,void*,int64_t)(purseOf(),-(int64_t)fee);lb.gold=CALL(int64_t,0x66590,void*)(purseOf());*paid=1;
    uint8_t *o=TOWN(t);mk.town=t;cp(mk.name,sizeof mk.name,townName(t));cp(mk.mood,sizeof mk.mood,CALL(const char*,0x148ef0,void*)(o));
    unsigned nation=CALL(int,0x143260,void*)(o)&255;uint8_t *land=CALL(uint8_t*,0x177d00,void)()+nation*0xe8+8;   // 0x16 是没有国别
    snprintf(mk.typeName,sizeof mk.typeName,"%s%s%s",CALL(const char*,0x143170,void*)(o),nation==0x16?"":"\xa1\xa4",nation==0x16?"":VT(const char*,land,2,void*)(land));
    mk.dev=CALL(int,0x146c80,void*,int)(o,0);mk.arms=CALL(int,0x146c80,void*,int)(o,1);
    for(int k=0;k<3;k++){uint8_t *s=CALL(uint8_t*,0x146c60,void*,unsigned)(o,k);mk.share[k]=s?s[1]:0;mk.who[k][0]=0;if(s)cp(mk.who[k],64,CALL(const char*,0x657c0,void*)(CALL(uint8_t*,0x177ca0,void)()+s[0]*0x60+8));}
    int stock[5],lv[5];for(int k=0;k<5;k++){stock[k]=CALL(int,0x147a70,void*,int,int)(o,k,0)&255;lv[k]=CALL(int,0x147dd0,void*,int)(o,k)&255;mk.special[k]=CALL(int,0x147a70,void*,int,int)(o,k,1)&255;}
    for(int k=0;k<LB_KINDS;k++){mk.nGood[k]=0;mk.rate[k]=*(uint16_t*)(o+0x56+k*2);cp(mk.kindName[k],24,CALL(const char*,0x165e70,unsigned)(k));cp(mk.when[k],40,CALL(const char*,0x162360,unsigned)(k));}
    for(int g=0;g<0x69;g++){
        uint8_t *q=goodOf(g);int k=q[0x14];if(!(q[0x16]&1)||k>=LB_KINDS||mk.nGood[k]>=12)continue;
        LBQuote *e=&mk.good[k][mk.nGood[k]++];memset(e,0,sizeof *e);e->id=g;cp(e->name,32,VT(const char*,q,2,void*)(q));e->trend=CALL(int,0x148980,void*,unsigned)(o,g)&255;
        for(int j=0;j<5;j++)if(stock[j]==g&&lv[j]<6){                       // 店里有这件：卖价按它的品级；买价按原算法
            e->stock=1;e->sell=CALL(uint64_t,0x1484b0,void*,unsigned,int)(o,g,lv[j]);e->buy=CALL(uint64_t,0x156d30,unsigned,int,int)(t,mk.special[j],lv[j]);
        }
        if(!e->stock)e->buy=CALL(uint64_t,0x1487e0,void*,unsigned,int)(o,g,5);
        for(int s=0;s<lb.nShips;s++)if(!lb.ships[s].group)for(int c=0;c<lb.ships[s].cargo;c++)e->held+=lb.ships[s].goods[c].id==g;
    }
    return 1;
}
static void market(void){                                 // 原函数 1575b0：掌柜一句话 → 地图选城 → 行情窗，反复
    CALL(void,0x8fb60,int64_t,int,int64_t,int64_t)(CALL(int64_t,0x1495d0,void*,int)(CALL(void*,0x14f030,void)(),*(int*)(*AT(uint8_t**,0x549698)+0x18)),0x13,0,0);
    if(!running())return;lb_read();marketPorts();logbook_market();if(hpShop())hpOn();
}
// ---- 人事甲板 ----
LBDeck dk;static int ratRoom[3],nRat,chat[8],nChat;
static uint8_t *flagship(void){return CALL(uint8_t*,0x4c950,void*)(FORCE+meFleet()*0xd8+0x20);}
void lb_own_slip(SlipAsk *to){uint8_t *o=flagship();slipOf(to,o,VT(int,o,10,void*)(o));craftSlip(to,lampShipNo(o));}        // 自己的旗舰，照眼下的装配
static int dutyOf(int slot){uint8_t *s=flagship();return s?VT(int,s,8,void*,int)(s,slot):0x18;}
static int holder(int slot){int w=CALL(int,0xf2640,void*,unsigned)(POSTS,slot)&255;return w>=0xec?-1:w;}
static int slotOf(int who){int s=CALL(int,0xf3d60,void*,unsigned)(POSTS,who);return s==0x20?-1:s;}
static int fits(int slot,int who){return CALL(int,0x29950,void*,unsigned)(person(who),dutyOf(slot))&&(CALL(int,0xf4090,void*,int,unsigned)(POSTS,slot,who)&255);}
static int gather(int kind,int *out){static unsigned a[512],b[512];int n=CALL(int,0xf2920,void*,unsigned,unsigned*,unsigned*)(POSTS,kind,a,b);for(int i=0;i<n;i++)out[i]=a[i];return n;}
static int skillAt(int who,int duty){uint8_t *k=CALL(uint8_t*,0x11ca0,unsigned)(duty);return k&&k[0x10]<10?CALL(int,0xe64c0,void*,int,int)(person(who),k[0x10],duty):0;}
static int dice(int n){return CALL(int,0x8c4e0,int)(n);}
// 船剖面上第 i 间舱摆在哪（0–2 桅下，3 桅顶，4 起一排七间）。底排在原程序里比上头往右错一截（33370：0x1cd，上头 0x15a）；照着剖面图（deck/hull）上画的洞量准，一间一百六
static void cabinPut(int i,int *x,int *y){static const int Y[4]={380,508,636,765};if(i<3)*x=i*0xf7+0x285,*y=0xfe;else if(i==3)*x=0x170,*y=0x8c;else *x=(i-4)%7*160+(i>=25?463:351),*y=Y[(i-4)/7];}
void lb_deck_read(void){
    uint8_t *s=flagship();dk.n=dk.nIdle=0;if(!s)return;
    static const uint8_t special[14]={9,10,11,12,3,4,5,6,7,8,13,14,15,16};int type=VT(int,s,4,void*)(s);
    dk.hull=type>=0x14&&type<0x22?special[type-0x14]:CALL(int,0x12d700,void*)(s)&255;
    cp(dk.name,48,VT(const char*,s,3,void*)(s));uint8_t *t=CALL(uint8_t*,0x12d6c0,void*)(s);cp(dk.typeName,48,VT(const char*,t,3,void*)(t));
    for(int i=0;i<31;i++){
        int d=dutyOf(i);if(d>=0x17)continue;LBRoom *r=&dk.room[dk.n++];r->slot=i;r->duty=d;r->who=holder(i);r->post=CALL(int,0x11d70,unsigned)(d)&255;r->rats=0;
        for(int k=0;k<nRat;k++)r->rats|=ratRoom[k]==i;
        cabinPut(i,&r->x,&r->y);
    }
    int all[512],n=gather(10,all);for(int i=0;i<n&&dk.nIdle<LB_PEOPLE;i++)dk.idle[dk.nIdle++]=all[i];
    for(int k=0;k<4;k++)dk.plan[k]=CALL(int,0xf4c90,void*,unsigned)(POSTS,k)&255;
}
int lb_deck_hands(int slot,LBHand *out,int max){
    int all[512],n=gather(0xf,all),m=0,duty=dutyOf(slot),now=holder(slot);
    for(int i=0;i<n;i++){
        int w=all[i];if(m==max||w==now||!fits(slot,w))continue;int v=skillAt(w,duty),k=m++;
        while(k&&out[k-1].value<v){out[k]=out[k-1];k--;}
        out[k].id=w;out[k].value=v;out[k].from=slotOf(w);out[k].swap=now>=0&&out[k].from>=0&&fits(out[k].from,now);
    }
    return m;
}
int lb_deck_fits(int slot,int who){return holder(slot)!=who&&fits(slot,who);}
int lb_deck_put(int slot,int who){
    int now=holder(slot);void(*wipe)(void*,unsigned)=CALL(void,0xf26b0,void*,unsigned);void(*set)(void*,unsigned,int)=CALL(void,0xf2670,void*,unsigned,int);
    if(who<0){wipe(POSTS,slot);return 1;}
    if(!fits(slot,who))return 0;
    int from=slotOf(who),swap=now>=0&&from>=0&&fits(from,now);
    if(from>=0)wipe(POSTS,from);set(POSTS,slot,who);if(swap)set(POSTS,from,now);
    if(who==0x1b){atomic_store(&lbOpen,0);CALL(void,0x8fb60,void*,int,int64_t,int64_t)(person(who),dutyOf(slot)==0xf?0x639:0x63a,0,0);atomic_store(&lbOpen,1);}   // 这位上岗时原窗口有一句专门的话
    return 1;
}
void lb_deck_plan(int plan){
    if(dk.plan[plan]){CALL(void,0xf5130,void*,unsigned)(POSTS,plan);return;}
    if(plan>2)return;
    static const uint8_t *order;order=lbBase+0x4052d0;int list[513],*who=list+1;         // 以下与原窗口的自动分工逐步相同
    for(int i=0;i<31;i++)CALL(void,0xf26b0,void*,unsigned)(POSTS,i);
    if(CALL(int,0xf4090,void*,int,unsigned)(POSTS,0xe,hero())&255)CALL(void,0xf2670,void*,unsigned,int)(POSTS,0xe,hero());
    int n=gather(8,who);
    for(int k=0;k<25&&n>0;k++){
        int duty=*(int*)(order+plan*4+k*12),slot=CALL(int,0xf3fd0,void*,int)(POSTS,duty),best=-1,top=0;if(slot==0x20)continue;
        for(int j=0;j<n;j++){if(!(CALL(int,0x29950,void*,unsigned)(person(who[j]),duty)&255))continue;uint8_t *q=CALL(uint8_t*,0x11ca0,unsigned)(duty);int v=CALL(int,0xe64c0,void*,int,int)(person(who[j]),q[0x10],duty);if(v>top){top=v;best=j;}}
        if(best>=0&&CALL(int,0xf4090,void*,int,unsigned)(POSTS,slot,who[best])&255){CALL(void,0xf2670,void*,unsigned,int)(POSTS,slot,who[best]);who[best]=who[--n];}
    }
    void(*rest)(int*,int*,int,int)=CALL(void,0x2b270,int*,int*,int,int);
    if(n>0){int slot=CALL(int,0xf3fd0,void*,int)(POSTS,0x10);if(slot!=0x20)rest(&n,who,slot,0x10);while(n>0&&(slot=CALL(int,0xf3fd0,void*,int)(POSTS,0xc))!=0x20){int was=n;rest(&n,who,slot,0xc);if(n==was)break;}}
}
void lb_deck_keep(int plan){CALL(void,0xf53f0,void*,unsigned)(POSTS,plan);}
const char *lb_deck_word(int who){
    static char s[512];int in=0;for(int k=0;k<nChat;k++)in|=chat[k]==who;s[0]=0;
    const char *t=CALL(const char*,0x24910,unsigned,int)(who,in?2:0);if(!t)return s;
    char *o=CALL(char*,0x133290,void*)(*AT(void**,0x5496a0));CALL(void,0x90d30,char*,const char*,void*)(o,t,person(who));cp(s,sizeof s,o);return s;
}
static void deck(void){                                   // 原函数 2b040
    if(!flagship())return;lb_read();nRat=nChat=0;
    int now=*(int*)(CALL(uint8_t*,0x177bf0,void)()+0x10);uint8_t *p=POSTS;
    if((unsigned)(now-*(int*)(p+0x2c))>0x3bf&&(unsigned)(now-*(int*)(p+0x130))>0x3bf)for(int i=0;i<8;i++){   // 隔些日子来看，有几个人正说着闲话
        int w=CALL(int,0x15550,unsigned)(*AT(int*,0x3e5ae0+i*4)),s=slotOf(w);if(s<0||dice(3))continue;
        int d=dutyOf(s);if(CALL(int,0xe5cc0,void*)(person(w))>3||(d<0x19&&1u<<d&0x1011000))continue;chat[nChat++]=w;
    }
    *(int*)(p+0x130)=now;
    if(p[0x30]==1){                                       // 船上闹老鼠：每层随机一间，只是样子，不拦派人
        int f=CALL(int,0x12d700,void*)(flagship())&255,s;do s=dice(13)+4;while(dutyOf(s)==0x18);ratRoom[nRat++]=s;
        if(f>0){do s=dice(6)+0x12;while(dutyOf(s)==0x18);ratRoom[nRat++]=s;}
        if(f==2){do s=dice(6)+0x19;while(dutyOf(s)==0x18);ratRoom[nRat++]=s;}
        cp(dk.rats,sizeof dk.rats,CALL(const char*,0x8e9c0,int)(0x6b5));
    }
    lb_deck_read();logbook_deck();
}
// ---- 造船厂改造：原窗口 30c80／2c350。rv 是它的数据区（没有图形对象），M 是改着的船、O 是原船 ----
enum{SPLIT=0xd};                                           // 船匠的岗位
static int smithOff(char name[64]){                       // 船匠的能力满 25，修船、改造都少收能力÷5 这么多个百分点（原函数 b6650、30210，同一个算法）
    const int w=CALL(int,0xf31e0,void*,int)(POSTS,SPLIT),v=w==noOne()?0:CALL(int,0xe4bf0,void*)(person(w));name[0]=0;if(v<25)return 0;cp(name,64,VT(const char*,person(w),8,void*)(person(w)));return v/5;
}
LBRefit rf;static uint8_t rv[0x540] __attribute__((aligned(16))),rfShip[0xa8] __attribute__((aligned(16)));
#define RM rfShip
#define RO (*(uint8_t**)(rv+0x4b8))
#define RCOST (*(int64_t*)(rv+0x4d0))
static int rCell(uint8_t *s,int i){return VT(int,s,8,void*,int)(s,i);}
static int rCount(int k){return CALL(int,0x12da70,void*,int)(RM,k);}
static int rClass(void){return CALL(int,0x12d700,void*)(RM)&255;}
static int rHas(uint8_t *s,int k){return CALL(int,0x12d820,void*,unsigned)(s,k)&255;}
static int rMast(uint8_t *s,int i){return CALL(int,0x12d940,void*,unsigned)(s,i)&255;}
static int rRig(uint8_t *s,int i){return CALL(int,0x12d970,void*,unsigned)(s,i);}      // 0 三角帆 1 横帆
static int rUp(uint8_t *s,int i){return CALL(int,0x12d9a0,void*,unsigned)(s,i)&1;}
static int rSide(uint8_t *s,int i){return CALL(int,0x12d9d0,void*,unsigned)(s,i)&1;}
static void rGear(int k,int on){CALL(void,0x1235d0,void*,unsigned,int)(RM,k,on);}
static int rKnown(void){return CALL(int,0x3ca20,void*,int)(*AT(uint8_t**,0x5496f8)+0x10,0x1e)&255;}   // 第二层装甲的技术
static int rValue(uint8_t *s,int id){                    // 这一处现在是什么
    if(id<3)return rRig(s,id);if(id<31)return rCell(s,id);if(id<RF_SIDE)return rUp(s,id-RF_UP);if(id<RF_GEAR)return rSide(s,id-RF_SIDE);
    if(id==RF_GEAR)return CALL(int,0x12d860,void*)(s);if(id==RF_GEAR+1)return CALL(int,0x12d8e0,void*)(s);if(id<RF_FIGURE)return rHas(s,id-RF_GEAR)?id-RF_GEAR:10;
    if(id==RF_FIGURE)return s==RM?*(int*)(rv+0x4c8):CALL(int,0x1234d0,void*)(s);return VT(int,s,9,void*)(s);
}
static void rPrice(void){CALL(void,0x2edc0,void*)(rv);CALL(void,0x2e940,void*)(rv);}
static const char *gearName(int k){return k==0?"\xb4\xac\xca\xd7\xb7\xab":k==1?"\xb4\xac\xce\xb2\xb7\xab":k==2?"\xd7\xb7\xbc\xd3\xd7\xb0\xbc\xd7\xa3\xb1":k==3?"\xd7\xb7\xbc\xd3\xd7\xb0\xbc\xd7\xa3\xb2":k==6?"\xb4\xac\xca\xd7\xc5\xda":k==7?"\xb4\xac\xce\xb2\xc5\xda":k==8?"\xd7\xb2\xbd\xc7":"";}
static int gearImg(int k){static const int8_t I[9]={21,22,23,24,28,28,25,26,27};return k>=0&&k<9?I[k]:28;}
static const char *cellName(int k){if(k==0x15||k==0x16)return "\xb2\xbb\xbc\xd3\xb8\xc7";uint8_t *p=CALL(uint8_t*,0x11ca0,unsigned)(k);return p?*(const char**)(p+8):"";}
static int cellImg(int k){return k<21?k:28;}
static int cellFree(int slot){int k=rCell(RM,slot);return slot>8&&slot!=14&&slot!=15&&((k>=7&&k<=10)||k==0x15||k==0x16||(k>=12&&k<=20));}
const char *lb_refit_why(int id){
    if(id<3){for(int i=0;i<3;i++)if(i!=id&&rMast(RM,i)&&(rRig(RM,id)?i>id&&rRig(RM,i):i<id&&!rRig(RM,i)))return rRig(RM,id)?"要先把后面那根桅换成大三角帆":"要先把前面那根桅换成横帆";return "";}
    if(id<31){
        int k=rCell(RM,id);if(!cellFree(id))return "这一间不能改";
        if(k==9&&rCount(9)<=1)return "至少要留一间放粮食和水";
        if(k==10&&rCount(10)<=(CALL(int,0x124ea0,void*)(RM)&255))return "货舱里还装着货，卸了才能改";
        return "";
    }
    if(id==RF_GEAR+2&&rHas(RM,2)&&rHas(RM,3))return "要先拆掉外面那层装甲";
    return "";
}
static void rApply(int id,int v){
    int now=rValue(RM,id);if(now==v)return;
    if(id<3){
        if(now)CALL(void,0x1235b0,void*,unsigned,int)(RM,id,0);                          // 改回三角帆时，桅边的斜帆一并取下
        CALL(void,0x123570,void*,unsigned,int)(RM,id,v);
        int t=VT(int,RM,4,void*)(RM);if(t==2&&rRig(RM,0)==1)return;const int *T=AT(int*,0x405810);
        for(int r=0;r<6;r++)if(T[r*2+!v]==t){RM[0x51]=T[r*2+v];break;}
    }else if(id<31){CALL(void,0x123560,void*,unsigned,int)(RM,id,v);if(id==0x18||id==0x1e)rGear(id==0x18?4:5,v!=0x15&&v!=0x16);}
    else if(id<RF_SIDE)CALL(void,0x123590,void*,unsigned,int)(RM,id-RF_UP,v);
    else if(id<RF_GEAR)CALL(void,0x1235b0,void*,unsigned,int)(RM,id-RF_SIDE,v);
    else if(id<RF_FIGURE){if(now!=10)rGear(now,0);if(v!=10)rGear(v,1);}
    else if(id==RF_FIGURE)*(int*)(rv+0x4c8)=v;
    else RM[0x52]=v;
}
int lb_refit_options(int id,LBOption *o,int max){
    int n=0,now=rValue(RM,id),was=rValue(RO,id),shut=*lb_refit_why(id)!=0;
#define OPT(val,pic,nm) {if(n<max){memset(&o[n],0,sizeof *o);o[n].v=(val);o[n].img=(pic);cp(o[n].name,40,(nm));n++;}}   // 外层花括号不能省：前后有 else
    if(id<3){for(int k=0;k<2;k++)if(!shut||k==now)OPT(k,29+k,k?"\xba\xe1\xb7\xab":"\xb4\xf3\xc8\xfd\xbd\xc7\xb7\xab")}
    else if(id<31){
        if(shut)OPT(now,cellImg(now),cellName(now))
        else if(now>=12&&now<=20){int five=*AT(int*,0x374f7b0+0x7c)==5;for(int k=12;k<=20;k++)if(k==now||k==12||(rCount(k)<1&&!(five&&k==18)))OPT(k,cellImg(k),cellName(k))}
        else{for(int k=7;k<=10;k++)if(k==now||CALL(int,0x2f920,void*,int,int)(rv,id,k)&255)OPT(k,cellImg(k),cellName(k)) if(id==0x18||id==0x1e){int k=id==0x18?0x15:0x16;OPT(k,28,cellName(k))}}
    }
    else if(id<RF_SIDE){OPT(0,31,"\xb2\xbb\xb9\xd2")OPT(1,31,"\xc9\xcf\xb7\xab")}
    else if(id<RF_GEAR){OPT(0,32,"\xb2\xbb\xb9\xd2")OPT(1,32,"\xd0\xb1\xb7\xab")}
    else if(id<RF_FIGURE){
        static const int8_t L[4][3]={{0,6,8},{1,7,-1},{2,-1,-1},{3,-1,-1}};int c=rClass(),l=id-RF_GEAR;
        if(!shut)OPT(10,28,"\xb2\xbb\xd7\xb0")
        for(int i=0;i<3&&L[l][i]>=0;i++){int k=L[l][i];if(k!=now&&((k==0&&c==0)||(k==1&&c!=2)))continue;OPT(k,gearImg(k),gearName(k))}
    }
    else if(id==RF_FIGURE){
        static int ids[256];int m=CALL(int,0x2e180,int*)(ids);OPT(NOITEM,28,"\xb2\xbb\xd7\xb0")
        for(int i=0;i<m;i++){static LBItem t;if(ids[i]<0||ids[i]>=LB_ITEMS)continue;readItem(&t,ids[i]);OPT(t.id,200+t.id,t.name)if(n)cp(o[n-1].note,96,t.owner<0&&*t.holder&&t.id!=now?t.holder:"");}
    }
    else{
        int d=CALL(int,0x146c80,void*,int)(CALL(uint8_t*,0x177c60,void)()+CALL(unsigned,0x503d0,void*)(FLEET(meFleet()))*0x88+8,1);
        int m=d<=0?0:d<2000?2:d<3500?3:d<5000?4:d<7000?5:6;
        for(int k=0;k<6;k++)if(k<m||k==now){uint8_t *g=CALL(uint8_t*,0x7c5d0,unsigned)(k);OPT(k,100+k,(const char*)g)if(n)snprintf(o[n-1].note,96,"%d%s",g[0x11],k==1||k==5?"L":"");}
    }
#undef OPT
    uint8_t keep[0xa8];int fig=*(int*)(rv+0x4c8);memcpy(keep,RM,0xa8);int64_t base=0;rApply(id,was);rPrice();base=RCOST;memcpy(RM,keep,0xa8);*(int*)(rv+0x4c8)=fig;
    for(int i=0;i<n;i++){o[i].now=o[i].v==now;o[i].was=o[i].v==was;rApply(id,o[i].v);rPrice();o[i].cost=RCOST-base;memcpy(RM,keep,0xa8);*(int*)(rv+0x4c8)=fig;}
    rPrice();return n;
}
static void rPart(int id,int x,int y,int img,int can,int empty,const char *name){LBPart *p=&rf.part[rf.n++];p->id=id;p->x=x;p->y=y;p->img=img;p->can=can;p->empty=empty;p->changed=rValue(RM,id)!=rValue(RO,id);cp(p->name,40,name);}
static void rRead(void){
    static const uint8_t special[14]={9,10,11,12,3,4,5,6,7,8,13,14,15,16};int type=VT(int,RM,4,void*)(RM);rf.hull=type>=0x14&&type<0x22?special[type-0x14]:rClass();
    uint8_t *t=CALL(uint8_t*,0x12d6c0,void*)(RM);cp(rf.typeName,48,VT(const char*,t,3,void*)(t));cp(rf.name,48,*(const char**)(rv+0x4a8));
    rPrice();rf.was=RCOST;rf.days=rv[0x4d8];rf.smith=rf.was>0&&rf.days?smithOff(rf.smithName):0;rf.cost=rf.was-rf.was*rf.smith/100;      // 动工时原函数 30210 自己扣的就是折后价，这里照样算出来给人看
    rf.n=0;shipFrom(&rf.b,RM);rf.mount=shellNo(RM)?34+shellNo(RM):rf.b.type;{int tough=CALL(int,0x7f820,unsigned)(3);rf.b.durMax+=10*((*(int*)(rv+0x4c8)==tough)-(rf.a.figure==tough));}   // 船首像要动工后才归这条船，耐久那 10 点先替它算上
    for(int i=0;i<3;i++)if(rMast(RM,i)){
        int x=i*0xf7+0x285,y=0xfe,g=rRig(RM,i);rPart(i,x,y,29+g,1,0,g?"\xba\xe1\xb7\xab":"\xb4\xf3\xc8\xfd\xbd\xc7\xb7\xab");
        rPart(RF_UP+i,x,y-0x72,31,1,!rUp(RM,i),"\xc9\xcf\xb7\xab");if(g)rPart(RF_SIDE+i,x-0x72,y,32,1,!rSide(RM,i),"\xd0\xb1\xb7\xab");
    }
    for(int i=3;i<31;i++){
        int k=rCell(RM,i);if(k>=0x17)continue;int no=k==0x15||k==0x16,x,y;cabinPut(i,&x,&y);
        rPart(i,x,y,cellImg(k),cellFree(i),no,no?"\xd7\xb7\xbc\xd3\xb4\xac\xb2\xd5":cellName(k));
    }
    static const short GX[4]={0x170+0x82,1290,1473,1473},GY[4]={0x8c,254,381,507};
    for(int l=0;l<4;l++){
        int v=rValue(RM,RF_GEAR+l);if(l==3&&v==10&&!(rHas(RM,2)&&rKnown()))continue;
        rPart(RF_GEAR+l,GX[l],GY[l],gearImg(v),l!=3||(rHas(RM,2)&&rKnown()),v==10,v==10?(l==0?"\xb4\xac\xca\xd7":l==1?"\xb4\xac\xce\xb2":gearName(l)):gearName(v));
    }
    static int ids[256];int fig=*(int*)(rv+0x4c8),m=CALL(int,0x2e180,int*)(ids);
    if(m>0||fig!=NOITEM){static LBItem t;if(fig!=NOITEM)readItem(&t,fig);rPart(RF_FIGURE,351,380,fig!=NOITEM?200+fig:28,m>0,fig==NOITEM,fig!=NOITEM?t.name:"\xb4\xac\xca\xd7\xcf\xf1");}
    int g=VT(int,RM,9,void*)(RM);rPart(RF_GUN,1473,254,100+g,1,0,g<6?CALL(const char*,0x7c5d0,unsigned)(g):"");
}
void lb_refit_set(int id,int v){rApply(id,v);rRead();}
void lb_refit_slip(int id,int v,SlipAsk *to){uint8_t keep[0xa8];const int fig=*(int*)(rv+0x4c8);memcpy(keep,RM,0xa8);rApply(id,v);const int own=*(int*)(rv+0x4c8);int kind=13;for(int k=0;k<12;k++)if(CALL(int,0x7f820,unsigned)(k)==own)kind=k;slipOf(to,RM,kind);to->crest=1;memcpy(RM,keep,0xa8);*(int*)(rv+0x4c8)=fig;}
void lb_refit_name(void){atomic_store(&lbOpen,0);const int ok=CALL(int,0x141510,void*,int64_t)(rv+0x4a0,0x191);const char *n=*(const char**)(rv+0x4a8);cp(rf.name,48,n);atomic_store(&lbOpen,1);
    if(ok){CALL(void,0x1237e0,void*,const char*)(RO,n);CALL(void,0x1237e0,void*,const char*)(RM,n);cp(rf.a.name,48,n);char s[96];utf8(s,sizeof s,n);LOG("[改造] 船名写好了：%s",s);}}      // 写好就算数，不等动工：名字不要钱，玩家直接离开就丢了（内测 某位玩家）。原函数 1237e0 把名字落到船上
static int craftOf(int id);static void craftStay(void *o);
int lb_refit_done(void){
    const int64_t had=*(int64_t*)ledgerGold();rPrice();if(!yOn)atomic_store(&lbOpen,0);
    if(!(CALL(int,0x30210,void*)(rv)&255)){atomic_store(&lbOpen,1);rRead();return 0;}
    uint8_t *o=RO;const int own=craftOf(lampShipNo(o));CALL(void,0x2e230,void*)(rv);if(own)craftStay(o);if(o==flagship())CALL(void,0x2e890,void*)(rv);
    LOG("[改造] %s：折前 %lld，船匠打 %d%%，费用 %lld，真扣了 %lld，%d 日",rf.typeName,(long long)rf.was,rf.smith,(long long)rf.cost,(long long)(had-*(int64_t*)ledgerGold()),rf.days);return 1;
}
static void nothing(void){}
static void refit(unsigned id){                          // 原函数 30c80
    rfLegend=lamp_which((int)id);rfKeel=keelAt(SHIP(id));
    memset(rv,0,sizeof rv);RO=SHIP(id);*(uint8_t**)(rv+0x4c0)=RM;memcpy(RM,RO,0xa8);*(int*)(rv+0x4c8)=CALL(int,0x1234d0,void*)(RO);
    void *s=rv+0x4a0;CALL(void,0xe670,void*,int,int)(s,0,0);CALL(void,0xe580,void*,int)(s,0x13);CALL(void,0xe740,void*,const char*)(s,VT(const char*,RO,3,void*)(RO));
    if(RO==flagship())for(int i=0;i<31;i++){rv[0x4d9+i*2]=CALL(int,0xf2640,void*,unsigned)(POSTS,i);rv[0x4da+i*2]=rCell(RM,i);}   // 改完按舱室找回原来的人
    lb_read();shipFrom(&rf.a,RO);rRead();LOG("[改造] 打开 %d 处",rf.n);logbook_refit();CALL(void,0xe580,void*,int)(s,0);
}
// ---- 分配水手 ----
static uint8_t crewBuf[0x120];
#define CREWS ((int*)(crewBuf+0xa8))
void lb_crew_auto(int how,LBCrew *c){
    int *d=CREWS;for(int i=0;i<c->n;i++)d[4+i*4]=c->ship[i].crew;
    if(how==0)CALL(void,0x36f50,int*)(d);else if(how==1)CALL(void,0x37270,int*)(d);
    else{int sum=0;for(int i=0;i<c->n;i++)sum+=c->ship[i].need;for(int i=0;i<c->n;i++)d[4+i*4]=sum<=c->total?c->ship[i].need:0;if(sum>c->total)CALL(void,0x36660,int*,int)(d,0);}
    for(int i=0;i<c->n;i++)c->ship[i].crew=d[4+i*4];
}
static int crew(int extra,int64_t parent){                // 原函数 3a240：返回是否真的改了
    lb_read();static LBCrew c;memset(crewBuf,0,sizeof crewBuf);memset(&c,0,sizeof c);int *d=CREWS;CALL(void,0x36480,int*,int)(d,extra);
    c.n=d[0];c.total=d[0x16];c.extra=extra;
    for(int i=0;i<c.n;i++){
        uint8_t *s=*(uint8_t**)(d+2+i*4);c.ship[i].crew=d[4+i*4];c.ship[i].type=faceNo(s);cp(c.ship[i].name,48,VT(const char*,s,3,void*)(s));
        c.ship[i].need=CALL(int,0x12e880,void*)(s);c.ship[i].cap=CALL(int,0x12e960,void*)(s);c.ship[i].bust=-1;
        uint8_t *p=CALL(uint8_t*,0x123410,void*)(CALL(void*,0x12eb50,void*)(s));if(p){c.ship[i].bust=p[0x30];cp(c.ship[i].captain,64,VT(const char*,p,8,void*)(p));}
    }
    for(;;){
        if(!logbook_crew(&c)||!running())return 0;
        for(int i=0;i<c.n;i++)d[4+i*4]=c.ship[i].crew;
        crewSure=1;const int fit=CALL(int,0x39790,void*)(crewBuf)&255;crewSure=0;if(!fit)continue;      // 没人上船：提示照旧。有人没上船：页上写着人数和下场、盖过章了，不再问
        int changed=0;for(int i=0;i<c.n;i++){uint8_t *s=*(uint8_t**)(d+2+i*4);changed|=VT(int,s,12,void*)(s)!=d[4+i*4];VT(void,s,17,void*,int)(s,d[4+i*4]);}
        LOG("[水手] 共 %d，分到 %d 条船",c.total,c.n);return changed;
    }
}
// ---- 航线图 ----
LBChart ch;typedef struct{int64_t x,y;}Spot;
// 眼下在哪座港。f26f0 记的是上一个离开的港，只有刚出港、在海上选港时才是它；人在城里要看舰队自己那格
static int portNow(void){const int p=CALL(int,0x503d0,void*)(FLEET(meFleet()))&255;return p<0x61?p:CALL(int,0xf26f0,void*)(CALL(uint8_t*,0x177bd0,void)()+0x3a50);}
#define HOUSE(i) (CALL(uint8_t*,0x177ca0,void)()+(i)*0x60+8)
static int meHouse(void){return CALL(int,0x659c0,void)();}
static void spotOf(void *o,int slot,float *x,float *y){Spot s=VT(Spot,o,slot,void*)(o);*x=s.x;*y=s.y;}
static unsigned share(uint8_t *town){unsigned m=0;for(int k=0;k<3;k++)if(town[0x19+k*2]&&town[0x18+k*2]<LB_HOUSES)m|=1u<<town[0x18+k*2];return m;}
static int64_t wonderMonthly(void);                       // 过河税每月多少，见 play/landmark/wonder.h
static void readHouse(int i){
    LBHouse *h=&ch.house[i];uint8_t *o=HOUSE(i),*p=CALL(uint8_t*,0x66450,void*)(o);memset(h,0,sizeof *h);h->id=i;h->leader=-1;h->gold=-1;
    cp(h->name,64,CALL(const char*,0x657c0,void*)(o));int base=CALL(int,0x664d0,void*)(o)&255;if(base<0x61)cp(h->base,48,townName(base));if(!p)return;
    h->known=VT(int,p,12,void*)(p)&255?2:CALL(int,0xe6890,void*)(p);h->bust=p[0x30];if(h->known<1&&(CALL(int,0x66670,void*)(o)&255)==meHouse())h->known=1;if(h->known<1)return;      // 归在麾下的，没打过交道也算知道底细：要在这儿分占有率给他们
    for(int a=0;a<7;a++)h->power[a]=CALL(int,0x665f0,void*,unsigned)(o,a)&0xffff;h->total=CALL(int,0x66630,void*)(o);h->fleets=CALL(int,0x633c0,void*,unsigned)(CALL(void*,0x177bd0,void)(),i);      // 一共几支舰队：原版在它根据地的情报页上写成“×几”，同一个函数
    if(h->known>1){h->gold=CALL(int64_t,0x66590,void*)(o);h->leader=CALL(int,0x66420,void*)(o);}
    int me=meHouse(),r=CALL(int,0x667f0,void*,unsigned)(o,me)&255;h->love=i==me?-1:CALL(int,0x671b0,void*,unsigned)(o,me)&255;
    if(i==me)return;
    if((CALL(int,0x66670,void*)(o)&255)==me){h->tie=1;cp(h->tieName,24,(char*)lbBase+0x3ef090);return;}
    h->tie=CALL(int,0x66780,void*)(o)&255?2:r==1?3:r==2?4:5;cp(h->tieName,24,CALL(const char*,0x668e0,void*,unsigned)(o,me));
}
static int seaAt(int64_t x,int64_t y){                      // 海上这一处在哪片海，和海面那张航线图同一份算式
    double r[7][4],port[97][2];signed char home[97];for(int a=0;a<7;a++){const uint8_t *q=CALL(const uint8_t*,0x111180,unsigned)(a);for(int k=0;k<4;k++)r[a][k]=((const int64_t*)(q+8))[k];}
    for(int t=0;t<97;t++){float px,py;spotOf(TOWN(t),8,&px,&py);port[t][0]=px;port[t][1]=py;home[t]=CALL(int,0x147490,void*)(TOWN(t))&255;}return sea_here(x,y,r,port,home);
}
static int seaOfFleet(int f){                               // 一支船队在哪片海。海上翻页时自家那条记录还写着停在上一座港（lb_aboard 前头还原的），所以自家的先看人在不在海上，在就只认船位（内测 某位玩家）
    uint8_t *g=FLEET(f);if((CALL(int,0x503d0,void*)(g)&255)<0x61&&!(f==(int)meFleet()&&atomic_load(&lbGlass)))return CALL(int,0x1064b0,unsigned)(f);return seaAt(*(int64_t*)(g+0x68),*(int64_t*)(g+0x70));
}
// 原版雅典的船停在城南的湾里，我们的泊位在城东北，两处隔着半岛，沿水要绕 41 格：航线表收在那头的七条，末一段改从半岛东边接到泊位（内测 某位玩家）。只改海图上画的这一份，原版的表没动。
// 别的 96 座港，表上的线头沿水离泊位最多 7 格，画出来都在城标底下。水路是 Intel 线量的，见 交接/交付/路过的港.md
static void laneAthens(LBLane *l){
    enum{ATHENS=19,ISTANBUL=22,ALEXANDRIA=25};if(l->t0!=ATHENS&&l->t1!=ATHENS)return;const int far=l->t0==ATHENS?l->t1:l->t0,flip=l->t1==ATHENS;
    static const float gulf[][2]={{1414,357},{1415,354},{1417,354},{1426,361},{1425,367}},north[][2]={{1414,357},{1415,354},{1430,346}},south[][2]={{1414,357},{1415,354},{1417,354},{1432,369}};      // 海图格：出湾往西往南、往伊斯坦布尔、往亚历山大
    const float (*w)[2]=far==ISTANBUL?north:far==ALEXANDRIA?south:gulf;const int m=far==ISTANBUL?3:far==ALEXANDRIA?4:5,drop=far==ISTANBUL?4:far==ALEXANDRIA?3:1;      // drop：表上靠雅典的几个点不要了
    float p[12][2];int n=0;for(int i=0;i<m;i++,n++)p[n][0]=w[i][0]*16,p[n][1]=w[i][1]*16;for(int i=drop;i<l->n;i++,n++)memcpy(p[n],l->p[flip?l->n-1-i:i],sizeof *p);if(n>9)return;
    l->n=n;for(int i=0;i<n;i++)memcpy(l->p[flip?n-1-i:i],p[i],sizeof *p);
}
void lb_chart_read(void){
    memset(&ch,0,sizeof ch);ch.me=meHouse();ch.tired=FLEET(meFleet())[0x79];
    for(int a=0;a<8;a++){const uint8_t *r=CALL(const uint8_t*,0x111180,unsigned)(a);if(!r)continue;cp(ch.areaName[a],32,*(const char**)r);for(int k=0;k<4;k++)ch.rect[a][k]=((const int64_t*)(r+8))[k];if(a<7)memcpy(ch.next[a],r+0x28,32);}
    memcpy(ch.rect[8],(double[4]){33300,2100,49300,14900},32);      // 太平洋，和 instruments.m 的 AREA、界面/海图/制图.py 一致
    ch.here=portNow();ch.start=seaOfFleet(meFleet());
    for(int t=0;t<0x61;t++){
        uint8_t *o=TOWN(t);int big=CALL(int,0x143120,void*)(o)&1;if(!big&&!(CALL(int,0x143410,void*)(o)&1))continue;
        LBMark *m=&ch.port[ch.nPorts++];m->id=t;m->big=big;m->area=CALL(int,0x147490,void*)(o)&255;m->who=share(o);spotOf(o,8,&m->x,&m->y);cp(m->name,48,townName(t));
    }
    void *book=CALL(void*,0x177d60,void)();const uint32_t ask=villAsk();
    for(int i=0;i<24;i++){
        uint8_t *o=CALL(uint8_t*,0x1721b0,void*,unsigned)(book,i);LBSite *s=&ch.site[i];s->known=CALL(int,0x172080,void*)(o)&255;
        if(ask>>i&1){float x,y;spotOf(o,7,&x,&y);villRing(i,x,y,&s->hx,&s->hy);if((s->told=1+(villTold[1]>>i&1))==2)cp(s->name,48,VT(const char*,o,2,void*)(o));}
        if(s->known){spotOf(o,7,&s->x,&s->y);cp(s->name,48,VT(const char*,o,2,void*)(o));continue;}
        for(int k=0;k<2;k++){int64_t p[2],z[2];if(CALL(uint64_t,0x172160,void*,int,int64_t*,int64_t*)(o,k,p,z)&255){s->fog[k][0]=p[0];s->fog[k][1]=p[1];s->fog[k][2]=z[0];s->fog[k][3]=z[1];}}
    }
    for(int i=0;i<200;i++){
        uint8_t *o=CALL(uint8_t*,0x101ef0,unsigned)(i);if(!o||!(CALL(int,0x101f10,void*)(o)&255))continue;
        int a=*(int*)(o+8)&0xffffff,b=*(int*)(o+0x1c)&0xffffff;LBLane *l=&ch.lane[ch.nLanes++];int64_t p[6][2];
        l->n=(int)CALL(uint64_t,0x102150,void*,void*)(o,p);for(int k=0;k<l->n;k++){l->p[k][0]=p[k][0];l->p[k][1]=p[k][1];}
        l->t0=a;l->t1=b;l->a=CALL(int,0x147490,void*)(TOWN(a))&255;l->b=CALL(int,0x147490,void*)(TOWN(b))&255;l->who=share(TOWN(a))&share(TOWN(b));laneAthens(l);
    }
    int port=CALL(int,0x503d0,void*)(FLEET(meFleet()));
    for(int i=0;i<LB_FLEETS;i++){                         // 自己、本商会、麾下总看得见；别家的要在同一座城里，或行踪已被探到
        uint8_t *f=FLEET(i);if(!(VT(int,f,4,void*)(f)&255)||f[0x10]==0xc5)continue;
        int me=CALL(int,0x4d1f0,void*)(f)&255,own=CALL(int,0x4d240,void*)(f)&255,under=CALL(int,0x4d350,void*)(f)&255,seen=0;
        if(f[0x7a]!=6)seen=(f[0x98]&6)||(port!=0x62&&CALL(int,0x503d0,void*)(f)==port);
        if(!me&&!own&&!under&&!seen)continue;
        LBSail *s=&ch.sail[ch.nSails++];s->id=i;s->me=me;s->seen=seen!=0;s->kind=CALL(int,0x4d3f0,void*)(f);if(s->kind==0||s->kind==3||s->kind==4||s->kind==6)cp(s->tie,24,CALL(const char*,0x668e0,void*,unsigned)(HOUSE(CALL(int,0x4d2d0,void*)(f)),ch.me));else if(s->kind==5)cp(s->tie,24,(char*)lbBase+0x3ef090);else if(s->kind==7)cp(s->tie,24,"\xba\xa3\xb5\xc1");s->order=!me&&(own||under);s->info=own;spotOf(f,9,&s->x,&s->y);s->leader=s->bust=-1;
        cp(s->name,64,VT(const char*,f,2,void*)(f));uint8_t *p=CALL(uint8_t*,0x4cf50,void*)(f);if(p){s->leader=f[0x10];s->bust=p[0x30];cp(s->leaderName,96,CALL(const char*,0xe3fb0,void*)(p));}
        int id[100],n=CALL(int,0x4d7a0,void*,int*,int,int)(f,id,0,1);s->n=n;for(int k=0;k<n&&k<5;k++){s->type[k]=faceNo(SHIP(id[k]));cp(s->ship[k],48,VT(const char*,SHIP(id[k]),3,void*)(SHIP(id[k])));}
        if(!me)cp(s->purpose,32,CALL(const char*,0x4fcf0,void*)(f));if(f[0x7b]<0x61)cp(s->to,48,townName(f[0x7b]));
        uint8_t *q=CALL(uint8_t*,0x4d660,void*)(f);if(q){s->cash=1;s->in=*(int64_t*)(q+0x20);s->out=*(int64_t*)(q+0x18);s->put=*(int64_t*)(q+0x28);s->last=((int64_t*)q)[1]-((int64_t*)q)[0]-((int64_t*)q)[2];}      // 前三格是上个月的，月底那句收支报告就是这个数
        if(me){for(int k=0;k<97;k++){const uint8_t *y=TOWN(k);if(y[0x18]==meHouse()&&y[0x19]>=100)s->due+=*(uint16_t*)(y+0x1e)/10;}s->toll=wonderMonthly();}
    }
    for(int i=0;i<LB_HOUSES;i++)readHouse(i);
    for(int a=0;a<7;a++){int id[64],n=CALL(int,0x6cb10,void*,int*,unsigned)(CALL(void*,0x177ca0,void)(),id,a);   // 在这片海有势力的商会，强的在前
        for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(ch.house[id[i]].power[a]<ch.house[id[j]].power[a]||(CALL(int,0x665f0,void*,unsigned)(HOUSE(id[i]),a)&0xffff)<(CALL(int,0x665f0,void*,unsigned)(HOUSE(id[j]),a)&0xffff)){int t=id[i];id[i]=id[j];id[j]=t;}
        for(int i=0;i<n&&i<LB_HOUSES;i++)ch.in[a][ch.nIn[a]++]=id[i];}
}
void lb_town(int t,LBTown *q){
    uint8_t *o=TOWN(t);memset(q,0,sizeof *q);q->id=t;q->known=CALL(int,0x143410,void*)(o)&1;q->big=CALL(int,0x143120,void*)(o)&1;q->sea=CALL(int,0x147490,void*)(o)&255;cp(q->name,48,townName(t));cp(q->mood,24,CALL(const char*,0x148ef0,void*)(o));
    unsigned nation=CALL(int,0x143260,void*)(o)&255;uint8_t *land=CALL(uint8_t*,0x177d00,void)()+nation*0xe8+8;   // 0x16 是没有国别
    snprintf(q->typeName,64,"%s%s%s",CALL(const char*,0x143170,void*)(o),nation==0x16?"":"\xa1\xa4",nation==0x16?"":VT(const char*,land,2,void*)(land));
    q->dev=CALL(int,0x146c80,void*,int)(o,0);q->arms=CALL(int,0x146c80,void*,int)(o,1);
    for(int k=0;k<3;k++){uint8_t *s=CALL(uint8_t*,0x146c60,void*,unsigned)(o,k);q->share[k]=s?s[1]:0;if(!s)continue;cp(q->who[k],64,CALL(const char*,0x657c0,void*)(HOUSE(s[0])));q->tone[k]=s[0]==meHouse()?1:(CALL(int,0x667f0,void*,unsigned)(HOUSE(meHouse()),s[0])&255)==2?2:0;}
    for(int k=0;k<5;k++){int g=q->special[k]=CALL(int,0x147a70,void*,int,int)(o,k,1)&255;if(g>=NOGOODS)continue;uint8_t *w=W(0x1df80)+g*0x48;cp(q->good[k],32,VT(const char*,w,2,void*)(w));cp(q->kind[k],24,CALL(const char*,0x165e70,unsigned)(w[0x14]));q->grade[k]=CALL(int,0x147dd0,void*,int)(o,k);q->star[k]=q->grade[k]==1&&g==W(0x1df78)[0x1d90];}      // 分类、等级：和交易所摆货架（1582a0）同一个原函数。等级 1 最好、5 最差，发展度越高越好
}
// 选城、派不出去、没下命令，原程序各说一句。在船厂里组建舰队时，这些话从前都被船厂那一页收走，海图盖着，玩家一句也看不到：点了“攻击城市”再挑自己有份额的城，图原样弹回来；取消，命令单也原样弹回来，只能强退（内测 某位玩家）。这里自己摊开说
static void orderSay(const char *s){LBSay q={.bust=-1};gbk(q.text,sizeof q.text,s);const int on=atomic_exchange(&lbOpen,0);logbook_say(&q,NULL,NULL,NULL);atomic_store(&lbOpen,on);LOG("[舰队] 说：%s",s);}
static void orderNo(int why,int t){                         // 四种不行，条件照原程序；原文只说“已经签订好合约了”，看不出该怎么办，“与敌人有合约”还说反了
    char at[64],s[400];utf8(at,sizeof at,townName(t));
    snprintf(s,sizeof s,why==0x86?"%s没有我们的份额，舰队派不过去。请挑一座有我们份额的城。":why==0x8a?"%s有我们自己的份额，不能攻打。想让舰队去那里，按取消，改选“警戒”“靠港”或“海域委任”。":why==0x8b?"%s有友好商会的份额，不能攻打。":"%s没有敌对商会的份额，不用攻打。",at);orderSay(s);
}
// 刚组建的舰队，原程序不下命令不放人走（9d7a8 那圈，+7a 还是 0xb 就再问）。取消两回，替玩家让它靠港待命：先这座港，没有份额就挑份额最高的，一座都没有也停在这座港
static void orderRest(uint8_t *f){
    const int house=CALL(int,0x4d2d0,void*)(f);int t=f[0x78]<97?f[0x78]:portNow(),most=t<97?CALL(int,0x144270,void*,unsigned)(TOWN(t),house)&255:0;
    if(!most)for(int i=0;i<97;i++){const int s=TOWN(i)[0x10]&1?CALL(int,0x144270,void*,unsigned)(TOWN(i),house)&255:0;if(s>most)most=s,t=i;}
    CALL(void,0x50120,void*,int,int)(f,3,t);LOG("[舰队] 带队 %d、商会 %d，取消两回，先在 %d 靠港待命，份额 %d",f[0x10],house,t,most);
    char who[96],at[64],s[400];utf8(who,sizeof who,VT(const char*,f,2,void*)(f));utf8(at,sizeof at,townName(t));snprintf(s,sizeof s,"没有下命令，%s先在%s靠港待命。以后点航线图上的这支舰队，就能改命令。",who,at);orderSay(s);
}
static void order(uint64_t fleet,int parent){             // 原函数 106790
    static const int CMD[4]={1,4,3,5};static const char *const ASK[4]={"请选一座有我们份额的城，作为舰队的根据地。","请选一座有我们份额的城，让舰队去那里警戒。","请选一座有我们份额的城，让舰队去那里靠港。","请选要攻打的城。只能挑有敌对商会份额、我们和友好商会都没有份额的。"};(void)parent;uint8_t *f=FLEET(fleet&255);
    int area=seaOfFleet(fleet&255);
    static int balked;const int fresh=f[0x7a]==0xb&&under(0x9d350,0x9dc30);if(!fresh)balked=0;
    if(fresh&&f[0x10]<0xec&&person(f[0x10])[0xc]!=meHouse())LOG("[RED] 新舰队带队的 %d 号记在 %d 号商会名下，归到自家",f[0x10],person(f[0x10])[0xc]),person(f[0x10])[0xc]=meHouse();      // 名单上列的都是自家的人（9d130），这一格要是中途变了，哪座城都派不出去
    static const char *const N[5]={(char*)0x3fc078,(char*)0x3fa243,(char*)0x3e7724,(char*)0x3fc081,0};
    for(;;){
        LBMenu m;memset(&m,0,sizeof m);m.title="舰队命令";m.n=5;m.cancel=4;m.mid=1;for(int i=0;i<4;i++){m.item[i].id=i;m.item[i].on=1;cp(m.item[i].text,128,(char*)lbBase+(size_t)N[i]);}
        m.item[4].id=4;m.item[4].on=1;cp(m.item[4].text,128,"\xc8\xa1\xcf\xfb");
        int c=logbook_menu(&m);if(!running())return;
        if(c<0||c>3){if(fresh&&++balked>1)balked=0,orderRest(f);else if(fresh)orderSay("新舰队要先下一道命令，再挑一座城。再取消一回，就让它在港里待命。");return;}
        for(int at=area,k=0;;k++){                          // 说过一遍的不再说；不行的话，图还停在刚才那片海
            if(!k)orderSay(ASK[c]);if(!running())return;lb_read();lb_chart_read();int t=logbook_chart(at>7?ch.start:at,1);if(!running())return;if(t<0)break;
            uint8_t *o=TOWN(t);int has=CALL(int,0x144270,void*,unsigned)(o,CALL(int,0x4d2d0,void*)(f))&255,mine=CALL(int,0x1442d0,void*)(o)&255,no=0;
            if(CMD[c]!=5)no=has?0:0x86;                   // 警戒、委任、靠港：这支舰队的商会在当地要有份额
            else if(has)no=0x8a;
            else{int foe=0,other=0;for(int k=0;k<3;k++){uint8_t *s=CALL(uint8_t*,0x146c60,void*,unsigned)(o,k);if(!s)continue;if((CALL(int,0x667f0,void*,unsigned)(HOUSE(s[0]),meHouse())&255)==2)foe=1;else other=1;}no=other||mine?0x8b:foe?0:0x8c;}
            if(no){LOG("[舰队] %d 号令 %d 去 %d 不行（%x）：带队 %d，商会 %d，自家 %d，自家份额 %d",(int)fleet,CMD[c],t,no,f[0x10],CALL(int,0x4d2d0,void*)(f),meHouse(),mine);orderNo(no,t);at=CALL(int,0x147490,void*)(TOWN(t))&255;continue;}
            balked=0;CALL(void,0x50120,void*,int,int)(f,CMD[c],t);LOG("[舰队] %d 号改令 %d → 城市 %d",(int)fleet,CMD[c],t);return;
        }
    }
}
void lb_order(int fleet){order(fleet,1);}
static void chart(void){lb_read();lb_chart_read();logbook_chart(ch.start,0);}          // 原函数 106380
static void card(int id,int deck,int64_t layer){          // 原函数 ed200：甲板、舰队、商会里的“提督资讯”
    static LBPerson p;(void)deck;(void)layer;if(id>=0xec)return;int on=atomic_load(&lbOpen);lb_read();readPerson(&p,id);worn(&p);logbook_card(&p);atomic_store(&lbOpen,on);
}
void lb_card(int who){card(who,0,0);}
// ---- 黄金航线、委托、船只、舰队 ----
static LBSpot spotTown(int t){LBSpot s;memset(&s,0,sizeof s);s.id=-1;if(t<0||t>=0x61)return s;s.id=t;s.area=CALL(int,0x147490,void*)(TOWN(t))&255;spotOf(TOWN(t),8,&s.x,&s.y);cp(s.name,48,townName(t));return s;}
static LBSpot loveShoreAt(int k);
static LBSpot spotRoad(int t,int home){if(!home)return spotTown(t);LBSpot s=loveShoreAt(home_site());cp(s.name,48,home_name());const int sea=CALL(int,0x147490,void*)(TOWN(HP_LIKE[home_site()]))&255;if(sea<7){const double *r=ch.rect[sea];if(s.x>r[0]&&s.x<r[2]&&s.y>r[1]&&s.y<r[3])s.area=sea;}return s;}      // 航线的一头：大本营写玩家自己起的名字，箭头从那处岸画起
static LBRoads roadBook;
static void roadsOf(int fresh){                             // fresh：只要刚发现、还没给玩家看过的
    LBRoads *r=&roadBook;memset(r,0,sizeof *r);r->fresh=fresh;lb_read();lb_chart_read();const int shop=hp.on;if(shop)hpOff();      // 正在自己家店里：先换回真江户，不然写着江户的也成了大本营
    for(int i=0;i<0x69;i++){uint8_t *g=goodOf(i);if(fresh?*(int*)(g+0x18)!=1:*(int*)(g+0x18)<4)continue;LBGold *o=&r->g[r->n++];o->id=i;o->from=spotRoad(*(int*)(g+0x20),hwRoad(i,0));o->to=spotRoad(*(int*)(g+0x24),hwRoad(i,1));o->cost=*(int64_t*)(g+0x28);o->sell=*(int64_t*)(g+0x30);o->prize=*(int64_t*)(g+0x38);cp(o->name,32,VT(const char*,g,2,void*)(g));}
    if(shop)hpOn();
}
static void roads(void){roadsOf(0);logbook_roads(&roadBook);}   // 原窗口 121640：评到四星的货都有一条最赚的路
static void roadNew(uint8_t *o){                           // 原函数 1538b0：大字演完，把刚发现的几条一条条给玩家看。看完把条数走满，外面那个循环就收场
    roadsOf(1);if(roadBook.n)logbook_roads(&roadBook);*(int*)(o+0x574)=*(int*)(o+0x578);LOG("[航线] 新发现 %d 条，原程序记的 %d 条",roadBook.n,*(int*)(o+0x578));
}
// 要一封信的两种委托（12 介绍信、13 推荐信），原版只写“得到推荐信”，从来不说信从哪儿来（内测 某位玩家）。怎么换照原函数 1550e0：自己份额到八成的城，在交易所一回卖出当地流行的货，10 舱起给介绍信，16 舱起给推荐信；信在 W(0xbfb0+0x35ac) 低两位，f6830 读
enum{LETTER_SHARE=80,LETTER_SMALL=10,LETTER_BIG=16};
static void letterHow(char *d,size_t n,int big,const char *home){
    char t[400],at[160]="";const int have=CALL(int,0xf6830,void*)(W(0xbfb0+0x3530));int k=0;if(have==1||(!big&&!have)){snprintf(t,sizeof t,"\n%s已经拿到了，回%s的行会交差。",have==1?"推荐信":"介绍信",home);gbk(d,n,t);return;}
    for(int i=0;i<97;i++)if(TOWN(i)[0x10]&1&&(CALL(int,0x1442d0,void*)(TOWN(i))&255)>=LETTER_SHARE&&k++<3){char c[40];utf8(c,sizeof c,townName(i));snprintf(at+strlen(at),sizeof at-strlen(at),"%s%s",k>1?"、":"",c);}
    snprintf(t,sizeof t,"\n找一座自己份额到八成的城，在交易所一回卖出 %d 舱当地流行的货，掌柜就会写。\n流行什么，去广场、酒馆打听。\n%s%s%s。",big?LETTER_BIG:LETTER_SMALL,k?"份额到八成的城：":"眼下还没有份额到八成的城",at,k>3?"等":"");gbk(d,n,t);
}
// 找村庄的委托（11），原版只写“寻找科尔夫”，玩家不知道从哪儿找起（内测 某位玩家）。线索照原函数：a0430 只挑和这座行会同一片海的村庄；世界图上没找到的那些底下留白（24 个里 20 个）；酒馆请全场喝酒的末一句 9ae10，份额过 30 才说，只说离那座城最近、还没找到的一个
static const char *villageSea(int k){static char s[40];utf8(s,sizeof s,*CALL(const char**,0x1110d0,unsigned)(CALL(uint8_t*,0x1721b0,void*,unsigned)(CALL(void*,0x177d60,void)(),k)[0x68]));return s;}
static void villageHow(char *d,size_t n,int k){
    char t[400];snprintf(t,sizeof t,"\n行会把它算在%s这片海，和托事的这座城一样。\n接下以后，航线图上会圈出大概在哪一带，到那儿的岸边找。\n在自己份额过三成的城里请全场喝酒，有时会有人说出一个村庄的经纬度：没找到的里头，离那座城最近的一个。",villageSea(k));gbk(d,n,t);
}
static int dueHush;                                        // duerules.h：只数几件的时候不写日志
static LBQuest *questOf(int accept,int id){                 // 句式与填空照 1007b0
    static LBQuest q;memset(&q,0,sizeof q);uint8_t *o=CALL(uint8_t*,0x177d80,void)()+id*0x18+8;lb_read();lb_chart_read();
    q.accept=accept;q.state=*(uint32_t*)(W(0xbfb0)+0x35ac)>>3&1?2:CALL(int,0xfeca0,void*)(o)==0x45;q.goods=NOGOODS;q.item=NOITEM;q.home=spotTown(o[8]);q.to=spotTown(-1);
    cp(q.name,96,VT(const char*,o,2,void*)(o));q.pay=CALL(int64_t,0x9ff40,void*)(o);
    int k=o[9],to=o[0xf];const char *f=k<14?CALL(const char*,0x8e9c0,int)(0x11a+k+(k>8)):"",*a="",*b="",*c="";
    #define NUMBER(v) CALL(const char*,0x133340,int64_t)(v)
    #define WHO CALL(const char*,0x101d90,unsigned)(o[0x11])
    #define SEA (*CALL(const char**,0x1110d0,unsigned)(CALL(int,0x147490,void*)(TOWN(to))))
    if(k==1||k==2){q.goods=o[0xa];a=NUMBER(*(uint16_t*)(o+0xc));b=VT(const char*,goodOf(o[0xa]),2,void*)(goodOf(o[0xa]));}
    if(k>=7&&k<=9){q.item=o[0xe];a=(const char*)ITEM(q.item)+0x10;if(k>7)q.hand=!accept&&CALL(int,0x7fe90,void*)(ITEM(q.item))&255?2:1;}
    switch(k){
        case 0:a=townName(to);q.to=spotTown(to);break;
        case 2:c=townName(to);q.to=spotTown(to);break;
        case 3:{uint8_t *land=CALL(uint8_t*,0x177d00,void)()+(CALL(int,0x143260,void*)(TOWN(to))&255)*0xe8+8;a=VT(const char*,land,2,void*)(land);b=WHO;}break;
        case 4:a=WHO;b=townName(to);q.to=spotTown(to);break;
        case 5:a=SEA;b=WHO;c=NUMBER(CALL(int64_t,0x101d70,const char*)(b));break;
        case 6:a=SEA;b=WHO;break;
        case 7:b=townName(to);q.to=spotTown(to);break;
        case 8:if(CALL(int,0x7fe90,void*)(ITEM(q.item))&255)f=CALL(const char*,0x8e9c0,int)(0x123);else{b=a;to=ownerOf(q.item).who;a=SEA;}break;
        case 10:a=VT(const char*,person(o[0x11]),2,void*)(person(o[0x11]));if(q.state!=2)cp(q.sea,sizeof q.sea,*CALL(const char**,0x1110d0,unsigned)(CALL(int,0x147490,void*)(TOWN(o[8]))));break;      // 讨伐海盗：是人物表里的提督，不是 WHO 那张名单。接单那一刻原程序放他去攻同一片海的另一座城（a4310 起），往后他会自己换海
        case 11:{uint8_t *p=CALL(uint8_t*,0x1721b0,void*,unsigned)(CALL(void*,0x177d60,void)(),o[0x10]);a=VT(const char*,p,2,void*)(p);}break;
    }
    snprintf(q.text,512,f,a,b,c);if(k==12||k==13){char home[48];utf8(home,48,townName(o[8]));letterHow(q.text+strlen(q.text),512-strlen(q.text),k==13,home);}if(k==11&&q.state!=2)villageHow(q.text+strlen(q.text),512-strlen(q.text),o[0x10]);if(!dueHush)LOG("[委托] 第 %d 件，类型 %d，状态 %d",id,k,q.state);return &q;
}
static int quest(int accept,int id,int64_t z,int64_t layer){(void)z;(void)layer;return logbook_quest(questOf(accept,id));}   // 原函数 101b30
static void shipState(char *d,int id,uint8_t *fleet){      // 原列表右上角那一格：别家舰队只写旗舰归谁；自家的写系留在哪或谁当舰长
    uint8_t *o=SHIP(id),*p=NULL;*d=0;
    if(fleet&&!(CALL(int,0x4d1f0,void*)(fleet)&255)){if(VT(int,o,18,void*)(o)!=fleet[0x20])return;p=CALL(uint8_t*,0x4cf50,void*)(fleet);}
    else if(o[0x54]<0x61){snprintf(d,64,"\xcf\xb5\xc1\xf4 %s",townName(o[0x54]));return;}
    else if((VT(int,o,2,void*)(o)&255)&&*(int16_t*)(o+0x4e)<0){cp(d,64,"\xcd\xcf\xba\xbd\xd6\xd0");return;}
    else p=CALL(uint8_t*,0x123410,void*)(o);
    if(p)cp(d,64,VT(const char*,p,8,void*)(p));
}
typedef struct{int *ids;int n,at;uint8_t *fleet;void *yard;int mode,tab;}ShipArg;
static int ships(ShipArg *a,int choose){
    static LBPick p;memset(&p,0,sizeof p);p.choose=choose;p.buy=a->mode==2;p.n=a->n>LB_SHIPS?LB_SHIPS:a->n;p.at=a->at;int on=atomic_load(&lbOpen);lb_read();
    for(int i=0;i<p.n;i++){int id=a->ids[i];readShip(&p.ship[i],id,0);p.price[i]=-1;
        if(a->yard){int64_t v=VT(int64_t,SHIP(id),5,void*)(SHIP(id));if(a->mode==2)v*=2;CALL(void,0x149410,void*,int64_t*)(a->yard,&v);p.price[i]=v;if(a->mode==2)p.ship[i].crew=0;}else shipState(p.state[i],id,a->fleet);}
    int r=logbook_ships(&p);if(on)atomic_store(&lbOpen,1);LOG("[船只] %d 艘可看，模式 %d → %d",p.n,a->mode,r);return r;
}
static void shipView(ShipArg *a){ships(a,0);}             // 原函数 121430
static int shipPick(ShipArg *a){if(yOn&&(yYes||yPick>=0)){int id=yHull=yPick;yPick=-1;for(int i=0;i<a->n;i++)if(id>=0&&a->ids[i]==id)return i;return -1;}if(yOn&&yard.act==YD_CAPTAIN)return -1;return ships(a,1);}       // 原函数 1212a0
static void fleetPage(int id,int full,int64_t z,int64_t layer){   // 原函数 65600；full 0 时原窗口也没有“变更命令”
    static LBFleet f;(void)z;(void)layer;uint8_t *o=FLEET(id);int on=atomic_load(&lbOpen);
    for(;;){
        lb_read();readFleet(&f,id);int own=CALL(int,0x4d240,void*)(o)&255,under=CALL(int,0x4d350,void*)(o)&255,me=CALL(int,0x4d1f0,void*)(o)&255;
        int go=logbook_fleet(&f,full&&!me&&(own||under));if(!running())return;
        if(go==LF_SHIPS){int ids[100],n=CALL(int,0x4d7a0,void*,int*,int,int)(o,ids,0,1);ShipArg a={ids,n,0,o,NULL,0,0};if(n)ships(&a,0);}
        else if(go==LF_CARD){if(f.leader<0xec)card(f.leader,0,0);}
        else if(go==LF_ORDER)order(id,1);
        else break;
    }
    atomic_store(&lbOpen,on);
}
// ---- 右侧情报牌：原函数照画（城镇层靠它认城市），我们另记一份内容 ----
// 城牌上写的流行。原版一座城最多两样同时流行，各记一个数，从 1 走到 200 散场，没有固定换的日子：
// 起头：每十天随便挑一座开着的城，两成机会（14a410）；或者阿科布带来（4c750）、交易所发现新特产（ab4d0）。往前走：每两天加一回，加几看那座城的文化区，100 以前、以后各一档（148af0）；自己来卖货会一下推过去一截（148c80）。
// 价钱（147ba0）：20 以前不涨，到 100 涨到两倍，再一路落回原价。天数照每回平均加几算，不把自己卖货推的算进去
static int vogueDays(uint8_t *o,int v){
    static const float mean[7]={1,1.5f,2.5f,3,3.5f,4.5f,5};const int zone=CALL(int,0x143260,void*)(o)&255;const uint8_t *l=CALL(uint8_t*,0x177d00,void)()+zone*0xe8;
    const float a=zone==0x16||l[0x19]>6?5:mean[l[0x19]],b=zone==0x16||l[0x1a]>6?5:mean[l[0x1a]];return (int)lroundf(2*((v<100?(100-v)/a:0)+(201-(v>100?v:100))/b));}
static int vogueOf(uint8_t *o,LBVogue to[2]){
    int n=0;for(int k=0;k<2;k++){const int g=o[0x7c+k*2],v=o[0x7d+k*2];if(g>=0x69)continue;LBVogue *q=to+n++;q->good=g;q->up=v<=20?0:v<=100?v:200-v;q->fall=v>100;q->days=vogueDays(o,v);cp(q->name,32,VT(const char*,goodOf(g),2,void*)(goodOf(g)));}return n;}
static void (*oldTown)(void*,unsigned,int,int),(*oldDate)(void*,unsigned,int,int64_t,int);static LBPanel pn;
static void townPanel(void *to,unsigned t,int full,int fleet){   // 原函数 14c5e0
    if(t<0x61)atomic_store(&lbMing,ming(t));oldTown(to,t,full,fleet);if(t>=0x61)return;uint8_t *o=TOWN(t),*f=FLEET(meFleet());memset(&pn,0,sizeof pn);lb_town(t,&pn.t);
    pn.full=CALL(int,0x143410,void*)(o)&255;pn.fleet=fleet!=0;pn.tired=f[0x79];spotOf(o,8,&pn.x,&pn.y);pn.hot=CALL(int,0x8d6c0,unsigned)(t)&255?CALL(uint8_t*,0x177d40,void)()[0x1d90]:-1;
    for(int k=0;k<3;k++){uint8_t *s=CALL(uint8_t*,0x146c60,void*,unsigned)(o,k);if(s)pn.flags[k]=CALL(int,0x143d30,void*,unsigned)(o,s[0]);}
    if(fleet)for(int k=0;k<5;k++){uint8_t *s=CALL(uint8_t*,0x4c950,void*)(f+0x18+k*0x10);if(!s)continue;pn.shipType[pn.nShips]=faceNo(s);cp(pn.ship[pn.nShips++],48,VT(const char*,s,3,void*)(s));}
    if(pn.full)pn.nVogue=vogueOf(o,pn.vogue);
    logbook_panel(&pn);
}
static void datePanel(void *to,unsigned t,int y,int64_t layer,int own){if(t<0x61)atomic_store(&lbMing,ming(t));oldDate(to,t,y,layer,own);dateStrip(t);}   // 原函数 14d7a0
static void dateStrip(unsigned t){
    LBStrip s;memset(&s,0,sizeof s);int64_t d[8]={0};CALL(void,0x1781c0,void*,uint64_t)(d,*(uint32_t*)W(0x10));s.year=((int*)d)[2]+1;s.month=((int*)d)[3]+1;s.day=((int*)d)[4]+1;
    s.gold=CALL(int64_t,0x66590,void*)(HOUSE(meHouse()));if(t<0x61)cp(s.mid,48,CALL(const char*,0x148ef0,void*)(TOWN(t)));logbook_strip(&s);
}
static uint8_t *base(uint8_t *o,int back){return o?o+*(int64_t*)(*(uint8_t**)o-back):NULL;}   // back：0x18 画面部分，0x20 触摸部分
static uint8_t *poster(int w,int h,int64_t *r,int z){         // 一张按尺寸认的占位精灵，进显示列表
    uint8_t *o=CALL(uint8_t*,0x6efb0,uint64_t)(0x108);CALL(void,0x11730,void*)(o);int64_t d[2]={w,h};VT(uint64_t,o,2,void*,void*)(o,d);
    unsigned c=VT(unsigned,o,6,void*,void*,unsigned)(o,lbBase+0x4180d0,0xffff00ff);VT(uint64_t,o,7,void*,unsigned)(o,c);CALL(void,0xfb80,void*,void*,unsigned)(o,NULL,c);CALL(void,0x110d0,void*,void*,int64_t,int)(base(o,0x18),r,z,0);return o;
}
static void scrap(uint8_t *o){VT(void,o,3,void*)(o);CALL(void,0x111d0,void*)(base(o,0x18));VT(void,o,1,void*)(o);}
// 城镇右边的挂牌：原来挂在旧右栏的左沿（x=1260），右侧牌收窄后左沿在 1384，挂牌跟着右移，杆头插进牌里
static unsigned (*oldSign)(uint8_t*,int,int64_t,int64_t*,int64_t,void*);
static unsigned sign(uint8_t *o,int k,int64_t z,int64_t *at,int64_t id,void *view){   // 原函数 151e70
    int64_t r[4];memcpy(r,at,32);if(k>=9){r[0]=1536;r[2]=1716;r[1]=628;r[3]=808;}   // 遗迹、教堂、城门：原来挂在右栏左沿最下面，现在右侧牌短了，改挂在牌子下沿正中
    else if(r[0]==1080){r[0]+=138;r[2]+=138;}return oldSign(o,k,z,r,id,view);
}
static uint8_t *areaNow;                                     // 正开着的选港场景
void lb_voyage(int to,LBVoyage *v){
    memset(v,0,sizeof *v);v->to=to;v->from=CALL(int,0xf26f0,void*)(POSTS);v->code=4;if(!areaNow||v->from<0||v->from>=0x61)return;cp(v->here,48,townName(v->from));if(v->from==to)return;
    v->shareFrom=CALL(int,0x1442d0,void*)(TOWN(v->from))>0;v->shareTo=CALL(int,0x1442d0,void*)(TOWN(to))>0;v->code=CALL(int,0x116800,void*,unsigned,unsigned)(areaNow,v->from,to)&255;
    if(v->code==2||v->code==3)cp(v->need,32,postName(v->code==2?5:3));
    if(v->shareFrom&&v->shareTo){                            // 走哪几条航线由原来的导航器说了算
        _Alignas(16) uint8_t nav[0x100]={0};CALL(void,0x102950,void*)(nav);
        if(CALL(uint64_t,0x102fa0,void*,int,int,int)(nav,v->from,to,meHouse())&255){int id[28],n=0,at=v->from;while(n<28&&nav[0x18+n]<200){id[n]=nav[0x18+n];n++;}
            uint8_t *first=n?CALL(uint8_t*,0x101ef0,unsigned)(id[0]):NULL;if(first&&(*(int*)(first+8)&0xffffff)!=at&&(*(int*)(first+0x1c)&0xffffff)!=at)for(int i=0;i<n/2;i++){int t=id[i];id[i]=id[n-1-i];id[n-1-i]=t;}   // 名单按城市号大小排，可能是倒着的
            for(int i=0;i<n;i++){uint8_t *o=CALL(uint8_t*,0x101ef0,unsigned)(id[i]);int64_t p[6][2];int k=(int)CALL(uint64_t,0x102150,void*,void*)(o,p),a=*(int*)(o+8)&0xffffff,b=*(int*)(o+0x1c)&0xffffff,back=b==at;
                for(int j=0;j<k&&v->n<180;j++){int q=back?k-1-j:j;v->p[v->n][0]=p[q][0];v->p[v->n++][1]=p[q][1];}at=back?a:b;if(i<n-1&&at<0x61)cp(v->via[v->nVia++],48,townName(at));}}
        }
    int ship[100],n=CALL(int,0x4d7a0,void*,int*,int,int)(FLEET(meFleet()),ship,0,1),food=0,water=0,crew=0;for(int i=0;i<n;i++){static LBShip s;readShip(&s,ship[i],0);food+=s.food;water+=s.water;crew+=s.crew;}
    v->food=crew?food*10/crew:9999;v->water=crew?water*10/crew:9999;                                 // 同海上船况牌：每人每天各耗十分之一
}
static int sceneTo(uint8_t *s,int port){                     // 换场景：进港；desc 的样子照 107910
    _Alignas(16) uint8_t d[0x40]={0};CALL(void,0x107910,void*,int,int)(d,port,0xd);return CALL(int,0x107b20,void*,void*)(s+0x158,d)&255;
}
#include "score.h"
_Atomic int lbGlass;static void glassOn(void),glassOff(void),gainOwed(void);static void lb_watch(const LBWatch*);
// 海面递来的单子，睡着的时候当场办（sealink.m 的 logbook_handover 里叫）。只记账，不说话
static int sailedSoon;      // 离港的账结了，“上次出海”那份还没存
void logbook_book(BookAsk *k){
    if(k->kind==BOOK_ROUTES){bookRoutes(k->a,k->routes);return;}if(k->kind==BOOK_SEAS){courseMet();lb_chart_read();k->seas->ch=ch;for(int i=0;i<97;i++)lb_town(i,k->seas->town+i);return;}
    if(k->kind==BOOK_FLEET)k->result=bookFleet(k->types,k->a);if(k->kind==BOOK_SETTLE){bookSettle(k->a,k->q,k->to);if(k->to->wiped)return;owedPut(k->a,k->q);}if(k->kind==BOOK_BEAST)lb_beast(k->a,k->b,k->c,k->d);
    if(k->kind==BOOK_SUPPLY){k->result=bookSupply(k->a);bookOut("离港");sailedSoon=1;if(getenv("JOT_NOW"))logbook_booked();/* 走查：照旧存完再回话 */}else if(k->kind==BOOK_SAVE)k->result=bookSave(SLOT_NOW);else bookOut(k->kind==BOOK_SETTLE?"战后":k->kind==BOOK_FLEET?"新航程":"海怪");
    if(k->kind!=BOOK_SAVE)saveSoon=1;
}
// 回过话再存：海面等着回话时攥着画面的锁，硬盘慢的机器起锚就停一下（2026-12-28）。同一条线紧接着存，后来的单子、值班都排在它后头，存的还是离港那一刻
void logbook_booked(void){if(sailedSoon){sailedSoon=0;bookSoon(SLOT_SAILED);}}
void logbook_idle(void){saveLanded(0);if(saveSoon&&(!saveLater||mach_absolute_time()>saveLater))bookSoon(SLOT_NOW);}
static void again(void){                                    // 从上次出海那一份重来：和「功能」里选「载入进度」同一条路（73840、76c30），整套场景由原程序自己拆掉重搭
    portSlot=0;ledgerBoot=1;uint8_t *stage=*AT(uint8_t**,0x549698);*(int*)(stage+0x80)=bookWhen(SLOT_SAILED)<0?SLOT_NOW:SLOT_SAILED;stage[0x84]=1;*(int*)(stage+0x88)=2;
}
static int bornTale;static int sunkAll(void);static int lampNight(int port);static void strayCopies(void);static int landing(uint8_t *s,int port,int *ok);static void putOut(void);
static int ashore(uint8_t *s,int kept){                     // 出港后海上归高清海面管，等它靠了港再回来。kept：上一回靠港，剧情把船留在了海上，见 watch.h 的 landing；返回 1 就是又留下了，得再来一回
    int here=CALL(int,0xf26f0,void*)(POSTS),port,ticks,was,go,on=logbook_atsea(),out=kept||!plotOut;plotOut=0;const int left=*(int*)W(0x10);uint8_t *world=W(0),*own=FLEET(meFleet());if(kept)bookOut("留在海上");else if(on&&!logbook_afloat()){bookOut("出海");bookSoon(SLOT_SAILED);saveSoon=1;putOut();}else if(on){bookOut("起来"),bookLine("起来");if(getenv("LOAD_SLOW"))usleep(1500000);}      // LOAD_SLOW：走查用，把“账换了、船位还没换”那一小段拉长，见 qa/长跑/城里存.py 的 串档
    
    strayCopies();                                           // 见 watch.h
    ledgerBoot=0;                                            // 自动存的档读出来直接到这里，不经过码头；不清掉，进港后还会被它从码头再送出海
    aheadTown=-1;glassOn();lb_tidy();lb_rest();                                     // 先把城和看过的页都放掉，再告诉海面船出来了
    do{if(!(go=logbook_handover(here,&port,&ticks)))return 0;
        if(go==4){glassOff();again();return 0;}
        out|=go!=1;if(go==3){lb_watch(&lbWatchNow);const int to=*(int*)(*AT(uint8_t**,0x549698)+0x88);if(to!=1){glassOff();if(sunkAll())again();if(!to){logbook_ended();return 0;}if(ledgerBoot)logbook_boot();else turning=1,logbook_knock(1);logbook_leave();return 0;}continue;}   // 船还在走：值一班，见 watch.h
        was=*(int*)(world+0x10);const int door=go==2&&port<=LAND_HOME?LAND_HOME-port:0;if(go==1)glassOff();hpRest(ticks,door?LAND_HOME:go==1?port:-1);glassOff();gainOwed();hpLanded(port);if(go==1)lb_scoreOut();     // 先把上一班以后又过的那几格走完：进港的、停在大本营的已经靠着，登岸的还在海上。进港的海面已经收了，这几格里来的信、说的话得走平常那条路上屏：还留着透明层的话两边都不画，海定住 5 秒等保底
        if(door){hpVisit(door);if(!running())return 0;glassOn();lb_tidy();}      // 大本营：上岸进一间店。出来先把店里的东西放掉，再告诉海面
        else if(go==2&&!lb_land(port))return 0;               // 放小艇登岸：在这边演完、记完账，再把画面交回海上
        if(go==2&&on){bookOut(door?"大本营":"登岸");bookSoon(SLOT_SAILED);saveSoon=1;}}while(go>=2);
    // 从码头点“自动移动”、摊开海图又收起来的：一班没值、一格没过、还是这座港，就当没出去过。疲劳、正闹着的事、到港的剧情都不动，回到码头那一页（内测 某位玩家）
    const int stayed=on&&!out&&!ticks&&port==here&&*(int*)(world+0x10)==left;
    if(on){CALL(void,0x5dee0,void*,int)(own,port);
        // 原函数 108360 从海上换到城里时办的两样：正闹着的事就此了结，疲劳降两成。它看的是换场登记的来路，我们从码头那一页进来，它不认，在这里补
        if(!stayed){if(CALL(int,0xf27c0,void*)(POSTS)!=0x1b)CALL(void,0xf2810,void*)(POSTS);own[0x79]=own[0x79]*80/100;}rosterBack();bookOut("进港");stayed?bookSoon(SLOT_NOW):bookPort(port);}   // 5dee0：把舰队搬到这个港，存档里停的才是这儿
    if(stayed){bornTale=0;quayBack=1;LOG("[出海] 没走，回 %d 的码头，换场 %d",port,sceneTo(s,port));return 0;}
    if(on&&lampNight(port)){if(!running())return 0;bookOut("黑市");}   // 地下黑市：先演码头那一夜
    int ok;const int stay=landing(s,port,&ok);
    if(on&&ok&&(port!=here||*(int*)(world+0x10)!=left)&&scrapTold!=port)scrapLanded();scrapTold=-1;      // 读档落在港里的不算进港
    LOG("[出海] 到港 %d：换场 %d，日期 %d→%d，所在港 %d",port,ok,was,*(int*)(world+0x10),CALL(int,0xf26f0,void*)(POSTS));return on&&stay;
}
static void seaArea(uint8_t *s){                             // 原函数 1163f0：出港后选港的海图
    unsigned area=*(unsigned*)(CALL(uint8_t*,0x107970,void*)(s+0x158)+0xc);if(area<7&&!logbook_atsea())tuneAsk=0,CALL(void,0x1302b0,float,void*,int,int,int)(0,*AT(void**,0x549900),CALL(int,0x7b2f0,unsigned)(area),0,1),tuneAsk=-1;
    *(int*)(s+0x160)=0;*(int64_t*)(s+0x150)=0;void *town=*AT(void**,0x5496e8);CALL(void,0x8720,void*,int)(town,0);*(int64_t*)(s+0x48)=-1;s[0x40]=1;areaNow=s;
    if(logbook_atsea()){for(int kept=0;(kept=ashore(s,kept)););s[0x40]=0;}
    uint8_t *back=NULL;int first=1;
    while(running()&&s[0x40]){
        int arg=-1;lb_read();lb_chart_read();int go=logbook_sail(first,&arg);if(!back){int64_t r[4]={0,0,1920,1080};back=poster(1918,1078,r,0);}first=0;if(!running())break;int here=CALL(int,0xf26f0,void*)(POSTS);LOG("[选港] 动作 %d 对象 %d 当前港 %d",go,arg,here);
        if(go==SA_DECK)deck();if(go==SA_INFO)logbook_info();if(go==SA_CREW)crew(0,0x191);if(go==SA_MENU)CALL(void,0x76900,int)(0);if(go==SA_FLEET)fleetPage(arg,1,0,9);
        if(go==SA_PORT&&sceneTo(s,here))s[0x40]=0;if(go==SA_GO&&sceneTo(s,arg))s[0x40]=0;      // 单独试玩：挑了哪座港就直接到
    }
    areaNow=NULL;if(back)scrap(back);
    CALL(void,0x8890,void*)(town);
}
// ---- 选项、起名、生日 ----
static uint8_t *sysCfg(void){return *AT(uint8_t**,0x549f38);}
void lb_volume(int which,int on,int level){               // 照原窗口 16a0d0 / 16a210 的步骤：先记开关，再记大小，当场出声
    uint8_t *cfg=sysCfg(),*snd=*AT(uint8_t**,0x549900);int was=CALL(int,which?0x7bd20:0x7bcf0,void*)(cfg)&255;
    if(was!=on){
        CALL(void,which?0x7bd30:0x7bd00,void*,int)(cfg,on);
        if(!which){int now=*(int*)snd;if(!on)CALL(void,0x130590,void*,int)(snd,0);CALL(void,0x1302b0,float,void*,int,int,int)(0,snd,now,on,1);}
    }
    CALL(void,which?0x7bd90:0x7bd60,void*,int)(cfg,level);CALL(void,which?0x130eb0:0x130610,void*)(snd);scHush();
    if(which&&on)CALL(void,0x130430,float,void*,int,int,int)(0,snd,0,2,1);
}
static int pad(void **v,char *buf,int max,int64_t layer,void *pos){   // 原函数 13ef40：一栏文字
    uint64_t from=(uint64_t)__builtin_return_address(0)-(uint64_t)lbBase;(void)layer;(void)pos;
    if(yOn&&yYes&&yName){int k=(int)strlen(yName);if(k>max)k=max&~1;memcpy(buf,yName,k);buf[k]=0;VT(void,v,5,void*)(v);return 1;}   // 船厂里已经起好了
    LBName q={.title=from>=0x141270&&from<0x141510?"势力名":"船名",.n=1};q.f[0].max=max>30?30:max;q.f[0].must=1;cp(q.f[0].text,32,buf);
    int ok=logbook_name(&q);if(ok)memcpy(buf,q.f[0].text,strlen(q.f[0].text)+1);
    VT(void,v,5,void*)(v);LOG("[起名] %s %d",q.title,ok);return ok;
}
static int person3(void *first,void *mid,void *last,int ask,int hero,int64_t layer){   // 原函数 140ca0：名、中间名、姓，原来分三次填
    (void)layer;(void)hero;
    void *str[3]={first,mid,last};LBName q={.title="主人公名",.n=3,.f={{.label="名",.max=16,.must=1},{.label="中间名",.max=16},{.label="姓",.max=16,.must=1}}};
    for(int i=0;i<3;i++)cp(q.f[i].text,32,*(char**)((uint8_t*)str[i]+8));
    while(running()){
        if(!logbook_name(&q))return 0;
        if(ask&255&&!(CALL(int,0x8f780,int)(0x7d)&255))continue;
        for(int i=0;i<3;i++)CALL(uint64_t,0xe740,void*,const char*)(str[i],q.f[i].text);
        LOG("[起名] %s 1",q.title);return 1;
    }
    return 0;
}
static const char *zodiac(int m,int d,int *which){int z=CALL(int,0x17bb00,int,int)(m,d);*which=z;const char **p=CALL(const char**,0x17b520,int)(z);return p?*p:"";}
static int birthday(int *month,int *day,int leap,int ask,int64_t layer){   // 原函数 16b990
    int n[12];(void)layer;for(int i=0;i<12;i++)n[i]=CALL(int,0x178150,int)(i)+(i==1&&leap&255);
    int m=*month,d=*day;while(running()){if(!logbook_birthday(&m,&d,n,zodiac))return 0;if(ask&255&&!(CALL(int,0x8f780,int)(0x69)&255))continue;*month=m;*day=d;return 1;}
    return 0;
}
static int eastern(void){const int h=lb_hero();return h==3||h==4;}   // 李华梅、佐伯杏太郎：姓在前，不加点
static void optRead(LBOptions *o,char n[3][24]){
    uint8_t *cfg=sysCfg(),*me=person(hero());memset(o,0,sizeof *o);
    for(int i=0;i<2;i++){o->on[i]=CALL(int,i?0x7bd20:0x7bcf0,void*)(cfg)&255;o->level[i]=CALL(int,i?0x7bd80:0x7bd50,void*)(cfg)&255;}
    for(int i=0;i<3;i++)cp(n[i],24,VT(const char*,me,i==0?8:i==1?10:9,void*)(me));   // 名、中间名、姓
    if(eastern())snprintf(o->name,sizeof o->name,"%s%s",n[2],n[0]);else
    snprintf(o->name,sizeof o->name,"%s%s%s%s%s",n[0],*n[1]?"\xa1\xa4":"",n[1],*n[2]?"\xa1\xa4":"",n[2]);cp(o->house,sizeof o->house,(char*)me+0x68);
}
static void rename_(int house,char n[3][24],const char *was){   // 照原函数 76520：改主人公名、改势力名。纸上按过「写好了」，不再另问「可以吗」
    struct{void *vt;char *p;int64_t cap;}s[3];uint8_t *me=person(hero()),*top=CALL(uint8_t*,0x72d70,void)();const int afloat=atomic_load(&lbGlass);      // 1086e0 把城里画面上写着的名字换成新的。海上没有那套画面，叫了就崩（2026-12-28 内测 某位玩家）；回城重摆时自然是新的
    if(!house){
        for(int i=0;i<3;i++)CALL(void,0xe670,void*,int,const char*)(&s[i],0x11,n[i]);
        if(person3(&s[0],&s[1],&s[2],0,8,0x191)){CALL(void,0xf5550,void*,const char*)(me,s[0].p);CALL(void,0xf55a0,void*,const char*)(me,s[2].p);CALL(void,0xf55f0,void*,const char*)(me,s[1].p);if(!afloat){CALL(void,0x1086e0,void*,int)(top,0);LOG("[起名] 城里的名字换过");}}
    }else{
        CALL(void,0xe670,void*,int,const char*)(&s[0],0x13,was);
        if(CALL(int,0x141270,void*,int,int64_t)(&s[0],0,0x191)&255){CALL(void,0xf5640,void*,const char*)(me,s[0].p);if(!afloat){CALL(void,0x1086e0,void*,int)(top,1);LOG("[起名] 城里的名字换过");}}
    }
    for(int i=0;i<(house?1:3);i++)CALL(void,0xe8c0,void*)(&s[i]);
}
static LBFunc fn;static int fEnd;
static int funcMenu(const LBMenu *m){                      // 原函数 76900 的菜单：存、载、结束仍由它往下办，选项就在这一页上改
    LBFunc *f=&fn;if(!fOn)f->at=0;memset(f->on,0,sizeof f->on);for(int i=0;i<m->n;i++)if(m->item[i].id<6)f->on[m->item[i].id]=m->item[i].on;f->on[FN_MANUAL]=1;
    const int afloat=atomic_load(&lbGlass);
    int r=FN_BACK;
    while(running()){
        char n[3][24];optRead(&f->o,n);lb_read();uint8_t *me=person(hero());f->bust=me[0x30];f->year=lb.year;f->month=lb.month;f->day=lb.day;f->gold=lb.gold;const int east=eastern();cp(f->name,96,east?f->o.name:n[0]);cp(f->family,64,east?"":n[2]);
        int here=portNow();const unsigned area=afloat?seaOfFleet(meFleet()):7;cp(f->where,48,area<7?*CALL(const char**,0x1110d0,unsigned)(area):!afloat&&here>=0&&here<0x61?townName(here):"");
        for(int k=f->cheats=0;k<CH_SWITCH;k++)f->cheats+=cheatOn(k)>0;
        r=logbook_func(f);LOG("[功能] %d",r);f->note[0]=0;if(r==FN_KEEP)logbook_keep(0);else if(r==FN_MANUAL)logbook_asked();else if(r==FN_CHEAT)logbook_cheat();else if(r==FN_NAME||r==FN_HOUSE)rename_(r==FN_HOUSE,n,f->o.house);else if(r==FN_QUIT)leaveGame(1);else if(r!=FN_END||leaveAsk(1,0))break;
    }
    fOn=r==FN_SAVE||r==FN_LOAD;fEnd=r==FN_END;atomic_store(&lbOpen,fOn);if(fEnd&&logbook_atsea()&&!afloat)logbook_title_rush();return r;
}
// ---- 开新游戏：海图上选人、证书上改名启程（原函数 11dab0 是先挑头像、再进详细页；三样擅长照 11b4f0 写进 +0x60）----
typedef struct{void *vt;char *p;int64_t cap;}Str;
static int newGame(uint8_t *out){
    static uint8_t seed[7][0x80];static LBHeroes q;memset(&q,0,sizeof q);CALL(void,0x7c480,void*,int,int)(out,0,1);
    for(int i=0;i<7;i++){memset(seed[i],0,sizeof seed[i]);CALL(void,0x7c460,void*,int)(seed[i],i);cp(q.h[i].quip,256,CALL(const char*,0x8e9c0,int)(0x76+i));cp(q.h[i].about,512,CALL(const char*,0x8e9c0,int)(AT(uint32_t*,0x41bb08)[i]));}
    for(int i=0;i<10;i++)cp(q.artName[i],24,CALL(const char*,0xe3880,unsigned)(i));
    int on=atomic_load(&lbOpen);
    while(running()){
        for(int i=0;i<7;i++){uint8_t *s=seed[i];LBHero *h=&q.h[i];cp(h->first,20,(char*)s+0x10);cp(h->mid,20,(char*)s+0x21);cp(h->last,20,(char*)s+0x32);cp(h->house,24,(char*)s+0x43);h->month=*(int*)(s+0x58);h->day=*(int*)(s+0x5c);cp(h->signName,24,zodiac(h->month,h->day,&h->sign));}
        int go=logbook_heroes(&q);uint8_t *s=seed[q.at];if(go<2)atomic_store(&lbOpen,on);LOG("[开局] 主角 %d 动作 %d",q.at,go);
        if(!go||!running())return 0;
        CALL(void,0x7c480,void*,int,int)(out,q.at,1);
        if(go==1){if(!q.at)memcpy(s+0x60,q.arts,12);memcpy(out+8,s+8,0x70);return 1;}
        if(go==2){static const int at[3]={0x10,0x21,0x32};Str t[3];for(int i=0;i<3;i++)CALL(void,0xe670,void*,int,const char*)(&t[i],0x11,(char*)s+at[i]);
            if(person3(&t[0],&t[1],&t[2],0,q.at,0x191))for(int i=0;i<3;i++)cp((char*)s+at[i],0x11,t[i].p);for(int i=0;i<3;i++)CALL(void,0xe8c0,void*)(&t[i]);}
        if(go==3){Str t;CALL(void,0xe670,void*,int,const char*)(&t,0x13,(char*)s+0x43);if(CALL(int,0x141270,void*,int,int64_t)(&t,0,0x191)&255)cp((char*)s+0x43,0x13,t.p);CALL(void,0xe8c0,void*)(&t);}
        if(go==4){int m=*(int*)(s+0x58),d=*(int*)(s+0x5c);if(birthday(&m,&d,1,0,0x191)){*(int*)(s+0x58)=m;*(int*)(s+0x5c)=d;}}
    }
    return 0;
}
// ---- 挑宝物 87d40、看宝物 83950、单件详细 83b50 ----
static int goods(const int *ids,int n,int at,int *tab,int mode){
    static LBGoods g;static LBItem it[LB_ITEMS];memset(&g,0,sizeof g);int on=atomic_load(&lbOpen);lb_read();g.item=it;g.mode=mode;
    for(int i=0;i<n&&g.n<LB_ITEMS;i++)if(ids[i]>=0&&ids[i]<NOITEM){readItem(&it[g.n++],ids[i]);if(mode==4)it[g.n-1].used=0;}      // 标题里的博物馆不是哪一局的，不标
    static const int in[8]={1,2,3,4,5,6,0,0},out[7]={7,0,1,2,3,4,5};if(tab)g.tab=in[*tab&7];g.at=at;
    int r=logbook_goods(&g);if(tab)*tab=out[g.tab];atomic_store(&lbOpen,on);LOG("[宝物] 方式 %d，%d 件 → %d",mode,g.n,r<0?-1:it[r].id);
    return mode>=3?(g.n?it[g.at].id:NOITEM):r<0?NOITEM:it[r].id;
}
static int itemPick(int *ids,int n,int *tab,int mode,int64_t layer,int flag){(void)layer;(void)flag;if(pOn&&!yPass)return courtItem();if(hOn&&!yPass)return hallItem(ids,n,tab,mode);if(under(0x76c50,0x76fa0))mode=4;return goods(ids,n,0,tab,mode);}
static int itemView(int *ids,int n,int at,void *pos,int64_t layer){(void)pos;(void)layer;return goods(ids,n,at,NULL,3);}
static void itemOne(int id,void *pos,int64_t layer){       // 买宝物时挑完又弹一遍单件详细，新页右边一直摆着，不再弹
    (void)pos;(void)layer;uint64_t from=(uint64_t)__builtin_return_address(0)-(uint64_t)lbBase;if(from>=0x9e850&&from<0x9ed70)return;goods(&id,1,0,NULL,3);
}
// ---- 挑人 efe30 ----
static int pickFired;      // 选舰长的名单上点了「撤下舰长」。原版没有这个钮：名单上按取消，原程序就问要不要解雇（9d07c），玩家想不到（内测 某位玩家）。现在取消就是取消，见 yardrules.h 的 yardTalk
static char pickNo[512];static int pickNoWho=-1;              // 点了 TA，TA 不肯去：原函数 9d890 里说的那句，紧接着名单又打开，话写在名单页上（yardTalk 记下）
static int personPick(int *ids,int n,int key,int flag,int64_t layer){
    static LBFolk f;(void)flag;(void)layer;int none=CALL(int,0x72c20,void)()&255?0xf4:0xec;if(n<1)return none;
    int on=atomic_load(&lbOpen);lb_read();memset(&f,0,sizeof f);f.key=key;f.at=pickNoWho;cp(f.say,sizeof f.say,pickNoWho<0?"":pickNo);pickNoWho=-1;f.lead=under(0x9d350,0x9dc30);f.helm=under(0x9cba0,0x9d130)?hero():-1;f.fire=f.helm>=0&&yHull>=0&&yHull!=FLEET(meFleet())[0x20]&&(unsigned)CALL(int,0x1233a0,void*)(SHIP(yHull))-0xa7>8;      // 没派舰长的，原程序记成一位水手（167 到 175 号），9d070 也这样认
    lb.nPeople=0;
    for(int i=0;i<n&&f.n<LB_PEOPLE;i++){int dup=0;for(int k=0;k<f.n;k++)dup|=lb.people[k].id==ids[i];if(dup)continue;LBPerson *p=&lb.people[f.n];readPerson(p,ids[i]);worn(p);
        for(int k=0;k<12;k++)f.rank[f.n][k]=(int)CALL(uint64_t,0xee9a0,unsigned,int)(ids[i],k);f.n++;}
    lb.nPeople=f.n;int r=logbook_people(&f);pickFired=f.fire==2;lb_read();atomic_store(&lbOpen,on);LOG("[挑人] %d 人 → %d",f.n,r);return r<0?none:r;
}
// ---- 得到古地图残片：原动画的两步接成一页，标出刚拿到的那块 ----
static void (*oldPiece)(void*);static uint8_t pieceWas[0x190],*pieceBook;static int pieceMap;
static void piece(uint8_t *book){const int left=*(int*)(book+0x190),had=*(int*)(book+0x19c);memcpy(pieceWas,book,sizeof pieceWas);pieceBook=book;oldPiece(book);pieceBook=NULL;scrapGiven(had);LOG("[古地图] 进城：倒数 %d→%d，得过 %d 块，正拼 %d 号，还欠 %d 块",left,*(int*)(book+0x190),*(int*)(book+0x19c),*(int*)(book+0x198),scrapBk.owed);ledgerStreet();}
void lb_located(int id){uint8_t *r=questBook()+id*0x14;r[0x11]=0xa5;LOG("[古地图] %d 号对上了海岸",id);}   // 记在这条记录的空字节里
static void oldMapPage(int id,int fresh){
    uint8_t *q=questBook(),*r=q+id*0x14;static LBOldMap m;memset(&m,0,sizeof m);m.id=id;m.fresh=fresh;m.found=r[0x11]==0xa5;{int64_t *q4=*AT(int64_t**,0x54a490)+id*4;m.x=(q4[0]+q4[2])*8;m.y=(q4[1]+q4[3])*8;}
    for(int i=0;i<4;i++){m.got[i]=r[0xd+i]!=0;if(m.got[i])cp(m.note[i],256,CALL(const char*,0xb7030,void*,int)(r,i));}
    logbook_oldmap(&m);
}
static void guardPick(int id);                              // hunt.h
static void pieceSet(void *v,int64_t layer,int id,uint8_t *got,int flag){(void)v;(void)layer;(void)got;(void)flag;pieceMap=id;guardPick(id);}
static void pieceShow(void *v){
    (void)v;int fresh=-1;if(pieceBook)for(int i=0;i<4;i++){int at=pieceMap*0x14+0xd+i;if(pieceBook[at]&&!pieceWas[at])fresh=i;}
    int on=atomic_load(&lbOpen);lb_read();oldMapPage(pieceMap,fresh);atomic_store(&lbOpen,on);LOG("[古地图] %d 号，新得第 %d 块",pieceMap,fresh);
}
// ---- 编组 ----
static LBSquad sqd;static int sqdWas=NOSHIP;
static int noOne(void){return CALL(int,0x72c20,void)()&255?0xf4:0xec;}
static int freeShips(int *o){return CALL(int,0x125870,void*,int*,unsigned)(W(0x14238),o,CALL(int,0x503d0,void*)(FLEET(meFleet()))&255);}
static int squadPage(int mode,const char *title,const char *who,const int *in,const int *out,int m,int *id){   // id[] 收回新次序，返回艘数，-1 不改
    static int all[LB_SHIPS+5];int on=atomic_load(&lbOpen);lb_read();memset(&sqd,0,sizeof sqd);sqd.mode=mode;sqd.was=mode<2&&sqdWas!=NOSHIP?sqdWas:-1;sqd.title=title;cp(sqd.fleet,64,who);cp(sqd.town,48,townName(CALL(int,0x503d0,void*)(FLEET(meFleet()))&255));int k=0;
    for(int i=0;i<5;i++)if(in[i]!=NOSHIP){all[k]=in[i];readShip(&sqd.ship[k],in[i],0);sqd.in[sqd.n++]=k++;}
    for(int i=0;i<m&&k<LB_SHIPS+5;i++){int dup=0;for(int j=0;j<k;j++)dup|=all[j]==out[i];if(dup)continue;all[k]=out[i];readShip(&sqd.ship[k],out[i],1);sqd.out[sqd.m++]=k++;}
    int go=logbook_squad(&sqd);atomic_store(&lbOpen,on);for(int i=0;i<5;i++)id[i]=i<sqd.n?all[sqd.in[i]]:NOSHIP;return go?go:-1;
}
static void lay(uint8_t *f,const int *id){                 // 先全部退回港里，再按新次序放上
    int town=CALL(int,0x503d0,void*)(f);for(int i=0;i<5;i++)if(CALL(void*,0x4c950,void*)(f+0x18+i*0x10))CALL(void,0x4dc30,void*,int,int)(f,i,town);
    for(int i=0;i<5;i++)if(id[i]!=NOSHIP)CALL(void,0x4dcc0,void*,int,int)(f,id[i],i);
}
static void flagshipMine(uint8_t *f){                      // 旗舰由主人公掌舵；主人公原先掌的那艘空出来
    int me=hero(),no=noOne();for(int i=0;i<5;i++){uint8_t *s=CALL(uint8_t*,0x4c950,void*)(f+0x18+i*0x10);if(!s)continue;if(!i)s[0x50]=me;else if(CALL(int,0x1233a0,void*)(s)==me)s[0x50]=no;}
}
static int squadSwap(void){                                // 原函数 12d1a0：编入、留下
    uint8_t *f=FLEET(meFleet());int was[5],id[5],out[100],crewWas[100],m=freeShips(out);for(int i=0;i<5;i++)was[i]=f[0x20+i*0x10];
    int first=sqdWas=was[0];for(int i=0;i<100;i++)crewWas[i]=VT(int,SHIP(i),2,void*)(SHIP(i))&255?VT(int,SHIP(i),12,void*)(SHIP(i)):-1;
    memcpy(id,was,sizeof id);
    while(running()){
        int in[5];memcpy(in,id,sizeof in);int go=squadPage(0,"编组船队",VT(const char*,f,2,void*)(f),in,out,m,id);if(!running())break;
        if(go==2){lay(f,id);CALL(int,0x3a240,int,int64_t)(0,0x191);int k=0;for(int i=0;i<100&&k<100;i++)if((VT(int,SHIP(i),2,void*)(SHIP(i))&255)&&SHIP(i)[0x54]==(CALL(int,0x503d0,void*)(f)&255))out[k++]=i;m=k;continue;}
        if(go<0){lay(f,was);for(int i=0;i<100;i++)if(crewWas[i]>=0)VT(void,SHIP(i),17,void*,int)(SHIP(i),crewWas[i]);LOG("[编组] 不改");return 0;}
        for(int i=0;i<5;i++)if(was[i]!=NOSHIP){int in5=0;for(int j=0;j<5;j++)in5|=id[j]==was[i];if(!in5)SHIP(was[i])[0x50]=noOne();}   // 留在港里的船不再有舰长
        lay(f,id);CALL(void,0x4e450,void*)(f);flagshipMine(f);LOG("[编组] 换船 %d %d %d %d %d",id[0],id[1],id[2],id[3],id[4]);return f[0x20]!=first;
    }
    return 0;
}
static int squadTurn(void){                                // 原函数 12d210：换次序
    uint8_t *f=FLEET(meFleet());int id[5];for(int i=0;i<5;i++)id[i]=f[0x20+i*0x10];int first=sqdWas=id[0];
    while(running()){
        int in[5];memcpy(in,id,sizeof in);if(squadPage(1,"变更队列",VT(const char*,f,2,void*)(f),in,NULL,0,id)<0||!running())return 0;
        uint8_t *s=CALL(uint8_t*,0x4c950,void*)(f+0x18);if(s)s[0x50]=noOne();lay(f,id);CALL(void,0x4e450,void*)(f);s=CALL(uint8_t*,0x4c950,void*)(f+0x18);if(s)s[0x50]=hero();
        LOG("[编组] 次序 %d %d %d %d %d",id[0],id[1],id[2],id[3],id[4]);return f[0x20]!=first;
    }
    return 0;
}
static int squadLocal(uint8_t *who,int *ids,int isNew){    // 原函数 12d280：地方舰队
    int out[100],m=freeShips(out),id[5];memcpy(id,ids,sizeof id);char name[64];snprintf(name,sizeof name,"%s\xbd\xa2\xb6\xd3",VT(const char*,who,8,void*)(who));
    while(running()){
        int in[5];memcpy(in,id,sizeof in);if(squadPage(2,isNew&255?"组建地方舰队":"编组地方舰队",name,in,out,m,id)<0||!running())return 0;
        for(int i=0;i<5;i++)if(ids[i]!=NOSHIP){int dup=0;for(int j=0;j<m;j++)dup|=out[j]==ids[i];if(!dup&&m<100)out[m++]=ids[i];}
        memcpy(ids,id,sizeof id);LOG("[编组] 地方舰队 %d %d %d %d %d",id[0],id[1],id[2],id[3],id[4]);return 1;
    }
    return 0;
}
static int fleetPick(int *ids,unsigned n,int64_t layer){   // 原函数 1181a0：挑一支地方舰队，返回第几支
    (void)layer;LBMenu m;memset(&m,0,sizeof m);m.title="选一支舰队";m.mid=1;m.n=n>60?60:n;
    for(int i=0;i<m.n;i++){uint8_t *f=FLEET(ids[i]);int s[100],k=CALL(int,0x4d7a0,void*,int*,int,int)(f,s,0,1);m.item[i].id=i;m.item[i].on=1;snprintf(m.item[i].text,128,"%s\xa1\xa1%d \xcb\xd2",VT(const char*,f,2,void*)(f),k);}
    m.item[m.n].id=m.n;m.item[m.n].on=1;cp(m.item[m.n].text,128,"\xc8\xa1\xcf\xfb");m.cancel=m.n++;int r=logbook_menu(&m);return r<0||r>=m.n-1||!running()?-1:r;
}
// ---- 分配货物 fd3e0 ----
static void readCase(LBCase *c,const uint8_t *g){
    memset(c,0,sizeof *c);memcpy(c->raw,g,16);c->id=g[0];if(c->id>=NOGOODS){c->id=NOGOODS;return;}c->grade=g[1];c->cost=*(int64_t*)(g+8);
    uint8_t *t=goodOf(c->id);cp(c->name,32,VT(const char*,t,2,void*)(t));cp(c->kindName,24,CALL(const char*,0x165e70,unsigned)(t[0x14]));
}
static int loadBy(const uint8_t *extra,int n,int kind,uint8_t *give,int tow){   // give：没装上船的货写在这里，广场发样品的交还原程序，缴获的留给拖着的船；返回几舱
    static LBLoad q;static const uint8_t none[16]={0x6a,1,0x62};uint8_t *f=FLEET(meFleet());CALL(void,0x4e450,void*)(f);memset(&q,0,sizeof q);q.kind=kind;q.tow=tow;readCase(&q.none,none);
    for(int i=0;i<25;i++)readCase(&q.pool[i],i<n?extra+i*16:none);
    uint8_t *at[5];for(int i=0;i<5;i++){uint8_t *s=CALL(uint8_t*,0x4c950,void*)(f+0x18+i*0x10);if(!s)continue;__typeof__(q.ship[0]) *o=&q.ship[q.n];at[q.n++]=s;LBShip v;shipFrom(&v,s);o->type=faceNo(s);o->cargo=v.cargo;cp(o->name,48,v.name);cp(o->typeName,48,v.typeName);for(int k=0;k<5;k++)readCase(&o->hold[k],k<v.cargo?s+0x58+k*16:none);}
    int on=atomic_load(&lbOpen);lb_read();
    while(running()){
        int go=logbook_load(&q);atomic_store(&lbOpen,on);if(!go||!running()){LOG("[载运] 不改");if(kind!=3||!running())return 0;memcpy(give,extra,n*16);return n;}
        int left=0;for(int i=0;i<25;i++)left+=q.pool[i].id<NOGOODS;      // 没装上船的货就此放弃，页上写着
        for(int i=0;i<q.n;i++)for(int k=0;k<5;k++){uint8_t *g=at[i]+0x58+k*16;*(uint16_t*)g=0x16a;g[2]=0x62;*(int64_t*)(g+8)=0;if(q.ship[i].hold[k].id<NOGOODS)CALL(void,0x124e70,void*,unsigned,void*)(at[i],k,q.ship[i].hold[k].raw);}
        for(int i=0,k=0;give&&i<25;i++)if(q.pool[i].id<NOGOODS)memcpy(give+k++*16,q.pool[i].raw,16);
        LOG("[载运] 定下，%s %d 舱",kind==3?"没装":give?"发放":"放弃",left);return left;
    }
    return 0;
}
static void load(const uint8_t *extra,int n,int dock){loadBy(extra,n,!(dock&255),NULL,0);}
static void sample(uint8_t *give,int *n){*n=loadBy(NULL,0,2,give,0);}   // 原函数 fd510：在广场免费发样品，挑哪几舱
#include "yardrules.h"
#include "../../play/lantern/door.h"
#include "../../play/shells/door.h"
#include "../../play/shells/craft.h"
#include "tavernrules.h"
int lb_room(void){return roomOf(CALL(int,0x14ef40,void)());}
#include "courtrules.h"
#include "gains.h"
#include "hunt.h"
#include "loot.h"
#include "../../play/homeport/proofs.h"
#include "../../play/homeport/have.h"
#include "watch.h"
#include "tale.h"
#include "risen.h"
#include "duerules.h"
#include "grantrules.h"
#include "lastrules.h"
#include "hallrules.h"
#include "games/rules.h"
// 贴图来历账：原程序所有装图都从 f6c0（整张）、f840（局部）过，这里记下每张贴图装的是哪个包的第几张图。画面侧按贴图序号来问，不读像素、不猜尺寸
static _Atomic uint64_t picBook[4096];                       // 序号<<16 | 包<<8 | 图号
static uint64_t picId(uint8_t *s){uint8_t *t=s?*(uint8_t**)(s+0x18):NULL,*o=t?*(uint8_t**)(t+0x10):NULL;return o&&*(uint32_t*)(o+0x20)==(84u|69u<<8|88u<<16)?*(uint64_t*)(o+0x98):0;}
static void picSet(uint8_t *s,unsigned what){uint64_t id=picId(s);if(id)atomic_store(&picBook[id%4096],what?id<<16|what:0);}
int lb_pic(uint64_t id,int pack){uint64_t e=atomic_load(&picBook[id%4096]);return id&&e>>16==id&&(int)(e>>8&255)==pack?(int)(e&255):-1;}   // 是这个包的第几张；不是则 -1
// 剧情插图里的脸在哪（artface.h）跟着贴图走，上屏取景时来问。还回 0：不是插图，或者没有脸
#include "artface.h"
static _Atomic uint64_t faceBook[4096];                      // 序号<<16 | 第几张插图＋1
static void faceSet(uint8_t *s,int i){uint64_t id=picId(s);if(id)atomic_store(&faceBook[id%4096],i>=0&&i<416?id<<16|(unsigned)(i+1):0);}
static int faceOfPic(uint8_t *s){uint64_t id=picId(s),e=atomic_load(&faceBook[id%4096]);return id&&e>>16==id?(int)(e&0xffff)-1:-1;}
int lb_face(uint64_t id,float *to){const uint64_t e=atomic_load(&faceBook[id%4096]);if(!id||e>>16!=id||!(e&0xffff))return 0;const uint8_t *f=ARTFACE[(e&0xffff)-1];if(f[0]==255)return 0;for(int k=0;k<3;k++)to[k]=f[k]/254.f;return 1;}
static int storyOf(const char *p,int i){return p&&!strncmp(p,"EventBG",7)&&i>=0&&i<50?(p[7]=='E'?8:p[7]-'1')*50+i:-1;}
static unsigned picOf(const char *p,int i){static const char *const K[]={LB_PACKS};if(p&&i>=0&&i<256)for(unsigned k=0;k<sizeof K/sizeof*K;k++)if(!strcmp(p,K[k]))return (k+1)<<8|(unsigned)i;return 0;}
static unsigned picWhat(uint8_t *s){uint64_t id=picId(s),e=atomic_load(&picBook[id%4096]);return id&&e>>16==id?(unsigned)(e&0xffff):0;}
// 三个都还回“成没成”，原程序有六十来处会看：不还的话寄存器里剩什么算什么，窗口碰巧就建不起来（量水、石墙两个小游戏一开就退）
static int64_t (*oldWhole)(uint8_t*,const char*,int,int,int);static int64_t (*oldPart)(uint8_t*,const char*,int,void*,void*,int,int);
static int taleRush;                                        // tale.h：按着快进、跳着的时候，转场一步到位
static void turnKeep(int,int,float),turnGo(void);
// ---------- 标题 ----------
// 原程序是三步：标题画（e2d90，按一下）→ 羊皮纸上的选单（747f0 铺底、73c20 出单子）→ 存档册。前两步合成一屏：
// e2d90 里标题画那一段不再等、不再淡出（一帧都不上屏），747f0 铺的底换成同一张标题画，单子写在画上。其余初始化照走。
static void titleWait(int n,int *key){(void)n;*key=1;}static void titleFade(void){}
static int titleMenu(LBMenu *m){
    portToo=1;crest_slot_none();love_slot_none();casino_slot_none();lamp_slot_none();keel_slot_none();order_slot_none();craft_slot_none();owed_slot_none();siteSeen=0;proof_slot_none();memset(villTold,0,sizeof villTold);wonder_slot_none();cheat_slot_none();course_slot_none();mine_slot_none();heard_slot_none();duel_slot_none();scrap_slot_none();
    logbook_title_here();
    const uint8_t *stage=*AT(uint8_t**,0x549698);int any=ledgerBoot;for(int i=0;i<50;i++)any|=stage[0x9d+i];   // 73770 开机时数过的五十格
    const int kept=any||bookWhen(SLOT_NOW)>=0||bookWhen(SLOT_PORT)>=0;                // 自动存的那格不在五十格里：只有它，也载入得了
    static LBMenu q;memset(&q,0,sizeof q);q.n=2;q.at=kept;q.item[0].id=1;q.item[1].id=0;q.item[0].on=1;q.item[1].on=kept||logbook_can_restore();gbk(q.item[0].text,sizeof q.item[0].text,"开始新游戏");gbk(q.item[1].text,sizeof q.item[1].text,"载入存档");      // 主菜单只有这两项（作者 2026-12-26 定），原程序的附录几样不上
    turnGo();const int r=logbook_title(&q);
    if(kept&&logbook_atsea()&&r==1)keepVoyage();              // 1 是开始新游戏
    LOG("[标题] %d 项 → %d",m->n,r);
    return r;
}
static int64_t wholePic(uint8_t *s,const char *p,int i,int m,int t){if(p&&!strcmp(p,"startup.dk4")&&!i){p="TitleSC.dk4";i=2;turnKeep(2,0,.7f);}const int64_t ok=oldWhole(s,p,i,m,t);const unsigned w=picOf(p,i);const int k=storyOf(p,i);picSet(s,w?w:k>=0?LB_STORY<<8:LB_OTHER<<8);faceSet(s,k);return ok;}
static int64_t partPic(uint8_t *s,const char *p,int i,void *a,void *b,int m,int t){const int64_t ok=oldPart(s,p,i,a,b,m,t);unsigned w=picOf(p,i);if(p&&!strcmp(p,"Remains.dk4")){picSet(s,LB_STORY<<8);faceSet(s,-1);}      // 遗迹画也按剧情插图铺满整屏
    if(w>>8==LB_TITLE||(w>>8==LB_TOWNGRP&&(w&255)>2&&(w&255)<60)||w==(LB_SCREEN<<8|LB_HIDE))picSet(s,w);return ok;}   // 局部装的只记铺满整屏的：城镇底图、广场皮面、标题那几张
// 剧情背景另有一张画布：整张拷过去（10c40）或逐渐展开（3ff30，返回时已展开完），来历跟着走
static int wholeBox(const int64_t *r){return !r||(!r[0]&&!r[1]&&r[2]==1920&&r[3]==1080);}
static int64_t (*oldCopy)(uint8_t*,uint8_t*,void*,void*);static int64_t copyPic(uint8_t *to,uint8_t *from,void *a,void *b){const int64_t ok=oldCopy(to,from,a,b);if(wholeBox(a)&&wholeBox(b))picSet(to,picWhat(from)),faceSet(to,faceOfPic(from));return ok;}
// 剧情里亮出一件宝物：原程序备好画布叫 80e20 来画，这里只记下这张画布是哪件，画面侧换上 gift.h 画的卡片
static void giftCard(uint8_t *to,unsigned id,int soft,int down){(void)soft;(void)down;if(id>=NOITEM)return;static LBItem t;readItem(&t,id);logbook_gift(0,&t);picSet(to,LB_GIFT<<8|id);}
static void giftTold(int i,void (^say)(void)){              // 「得到了什么」那句话，右边空处搁上那件东西；摆法、收法照 e1210 里那张幼鲨图
    static LBItem t;readItem(&t,i);logbook_gift(1,&t);int64_t *w=CALL(int64_t*,0x6efb0,size_t)(0x58);CALL(void,0xef50,void*)(w);w[10]=0;w[0]=*AT(int64_t*,0x54a780)+0x10;uint8_t *pic=CALL(uint8_t*,0x801a0,void*)(ITEM(i));picSet(pic,LB_GIFTPIC<<8|i);
    const int64_t x=1430,y=872,a=122,b=122;w[10]=(int64_t)pic;w[6]=x-a;w[7]=y-b;w[8]=x+a;w[9]=y+b;
    CALL(int,0xe970,void*,int64_t)(w,0x2f0);((void(*)(void*))(*(void***)w)[7])(w);say();CALL(int,0xea30,void*)(w);((void(*)(void*))(*(void***)w)[7])(w);
    ((void(*)(void*))(*(void***)pic)[3])(pic);((void(*)(void*))(*(void***)pic)[1])(pic);w[10]=0;((void(*)(void*))(*(void***)w)[1])(w);
}
// 换画面的九种花样原来在这里一格格挪像素块（每秒 30 格）。现在旧画面留一份，新画整张放上去，交给上屏那一步按同样的花样、方向和时长化开（glass.metal 的 turn，present.inc 的 turnPresent）。
// how：花样、方向、快慢，每慢一档时间翻倍。画布不是整屏的（插图上贴的小图），不知道它摆在哪，一律叠化。
_Atomic int lbTurn,lbTurnKind,lbTurnDir;_Atomic float lbTurnSecs;   // 1 请留下眼前这一屏，2 留好了，3 新画放好了、开始变；变完归 0
static int anyKey(void){uint8_t *p=*AT(uint8_t**,0x5496e0);return p[0x60]||p[0x61]||CALL(int,0x7e20,void*,int)(p,0)&255||CALL(int,0x7e20,void*,int)(p,1)&255;}
static int turnKey;                                         // 接旧画那几帧里按过键：键只亮一帧，得替后面的人记着
static void turnKeep(int kind,int dir,float secs){          // 接旧画、等新画走到上屏那一步要六帧上下，从时长里扣
    if(!running()||taleRush)return;atomic_store(&lbTurnKind,kind);atomic_store(&lbTurnDir,dir);atomic_store(&lbTurnSecs,fmaxf(.15f,secs-.1f));
    turnKey=0;atomic_store(&lbTurn,1);for(int i=0;i<12&&atomic_load(&lbTurn)==1&&lb_pump();i++)turnKey|=anyKey();
    int one=1;atomic_compare_exchange_strong(&lbTurn,&one,0);                    // 没人在上屏（海上睡着）：不变了
}
static void turnGo(void){int two=2;atomic_compare_exchange_strong(&lbTurn,&two,3);}
static void turnRun(void){if(taleRush)return;turnGo();for(int i=0,most=atomic_load(&lbTurnSecs)*60+40;i<most&&atomic_load(&lbTurn)&&lb_pump();i++);atomic_store(&lbTurn,0);}
#include "annexrules.h"
#include "artfolk.h"
// 剧情画布上铺的是第几张插图、里面有没有人；换成城里或屋里的底图就抹掉
static void (*oldStory)(uint8_t*,int);static void story(uint8_t *to,int i){
    const int album=under(0x76fa0,0x771a8);if(album)turnKeep(2,0,1);else i=lovePicture(i);oldStory(to,i);if(album)turnGo();      // 照相馆一张张翻：叠化过去
    picSet(to,LB_STORY<<8|(i>=0&&i<416&&ARTFOLK[i>>3]>>(i&7)&1));faceSet(to,i);}
static int64_t (*oldRoom)(uint8_t*,int,int,void*,void*);static int64_t chamber(uint8_t *to,int a,int b,void *c,void *d){const unsigned was=picWhat(to);const int64_t ok=oldRoom(to,a,b,c,d);if(was>>8==LB_STORY&&picWhat(to)==was)picSet(to,0);return ok;}
static void (*oldUnfold)(uint8_t**,void*);static void unfold(uint8_t **w,void *how){
    static const uint8_t STEPS[10]={0,16,16,2,8,4,8,32,20,8};static int plain[3];const int *h=how;uint8_t *to=w[1],*from=w[2];
    if(h[0]>0&&h[0]<10)turnKeep(*(int64_t*)(to+0x68)==1920&&*(int64_t*)(to+0x70)==1080&&wholeBox((int64_t*)(w+3))?h[0]:2,h[1],fmaxf(.4f,(STEPS[h[0]]<<(h[2]&3))*.033f));
    oldUnfold(w,plain);picSet(to,picWhat(from));turnRun();       // 花样 0 就是整张放上去
}
// 开场影片、片尾是另一套时间轴（46f00），同样九种花样，连方向编成 1～21 号，steps 是给它几格（一格 33 毫秒）
// 片钟数的是上屏次数：lb_pump 上一次屏、走 16.7 毫秒；“等到第几格”那个回调自己也上一次屏，时候已到就不走钟，得替它补上，不然片子越放越慢
static int filmBeat(uint8_t **w,int i){static unsigned n;unsigned *clock=(unsigned*)(*AT(uint8_t**,0x5499e0)+0x98);const int late=*clock-*(unsigned*)&w[8]>=i*33u,ok=VT(int,w,3,void*,int)(w,i)&255;if(late)*clock+=n++%3?17:16;return ok;}
// 片尾名单（原函数 48440）：浅字压在浅画上看不清。这里只记下“又写了一页”，字底下那层暗影由显卡垫（roll.inc）
_Atomic int lbRoll;static void (*oldRoll)(void*,const char*,void*,int,int);static void roll(void *o,const char *s,void *at,int z,int mid){oldRoll(o,s,at,z,mid);atomic_fetch_add(&lbRoll,1);}
static void (*oldReel)(uint8_t**,unsigned,void*,int);static void reel(uint8_t **w,unsigned how,void *box,int steps){
    static const uint8_t AS[22][2]={{0},{1,0},{1,1},{1,2},{1,3},{2,0},{3,0},{3,1},{4,0},{5,0},{5,1},{6,0},{6,1},{7,0},{7,1},{7,2},{7,3},{8,0},{8,1},{9,0},{9,1},{2,0}};
    if(how<1||how>21){oldReel(w,how,box,steps);return;}
    // 两个回调照原样调：2 等到轮到这一段的那一格，3 等到这一段的第几格。配乐、片名字幕、按键跳过都在它们里面，漏了整部片子会赶拍
    if(!(VT(int,w,2,void*)(w)&255))return;const unsigned *clock=(unsigned*)(*AT(uint8_t**,0x5499e0)+0x98),from=*(unsigned*)&w[8];
    turnKeep(AS[how][0],AS[how][1],steps*.033f);oldReel(w,0,box,steps);turnGo();
    uint8_t *me=(uint8_t*)w;int cut=0;for(int i=1;i<=steps;i++){
        while(!(turnKey|=anyKey())&&*clock-from<i*33u&&atomic_load(&lbTurn)&&lb_pump());
        if(turnKey&&me[0xb9]){me[0xb8]=0;CALL(void,0x130590,void*,int)(*AT(void**,0x549900),33);cut=1;break;}      // 能跳过的片子：和回调里认出按键时做的一样
        turnKey=0;if(!filmBeat(w,i)){cut=1;break;}
    }
    atomic_store(&lbTurn,0);
    // 化到一半被按键打断：新画早放好了，可一回也没整张上过屏。不送这几张，屏上就一直是旧的，原程序接着空等下一段，一等几秒（进城那一瞬正按着确认，海面也因此等满五秒才让开，2026-12-27）
    if(cut)for(int i=0;i<4&&lb_pump();i++);
}
// 同一条时间轴上的 7、8 号指令：整幅画慢慢推、拉、摇、移（7 用第一张画，8 用第二张）。原来每 33 毫秒挪一格，还只落在整像素上，慢镜头一跳一跳。
// 这里每次上屏都按此刻的时间算位置。取画那一块的边原来是整数除以画的宽高（f1d0），两样一起放大 16 倍，就能落在十六分之一像素上。
static void panDraw(uint8_t **w,const int *v,uint8_t *pic,float k,int64_t *to){   // v：取哪一块 4 个数、贴在哪 4 个数，起、止各一组；to 是上次贴的地方，先抹掉
    uint8_t *canvas=w[1];CALL(void,0xfb80,void*,void*,int)(canvas,to,VT(int,canvas,10,void*,int)(canvas,*(int*)&w[17]));
    float r[8];for(int i=0;i<8;i++)r[i]=v[i]+(v[i+8]-v[i])*k;int64_t from[4];uint8_t *tex=*(uint8_t**)(pic+0x18);uint16_t *size=(uint16_t*)(tex+0x40),was[2]={size[0],size[1]};
    const int fine=was[0]<4096&&was[1]<4096?16:1;for(int i=0;i<2;i++){from[i]=lroundf(r[i]*fine);from[i+2]=lroundf((r[i]+r[i+2])*fine);to[i]=lroundf(r[i+4]);to[i+2]=lroundf(r[i+4]+r[i+6]);}
    size[0]*=fine;size[1]*=fine;CALL(uint64_t,0xf1d0,void*,void*,void*,void*,unsigned,void*,int,int,int)(*(void**)(canvas+0x18),to,tex,from,0,NULL,0,255,0);size[0]=was[0];size[1]=was[1];
    uint8_t *base=canvas+*(int64_t*)(*(uint8_t**)canvas-0x18);VT(void,base,7,void*)(base);
}
static uint64_t (*oldBeat)(uint8_t**);static uint64_t beat(uint8_t **w){
    const uint8_t *cmd=w[13];const int kind=*(uint16_t*)(cmd+2),n=*(int16_t*)(cmd+6)-*(int16_t*)(cmd+4);const unsigned *clock=(unsigned*)(*AT(uint8_t**,0x5499e0)+0x98);
    if((kind!=7&&kind!=8)||n<1||*clock>=*(unsigned*)&w[20]+*(int16_t*)(cmd+6)*33u)return oldBeat(w);   // 已经过点的，原来直接摆到终点
    if(VT(int,w,2,void*)(w)&255){
        const int *v=(const int*)(cmd+8),all=n+1;uint8_t *pic=w[kind==7?18:19];const unsigned from=*(unsigned*)&w[8];int64_t box[4]={v[4],v[5],v[4]+v[6],v[5]+v[7]};int frames=0;
        for(int told=0;told<all;){
            const float at=fminf(all,(int)(*clock-from)/33.f+1);panDraw(w,v,pic,at/all,box);frames++;const int due=MIN(all,(int)(*clock-from)/33);
            if(due>told){told=due;if(!filmBeat(w,told))break;}else if(!lb_pump())break;
        }
        LOG("[影片] 推移 %d 格，画了 %d 次，用了 %u 毫秒",all,frames,*clock-from);
    }
    return VT(int,w,4,void*)(w);
}
// 11、12 号指令：新画推着旧画滑进来（41830 往下、41a30 往上、41c20 往右、41e20 往左）。每格滑几个整像素、滑多远照原样，只是按每次上屏的时间算
static void slide(uint8_t **w,const int64_t *box,int steps,int way){
    if(!(CALL(int,0x41700,void*,const void*)(w,box)&255))return;                    // 旧的一屏留在 w[7]
    const int64_t *in=(const int64_t*)&w[3],far=way<2?in[3]-in[1]:in[2]-in[0],step=MAX(1,far/MAX(1,steps));const unsigned *clock=(unsigned*)(*AT(uint8_t**,0x5499e0)+0x98);
    if(VT(int,w,2,void*)(w)&255&&far>=0){
        const unsigned from=*(unsigned*)&w[8];uint8_t *canvas=w[1],*base=canvas+*(int64_t*)(*(uint8_t**)canvas-0x18);
        for(int told=0;;){
            const int ms=*clock-from,due=ms/33;const int64_t s=MIN(far,(int64_t)((ms/33.f+1)*step));int64_t a[4],b[4],c[4],d[4]={0,0,box[2]-box[0],box[3]-box[1]};memcpy(a,box,32);memcpy(b,in,32);memcpy(c,box,32);
            if(way==0){a[3]=c[1]=box[1]+s;b[1]=far-s;d[3]-=s;}else if(way==1){a[1]=c[3]=box[3]-s;b[3]=in[1]+s;d[1]=in[1]+s;}
            else if(way==2){a[2]=c[0]=box[0]+s;b[0]=far-s;d[2]-=s;}else{a[0]=c[2]=box[2]-s;b[2]=in[0]+s;d[0]=in[0]+s;}
            CALL(void,0xfb80,void*,void*,int)(canvas,NULL,0xffff00ff);CALL(void,0x10c40,void*,void*,void*,void*)(canvas,w[2],a,b);if(c[way<2]!=c[(way<2)+2])CALL(void,0x10c40,void*,void*,void*,void*)(canvas,w[7],c,d);VT(void,base,7,void*)(base);
            if(due>told){told=due;if(!filmBeat(w,told)||told*step>=far)break;}else if(!lb_pump())break;
        }
    }
    if(w[7]){VT(void,w[7],1,void*)(w[7]);w[7]=NULL;}
}
static void slideDown(uint8_t **w,const int64_t *b,int n){slide(w,b,n,0);}static void slideUp(uint8_t **w,const int64_t *b,int n){slide(w,b,n,1);}
static void slideRight(uint8_t **w,const int64_t *b,int n){slide(w,b,n,2);}static void slideLeft(uint8_t **w,const int64_t *b,int n){slide(w,b,n,3);}

#include "pics.h"
// 挂钩总表在 hooks.h。跳转已经烤在代码里（towns/host/bake.c），这里只往一页指针里填地址
static void (*oldFight)(void);static int (*oldPortFight)(void);
void logbook_install(void){
    module_t *m=NULL;for(int i=0;i<g_nmod;i++)if(!strcmp(g_mod[i].name,"main"))m=&g_mod[i];
    if(!m||strcmp(m->build_id,HOOK_BUILD))die("[挂钩] 主程序版本不符");
    lbBase=m->base;uint64_t stamp;memcpy(&stamp,lbBase+HOOK_ROOM_END-8,8);if(stamp!=hook_stamp())die("[挂钩] 这份游戏代码没有挂过钩，或者 hooks.h 改过没重烤：跑 ./main-build town");
    void **page=(void**)(lbBase+m->key_page_off),**cell=page+HOOK_CELL;uint32_t room=HOOK_ROOM+16;
    const int sea=logbook_atsea()||getenv("HP_SEA");if(sea)coast(1);          // 先备好值班用的那片海，下面要它的地址。HP_SEA：验证台上没有海面，也走海上那几条（开战只记下对手）
    ledgerBoot=logbook_afloat();
    if(mprotect(page,m->key_page_size,PROT_READ|PROT_WRITE))die("[挂钩] 指针页写不了");
    #define HOOK(at,f) *cell++=(void*)(f);
    #define KEEP(at,f,old) old=(typeof(old))(void*)(lbBase+room);room+=HOP;*cell++=(void*)(f);
    #define SEND(at,to) room+=STUB;*cell++=(void*)(to);
    #define GATE(at,to,v) room+=FORK;*cell++=(void*)(v);
    #define WORD(at,w)
    #define BODY(name,...) room+=sizeof((const uint32_t[]){__VA_ARGS__});
    #define CALLS(at,name)
    #include "hooks.h"
    mprotect(page,m->key_page_size,PROT_READ);LOG("[日志] 已接管，指针 %d 格",(int)(cell-page-HOOK_CELL));
}
