// 船厂卖的新船和原程序接的地方，由 bridge.c 引入，跟在 lantern/door.h 后面。
// 船籍簿里它就是 SHELL[k].type 那一型的一条船，桅、舱、炮、标志字照原版的格子写，存档一个字节不多；“其实是哪种新船”另记一本小账，随档存
#pragma once
#include "keel.h"
enum{KEEL_VERSION=1};
typedef struct{uint32_t version;uint8_t kind[100];}KeelBook;
static KeelBook keelBk={.version=KEEL_VERSION};
static uint8_t keelShip[KEEL_ALL][0xa8] __attribute__((aligned(16))),keelType[KEEL_ALL][0x60] __attribute__((aligned(16)));static char keelName[KEEL_ALL][24];      // 图纸船、船型记录：原版的表加不进去，照样子各捏一份
static uint8_t *(*oldType)(void*);static int (*oldEnter)(uint8_t*,int,int);
static int keelAt(void *o){                                 // 这条船是哪种新船，0 不是。图纸、改造页上那条、海面上的替身都认
    if(o==RM)return rfKeel;const int64_t d=(uint8_t*)o-keelShip[0];if(d>=0&&d<(int64_t)sizeof keelShip&&d%0xa8==0)return (int)(d/0xa8);
    const int id=lampShipNo(o),k=id>=0?keelBk.kind[id]:0;return k>=KEEL_FIRST&&k<KEEL_ALL&&SHIP(id)[0x51]==SHELL[k].type?k:0;      // 型号对不上：小账是别的船留下的，不认
}
static int keelStout(void *o){const int k=keelAt(o);return k?KEEL[k].stout-*(uint16_t*)(oldType(o)+0x1a):0;}      // 满耐久 12d750 先照旧船型算，差多少补上
static int shellNo(void *o){const int k=lampOf(o);return k?k:keelAt(o);}
static void keelMake(void);
static uint8_t *typeOf(void *o){const int k=keelAt(o);if(!k)return oldType(o);keelMake();return keelType[k];}      // 原函数 12d6c0：船型记录。名字、底价都从这里问
static void craftEnter(int id,int from);
static int enter(uint8_t *o,int from,int town){             // 原函数 124c80：船籍簿上写一条新船，谁家的都从这里过。这个号上一条船的小账先清掉。读档的半路上原程序照新开局先造一条 0 号船、再拿存档盖掉，那一下不算，不然 0 号船的小账每读一回就没了
    const int id=lampShipNo(o);if(id>=0&&!fetching)keelBk.kind[id]=0,orderBk.at[id]=0;const int r=oldEnter(o,from,town);if(id>=0&&from>=0&&from<100)keelBk.kind[id]=keelBk.kind[from];if(!fetching)craftEnter(id,from);return r;}
// 原函数 4b1e0：剧情里的“得一条船”（指令 4，七位主角一共十段）。船号写死在剧本里，1 到 4，原样写下去不看那儿有没有船。以前造的终极船会坐在这几号上，
// 剧情一演就成了小三角帆船（内测 某位玩家：荷兰人号碰上爱留西奥号）。有船就让剧情那条另坐一个空号；除了 0 号，剧本再没有按船号认船的地方
static int (*oldGrant)(void*);static int grant(void *to){const uint32_t op=**(uint32_t**)((uint8_t*)to+8);const int at=op>>16&7,plan=100+(op>>8&255),port=op&255;uint8_t *o=SHIP(at);
    if(plan>0xce||port>0x60||!(VT(int,o,2,void*)(o)&255))return oldGrant(to);
    o=CALL(uint8_t*,0x125050,void*)(W(0x14238));if(!o){LOG("[RED] 剧情给船：%d 号有人，船籍簿也满了，这条没给",at);return 1;}CALL(int,0x124c80,void*,int,int)(o,plan,port);if(at==3)CALL(void,0x1237e0,void*,const char*)(o,"\xb0\xae\xc1\xf4\xce\xf7\xb0\xc2");
    LOG("[剧情] 给船 %08x：%d 号有人，改坐 %d 号，停在 %d",op,at,lampShipNo(o),port);return 1;}
static void keelFit(uint8_t *o,int k){                      // 照图纸装：桅、舱、标志字、炮
    const Keel *q=&KEEL[k];for(int i=0;i<3;i++)o[0x23+i]=(uint8_t)q->mast[i];for(int i=0;i<11&&q->cell[i][0];i++)o[0x26+q->cell[i][0]]=(uint8_t)q->cell[i][1];
    *(uint16_t*)(o+0x4e)=(uint16_t)((*(uint16_t*)(o+0x4e)&0x8000)|q->flags);o[0x52]=(uint8_t)q->gun;
}
static void keelMake(void){                                 // 头一次用到时捏图纸；原版的表那时已经填好了
    static int done;if(done)return;done=1;
    for(int k=KEEL_FIRST;k<KEEL_ALL;k++){
        uint8_t *o=keelShip[k],*t=keelType[k];memcpy(o,SHIP(100+SHELL[k].type),0xa8);keelFit(o,k);
        memcpy(t,oldType(SHIP(100+SHELL[k].type)),0x58);gbk(keelName[k],sizeof keelName[k],KEEL[k].name);*(const char**)(t+0x10)=keelName[k];*(int64_t*)(t+0x20)=KEEL[k].base;*(uint16_t*)(t+0x1a)=(uint16_t)KEEL[k].stout;
        char *n=(char*)VT(const char*,o,3,void*)(o);if((uint8_t*)n>o&&(uint8_t*)n<o+0x46)strlcpy(n,keelName[k],19);
    }
}
static uint8_t *keelPlan(int k){return keelShip[k];}
// 我家在各港投过多少钱：签合约、军事投资、商业投资都从 bridge.c 的 invest 过。随档存成单独一本，不动船的小账，老版本照样读得回自己的船
typedef struct{uint32_t version,put[97];}StakeBook;static StakeBook stakeBk={.version=1};static int stakeOld;      // stakeOld：读的是没有这本账的老档，占着份额的港就当投过
static void stakePut(int town,int64_t gold){if(town<0||town>96||gold<=0)return;if(hp.on&&town==hp.city){HW->stake=1;LOG("[投资] 在自己家投的，不算在江户头上");return;}      // 大本营借的是江户的号
    stakeBk.put[town]=(uint32_t)MIN((int64_t)stakeBk.put[town]+gold,(int64_t)4000000000);LOG("[投资] %d 号港，这回 %lld，一共 %u",town,(long long)gold,stakeBk.put[town]);}
static int stakeHad(void){return stakeOld||stakeBk.put[95]>0;}      // 分账以前，在自己家投过没有：和江户记在一处，记着就两边都算
// 自己家：船厂是第四级盖起来的，盖到这儿花的钱比投一回资多得多，就算投过，不用再另投一笔（内测 某位玩家）。看的是眼下盖到几级，老存档读进来就认
static int stakeIn(int town){if(town<0||town>96)return 0;if(hp.on&&town==hp.city)return HW->stake||home_level()>=4;if(stakeOld){stakeOld=0;for(int i=0;i<97;i++)if(!stakeBk.put[i]&&!(hp.on&&i==hp.city)&&CALL(int,0x144270,void*,int)(TOWN(i),meHouse())&255)stakeBk.put[i]=1;}return stakeBk.put[town]>0;}
static int keelGrown(int k,int town,int need){              // 是不是它老家的港，发展到没到数：先看小海区，再照原函数 149470 的式子
    if(town<0||town>96)return 0;const uint8_t *rec=CALL(uint8_t*,0x179480,int)(town),*t=TOWN(town);int here=0;for(int i=0;i<4&&KEEL[k].zone[i]>=0;i++){here|=KEEL[k].zone[i]==rec[0x39];if(i<3&&!KEEL[k].zone[i+1])break;}
    return here&&(*(uint16_t*)(t+0x1e)+*(uint16_t*)(t+0x20)/2)/5+*(uint32_t*)(W(0)+0x10)/0x4470*30>=(unsigned)need;
}
static int keelSold(int k,int town){return stakeIn(town)&&keelGrown(k,town,KEEL[k].need);}      // 船厂卖不卖
static int64_t keelPrice(int k,void *y){int64_t w=VT(int64_t,keelShip[k],5,void*)(keelShip[k])*2;CALL(void,0x149410,void*,int64_t*)(y,&w);return w;}
// 别家的船队：原版各家就是从自己那座港的名单里随便挑船，老巢造得出新船的，三条里约有一条换成它，一队最多两条（一仗里船型越杂越占内存）。
// 照舰队号、第几条、船号算，同一队每次遇上都一样；原版的账不改，它自己后台打的仗仍按旧船算
static int keelRoll(int id,int fleet,int nth,int port,int *had){      // 这一条换不换、换成哪种，0 不换。俘来拖走的那条也问它：看见的是什么船，拖回来就是什么船
    if(fleet>61)return 0;      // 62 是海怪和幽灵船，不是船队。幽灵船的船型由海面那边定死，再挂上新船的标记两头对不上，一开战就停机，存档读一回崩一回（内测 某位玩家）
    keelMake();if(*had>=2||port<0||port>96)return 0;int can[KEEL_ALL],n=0;for(int k=KEEL_FIRST;k<KEEL_ALL;k++)if(keelGrown(k,port,KEEL[k].sail))can[n++]=k;if(!n)return 0;
    const unsigned roll=(unsigned)(fleet*31+nth*17+id*7+port*13);if(roll%100>=35)return 0;++*had;return can[roll/100%n];
}
static void keelAs(uint8_t *o,int k){const int id=lampShipNo(o);if(id>=0)keelFit(o,k),keelBk.kind[id]=(uint8_t)k;}      // 船籍簿上已有的一条，改成这种新船
static void keelTow(uint8_t *o,int k){CALL(int,0x124c80,void*,int,int)(o,100+SHELL[k].type,0x62);keelAs(o,k);CALL(void,0x1237e0,void*,const char*)(o,keelName[k]);}      // 俘来拖走的是新船：从它的底型写起，船名也用它的
static void keelGuest(RulesShip *h,int fleet,int nth,int port,int *had){
    const int k=keelRoll(h->id,fleet,nth,port,had);if(!k)return;LBShip s;shipFrom(&s,keelShip[k]);
    h->type=s.type;h->hp=h->hpMax=s.durMax;h->need=s.need;h->cap=s.cap;h->crew=(s.need+s.cap)/2;h->gun=s.gun;h->banks=s.guns;h->figure=13;h->flags=KEEL[k].flags|shellBits(k);mastsOf(h->mast,keelShip[k]);
    snprintf(h->name,sizeof h->name,"%s",KEEL[k].name);LOG("[新船] 船队 %d 第 %d 条是%s",fleet,nth,KEEL[k].name);
}
static int keelBuy(void *scene,void *y,int k){              // 原函数 b4bd0 的后半：扣钱、入册、起名、编进船队或停坞；名单那一步在页里挑过了
    uint8_t *o=CALL(uint8_t*,0x125050,void*)(W(0x14238));const int64_t w=keelPrice(k,y);if(!o||(int64_t)*ledgerGold()<w)return 0;
    CALL(void,0x665a0,void*,int64_t)(ledgerHouse(meHouse()),-w);CALL(void,0xb4ff0,void*,void*,int)(scene,o,100+SHELL[k].type);
    const int id=lampShipNo(o);if(id<0)return 0;keelAs(o,k);LBShip s;readShip(&s,id,0);VT(void,o,15,void*,int)(o,s.durMax);saveSoon=1;
    LOG("[新船] 买到%s：船 %d，型 %d，付 %lld，耐久 %d，水手 %d–%d，炮台 %d",KEEL[k].name,id,s.type,(long long)w,s.durMax,s.need,s.cap,s.guns);return 1;
}
// 照手上那条新船再造一艘。原函数 b4de0 的名单按船型认，新船底下是旧船型，认不出，所以这一条单走：入册 b4ff0、价钱、过日子 14ed60 都还是原函数。
// 工期照 b51e0 的式子，原来拿这条船和出厂的旧船型比，这里拿它和自己的图纸比：换过桅两天，添过一样装备一天，换过炮舱或别的舱室各两天，换过炮一天。keel 16 拿原版的船逐条对过
static int keelDays(void *o,void *plan){
    int d=0,guns=0,rooms=0;for(int i=0;i<3&&!d;i++)if(CALL(int,0x12d940,void*,int)(o,i)&255&&((VT(int,o,6,void*,int)(o,i)^VT(int,plan,6,void*,int)(plan,i))&255))d=2;
    for(int i=0;i<9;i++)d+=CALL(int,0x12d820,void*,int)(o,i)&255&&!(CALL(int,0x12d820,void*,int)(plan,i)&255);
    for(int i=0;i<31;i++){const int a=VT(int,o,8,void*,int)(o,i),b=VT(int,plan,8,void*,int)(plan,i);if(a==b)continue;if(a>=7&&a<=11)guns=1;else if(a>=12&&a<=20)rooms=1;}
    return d+2*guns+2*rooms+(VT(int,o,9,void*)(o)!=VT(int,plan,9,void*)(plan));
}
static int keelAgain(void **scene,void *y,int id){
    uint8_t *from=SHIP(id),*o=CALL(uint8_t*,0x125050,void*)(W(0x14238));const int k=keelAt(from);if(!k||!o||!keelSold(k,CALL(int,0x14ef40,void)()))return 0;
    int64_t w=shipValue(id)*2;CALL(void,0x149410,void*,int64_t*)(y,&w);if((int64_t)*ledgerGold()<w)return 0;const int d=keelDays(from,keelPlan(k));
    CALL(void,0xb4ff0,void*,void*,int)(scene,o,id);LBShip s;const int no=lampShipNo(o);readShip(&s,no,0);VT(void,o,15,void*,int)(o,s.durMax);      // 小账在 enter 里跟着抄过去了；满耐久要等抄完才算得对
    CALL(void,0x665a0,void*,int64_t)(ledgerHouse(meHouse()),-w);saveSoon=1;LOG("[新船] 照 %d 号再造%s：船 %d，付 %lld，%d 天，耐久 %d",id,KEEL[k].name,no,(long long)w,d,s.durMax);CALL(void,0x14ed60,void*,int)(scene[1],d);return 1;
}
static void keel_slot_none(void){memset(&keelBk,0,sizeof keelBk);keelBk.version=KEEL_VERSION;memset(&stakeBk,0,sizeof stakeBk);stakeBk.version=1;stakeOld=0;}
static void keel_slot_saved(int slot){int any=0;for(int i=0;i<100;i++){if(keelBk.kind[i]&&!keelAt(SHIP(i)))keelBk.kind[i]=0;any|=keelBk.kind[i];}side_save("keel",slot,&keelBk,any?sizeof keelBk:0);stakeIn(0);side_save("stake",slot,&stakeBk,sizeof stakeBk);}
static void keel_slot_loaded(int slot){KeelBook b;keel_slot_none();if(side_load("keel",slot,&b,sizeof b)==sizeof b&&b.version==KEEL_VERSION)keelBk=b;StakeBook s;if(side_load("stake",slot,&s,sizeof s)==sizeof s&&s.version==1)stakeBk=s;else stakeOld=1;}
// 验证台（HP_TEST 的 keel 一步，只对存档副本用）：1 v 这种新船此刻哪几座港卖；2 v 照买船那条路买一条，不经过页面；3 名下每条船报一遍；4 v 船队第 v 条除名（沉没走的那几步）；
// 11 v 当作在 v 号港投过资；14 v 进船厂照船队第 v 条再造；15 v 新旧两条逐项比；16 工期的式子和原函数对拍；17 v 把第 v 条改装几处；18 v 进船厂把第 v 条卖掉；19 v 进船厂改造第 v 条；12 哪几处在卖；5 v 照 v 型图纸另造一条普通船；20 v 船队正好 v 条；21 v 眼下这座城停坞添 v 条；22 v 进船厂给第 v 条选舰长（要加新号先在这行和下面找一遍，撞了号前一个会把后一个盖住，不报错）；6 v 老巢在 v 号港的船队，各家会换上几条；7 v 船队第 v 条在改造页上认不认得
static int keelPick;                                        // 走查用：下一回进船厂直接买它；负数是手上第几号船，keelAct 说对它做什么
static int keelAct=YD_SAME;
static void keelTry(int what,int64_t v){
    uint8_t *g=FLEET(meFleet());if(what!=3&&what!=9)keelMake();      // 3、9 故意不先捏图纸：读完档就有人来问，也得答得上
    if(what==1){char s[400]="";for(int t=0;t<97;t++)if(keelSold((int)v,t))snprintf(s+strlen(s),sizeof s-strlen(s)," %d %s",t,hpSay(townName(t)));LOG("[验] %s卖在：%s",KEEL[v].name,*s?s:" 哪儿都不卖");}
    else if(what==2){keelPick=(int)v;LOG("[验] 进船厂买%s，钱 %lld",KEEL[v].name,(long long)*ledgerGold());uint8_t *stage=*AT(uint8_t**,0x549698);const int was=*(int*)(stage+0x18);*(int*)(stage+0x18)=2;hpInside(2);*(int*)(stage+0x18)=was;keelPick=0;}
    else if(what==23){LOG("[验] 走进船厂");uint8_t *stage=*AT(uint8_t**,0x549698);const int was=*(int*)(stage+0x18);*(int*)(stage+0x18)=2;hpInside(2);*(int*)(stage+0x18)=was;LOG("[验] 出了船厂");}      // 什么都不替他选，全由按键来
    else if(what==14||what==18||what==19||what==22){const int id=g[0x20+v*16];keelPick=-1-id;keelAct=what==14?YD_SAME:what==18?YD_SELL:what==22?YD_CAPTAIN:YD_REFIT;LOG("[验] 进船厂，第 %lld 条（%d 号）%s，钱 %lld",(long long)v,id,what==14?"照样再造":what==18?"卖掉":"改造",(long long)*ledgerGold());uint8_t *stage=*AT(uint8_t**,0x549698);const int was=*(int*)(stage+0x18);*(int*)(stage+0x18)=2;hpInside(2);*(int*)(stage+0x18)=was;keelPick=0;}
    else if(what==15){                                      // 第 v 条和最后造的那条逐项比：桅、标志、31 格舱、炮、型号、哪种新船、满耐久、最少最多水手、值多少
        const int id=g[0x20+v*16];int no=-1;for(int i=0;i<100;i++)if(i!=id&&VT(int,SHIP(i),2,void*)(SHIP(i))&255&&SHIP(i)[0x51]==SHIP(id)[0x51]&&keelAt(SHIP(i))==keelAt(SHIP(id)))no=i;if(no<0){LOG("[验] RED 没有第二条");return;}
        uint8_t *a=SHIP(id),*b=SHIP(no);LBShip p,q;readShip(&p,id,0);readShip(&q,no,0);int bad=memcmp(a+0x23,b+0x23,3)!=0;bad|=2*(memcmp(a+0x26,b+0x26,31)!=0);bad|=4*(((*(uint16_t*)(a+0x4e)^*(uint16_t*)(b+0x4e))&0x7fff)!=0);bad|=8*(a[0x52]!=b[0x52]);bad|=16*(p.durMax!=q.durMax||q.dur!=q.durMax);bad|=32*(p.need!=q.need||p.cap!=q.cap||p.guns!=q.guns||p.gunCount!=q.gunCount||p.cargo!=q.cargo||p.stores!=q.stores);bad|=64*(shipValue(id)!=shipValue(no))|128*(keelAt(a)!=keelAt(b));
        char m[64],n[64];utf8(m,64,p.typeName);utf8(n,64,q.name);LOG("[验] 照样再造：%d 号 对 %d 号「%s」，%s，耐久 %d/%d，水手 %d–%d，炮台 %d 炮 %d×%d，标志 %x，不一样的 %x",id,no,n,m,q.dur,q.durMax,q.need,q.cap,q.guns,q.gun,q.gunCount,*(uint16_t*)(b+0x4e),bad);}
    else if(what==16){                                      // 工期的式子：原版 34 种，各拿出厂的样子和一百多种改法，和 b51e0 逐条比
        int n=0,bad=0,odd=0;static uint8_t o[0xa8] __attribute__((aligned(16)));unsigned dice=7;for(int t=0;t<34;t++)for(int j=0;j<120;j++){memcpy(o,SHIP(100+t),0xa8);for(int m=0;m<j%5;m++){dice=dice*1664525u+1013904223u;const unsigned r=dice>>8;if(r%4==0)o[0x23+r/4%3]=r/16%16;else if(r%4==1)*(uint16_t*)(o+0x4e)^=(uint16_t)(1u<<(r/4%9));else if(r%4==2)o[0x26+r/4%31]=r/128%24;else o[0x52]=r/4%6;}
            const int a=CALL(int,0xb51e0,void*,void*)(NULL,o),b=keelDays(o,SHIP(100+t));n++;if(t==21){odd+=a!=b;continue;}if(a!=b&&bad++<4)LOG("[验] RED 型 %d 第 %d 种：原 %d 我 %d",t,j,a,b);}LOG("[验] 工期式子：%d 种，不对的 %d；21 型另算，差的 %d（原程序自己的船型表和图纸船就不一样，没改过也要两天）",n,bad,odd);}
    else if(what==17){uint8_t *o=SHIP(g[0x20+v*16]);int c=-1;for(int i=0;i<31;i++){if(c<0&&o[0x26+i]==10)c=i;}if(c>=0)o[0x26+c]=9;o[0x52]=(uint8_t)(o[0x52]==5?1:5);*(uint16_t*)(o+0x4e)^=1;LOG("[验] 改装第 %lld 条：货舱 %d 换物资仓，炮换 %d，标志 %x",(long long)v,c,o[0x52],*(uint16_t*)(o+0x4e));}
    else if(what==24)for(int k=KEEL_FIRST;k<KEEL_ALL;k++){      // 每种新船：剩 5 点往死里修修到几、满耐久扣 1 点剩几。前头走眼下的 12ee40，后头走原函数
        keelMake();uint8_t *o=keelShip[k];const int top=CALL(int,0x12d750,void*)(o),was=VT(int,o,11,void*)(o);int r[4];
        for(int i=0;i<4;i++){VT(void,o,15,void*,int)(o,i&1?top:5);if(i<2)CALL(void,0x12ee40,void*,int)(o,i&1?-1:400);else oldMend(o,i&1?-1:400);r[i]=VT(int,o,11,void*)(o);}
        VT(void,o,15,void*,int)(o,was);LOG("[验] 修%s：满 %d，底船满 %d｜修到 %d，扣一点剩 %d｜原函数修到 %d，扣一点剩 %d",KEEL[k].name,top,oldStout(o),r[0],r[1],r[2],r[3]);}
    else if(what==11){stakePut((int)v,1);LOG("[验] 当作在 %lld 号港投过资",(long long)v);}
    else if(what==13){                                      // 每条船、每座老家港：差一点不卖，刚好就卖；没投过资到了数也不卖。量完放回去
        int pairs=0,bad=0,free=0;for(int k=KEEL_FIRST;k<KEEL_ALL;k++)for(int t=0;t<97;t++){uint8_t *y=TOWN(t);const uint32_t was=stakeBk.put[t];uint16_t *d=(uint16_t*)(y+0x1e),*m=(uint16_t*)(y+0x20);const uint16_t d0=*d,m0=*m;if(!keelGrown(k,t,0)){stakeBk.put[t]=1;*d=*m=9999;bad+=keelSold(k,t);*d=d0;*m=m0;stakeBk.put[t]=was;continue;}
            const int need=(KEEL[k].need-(int)(*(uint32_t*)(W(0)+0x10)/0x4470*30))*5;pairs++;*m=need>9999?(need-9999)*2:0;*d=(uint16_t)MIN(need,9999);stakeBk.put[t]=1;const int just=keelSold(k,t);stakeBk.put[t]=0;free+=keelSold(k,t);stakeBk.put[t]=1;*d-=1;const int less=keelSold(k,t);if(!just||less){bad++;LOG("[验] RED %s %d：刚好 %d，差一点 %d",KEEL[k].name,t,just,less);}*d=d0;*m=m0;stakeBk.put[t]=was;}
        LOG("[验] 门槛：老家港 %d 处，刚好卖、差一点不卖，不对的 %d；到了数没投资也卖的 %d",pairs,bad,free);}
    else if(what==12){int all=0;for(int k=KEEL_FIRST;k<KEEL_ALL;k++)for(int t=0;t<97;t++)if(keelSold(k,t)){all++;LOG("[验] 在卖 %s %d %s",KEEL[k].name,t,hpSay(townName(t)));}LOG("[验] 第 %d 天，97 座港乘 13 条，在卖 %d 处",*(int*)(W(0)+0x10)/48,all);}
    else if(what==9){for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP){uint8_t *o=SHIP(g[0x20+k*16]),*t=CALL(uint8_t*,0x12d6c0,void*)(o);LOG("[验] 没进过船厂就问第 %d 条：船型名 %s，底价 %lld，值 %lld",k,hpSay(VT(const char*,t,3,void*)(t)),(long long)VT(int64_t,t,5,void*)(t),(long long)shipValue(g[0x20+k*16]));}}
    else if(what==8){LOG("[验] 照常进船厂");uint8_t *stage=*AT(uint8_t**,0x549698);const int was=*(int*)(stage+0x18);*(int*)(stage+0x18)=2;hpInside(2);*(int*)(stage+0x18)=was;}      // 照常进船厂，让外头按键
    else if(what==3){for(int i=0;i<100;i++){uint8_t *o=SHIP(i);if(!(VT(int,o,2,void*)(o)&255)){if(keelBk.kind[i])LOG("[验] 船号 %d 空着，小账还记着 %d，认作 %d",i,keelBk.kind[i],keelAt(o));continue;}LBShip s;readShip(&s,i,0);char a[64],b[64];utf8(a,sizeof a,s.name);utf8(b,sizeof b,s.typeName);const int in=g[0x20]==i||g[0x30]==i||g[0x40]==i||g[0x50]==i||g[0x60]==i;
        if(in||keelBk.kind[i]||keelAt(o))LOG("[验] 船 %d %s（%s）型 %d 小账 %d 认作 %d｜耐久 %d/%d 水手 %d–%d 舱 物%d 货%d 兵%d 炮台%d 炮 %d×%d 标志 %x｜值 %lld",i,a,b,s.type,keelBk.kind[i],keelAt(o),s.dur,s.durMax,s.need,s.cap,s.stores,s.cargo,s.marines,s.guns,s.gun,s.gunCount,*(uint16_t*)(o+0x4e),(long long)shipValue(i));}}
    else if((what==4||what==7)&&g[0x20+v*16]==NOSHIP)LOG("[验] RED 第 %lld 条没有船",(long long)v);
    else if(what==4){const int id=g[0x20+v*16];strikeOff(g,(int)v);LOG("[验] 第 %lld 条（%d 号）除名，小账还记着 %d，认作 %d",(long long)v,id,id<100?keelBk.kind[id]:-1,id<100?keelAt(SHIP(id)):-1);}
    else if(what==20){for(int k=4;k>=v&&k>0;k--)if(g[0x20+k*16]!=NOSHIP)strikeOff(g,k);int id[5];for(int k=0;k<5;k++){id[k]=g[0x20+k*16];if(id[k]==NOSHIP&&k<v)id[k]=ledgerBuild((3+5*k)%34);}reorder(g,id);LOG("[验] 船队 %d %d %d %d %d",g[0x20],g[0x30],g[0x40],g[0x50],g[0x60]);}
    else if(what==21){int n=0;for(int i=0;i<v;i++){const int id=ledgerBuild((4+7*i)%34);if(id!=NOSHIP)SHIP(id)[0x54]=g[0x78],n++;}LOG("[验] %d 号城停坞添 %d 条",g[0x78],n);}
    else if(what==5){const int id=ledgerBuild((int)v);LOG("[验] 照 %lld 型造了 %d 号船，小账 %d，认作 %d",(long long)v,id,id<100?keelBk.kind[id]:-1,id<100?keelAt(SHIP(id)):-1);}
    else if(what==6){int ships=0,mine=0,fleets=0,most=0;for(int f=0;f<0x3f;f++){int had=0;for(int k=0;k<5;k++){RulesShip h={.id=100+(f*5+k)%34};ships++;keelGuest(&h,f,k,(int)v,&had);}mine+=had;fleets+=had>0;most=MAX(most,had);}LOG("[验] 老巢在 %lld 号港：%d 条船里换了 %d 条，%d 支队里有，一队最多 %d",(long long)v,ships,mine,fleets,most);}
    else if(what==7){uint8_t *o=SHIP(g[0x20+v*16]);memcpy(RM,o,0xa8);rfKeel=keelAt(o);LOG("[验] 改造页上：认作 %d，满耐久 %d",keelAt(RM),CALL(int,0x12d750,void*)(RM));rfKeel=0;}
}
