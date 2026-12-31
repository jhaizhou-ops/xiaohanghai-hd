// 借牌的验证台。HP_TEST="一步;一步;…"，头一次进到城镇主循环时在游戏自己的线程上照着做；只对存档副本用。每一步的说明在 hpStep 里。
static int holder(int slot);static int dutyOf(int slot);
static void belong(int,int);static void marketPorts(void);static int proofs(int*,int*,int);static int portNow(void);static void spotOf(void *o,int slot,float *x,float *y);static int wonderSea(int port);static void sightSeen(int bits);                                 // play/landmark/wonder.h
// 该看哪些字节，由外面的脚本定（qa/）。这里只摆布局面、照实打印。
int crest_worn(void);static int townsOf(int);static int denTry(int);                                     // ui/logbook/games/rules.h
static uint8_t *goodOf(int);static int towed(int);static void lootTry(const int64_t *v);      // ui/logbook/loot.h
static void lampHint(LBTavern *t);static int stakeIn(int town);static void proofTell(CoreBooks *b);static void huntTry(int maps,int keep);static void asksTry(int);static void whisperTry(int,int,int);static void whisperAll(void);static void whisperFull(void);static void wordsTry(void);static void rumorsShow(void);static int wGlide,brief(int64_t,const char*);static void briefLearn(void);static void millTry(int);      // play/lantern/door.h、ui/logbook/hunt.h
#include "../tavern/love.h"
static int smithOff(char name[64]),fits(int slot,int who),dutyOf(int slot);static void deck(void);      // ui/logbook/bridge.c
static int lovePlayed(int),loveWith(int),landing(uint8_t*,int,int*);                  // play/tavern/door.h、ui/logbook/watch.h
static int roomOf(int town);                                // ui/logbook/tavernrules.h
static int grantShare(int h,int t,int n);static void dueDrill(int full);                             // ui/logbook/duerules.h
static void risenTry(int many,int64_t war,int64_t trade);      // ui/logbook/risen.h
static void lampTry(int what,int64_t v);                    // play/lantern/door.h
static void craftTry(int what,int64_t v,int64_t w);         // play/shells/craft.h
static size_t craftFrom(int id,const char *list,int nth);
static int vogueDays(uint8_t*,int);                         // ui/logbook/bridge.c
static void keelTry(int what,int64_t v);                    // play/shells/door.h
static int freeShips(int*);static int (*oldGrant)(void*);static void towSay(void);static int64_t shipValue(int);static void lb_watch(const LBWatch*);static int fight(void*,unsigned,unsigned,int64_t*);static uint8_t *perils(void);static uint32_t *taleAt(int);    // ui/logbook/watch.h、yardrules.h
static uint64_t hpSum(const uint8_t *p,int n){return hbHash(p,n);}
static const char *hpSay(const char *gbk){static char s[4][80];static int k;char *d=s[k++&3];utf8(d,80,gbk);return d;}
static int hpHolds(int id){int l[LB_ITEMS+8];uint8_t a[4]={0},b[4]={0};const int n=CALL(int,0x7b830,int*,void*,void*)(l,a,b);for(int i=0;i<n;i++)if(l[i]==id)return 1;return 0;}      // 宝物页上有没有这一件
static uint8_t hpWas[97][HP_DYN+HP_FIX];
static void hpSnap(uint8_t to[97][HP_DYN+HP_FIX]){for(int i=0;i<97;i++){memcpy(to[i],hpDyn(i),HP_DYN);memcpy(to[i]+HP_DYN,hpFix(i),HP_FIX);}}
static void hpHex(const char *t,const uint8_t *p,int n){char h[HP_FIX*2+1];for(int i=0;i<n;i++)sprintf(h+2*i,"%02x",p[i]);LOG("[验] %s %s",t,h);}
static void hpDiff(void){                                  // 九十七座城的两块记录，和上次 snap 逐字节比
    static uint8_t now[97][HP_DYN+HP_FIX];hpSnap(now);int towns=0,bytes=0;for(int i=0;i<97;i++){int n=0;char s[400];int k=0;s[0]=0;for(int j=0;j<HP_DYN+HP_FIX;j++)if(now[i][j]!=hpWas[i][j]){n++;if(k<360)k+=snprintf(s+k,sizeof s-k," %x:%02x>%02x",j,hpWas[i][j],now[i][j]);}if(n){towns++;bytes+=n;if(towns<=6)LOG("[验] 城 %d 变了 %d 字节%s",i,n,s);}}
    LOG("[验] 比 97 座城、%d 字节：变了 %d 座、%d 字节",97*(HP_DYN+HP_FIX),towns,bytes);
}
static void roadsOf(int fresh);static LBRoads roadBook;static int hpWare=-1;
static int hpGold[5];static unsigned hpDie=1;static int hpRoll(int n){hpDie=hpDie*1664525u+1013904223u;return (int)((hpDie>>8)%(unsigned)n);}
static void hpDeal(void);
static void hpAims(void){                                  // haggle 5：标了会评上黄金航线的，真卖一回看评没评。一半时候只卖标了的一舱，一半时候全卖
    int mark[25],id[25],n=0,m=0,at[25];for(int s=0;s<tr.nShips;s++)for(int k=0;k<5;k++){const LBHold *h=&tr.ship[s].hold[k];if(h->id>=NOGOODS)continue;mark[n]=h->gold;id[n]=h->id;at[n++]=s*5+k;m+=h->gold;}
    for(int i=0;i<0x69;i++)*(int*)(W(0x1df98)+i*0x48)=0;hpWare=-1;const int one=n&&hpRoll(2);if(one){int k=hpRoll(n);for(int t=0;t<n&&m&&!mark[k];t++)k=(k+1)%n;hpWare=at[k];}
    hpDeal();int right=0,wrong=0,shy=0,no=0;char t[200]="";for(int i=0;i<n;i++){if(hpWare>=0&&hpWare!=at[i])continue;const int got=*(int*)(W(0x1df98)+id[i]*0x48)==1;if(mark[i]){if(got)right++;else wrong++,snprintf(t+strlen(t),sizeof t-strlen(t)," %d号",id[i]);}else if(got)shy++;else no++;}
    hpGold[0]+=right;hpGold[1]+=wrong;hpGold[2]+=shy;hpGold[3]+=no;hpGold[4]++;hpWare=-1;LOG("[验] 黄金 %s 会计 %d %s：标了也评上 %d，标了没评上 %d%s，没标也评上 %d，都不是 %d",hpSay(townName(tradeTown)),tr.clerk,one?"卖一舱":"全卖",right,wrong,t,shy,no);
}
static void hpDeal(void){              // haggle：替玩家在买卖页上点，走的还是原程序成交那几步
    int did=0;for(int s=0;s<tr.nShips;s++)for(int k=0;k<tr.ship[s].cargo&&k<5;k++){const LBHold *h=&tr.ship[s].hold[k];if(hpHaggle==2||hpHaggle==5){if(h->id<NOGOODS&&(hpHaggle==2||hpWare<0||hpWare==s*5+k))lb_trade_do(s,T_SELL+k),lb_pump(),did++;}      // 页上一帧顶多一下：不走帧，原窗口写的字攒着不放，卖到二十几舱就要不到内存
        else if(h->id>=NOGOODS)for(int i=0,w=(did+0)%MAX(1,tr.nWares);i<tr.nWares;i++,w=(w+1)%tr.nWares)if((hpWare<0||tr.ware[w].id==hpWare)&&tr.ware[w].left>0){const int64_t was=tr.buy;lb_trade_do(s,T_BUY+w);if(tr.buy!=was){did++;break;}}}
    const int64_t buy=tr.buy,sell=tr.sell;const int shut=lb_trade_close(1);LOG("[验] 在 %s %s %d 舱，付 %lld 收 %lld，成交 %d",hpSay(townName(tradeTown)),hpHaggle==2?"卖":"买",did,(long long)buy,(long long)sell,shut);if(!shut)lb_trade_close(0);
}
static void hpReport(void){
    uint8_t *g=FLEET(meFleet());LOG("[验] 在店 %d｜95 台上 %016llx｜台下 %016llx｜船 停%d 海%d｜当前城 %d｜日 %d｜钱 %lld｜藏 %d",hp.on,hpSum(hpDyn(95)+HP_HEAD,HP_DYN-HP_HEAD),hpSum(hp.dyn+HP_HEAD,HP_DYN-HP_HEAD),g[0x78],g[0x98]>>3&1,CALL(int,0x14ef40,void)(),*(int*)W(0x10),(long long)*ledgerGold(),hpHids);
    if(hp.has){const uint8_t *y=hp.on?hpDyn(95):hp.dyn;LOG("[验] 大本营：%s 发展度 %d 武装 %d 待投 %lld 份额 %d:%d 木材行情 %d 柜台 %d %d %d %d %d",hpSay((const char*)(hp.on?hpFix(95):hp.fix)),*(uint16_t*)(y+0x1e),*(uint16_t*)(y+0x20),(long long)*(int64_t*)(y+0x28),y[0x18],y[0x19],*(uint16_t*)(y+0x56),y[0x3c]-y[0x3d],y[0x42]-y[0x43],y[0x48]-y[0x49],y[0x4e]-y[0x4f],y[0x54]-y[0x55]);}
    char s[700];int k=0,all=0,home=0;s[0]=0;for(int i=0;i<100;i++)if(SHIP(i)[0x51]!=0x28){all++;home+=hpLoose(i);if(k<600)k+=snprintf(s+k,sizeof s-k," %d(型%d 在%d%s)",i,SHIP(i)[0x51],SHIP(i)[0x54],hpLoose(i)?" 大本营":"");}LOG("[验] 名下的船%s",s);LOG("[验] 共 %d 条，停在大本营 %d 条",all,home);
}
static void hpPeek(void){                                  // 店里的函数眼里，95 号城有谁
    int on[8],ids[100],n=CALL(int,0x9e380,int,int*)(95,on),m=CALL(int,0x125870,void*,int*,unsigned)(W(0x14238),ids,95),a=0,b=0;
    for(int i=0;i<0x3f;i++){uint8_t *f=FLEET(i);if(!(VT(int,f,4,void*)(f)&255)||i==meFleet())continue;a+=CALL(int,0x503d0,void*)(f)==95;b+=f[0x7b]==95;}
    uint8_t *job=CALL(uint8_t*,0x177d80,void)()+0x680;LOG("[验] 95 号城眼下：叫 %s，自家地方舰队 %d 支，别家舰队 %d 支，要来的 %d 支，停着的船 %d 条，委托 类%d 送%d",hpSay(townName(95)),n,a,b,m,job[9],job[0xf]);
}
static int hpDocked=-1;static void hpDice(void){static int on=-1;if(on<0)on=getenv("HP_DICE")!=NULL;if(on)hpDocked=FLEET(meFleet())[0x78],CALL(void,0x2b7370,unsigned)(*(uint32_t*)W(0x10)*7919u);}   // 每半小时按日子重新播种：店里多掷几次骰子也不影响世界怎么走，两趟才好逐字节比
static void (*oldDays)(void*,int);static void hpStill(void *scene,int n){}
static uint8_t *hpScene(void){return *AT(uint8_t**,0x5496f8);}
#include "../../ui/logbook/tale.h"
#include "talecheck.h"
static void hpBuilt(int site){                             // 造一座盖好的大本营：走买下、升级那条路，再定成老验证用的规模
    hpFound(site,"\xb1\xb1\xb3\xbd\xb8\xdb");for(int k=2;k<=HR_LAST;k++)home_rise(k);hpGrow(HR_LAST);*(uint16_t*)(hp.dyn+0x1e)=6000;*(uint16_t*)(hp.dyn+0x20)=3000;      // 北辰港
}
// 下一回上岸，城还没画出来的时候翻开第几类页（qa/长跑/上岸各屏.py）。bridge.c 的 ashore 里叫，平时 hpPage 是 0，什么都不做
static int hpPage,hpWhat;static int enlistShow(int),lampNight(int);static void lampFeat(int,const char*,const char*),gainLater(int);static int gainShow(int,const char*);void lb_volume(int,int,int);static int quest(int,int,int64_t,int64_t);
static void hpLanded(int port){
    const int k=hpPage;if(!k)return;hpPage=0;LOG("[验] 上岸途中翻开第 %d 类",k);
    if(k==1)utter(NULL,0,person(31),"\xb5\xbd\xb8\xdb\xc1\xcb\xa1\xa3");      // 到港了。
    else if(k==2)CALL(int,0x8f780,int)(0x7d);               // 原程序问是不是
    else if(k==3)enlistShow(31);else if(k==4)logbook_love(hero(),0,0,NULL);else if(k==5)lampFeat(1,"验","验");
    else if(k==6){coreAir.lamp=(uint32_t)port+1;lampNight(port);}else if(k==7)ITEM(hpWhat)[0x4c]=(ITEM(hpWhat)[0x4c]&~2)|1,lb_land(hpWhat);
    else if(k==9)quest(0,0x45,0,0x191);else if(k==10)logbook_rite(15,114);else if(k==11)saveLost();else if(k==12)mergeShow(hpWhat);else LOG("[验] 没有这一类");
    LOG("[验] 第 %d 类收了",k);
}
static int hpCopies(const char *when){
    uint8_t *t=CALL(uint8_t*,0x177c00,void)(),*g=FLEET(meFleet());char b[400]="",c[200]="";int n=0,m=0,own=0;for(int i=0;i<20;i++)if(t[i*0x38+8+0x18]!=NOSHIP)own+=i<5,n+=snprintf(b+n,sizeof b-n," %d格=船%d",i,t[i*0x38+8+0x18]);
    for(int k=0;k<5;k++)m+=snprintf(c+m,sizeof c-m," 船%d→%d格",g[0x20+k*16],g[0x21+k*16]);LOG("[验] 替身，%s：自家五格占了 %d｜%s｜船队%s｜战位 %d %d %d %d",when,own,b,c,FORCE[0x3a40],FORCE[0x3a44],FORCE[0x3a48],FORCE[0x3a4c]);return own;
}
// HP_SPIN=多少回：海上每交一班就把船队转一圈（头一条排到末尾，换旗舰），和船厂里编组走同一处，看替身的格子涨不涨。HP_OPENING=1：头一回先补到五条船，再照原函数 61ea0 给自家摆上替身、登在战位 0
static void hpSpin(void){
    static int left=-1,k;if(left<0)left=getenv("HP_SPIN")?atoi(getenv("HP_SPIN")):0;if(!left)return;left--;uint8_t *q=FLEET(meFleet());if(!k&&getenv("HP_OPENING")&&*getenv("HP_OPENING")){for(int j=0;j<5;j++)if(q[0x20+j*16]==NOSHIP){const int id=ledgerBuild(28);CALL(int,0x4dcc0,void*,int,int)(q,id,6);SHIP(id)[0x50]=noOne();setShip(id,60,30);}CALL(int,0x61ea0,void*,int,int,int)(FORCE,0,meFleet(),5);hpCopies("给自家摆上以后");}int id[5],n=0;for(int j=0;j<5;j++)if(q[0x20+j*16]!=NOSHIP)id[n++]=q[0x20+j*16];
    const int first=id[0];for(int j=0;j+1<n;j++)id[j]=id[j+1];id[n-1]=first;for(int j=n;j<5;j++)id[j]=NOSHIP;reorder(q,id);char s[40];snprintf(s,sizeof s,"编组第 %d 回",++k);hpCopies(s);
}
// 位子和名单对账：1 到 3 组每组五个，占着的得有登在那一组的船队认领。返回没人认的个数
static int hpStray(char *why,int room){
    uint8_t *t=CALL(uint8_t*,0x177c00,void)();int bad=0;*why=0;for(int i=5;i<20;i++){const int s=t[8+i*0x38+0x18];if(s==NOSHIP)continue;const int f=FORCE[0x3a40+i/5*4];int ok=0;for(int k=0;f<0x45&&k<5;k++)ok|=FLEET(f)[0x21+k*16]==i&&FLEET(f)[0x20+k*16]==s;
        if(!ok){bad++;snprintf(why+strlen(why),room-strlen(why)," %d格=船%d（登着 %d）",i,s,f);}}
    return bad;
}
static int feud(uint8_t*);static void putOut(void);static int wFoe,wDock,wBeast,eventNow(void);static const char *omenName(int);                                            // watch.h：这一班碰上的船队
static void lookTry(int);static void gnaw(const int64_t *v,int n);
// 在船多的海里来回走，每班对一次账：哪一班多出没人认的位子，当场打出来。fightIt：碰上就打，结果和对方沉了哪几条轮着来
static int loose(int,int);                                // watch.h
static void hpProwl(int n,int fightIt){
    uint8_t *g=FLEET(meFleet());static uint8_t was[0x45][0xd8];int old=0,said=0,met=0,most=0,reg=0;uint8_t slot[16];char why[600];const int64_t cx=*(int64_t*)(g+0x68),cy=*(int64_t*)(g+0x70);old=hpStray(why,sizeof why);LOG("[验] 开走前没人认的 %d 个：%s",old,why);
    for(int i=0;i<25&&fightIt;i++)if(i!=meHouse()&&(VT(int,ledgerHouse(i),4,void*)(ledgerHouse(i))&255))CALL(void,0x66e20,void*,unsigned,int,int)(ledgerHouse(i),meHouse(),2,0x1a);
    uint8_t mine[5][0xa8],team[0x50];memcpy(team,g+0x18,0x50);for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP)memcpy(mine[k],SHIP(g[0x20+k*16]),0xa8);      // 粮水、船况每班还原：要走几千班，只看别家的位子
    for(int i=0;i<n&&running();i++){
        for(int k=0;k<5;k++)if(team[8+k*16]!=NOSHIP)memcpy(SHIP(team[8+k*16]),mine[k],0xa8),g[0x20+k*16]=team[8+k*16];g[0x79]=0;
        for(int f=0;f<0x45;f++)memcpy(was[f],FLEET(f),0xd8);memcpy(slot,FORCE+0x3a40,16);static int at=-1,run;if(at>=0&&(run>45||!((VT(int,FLEET(at),4,void*)(FLEET(at))&255)&&FLEET(at)[0x98]>>3&1)))at=-1;for(int q=0,z=CALL(int,0x8c4e0,int)(0x45);at<0&&q<0x45;q++){const int k=(q+z)%0x45;if(k!=(int)meFleet()&&k!=62&&(VT(int,FLEET(k),4,void*)(FLEET(k))&255)&&FLEET(k)[0x98]>>3&1)at=k,run=0;}const int off=180-run++*4;      // 随便盯上一支在路上的，从一百八十格慢慢靠过去
        LBWatch w={.ticks=1,.x=(int)(at<0?cx:*(int64_t*)(FLEET(at)+0x68)+MAX(off,20)),.y=(int)(at<0?cy:*(int64_t*)(FLEET(at)+0x70)+20)};lb_watch(&w);const int foe=wFoe;
        int now=hpStray(why,sizeof why);if(now>old&&said++<12){LOG("[验] RED 第 %d 班漏了 %d→%d：%s｜对手 %d 怪 %x 事 %x",i,old,now,why,foe,wBeast,eventNow());for(int k=1;k<4;k++){const int f=slot[k*4];if(f<0x45){char a[90]="",b[90]="";for(int j=0;j<5;j++)snprintf(a+strlen(a),90-strlen(a)," %d/%d",was[f][0x20+j*16],was[f][0x21+j*16]),snprintf(b+strlen(b),90-strlen(b)," %d/%d",FLEET(f)[0x20+j*16],FLEET(f)[0x21+j*16]);LOG("[验]   原来登在 %d 的 %d 号队：船/位%s → %s，在干 %d→%d 标记 %02x→%02x，如今这组登着 %d",k,f,a,b,was[f][0x7a],FLEET(f)[0x7a],was[f][0x98],FLEET(f)[0x98],FORCE[0x3a40+k*4]);}}}
        old=now;if(now>most)most=now;for(int k=1;k<4;k++)reg+=FORCE[0x3a40+k*4]<0x45;
        if(foe>=0&&foe<0x45){met++;if(fightIt){uint8_t *q=FLEET(foe);const int64_t x=*(int64_t*)(q+0x68),y=*(int64_t*)(q+0x70);LBWatch r={.what=2,.arg=foe,.arg2=met%4,.arg3=(unsigned)(met*7%31),.x=(int)x+20,.y=(int)y+20};lb_watch(&r);now=hpStray(why,sizeof why);if(now>old&&said++<12)LOG("[验] RED 第 %d 班，跟 %d 号打完（结果 %d 沉 %02x）漏了 %d→%d：%s",i,foe,met%4,met*7%31,old,now,why);old=now;if(now>most)most=now;}}
    }
    LOG("[验] 走了 %d 班，登记 %d 班次，碰上 %d 回，漏了 %d 次，最多 %d 个没人认",n,reg,met,said,most);
}
// ---- 内测修这批自己的几步，加在这里头，不和别的线挤一处 ----
static int cap_(int k){uint8_t *f=FLEET(meFleet());return f[0x20+k*16]==NOSHIP?-1:CALL(int,0x1233a0,void*)(SHIP(f[0x20+k*16]));}      // 第几条船的船长是几号人
static int mendStep(const char *w,const int64_t *v,int n){
    #define IS(x) !strcmp(w,x)
    if(IS("store")){for(int i=0;i<n;i++){own((int)v[i],0,0);ITEM((int)v[i])[0x4c]|=2;}LOG("[验] 仓库里添了 %d 件",n);}
    else if(IS("suits")){                                  // suits 几号人(-1 主角) 宝物号…：戴上它，任每一种岗位各加多少（原函数 e63c0），眼下这个岗位真算进本事里多少（e6630 戴和不戴的差）
        const int id=v[0]<0?hero():(int)v[0];uint8_t *o=person(id);for(int i=1;i<n;i++){const int it=(int)v[i];uint8_t *t=ITEM(it);const uint8_t old=o[0x2d];int need=t[0x49],k=need==0x18?5:CALL(uint8_t*,0x11ca0,unsigned)(need)[0x10];char s[300]="";
            o[0x2d]=NOITEM;const int bare=CALL(int,0xe6630,void*,int)(o,k);o[0x2d]=(uint8_t)it;for(int d=0;d<=24;d++)snprintf(s+strlen(s),sizeof s-strlen(s)," %d",CALL(int,0xe63c0,void*,int,int,int)(o,k,d,2)&255);const int with=CALL(int,0xe6630,void*,int)(o,k),on=lb_active(id,2,it);o[0x2d]=old;
            char a[64];utf8(a,64,VT(const char*,t,2,void*)(t));LOG("[验] 是我方 %d 在主舰队 %d 免看岗 %d，五条船的船长 %d %d %d %d %d",CALL(int,0xe55a0,void*)(o)&255,CALL(int,0xe67b0,void*)(o)&255,CALL(int,0x809a0,void*,int)(CALL(void*,0x177c20,void)(),id)&255,cap_(0),cap_(1),cap_(2),cap_(3),cap_(4));LOG("[验] 人 %d 岗 %d｜%s 要岗 %d、写 +%d｜各岗%s｜真算进去 %d，页上说%s",id,jobOf(id),a,need,t[0x4a],s,with-bare,on?"生效":"不生效");}}
    else if(IS("tally")){                                  // tally 城 份额：这座城自家占这么多，会计换成老手（会计术够 160），好看“跟别家匀、单价加倍”那一档
        uint8_t *y=hpDyn(v[0]);y[0x18]=meHouse();y[0x19]=(uint8_t)v[1];y[0x1a]=y[0x1c]=HP_NOBODY;y[0x1b]=y[0x1d]=0;y[0x10]|=3;const int who=CALL(int,0xf32e0,void*,int)(W(0x20+0x3a50),3);
        if(who!=noOne()){uint8_t *o=person(who);*(uint64_t*)(o+0x18)=*(uint64_t*)(o+0x20)=400000;LOG("[验] 会计 %d 号，会计术 %d，份额 %d",who,CALL(int,0xe64c0,void*,int,int)(o,4,0x14),y[0x19]);}else LOG("[验] 没有会计");}
    else if(IS("carve")){                                  // carve 城 自家份额 甲份额 乙份额 甲关系 乙关系 甲的本据地在不在这儿（0 不相干 1 同盟 2 交战）：摆好这座城的份额，甲乙是头两家还在的别家
        uint8_t *y=hpDyn(v[0]);int id[2],m=0;for(int i=0;i<25&&m<2;i++)if(i!=meHouse()&&(VT(int,ledgerHouse(i),4,void*)(ledgerHouse(i))&255)&&CALL(int,0x664d0,void*)(ledgerHouse(i))!=v[0])id[m++]=i;
        const uint8_t s[6]={v[1]?meHouse():0x1a,v[1],v[2]?id[0]:0x1a,v[2],v[3]?id[1]:0x1a,v[3]};memcpy(y+0x18,s,6);y[0x10]|=3;for(int k=0;k<2;k++)CALL(void,0x66e20,void*,unsigned,int,int)(ledgerHouse(id[k]),meHouse(),(int)v[4+k],0x1a);if(v[6])CALL(void,0x66580,void*,int)(ledgerHouse(id[0]),(int)v[0]);
        LOG("[验] 份额 %d 城（%d %d %d 号）：自家 %d，%s %d（关系 %d，留底 %d），%s %d（关系 %d）",(int)v[0],(int)meHouse(),id[0],id[1],y[0x19],hpSay(CALL(const char*,0x657c0,void*)(ledgerHouse(id[0]))),y[0x1b],CALL(int,0x667f0,void*,unsigned)(ledgerHouse(meHouse()),id[0])&255,v[6]?CALL(int,0x633c0,void*,int)(CALL(void*,0x177bd0,void)(),id[0]):0,hpSay(CALL(const char*,0x657c0,void*)(ledgerHouse(id[1]))),y[0x1d],CALL(int,0x667f0,void*,unsigned)(ledgerHouse(meHouse()),id[1])&255);}
    else if(IS("owed")){uint8_t *j=CALL(uint8_t*,0x177d80,void)()+0x680;j[8]=v[1];j[9]=v[2]?8:9;j[0xe]=v[0];CALL(uint8_t*,0x177c40,void)()[0x35ac]&=~8;if(v[2]==1)CALL(void,0x7fb20,void*)(ITEM(v[0]));LOG("[验] 委托找 %d 号宝物，%d 号城托的，归自己 %d",(int)v[0],(int)v[1],CALL(int,0x7fe90,void*)(ITEM(v[0]))&255);}      // owed 宝物 托的城 [1 已经到手]。没到手的按“埋在某处”那一类：“购买宝物”的那件原版总摆在哪座城里卖，凭空塞一件会查不到海域
    else if(IS("shares")){const uint8_t *y=hpDyn(v[0]);LOG("[验] 份额 %d 城眼下：%d:%d %d:%d %d:%d",(int)v[0],y[0x18],y[0x19],y[0x1a],y[0x1b],y[0x1c],y[0x1d]);}
    else if(IS("shops")){for(int k=1;k<9;k++){char t[600]="";int c=0;for(int i=0;i<97;i++)if(!(CALL(int,0x143470,void*,int)(TOWN(i),k)&255)&&c++<60)snprintf(t+strlen(t),sizeof t-strlen(t)," %d",i);LOG("[验] 没有第 %d 种店的 %d 座：%s",k,c,t);}}      // 1 交易所 2 造船厂 3 码头 4 酒馆 5 行会 6 王宫 7 总督府 8 旅馆
    else return 0;
    #undef IS
    return 1;
}
static void soulsOut(CoreReport *r);static int fight(void*,unsigned,unsigned,int64_t*);static void reply(void);static uint64_t wScene[0x80];static int wFoe,wBeast;static int eventNow(void);static int afloat(int k);static void parted(int foe,int result,unsigned lost);static void lb_watch(const LBWatch*);
static void hpSail(int n){                                 // 海上直开：每班一格，走 18
    static int seen;uint8_t *g=FLEET(meFleet());int told=0,beast=0;for(int i=0;i<n&&running();i++){LBWatch q={.ticks=1,.x=(int)*(int64_t*)(g+0x68)-(n>1?6:0),.y=(int)*(int64_t*)(g+0x70)};lb_watch(&q);beast|=wBeast;for(int k=1;k<4;k++)told+=FORCE[0x3a40+k*4]==62&&afloat(62)&&FLEET(62)[0x98]>>3&1;if(wFoe==62)seen++;}
    int in=0;for(int k=1;k<4;k++)in|=FORCE[0x3a40+k*4]==62;LOG("[验] 走 %d 格：第 62 支报出 %d 班，碰上怪物 %x，当敌队碰上 %d 回｜眼下在名单 %d 活着 %d 旗舰格 %x 事 %x",n,told,beast,seen,in,afloat(62),FLEET(62)[0x20],eventNow());
}
static int hpStep(const char *w,const int64_t *v,int n){int64_t v0;   // 返回 1：交还给游戏接着跑
    uint8_t *g=FLEET(meFleet());
    #define IS(s) (!strcmp(w,s))
    if(IS("found")){hpBuilt((int)v[0]);LOG("[验] 家在第 %lld 处，照 %s 的铺面，文化 %d",v[0],townName(HP_LIKE[v[0]]),CALL(uint8_t*,0x179480,int)(HP_LIKE[v[0]])[0x39]);}
    else if(IS("sea")){g[0x98]|=8;g[0x78]=HP_NOWHERE;const int64_t *e=(int64_t*)(hpFix(59)+0x18);((int64_t*)(g+0x68))[0]=e[0]+16*40;((int64_t*)(g+0x68))[1]=e[1]-16*50;}   // 船停在外海
    else if(IS("dock")){g[0x98]&=~8;g[0x78]=v[0];}
    else if(IS("moor")){float x,y;spotOf(TOWN(v[0]),8,&x,&y);*(int64_t*)(g+0x68)=x;*(int64_t*)(g+0x70)=y;g[0x98]&=~8;g[0x78]=v[0];if(n>1)g[0x98]|=8,g[0x78]=0x62;}      // 连船的位置一起挪到这座港；第二个数：在港外的海上
    else if(IS("at")){g[0x98]|=8;*(int64_t*)(g+0x68)=v[0];*(int64_t*)(g+0x70)=v[1];LOG("[验] 船在 %lld,%lld 的海上",v[0],v[1]);}      // 停过的港不改
    else if(IS("trove")){static char t[12000];lb_targets(t,sizeof t);double x,y;int id;const char *l=strstr(t,"item ");if(l&&sscanf(l,"item %d %lf %lf",&id,&x,&y)==3){g[0x98]|=8;*(int64_t*)(g+0x68)=x;*(int64_t*)(g+0x70)=y;LOG("[验] 船在 %d 号宝物跟前 %.0f,%.0f",id,x,y);}else LOG("[验] 没有听说过的宝物");}
    else if(IS("portsave")){bookPort((int)v[0]);LOG("[验] 靠 %d 号港，第 %d 天：%s",(int)v[0],*(int*)(W(0)+0x10)/48,portWas?"换":"不换");}      // 装作靠上这座港，看“上次进港时”那份换不换
    else if(IS("busytrove")){                               // busytrove 最多等几天：等到有支船队正好路过一件听说过的宝物跟前，把我们摆过去。船队的位置由航线算，挪不得，只能等。前头先 whisper -2
        static char t[24000];int got=0;for(int day=0;day<v[0]&&!got&&running();day++)for(int hour=0;hour<48&&!got;hour++){CALL(int,0x177b60,void*)(W(0));if(hour%4)continue;lb_targets(t,sizeof t);
            for(const char *l=strstr(t,"item ");l&&!got;l=strstr(l+5,"item ")){int id;double x,y;if(sscanf(l,"item %d %lf %lf",&id,&x,&y)!=3)continue;int near=0,bad=0;for(int j=0;j<0x45;j++){uint8_t *q=FLEET(j);if(j==(int)meFleet()||j==62||!(q[0x98]>>3&1)||!(VT(int,q,4,void*)(q)&255)||q[0x20]==NOSHIP)continue;const double d=fmax(fabs(*(int64_t*)(q+0x68)-x),fabs(*(int64_t*)(q+0x70)-y));bad|=d<100;near|=d<150;}
                if(near&&!bad){got=1;g[0x98]|=8;g[0x78]=0x62;*(int64_t*)(g+0x68)=x;*(int64_t*)(g+0x70)=y;LOG("[验] 第 %d 天，%d 号宝物跟前 %.0f,%.0f 正有船队路过",day,id,x,y);}}}
        if(!got)LOG("[验] 等了 %d 天，没有船队路过宝物跟前",(int)v[0]);}
    else if(IS("near")){int k=(int)v[0];for(int i=0;k<0&&i<0x45;i++)if(i!=(int)meFleet()&&i!=62&&FLEET(i)[0x98]>>3&1&&(VT(int,FLEET(i),4,void*)(FLEET(i))&255)&&CALL(uint8_t*,0x4cf50,void*)(FLEET(i)))k=i;if(k<0){LOG("[验] 海上没有别的船队");return 0;}uint8_t *f=FLEET(k);f[0x98]=(f[0x98]&~1)|8;f[0x78]=0x62;*(int64_t*)(f+0x68)=*(int64_t*)(g+0x68)+24;*(int64_t*)(f+0x70)=*(int64_t*)(g+0x70)+8;if(n>1)f[0x7a]=v[1];LOG("[验] %d 号船队摆在跟前",k);}      // -1：随便一支正在海上的；第二个数是它在干什么。它的位置由航线算出来，挪开了下一拍就当到了港：要真碰上用 cross
    else if(IS("where")){for(int i=0;i<0x45;i++){uint8_t *f=FLEET(i);if(VT(int,f,4,void*)(f)&255)LOG("[验] 船队 %d 商会 %d 在干 %d 停 %d 海上 %d 位 %lld,%lld 不认 %d 旗舰 %d",i,CALL(int,0x4d2d0,void*)(f),f[0x7a],f[0x78],f[0x98]>>3&1,*(long long*)(f+0x68),*(long long*)(f+0x70),CALL(int,0x50de0,void*)(f)&255,f[0x20]);}}
    else if(IS("crowd")){                                   // crowd 几支 最多等几天 [挑头一支跟我们交战] [要有一支自家的]：等到海上真有这么几支凑在一处（12 格以内），把我们摆到当中、离谁都过了碰面的 96。它们的位置由航线算，挪不得，只能挪我们
        const int want=v[0]?(int)v[0]:3;for(int day=0;day<(v[1]?v[1]:60);day++)for(int hour=0;hour<48;hour++){CALL(int,0x177b60,void*)(W(0));if(hour%4)continue;
            for(int i=0;i<0x45;i++){uint8_t *f=FLEET(i);if(i==(int)meFleet()||i==62||!(f[0x98]>>3&1)||!(VT(int,f,4,void*)(f)&255))continue;
                for(int k=0;k<16;k++){const int64_t x=*(int64_t*)(f+0x68)+(int)(125*cos(k*.3926991)),y=*(int64_t*)(f+0x70)+(int)(125*sin(k*.3926991));int n=0,id[16],bad=0;
                    for(int j=0;j<0x45&&n<16;j++){uint8_t *q=FLEET(j);if(j==(int)meFleet()||j==62||!(q[0x98]>>3&1)||!(VT(int,q,4,void*)(q)&255)||q[0x20]==NOSHIP)continue;const double d=MAX(fabs((double)(*(int64_t*)(q+0x68)-x)),fabs((double)(*(int64_t*)(q+0x70)-y)));if(d<108&&!(v[3]&&CALL(int,0x4d2d0,void*)(q)==meHouse()))bad=1;if(d<165)id[n++]=j;}
                    if(bad||n<want)continue;
                    if(v[3]){int kin=0,rival=-1;for(int j=0;j<n;j++){const int h=CALL(int,0x4d2d0,void*)(FLEET(id[j]));if(h==meHouse())kin=1;else if(rival<0)rival=j;}if(!kin||rival<0)continue;const int t=id[0];id[0]=id[rival];id[rival]=t;int off=0;for(int j=1;j<n;j++)if(CALL(int,0x4d2d0,void*)(FLEET(id[j]))==meHouse())off|=llabs(*(int64_t*)(FLEET(id[j])+0x68)-x)>50||llabs(*(int64_t*)(FLEET(id[j])+0x70)-y)>50;if(off)continue;}      // 第四个数：里头要有一支自家的地方舰队，就在我们旁边 50 以内（开战时 96 以内的自家船队才来助战），排头的是别家
                    for(int c=0;c<97&&!bad;c++){float tx,ty;spotOf(TOWN(c),8,&tx,&ty);bad=hypot(tx-x,ty-y)<260;}if(bad)continue;      // 离城远一点：在港口边上不露面，也免得一上来就是城里的事
{int apart=0;for(int a=0;a<n;a++){int own=1;for(int b=0;b<a&&own;b++)own=llabs(*(int64_t*)(FLEET(id[a])+0x68)-*(int64_t*)(FLEET(id[b])+0x68))+llabs(*(int64_t*)(FLEET(id[a])+0x70)-*(int64_t*)(FLEET(id[b])+0x70))>30;apart+=own;}if(apart<want&&day<(v[1]?v[1]:60)*2/3)continue;}      // 同一家的常结伴走在同一个点上：先找几支各在一处的
                    for(int j=2;j<n;j++)if(!v[3])FLEET(id[j])[0x7a]=7;      // 原程序第三个位子只给在干 0、7、8 的
                    if(v[2]){const int h=CALL(int,0x4d2d0,void*)(FLEET(id[0]));if(h>=0&&h<25&&h!=meHouse())CALL(void,0x66e20,void*,unsigned,int,int)(ledgerHouse(h),meHouse(),2,0x1a);}
                    g[0x98]|=8;g[0x78]=0x62;*(int64_t*)(g+0x68)=x;*(int64_t*)(g+0x70)=y;for(int j=0;j<n;j++)LOG("[验] 凑到 %d 号 商会 %d 关系 %d 差 %lld,%lld",id[j],CALL(int,0x4d2d0,void*)(FLEET(id[j])),CALL(int,0x4d3f0,void*)(FLEET(id[j])),(long long)(*(int64_t*)(FLEET(id[j])+0x68)-x),(long long)(*(int64_t*)(FLEET(id[j])+0x70)-y));LOG("[验] 第 %d 天凑齐 %d 支，船在 %lld,%lld",day,n,(long long)x,(long long)y);return 0;}}}
        LOG("[验] 没等到凑齐");}
    else if(IS("growth")){char s[1400]="";for(int i=0;i<97;i++)snprintf(s+strlen(s),sizeof s-strlen(s)," %d/%d",*(uint16_t*)(TOWN(i)+0x1e),*(uint16_t*)(TOWN(i)+0x20));LOG("[验] 发展 第 %d 天%s",*(int*)(W(0)+0x10)/48,s);}      // 97 座港的发展值/武装值
    else if(IS("stakes")){char s[600]="";for(int i=0;i<97;i++){const int w=CALL(int,0x144270,void*,int)(TOWN(i),meHouse())&255;if(w)snprintf(s+strlen(s),sizeof s-strlen(s)," %d:%d",i,w);}LOG("[验] 主角 %d 商会 %d 份额%s",hero(),meHouse(),s);}      // 我家在哪几座港占着多少
    else if(IS("fund")){CALL(void,0x146cb0,void*,int,int,int64_t)(TOWN(v[0]),(int)v[1],meHouse(),v[2]);LOG("[验] 拨 %lld 到 %lld 号城的%s账",(long long)v[2],(long long)v[0],v[1]?"军事":"商业");}      // 同投资页扣钱以后那一步（a77b4）
    else if(IS("sizes")){                                   // sizes 几天：别家在海上的船队各有几条船；十二格以内同时有几支、一共几条，从每支船队的位置各量一回
        int size[6]={0},pack[4][16]={{0}};for(int day=0;day<v[0];day++){for(int i=0;i<48;i++)CALL(int,0x177b60,void*)(W(0));int n[0x45]={0};
            for(int i=0;i<0x45;i++){uint8_t *f=FLEET(i);if(i==(int)meFleet()||i==62||!(f[0x98]>>3&1)||!(VT(int,f,4,void*)(f)&255))continue;for(int k=0;k<5;k++)n[i]+=f[0x20+k*16]!=NOSHIP;size[n[i]]++;}
            for(int i=0;i<0x45;i++)if(n[i]){int best[3]={n[i],0,0},m=1;for(int j=0;j<0x45;j++)if(j!=i&&n[j]&&m<3&&MAX(llabs(*(int64_t*)(FLEET(i)+0x68)-*(int64_t*)(FLEET(j)+0x68)),llabs(*(int64_t*)(FLEET(i)+0x70)-*(int64_t*)(FLEET(j)+0x70)))<191)best[m++]=n[j];pack[m][best[0]+best[1]+best[2]]++;}}
        LOG("[验] 船队大小 1:%d 2:%d 3:%d 4:%d 5:%d",size[1],size[2],size[3],size[4],size[5]);for(int m=1;m<4;m++){char s[200]="";for(int k=1;k<16;k++)if(pack[m][k])snprintf(s+strlen(s),sizeof s-strlen(s)," %d条:%d",k,pack[m][k]);LOG("[验] 同时 %d 支%s",m,s);}}
    else if(IS("sway"))CALL(void,0x66600,void*,unsigned,int)(ledgerHouse(meHouse()),v[0],v[1]);      // 我家在 v0 号海的势力值加 v1，同揭遗迹那一步（b4480）
    else if(IS("guild")){                                   // 在 v0 号城的行会问 v1 回有什么委托，数各类有几回；问完放回去。v2=1：碰上讨伐海盗的那一回留着，好进去接
        uint8_t *q=CALL(uint8_t*,0x177d80,void)();static uint8_t keep[0x46*0x18+16];const uint8_t dock=g[0x78],sea=g[0x98];g[0x78]=v[0];g[0x98]&=~8;memcpy(keep,q,sizeof keep);int by[32]={0},who[8],nw=0,left=0;
        for(int i=0;i<v[1]&&!left;i++){uint8_t box[0x80]={0};CALL(void,0xa0430,void*)(box);for(int k=0;k<*(int*)(box+0x1c);k++){uint8_t *r=q+8+*(int*)(box+0x10+k*4)*0x18;by[r[9]&31]++;if(r[9]==10){int j=0;while(j<nw&&who[j]!=r[0x11])j++;if(j==nw&&nw<8)who[nw++]=r[0x11];if(v[2])left=1;}}if(!left)memcpy(q,keep,sizeof keep);}
        g[0x78]=dock;g[0x98]=sea;char t[400]="";int m=0;for(int i=0;i<32;i++)if(by[i])m+=snprintf(t+m,sizeof t-m," 类%d:%d",i,by[i]);m+=snprintf(t+m,sizeof t-m,"｜讨伐谁");for(int i=0;i<nw;i++)m+=snprintf(t+m,sizeof t-m," %d",who[i]);LOG("[验] 行会 城%lld 问 %lld 回：%s",v[0],v[1],t);}
    else if(IS("lines"))for(int i=(int)v[0];i<(int)v[1];i++){const char *t=CALL(const char*,0x8e750,void*,int,int)(AT(void*,0x376d488),i,i);char x[400]="";if(t)for(int j=0;t[j]&&j<190;j++)snprintf(x+j*2,3,"%02x",(uint8_t)t[j]);LOG("[验] 话 %x %s",i,x);}      // 原程序的第几句话（国标码，十六进制）
    else if(IS("mail")){uint8_t *q=(uint8_t*)W(0x1dd30);int i=0;while(i<24&&(VT(int,q+8+i*0x18,4,void*)(q+8+i*0x18)&255))i++;const int h=(int)v[1];if(i<24)CALL(int,0x108e70,void*,int,int,int,int,int,int,int)(q+8+i*0x18,(int)v[0],h,ledgerHouse(h)[8],meHouse(),1,n>2?(int)v[2]:0x62,n>3?(int)v[3]:0x1a);LOG("[验] 寄出 %lld 类信，%d 号商会给我，第 %d 格",v[0],h,i);}      // 别家给我寄一封，明天到：0 送礼 1 联手 2 解约 3 停战 4 宣战 5 合并 6 假情报 7 假文书 8 坏话 9 收买
    else if(IS("oust")){int best=0,at=-1,h=-1;for(int t=0;t<97;t++)for(int k=0;k<25;k++){uint8_t *y=TOWN(t);const int c=k==meHouse()?0:CALL(int,0x144270,void*,int)(y,k)&255;int all=0;if(!c||k==17||k==23)continue;for(int j=0;j<25;j++)all+=CALL(int,0x144270,void*,int)(y,j)&255;if(all>=100&&(at<0||c<best))best=c,at=t,h=k;}
        if(at<0){LOG("[验] 没有满了的城");return 0;}uint8_t *y=TOWN(at);for(int w=0;w<4;w++){if(w)CALL(void,0x66e20,void*,unsigned,int,int)(ledgerHouse(h),meHouse(),2,0x1a);const int add=w<2?1:w==2?best-2:9;
#define OU(k) (CALL(int,0x144270,void*,int)(y,k)&255)
#define OL (CALL(int,0x671b0,void*,unsigned)(ledgerHouse(h),meHouse())&255)
            const int a=OU(meHouse()),b=OU(h),c=OL;CALL(int,0x1454c0,void*,unsigned,int,int,int)(y,meHouse(),add,0,1);LOG("[验] 城%d 满的，关系 %d，我投 %d：我 %d→%d，%d 号商会 %d→%d，它对我的好感 %d→%d",at,CALL(int,0x667f0,void*,unsigned)(ledgerHouse(h),meHouse()),add,a,OU(meHouse()),h,b,OU(h),c,OL);}}      // 往已经满了的城里投：平时、交战各一回，再一口气挤光。看顶不顶得掉别家、它记不记恨。同投资页办成那一步
    else if(IS("war")){if((int)v[0]!=meHouse()&&VT(int,ledgerHouse((int)v[0]),4,void*)(ledgerHouse((int)v[0]))&255)CALL(void,0x66e20,void*,unsigned,int,int)(ledgerHouse((int)v[0]),meHouse(),2,0x1a);}      // 只改成交战，好感不动。跟自家交战，原函数会转不出来
    else if(IS("spy"))for(int i=0;i<0x45;i++)FLEET(i)[0x98]|=2;                 // 各家舰队的行踪都探到了，势力图上看得见
    else if(IS("bond")){void *h=ledgerHouse((int)v[0]);if(v[1]==5)CALL(void,0x66680,void*,unsigned)(h,meHouse());else CALL(void,0x66e20,void*,unsigned,int,int)(h,meHouse(),(int)v[1],0x1a);}      // v0 号商会跟我：0 普通 1 同盟 2 交战 5 麾下
    else if(IS("spar")){                                    // 跟 v0 号提督真走一仗的账：开战一班、收场另一班，和真游戏一样隔开（2026-12-29 以前一口气办完，对手是谁还没被还原，盖住了“抓到他”不演那个毛病）；开战前那段照演，再报 v1（0 赢 1 输 2 我脱离 3 他走脱）、v2 按位是他第几条船没了，和海面报回来走同一处
        int64_t who=v[0];if(who<=-100){const int h=(int)(-100-who);for(int f=0;f<0x45;f++)if((VT(int,FLEET(f),4,void*)(FLEET(f))&255)&&CALL(int,0x4d2d0,void*)(FLEET(f))==h&&FLEET(f)[0x10]!=ledgerHouse(h)[8])who=FLEET(f)[0x10];}else if(who<0)who=ledgerHouse((int)(-1-who))[8];      // 负几：第几家（减一）的当家；负一百零几：第几家的一位别的提督
        const int k=CALL(int,0x4a8c0,int,int)(0,(int)who);if(k<0||k>=0x45||!(VT(int,FLEET(k),4,void*)(FLEET(k))&255)){LOG("[验] %lld 号提督不在外头",(long long)who);return 0;}
        LBWatch p={.what=4,.arg=k,.x=(int)*(int64_t*)(g+0x68),.y=(int)*(int64_t*)(g+0x70)};lb_watch(&p);const int on=wFoe==k;LBWatch q={.what=2,.arg=k,.arg2=(int)v[1],.arg3=(unsigned)v[2],.x=(int)*(int64_t*)(g+0x68),.y=(int)*(int64_t*)(g+0x70)};lb_watch(&q);int left=0;for(int i=0;i<5;i++)left+=FLEET(k)[0x20+i*0x10]!=NOSHIP;
        LOG("[验] 跟 %lld 号提督（%d 号船队）打：开得成 %d，结果 %lld；船队在外 %d，还剩 %d 条",v[0],k,on,v[1],VT(int,FLEET(k),4,void*)(FLEET(k))&255,left);}
    else if(IS("reach")){for(int i=0;i<25;i++){uint8_t *h=ledgerHouse(i);if(!(VT(int,h,4,void*)(h)&255)||(n&&i!=v[0]&&v[0]>=0))continue;int sum[8]={0},own[8]={0};for(int q=0;q<97;q++){const int z=CALL(int,0x147490,void*)(TOWN(q))&7,c=CALL(int,0x144270,void*,int)(TOWN(q),i)&255;sum[z]+=c;own[z]+=c>0;}const uint16_t *r=(uint16_t*)(h+0x18);LOG("[验] 势力 %d：记着 %d %d %d %d %d %d %d｜各港份额加起来 %d %d %d %d %d %d %d",i,r[0],r[1],r[2],r[3],r[4],r[5],r[6],sum[0],sum[1],sum[2],sum[3],sum[4],sum[5],sum[6]);}}      // 商会在七片海的势力值，和各港份额对一对。剧情拿它当条件
    else if(IS("names"))for(int i=(int)v[0];i<(int)v[1];i++){char x[2][60]={"",""};const char *a[2]={i<97?townName(i):"",VT(const char*,person(i),2,void*)(person(i))};for(int k=0;k<2;k++)for(int j=0;a[k][j]&&j<28;j++)snprintf(x[k]+j*2,3,"%02x",(uint8_t)a[k][j]);LOG("[验] 名 %d %s/%s",i,x[0],x[1]);}      // 城号、人号对名字：国标码写成十六进制，日志里才不坏
    else if(IS("ties")){char t[1500]="";int m=0,war=0;for(int i=0;i<25;i++){uint8_t *h=ledgerHouse(i);if(!(VT(int,h,4,void*)(h)&255))continue;for(int j=0;j<i;j++)if((VT(int,ledgerHouse(j),4,void*)(ledgerHouse(j))&255)&&CALL(int,0x667f0,void*,unsigned)(h,j)==2){war++;m+=snprintf(t+m,sizeof t-m," %d-%d",j,i);}}LOG("[验] 日期 %d 交战 %d 对：%s",*(int*)(W(0)+0x10),war,t);
        m=0;*t=0;for(int i=0;i<25;i++)if(VT(int,ledgerHouse(i),4,void*)(ledgerHouse(i))&255){int low=100,who=-1,sum=0;for(int j=0;j<25;j++)if(j!=i&&(VT(int,ledgerHouse(j),4,void*)(ledgerHouse(j))&255)){const int l=CALL(int,0x671b0,void*,unsigned)(ledgerHouse(i),j)&255;if(l<low)low=l,who=j;}for(int q=0;q<97;q++)sum+=CALL(int,0x144270,void*,int)(TOWN(q),i)&255;m+=snprintf(t+m,sizeof t-m," %d:钱%lld 份%d 态%d 最恨%d=%d",i,(long long)*(int64_t*)(ledgerHouse(i)+0x10),sum,ledgerHouse(i)[0x5a],who,low);}LOG("[验] 各家 %s",t);
        m=0;for(int i=0;i<24;i++)m+=VT(int,(uint8_t*)W(0x1dd30)+8+i*0x18,4,void*)((uint8_t*)W(0x1dd30)+8+i*0x18)&255;LOG("[验] 路上的信 %d 封",m);
        m=0;*t=0;for(int i=0;i<25;i++)if(i!=meHouse()&&(VT(int,ledgerHouse(i),4,void*)(ledgerHouse(i))&255))m+=snprintf(t+m,sizeof t-m," %d:%d/%d",i,CALL(int,0x667f0,void*,unsigned)(ledgerHouse(i),meHouse()),CALL(int,0x671b0,void*,unsigned)(ledgerHouse(i),meHouse())&255);LOG("[验] 我家 %d 号，各家对我：%s",meHouse(),t);}      // 商会之间谁和谁交战；各家对我的关系/友好
    else if(IS("feuds")){                                   // 抢地盘惹人：feuds 走法 几个月 一月抢几处 先跟几家交战 凑不凑到敌队跟前。走法 0 只叫原程序走日子的函数，1 走我们海上的值班。每月末报一行
        const int ours=(int)v[0];int hits=0,by[3]={0};
        for(int i=0,k=0;i<25&&k<v[3];i++)if(i!=meHouse()&&(VT(int,ledgerHouse(i),4,void*)(ledgerHouse(i))&255)&&CALL(int,0x8c4e0,int)(2)){CALL(void,0x66e20,void*,unsigned,int,int)(ledgerHouse(i),meHouse(),2,0x1a);CALL(void,0x672b0,void*,unsigned,int)(ledgerHouse(i),meHouse(),-25);k++;}      // 头一天就跟 v[3] 家翻脸，照打了中立船队那一步
        for(int mo=0;mo<v[1]&&running();mo++){
            for(int k=0;k<v[2];k++)for(int t=CALL(int,0x8c4e0,int)(97),n=0;n<97;n++,t=(t+1)%97){uint8_t *y=TOWN(t);int j=0;if(!(y[0x10]&1))continue;while(j<3&&(!y[0x19+j*2]||y[0x18+j*2]>=25||y[0x18+j*2]==meHouse()))j++;if(j==3)continue;
                CALL(int,0x1454c0,void*,unsigned,int,int,int)(y,meHouse(),10,0,1);break;}      // 同投资页办成那一步（a77dc）
            if(!ours)for(int i=0;i<1460&&running();i++)CALL(int,0x177b60,void*)(W(0));
            else for(int i=0;i<1460&&running();i++){const double a=(mo*1460+i)*.004;static int64_t cx,cy;static double rx,ry;static int at,run;if(!i){at=-1;cx=18300,cy=6300,rx=500,ry=700;}
                if(v[4]){if(at>=0&&!((VT(int,FLEET(at),4,void*)(FLEET(at))&255)&&FLEET(at)[0x98]>>3&1))at=-1;for(int q=0,z=CALL(int,0x8c4e0,int)(0x45);at<0&&q<0x45;q++){const int k=(q+z)%0x45;uint8_t *f=FLEET(k);if(k!=(int)meFleet()&&k!=62&&f[0x10]!=0xc5&&(VT(int,f,4,void*)(f)&255)&&feud(f)==0&&f[0x98]>>3&1)at=k,run=0;}      // 盯上一支在路上的敌队，从一百八十格慢慢靠过去；它进了港就换一支
                    if(at>=0)rx=ry=0,cx=*(int64_t*)(FLEET(at)+0x68)+(run<30?180-run*5:30),cy=*(int64_t*)(FLEET(at)+0x70)+30,run++;}
                LBWatch w={.ticks=1,.x=(int)(cx+rx*cos(a)),.y=(int)(cy+ry*sin(a))};lb_watch(&w);{static int near[3],touch[3],in[4];static double least=1e9;const int64_t mx=*(int64_t*)(FLEET(meFleet())+0x68),my=*(int64_t*)(FLEET(meFleet())+0x70);for(int q=1;q<4;q++)in[q]+=FORCE[0x3a40+q*4]!=0x46;
                for(int q=0;q<0x45;q++){uint8_t *f=FLEET(q);if(q==(int)meFleet()||f[0x10]==0xc5||!(VT(int,f,4,void*)(f)&255))continue;const int foe=feud(f)==0;double dx=llabs(*(int64_t*)(f+0x68)-mx),dy=*(int64_t*)(f+0x70)-my;if(dx>20000)dx=40000-dx;const double d=hypot(dx,dy);if(foe&&d<least)least=d;near[foe]+=d<200;touch[foe]+=d<48;}
                if(i==1459)LOG("[验]   两百格内：敌 %d 格次 别家 %d；四十八内：敌 %d 别家 %d；敌队最近到过 %.0f；三个位子占用 %d %d %d",near[1],near[0],touch[1],touch[0],least,in[1],in[2],in[3]);}
                if(wFoe>=0){const int h=CALL(int,0x4d2d0,void*)(FLEET(wFoe));hits++;by[h==0x1a?0:1]++;LOG("[验] 碰上 %d 号船队，商会 %d，日期 %d",wFoe,h,*(int*)(W(0)+0x10));}}
            int foes=0,pir=0,out=0,war=0,low=100;for(int i=0;i<0x45;i++){uint8_t *f=FLEET(i);if(i==(int)meFleet()||!(VT(int,f,4,void*)(f)&255)||!CALL(uint8_t*,0x4cf50,void*)(f))continue;const int h=CALL(int,0x4d2d0,void*)(f);out++;pir+=h==0x1a;foes+=h!=0x1a&&h!=meHouse()&&CALL(int,0x667f0,void*,unsigned)(ledgerHouse(h),meHouse())==2;}
            for(int i=0;i<25;i++)if(i!=meHouse()&&(VT(int,ledgerHouse(i),4,void*)(ledgerHouse(i))&255)){war+=CALL(int,0x667f0,void*,unsigned)(ledgerHouse(i),meHouse())==2;const int l=CALL(int,0x671b0,void*,unsigned)(ledgerHouse(i),meHouse())&255;if(l<low)low=l;}
            {int due=0,stay=0;uint8_t *q=(uint8_t*)W(0x1dd30);for(int i=0;i<24;i++){uint8_t *l=q+8+i*0x18;if(!(VT(int,l,4,void*)(l)&255))continue;const int late=*(unsigned*)(l+0x10)<=(unsigned)*(int*)(W(0)+0x10);due+=late;stay++;if(late)LOG("[验]   信 %d 种 %d 从 %d 到 %d 该 %u 到",i,l[8],l[9],l[0xb],*(unsigned*)(l+0x10));}LOG("[验] 日期 %d，信 %d 封，过期没拆 %d 封，1d30=%02x，996c0=%d",*(int*)(W(0)+0x10),stay,due,CALL(uint8_t*,0x177c00,void)()[0x1d30],CALL(int,0x966c0,void*)(CALL(uint8_t*,0x177c00,void)())&255);}
            LOG("[验] 月 %d 走法 %d｜在外 %d 海盗 %d 敌队 %d｜跟我交战 %d 家，最低好感 %d｜被找上 %d 回（海盗 %d）",mo+1,ours,out,pir,foes,war,low,hits,by[0]);}}
    else if(IS("pirates")){int on=0;for(int i=0;i<0x45;i++){uint8_t *f=FLEET(i);if(f[0x10]>=0xec||CALL(int,0x4d2d0,void*)(f)!=0x1a)continue;uint8_t *p=person(f[0x10]);on+=VT(int,f,4,void*)(f)&255;LOG("[验] 海盗 %d 号船队 提督 %d 在外 %d 标记 %02x 在干 %d 去 %d 海上 %d 旗舰 %d 人记 %d 提督号 %d",i,f[0x10],VT(int,f,4,void*)(f)&255,f[0x98],f[0x7a],f[0x7b],f[0x98]>>3&1,f[0x20],p[0x32],CALL(int,0xe3d90,void*)(p));}char t[900]="";int m=0;for(int i=0;i<0xec;i++)m+=snprintf(t+m,sizeof t-m,"%d",person(i)[0x32]);LOG("[验] 主角 %d 人记 %s",hero(),t);LOG("[验] 在外的海盗 %d 支，日期 %d",on,*(int*)(W(0)+0x10));}      // 世上的海盗船队，在不在外都列
    else if(IS("frail")){                                   // frail 几号提督 旗舰耐久 旗舰水手 僚舰耐久 僚舰水手（-1 不动）：把他的船弄弱，真开炮时好逼出想要的收场
        const int k=CALL(int,0x4a8c0,int,int)(0,(int)v[0]);if(k<0||k>=0x45)return 0;uint8_t *f=FLEET(k);char t[200]="";for(int i=0;i<5;i++)if(f[0x20+i*16]!=NOSHIP){LBShip q;readShip(&q,f[0x20+i*16],0);const int64_t hp=v[i?3:1],men=v[i?4:2];setShip(f[0x20+i*16],hp<0?q.dur:(int)hp,men<0?q.crew:(int)men);snprintf(t+strlen(t),sizeof t-strlen(t)," %d/%d 人 %d→%d",q.dur,q.durMax,q.crew,men<0?q.crew:(int)men);}LOG("[验] %lld 号提督（%d 号船队）的船：%s",v[0],k,t);}
    else if(IS("siege")){                                   // siege 港 几号提督 他怎么收场（同 spar） 他第几条没了：攻港时撞上海盗，两仗并一仗，炮台没降
        const int k=CALL(int,0x4a8c0,int,int)(0,(int)v[1]);if(k<0||k>=0x45)return 0;fight(hpScene(),k,meFleet(),0);LBWatch q={.what=7,.arg=(int)v[0],.arg2=3,.arg3=CALL(int,0x146c80,void*,int)(TOWN((int)v[0]),1)&0xffff,.x=(int)*(int64_t*)(g+0x68),.y=(int)*(int64_t*)(g+0x70)};snprintf(q.more,sizeof q.more,"guard %d %d %x\n",k,(int)v[2],(unsigned)v[3]);lb_watch(&q);LOG("[验] 攻 %lld 号港，来的是 %lld 号提督",v[0],v[1]);}
    else if(IS("cut")){                                     // cut 几号提督 收场 第几条没了：账结了、战果没报就关了游戏。后头接 save，再读回来看
        const int k=CALL(int,0x4a8c0,int,int)(0,(int)v[0]);if(k<0||k>=0x45)return 0;fight(hpScene(),k,meFleet(),0);static RulesOutcome q;memset(&q,0,sizeof q);q.result=(int)v[1];for(int i=0;i<5;i++)q.foe[i].fate=v[2]>>i&1?SHIP_SUNK:SHIP_AFLOAT;owedPut(k,&q);LOG("[验] 跟 %lld 号提督打完没报：第 %d 支，结果 %d，敌失 %x",v[0],owedBk.foe,owedBk.result,owedBk.lost);}
    else if(IS("skipper")){for(int k=1;k<5;k++)if(g[0x20+k*16]!=NOSHIP){const int id=g[0x20+k*16];if(k==(int)v[0])SHIP(id)[0x50]=(uint8_t)v[1];uint8_t *c=captainOf(id);LOG("[验] 第 %d 条（%d 号）舰长 %d，水手 %d",k,id,c?CALL(int,0xe3d90,void*)(c):-1,VT(int,SHIP(id),12,void*)(SHIP(id)));}}      // skipper 第几条 几号人：派他当舰长；0 0 只报
    else if(IS("lookout"))for(int i=0;i<n;i++)lookTry((int)v[i]);      // 几号提督…：了望手望见他时喊的是谁，见 watch.h
    else if(IS("brave")){uint8_t *p=person(hero());for(int i=0;i<5;i++)p[0xf+i]=100;*(uint16_t*)(p+0x28)=skillOf(p,0,4);LOG("[验] 主角练到顶：生命 %d，剑术 %d",*(uint16_t*)(p+0x28),abilityOf(p,5));}
    else if(IS("beak")){for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP)*(uint16_t*)(SHIP(g[0x20+k*16])+0x4e)|=0x100;LOG("[验] 船队都装上撞角");}      // 船装标志第 8 位
    else if(IS("shift")){LBWatch w={.sails=((uint8_t*)POSTS)[8]&3,.ticks=(int)v[0],.x=(int)*(int64_t*)(g+0x68),.y=(int)*(int64_t*)(g+0x70)};lb_watch(&w);char t[200]="";for(int i=0;i<4;i++)snprintf(t+strlen(t),sizeof t-strlen(t)," %d/%d",FORCE[0x3a40+i*4],FORCE[0x3a41+i*4]);LOG("[验] 海上过 %d 格，跟前的船队%s",w.ticks,t);}
    else if(IS("cross")){int k=-1,to=0;double least=1e9;for(int i=0;i<0x45;i++){uint8_t *f=FLEET(i);if(i==(int)meFleet()||i==62||f[0x20]==NOSHIP||!(f[0x98]>>3&1)||!(VT(int,f,4,void*)(f)&255)||CALL(int,0x4d2d0,void*)(f)==meHouse()||!CALL(uint8_t*,0x4cf50,void*)(f))continue;static uint8_t all[256][16];if(CALL(int,0x12da70,void*,int)(SHIP(f[0x20]),10)<1||CALL(int64_t,0x4e550,void*,void*)(f,all)<1)continue;      // 旗舰有货舱、队里有货的才要
        for(int p=0;p<97;p++)if(TOWN(p)[0x10]&1&&*(uint32_t*)(TOWN(p)+0x14)>>2&1){float x,y;spotOf(TOWN(p),8,&x,&y);const double d=hypot(x-*(int64_t*)(f+0x68),y-*(int64_t*)(f+0x70));if(d>v[0]&&d<least)least=d,k=i,to=p;}}
        if(n>1){k=CALL(int,0x4a8c0,int,int)(0,(int)v[1]);for(int i=0;k>=0&&k<0x45&&i<4000&&!(FLEET(k)[0x98]>>3&1);i++)CALL(int,0x177b60,void*)(W(0));if(k>=0x45)k=-1;}      // 第二个数：就要这位提督的那支，等他出了海
        if(k<0){LOG("[验] 海上没有别的船队");return 0;}uint8_t *f=FLEET(k);int64_t x=*(int64_t*)(f+0x68),y=*(int64_t*)(f+0x70);for(int i=0;i<12;i++)CALL(int,0x177b60,void*)(W(0));{const double dx=*(int64_t*)(f+0x68)-x,dy=*(int64_t*)(f+0x70)-y,l=MAX(1,MAX(fabs(dx),fabs(dy)));x=*(int64_t*)(f+0x68)+dx/l*115;y=*(int64_t*)(f+0x70)+dy/l*115;}g[0x98]|=8;*(int64_t*)(g+0x68)=x;*(int64_t*)(g+0x70)=y;LOG("[验] 摆到 %d 号船队的前头，最近的有造船厂的城是 %d，相距 %.0f；它在 %lld,%lld，我们在 %lld,%lld",k,to,least,*(long long*)(f+0x68),*(long long*)(f+0x70),(long long)x,(long long)y);}      // 真碰得上：挑离有造船厂的城最近的那支（近过第一个数的不要）。隔 115、在它要去的那头：原程序 cf1a0 只给隔 96 到 191 的记名，再近反而看不见
    else if(IS("peril")){                                    // 危险物 v0（14 到 19 号事）压在船队旁边 v1 格（14：小旗舰躲得过，大僚舰躲不过）；船队表外头那一格写成没人，认错船队就当场崩，照值班那样撞一回
        LBWatch w={.ticks=1,.x=(int)*(int64_t*)(g+0x68),.y=(int)*(int64_t*)(g+0x70)};CALL(void,0xf27e0,void*,int)(POSTS,(int)v[0]);lb_watch(&w);uint8_t *m=perils();const int64_t x=*(int64_t*)(g+0x68)<<7,y=*(int64_t*)(g+0x70)<<7;for(int i=0;i<6;i++){((int64_t*)(m+0x1cd0+i*0x10))[0]=x+((n>1?v[1]:0)<<7);((int64_t*)(m+0x1cd0+i*0x10))[1]=y;}m[0x1ccc]=0x3f;
        int cap=0,all=0;for(int k=1;k<5;k++)if(g[0x20+k*0x10]!=NOSHIP)all++,cap+=captainOf(g[0x20+k*0x10])!=0;uint8_t *off=FLEET(0x46)+0x10;const uint8_t was=*off;*off=0xec;lb_watch(&w);*off=was;int left=0;for(int k=0;k<5;k++)left+=g[0x20+k*0x10]!=NOSHIP;LOG("[验] 撞上 %lld：僚舰 %d 条、有船长 %d，撞完船队还有 %d 条，危险物还剩 %02x",v[0],all,cap,left,m[0x1ccc]);}
    else if(IS("gnaw"))gnaw(v,n);                           // 海怪让原函数真咬，见 ui/logbook/watch.h
    else if(IS("event")){int *day=(int*)W(0x10);*day+=(int)v[1];CALL(void,0xf27e0,void*,int)(POSTS,(int)v[0]);*day-=(int)v[1];}      // 海上正闹着什么，原版事件号；11 是白鲸，25 是鲨鱼。第二个数：再过几格才算起头，海怪只在起头那一格冒出来
    // 打法的小账：sign 第几条船 怎么走 先打谁，照打完一仗那样记；orders 报船队里每条船记着什么；swapships 两条僚舰换位子；scrap 第几条，船籍上除名
    else if(IS("sign")){static RulesOutcome q;CoreSpoils to;memset(&q,0,sizeof q);q.result=FIGHT_LEFT;int k=0;for(int j=0;j<5;j++)if(g[0x20+j*16]!=NOSHIP){LBShip s;readShip(&s,g[0x20+j*16],0);q.mine[k]=(RulesEnd){.fate=SHIP_AFLOAT,.hp=s.dur,.hpMax=s.durMax,.crew=s.crew,.order=j==(int)v[0]?order_pack((int)v[1],(int)v[2]):0};k++;}bookSettle(-1,&q,&to);LOG("[验] 第 %lld 条签 %lld/%lld",v[0],v[1],v[2]);}
    else if(IS("orders")){char t[300]="";for(int j=0;j<5;j++){const int id=g[0x20+j*16];if(id==NOSHIP)continue;const int o=orderOf(id);snprintf(t+strlen(t),sizeof t-strlen(t),o?" %d号型%d:%d/%d":" %d号型%d:没定",id,SHIP(id)[0x51],order_way(o),order_prey(o));}LOG("[验] 打法%s",t);}
    else if(IS("swapships")){uint8_t *a=g+0x18+v[0]*16,*b=g+0x18+v[1]*16,t[16];memcpy(t,a,16);memcpy(a,b,16);memcpy(b,t,16);LOG("[验] 第 %lld 条和第 %lld 条换了位子",v[0],v[1]);}
    else if(IS("scrap")){const int id=g[0x20+v[0]*16];strikeOff(g,(int)v[0]);LOG("[验] 第 %lld 条（%d 号）卖了",v[0],id);}
    // stain：船籍簿上的空号全抹上一份旧打法（最坏的情形）；hulls：名下每条船的号和她的打法，后头是还抹着的空号有几个
    else if(IS("stain")||IS("roll")){char s[900]="";int left=0;for(int i=0;i<100;i++){const int used=VT(int,SHIP(i),2,void*)(SHIP(i))&255;if(!used){if(IS("stain"))orderPut(i,order_pack(3,1));left+=orderOf(i)!=0;}else snprintf(s+strlen(s),sizeof s-strlen(s)," %d型%d:%d",i,SHIP(i)[0x51],orderOf(i));}LOG("[验] 船籍%s｜空号带旧账 %d",s,left);}
    else if(IS("volume")){lb_volume((int)v[0],(int)v[1],(int)v[2]);LOG("[验] 音量 %d 开 %d 到 %d",(int)v[0],(int)v[1],(int)v[2]);}      // v0：0 背景音乐 1 音效；v1 开关；v2 0 到 7
    else if(IS("sails")){((uint8_t*)POSTS)[8]=(((uint8_t*)POSTS)[8]&~3)|(v[0]&3);LOG("[验] 帆令 %d（0 全开 1 半开 2 停泊）",((uint8_t*)POSTS)[8]&3);}      // 原程序的帆令，暴风雨里扣多少耐久看它（5fb74）
    else if(IS("hulls")){char t[200]="";for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP){LBShip q;readShip(&q,g[0x20+k*16],0);snprintf(t+strlen(t),sizeof t-strlen(t)," %d/%d",q.dur,q.durMax);}LOG("[验] 耐久%s　事 %x　场面 %d",t,CALL(int,0xf27c0,void*)(POSTS),*(int*)(*AT(uint8_t**,0x549698)+0x88));}      // 场面：1 照常，3 是原版判了游戏结束
    else if(IS("buried"))for(int i=0;i<231;i++){int64_t x=*(int64_t*)(ITEM(i)+0x38),y=*(int64_t*)(ITEM(i)+0x40);if(x>=0&&y>=0){LBItem q;readItem(&q,i);LOG("[验] 埋 %d %lld %lld %s",i,x,y,hpSay(q.name));}}      // 埋在野外的宝物各在哪（原版单位，16 是一格）
    else if(IS("sighted"))wonderBk.version=4,wonderBk.found=v[0];      // 望见过哪几处名胜
    else if(IS("dry")){for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP){uint8_t *o=SHIP(g[0x20+k*16]);*(uint16_t*)(o+0x46)=*(uint16_t*)(o+0x48)=5;}}
    else if(IS("aim")){                                    // aim 城 种子：自己船上装满乱挑的货，有产地，进价挑在这座城卖价的五分之一上下；接着 haggle 5;mart 城
        hpDie=(unsigned)(v[1]*2654435761u+7);uint8_t *o=TOWN((int)v[0]);const int hot=hpRoll(3);if(hot)o[0x7c]=(uint8_t)hpRoll(0x69),o[0x7d]=(uint8_t)(20+hpRoll(175));const int base=hpRoll(0x69);
        for(int j=0;j<5;j++){if(g[0x20+j*16]==NOSHIP)continue;for(int k=0;k<5&&k<CALL(int,0x12da70,void*,int)(SHIP(g[0x20+j*16]),10);k++){const int id=!hpRoll(3)&&hot?o[0x7c]:!hpRoll(2)?base:hpRoll(0x69),lv=1+hpRoll(4);const int64_t p=CALL(int64_t,0x156d30,unsigned,int,int)((unsigned)v[0],id,lv);uint8_t raw[16]={(uint8_t)id,(uint8_t)lv,(uint8_t)(hpRoll(8)?hpRoll(97):0x62)};*(int64_t*)(raw+8)=hpRoll(9)?MAX(1,p*(70+hpRoll(45))/500):0;CALL(void,0x124e70,void*,unsigned,void*)(SHIP(g[0x20+j*16]),k,raw);}}}
    else if(IS("aimed"))LOG("[验] 黄金合计：%d 回，标了也评上 %d，标了没评上 %d，没标也评上 %d，都不是 %d",hpGold[4],hpGold[0],hpGold[1],hpGold[2],hpGold[3]);
    else if(IS("haggle"))hpHaggle=(int)v[0],hpWare=n>1?(int)v[1]:-1;      // 下回翻开买卖页不等人，自己做完：1 把柜台上的货装满（给了货号就只买那样） 2 全卖掉 0 照常
    else if(IS("dear")){uint8_t *y=TOWN(v[0]);for(int k=0;k<LB_KINDS;k++)((uint16_t*)(y+0x56))[k]=(uint16_t)v[1];if(n>2)*(uint16_t*)(y+0x1e)=(uint16_t)v[2];}      // 这座城十九类货的行情都拨到百分之几；第三个数：发展度也拨到这么多
    else if(IS("keepers")){for(int t=0;t<2;t++){const int c=t?HP_LIKE[v[0]]:95;for(int k=1;k<9;k*=2){uint8_t *q=CALL(uint8_t*,0x1495d0,void*,int)(hpDyn(c),k);LOG("[验] %s的掌柜 %d：%s 脸 %d",hpSay(townName(c)),k,q?hpSay(VT(const char*,q,8,void*)(q)):"没有",q?q[0x30]:-1);}const uint8_t *g0=CALL(uint8_t*,0x5660,int)(c);LOG("[验] %s的姑娘：%d",hpSay(townName(c)),g0?g0[0]:-1);}}      // 江户的、照着的那座城的，对一对
    else if(IS("mystake"))LOG("[验] 投过没有：%s %d",hp.on?"自家":"江户",stakeIn(95));
    else if(IS("roadpage")){if(!v[0])for(int i=0;i<HW_GOODS;i++){int *star=(int*)(W(0x1df80)+i*0x48+0x18);if(*star==1)*star=4;}LOG("[验] 航线页开 %lld",v[0]);roadsOf((int)v[0]);logbook_roads(&roadBook);}      // 1 刚发现那页，0 日志里那页（刚发现的先当成定了的）
    else if(IS("roadless")){memset(HW,0,sizeof *HW);LOG("[验] 装成还没分账的老版本");}
    else if(IS("lots")){char s[300]="";for(int i=0;i<HW_LOTS;i++)if(HW->lot[i].n)snprintf(s+strlen(s),sizeof s-strlen(s)," %d号货 进价 %u × %d 舱",HW->lot[i].good,hwCost(HW->lot[i].cost),HW->lot[i].n);LOG("[验] 单子：%s",*s?s:"空");}
    else if(IS("extra")){hwBefore();for(int i=0,did=0;i<100&&!did;i++)if(SHIP(i)[0x51]!=0x28&&i!=g[0x20]){uint8_t raw[16]={v[0],1,95};*(int64_t*)(raw+8)=v[1];CALL(void,0x124e70,void*,unsigned,void*)(SHIP(i),0,raw);did=1;LOG("[验] %d 号船上添一舱，算江户买的",i);}hwAfter();}      // 别的船上放一舱，同成交一样前后各清点一遍
    else if(IS("empty")){for(int i=0;i<100;i++)if(SHIP(i)[0x51]!=0x28&&!(n&&i==g[0x20]))for(int k=0;k<5;k++){uint8_t *l=SHIP(i)+0x58+k*16;l[0]=0x6a;l[1]=1;l[2]=0x62;*(int64_t*)(l+8)=0;}}      // 船舱全倒空；给个数就留着旗舰的
    else if(IS("nest")){uint8_t *o=SHIP(g[0x20]);const int kind=n>1?(int)v[1]:1;int c=-1;for(int i=0;i<31&&c<0;i++)if(o[0x26+i]==9||o[0x26+i]==11)c=i;if(c>=0)o[0x26+c]=kind,(POSTS+10)[c]=v[0];LOG("[验] 旗舰第 %d 间改成第 %d 种舱，%lld 号坐着",c,kind,v[0]);}      // nest 几号人 [哪种舱，不写是了望台]：没有了望手望远镜翻不开，没有会计长（20）看不到进价
    else if(IS("lade")){uint8_t *f=FLEET(v[0]);int k=0;for(int j=0;j<5;j++)if(f[0x20+j*16]!=NOSHIP)for(int c=0;c<5&&c<CALL(int,0x12da70,void*,int)(SHIP(f[0x20+j*16]),10);c++){uint8_t raw[16]={(uint8_t)(v[1]+k++),3,(uint8_t)(n>2?v[2]:7)};*(int64_t*)(raw+8)=n>3?v[3]:120;CALL(void,0x124e70,void*,unsigned,void*)(SHIP(f[0x20+j*16]),c,raw);}LOG("[验] 第 %lld 支装了 %d 舱",v[0],k);}      // lade 第几支 从几号货起 产地 进价：船舱装满，一舱一样
    else if(IS("holds"))for(int i=0;i<LB_FLEETS;i++){          // 自家每支舰队、每条船：原记录里五格是什么，日志、细看那两页读出来是什么
        uint8_t *f=FLEET(i);if(!fleetOn(f))continue;int id[100],m=CALL(int,0x4d7a0,void*,int*,int,int)(f,id,0,1);for(int k=0;k<m;k++){LBShip q;readShip(&q,id[k],0);char raw[200]="",say[160]="";if(!k)snprintf(raw,sizeof raw," 堆 %d/%d/%d/%lld×%d；",f[0x80],f[0x81],f[0x82],(long long)*(int64_t*)(f+0x88),f[0x90]);for(int c=0;c<5;c++){const uint8_t *l=SHIP(id[k])+0x58+c*16;snprintf(raw+strlen(raw),sizeof raw-strlen(raw)," %d/%d/%d/%lld",l[0],l[1],l[2],(long long)*(int64_t*)(l+8));}for(int c=0;c<q.cargo;c++)snprintf(say+strlen(say),sizeof say-strlen(say)," %d",q.goods[c].id);
            LOG("[验] 舰队 %d%s 停 %d 海 %d 去 %d｜船 %d 货舱 %d 间｜原记%s｜页上%s｜水 %d 粮 %d 水手 %d/%d 耐久 %d/%d 炮 %d×%d",i,i==meFleet()?"（自己）":"",f[0x78],f[0x98]>>3&1,f[0x7b],id[k],q.cargo,raw,say,q.water,q.food,q.crew,q.cap,q.dur,q.durMax,q.gun,q.gunCount);}}
    else if(IS("roads")){char a[200]="";roadsOf(0);LBRoads all=roadBook;for(int f=1;f>=0;f--){if(f)roadsOf(1);else roadBook=all;for(int i=0;i<roadBook.n;i++){LBGold *o=&roadBook.g[i];const uint8_t *q=goodOf(o->id);snprintf(a,sizeof a,"%s",hpSay(o->name));char b[60],c[60];snprintf(b,sizeof b,"%s",hpSay(o->from.name));snprintf(c,sizeof c,"%s",hpSay(o->to.name));
        LOG("[验] 航线%s %s（%d）：买 %s（%.0f,%.0f）卖 %s（%.0f,%.0f）｜原记 %d→%d 星 %d 进 %lld 卖 %lld",f?"新":"",a,o->id,b,o->from.x/16,o->from.y/16,c,o->to.x/16,o->to.y/16,*(int*)(q+0x20),*(int*)(q+0x24),*(int*)(q+0x18),(long long)o->cost,(long long)o->sell);}}
        for(int i=0;i<100;i++)if(SHIP(i)[0x51]!=0x28)for(int k=0;k<5;k++){const uint8_t *l=SHIP(i)+0x58+k*16;if(l[0]<NOGOODS)LOG("[验] 船 %d 舱 %d：%s 产地 %d 进价 %lld",i,k,hpSay(VT(const char*,goodOf(l[0]),2,void*)(goodOf(l[0]))),l[2],(long long)*(int64_t*)(l+8));}
        for(int t=0;t<2;t++){const uint8_t *f=t?(hp.on?hpFix(95):hp.fix):(hp.on?hp.fix:hpFix(95));char s[200]="";for(int k=0;k<5;k++)if(f[0x3c+k*6]<NOGOODS)snprintf(s+strlen(s),sizeof s-strlen(s)," %d%s",f[0x3c+k*6],hpSay(VT(const char*,goodOf(f[0x3c+k*6]),2,void*)(goodOf(f[0x3c+k*6]))));if(!t||hp.has)LOG("[验] %s卖的货：%s",t?"大本营":"真江户",s);}}
    else if(IS("visit")){LOG("[验] 店开 %lld",v[0]);hpVisit(v[0]);LOG("[验] 店关 %lld",v[0]);}
    else if(IS("plain")){uint8_t *stage=*AT(uint8_t**,0x549698);const int was=*(int*)(stage+0x18);*(int*)(stage+0x18)=v[0];LOG("[验] 原版的店开 %lld",v[0]);hpInside(v[0]);*(int*)(stage+0x18)=was;LOG("[验] 店关 %lld",v[0]);}   // 不借牌，进船眼下停的那座城的店
    else if(IS("map")){uint8_t *y=hpDyn(95);const int big=CALL(int,0x143120,void*)(y)&1,sign=CALL(int,0x143410,void*)(y)&1;bookOut(NULL);LOG("[验] 海图上的 95：%s 开%d 签约%d 画不画 %d 海面那边看到的 开%d 发展度%d",hpSay(townName(95)),y[0x10]&1,sign,big||sign,bookNow.town[95].open,bookNow.town[95].grown);}
    else if(IS("chart")){LOG("[验] 翻海图");CALL(void,0x106380,void)();}
    else if(IS("deed")){const int ok=hpDeed((int)v[0],(int)v[1],"\xe6\x9c\x9b\xe6\xb5\xb7\xe5\x9f\x8e");LOG("[验] 单子 %lld %lld %s 级 %d 税箱 %d 身上 %lld 店 %x 名 %s",v[0],v[1],ok?"成":"不成",home_level(),homeMore().owed,(long long)*(int64_t*)ledgerGold(),hp.has?*(uint32_t*)(hp.dyn+0x14)&15:0,hp.has?hpSay(home_name()):"无");}
    else if(IS("bits"))*(uint32_t*)(hp.dyn+0x14)=v[0];     // 我们那座城有哪几间店
    else if(IS("forget"))hp.has=0;
    else if(IS("late")){                                   // 造一份后期的样子：城都长大了，到处签了约，六支地方舰队，几十条船散在各地
        for(int t=0;t<97;t++){uint8_t *y=hpDyn(t);if(!(y[0x10]&1))continue;*(uint16_t*)(y+0x1e)=5000+t*47;*(uint16_t*)(y+0x20)=3000+t*31;y[0x10]|=2;if(t%3==0){y[0x18]=meHouse();y[0x19]=100;y[0x1a]=y[0x1c]=HP_NOBODY;y[0x1b]=y[0x1d]=0;}}
        int made=0;for(int t=0;t<97&&made<48;t+=2)if(hpDyn(t)[0x10]&1){const int id=ledgerBuild(8+made%8);if(id==NOSHIP)break;SHIP(id)[0x54]=t;made++;}
        for(int i=0;i<6;i++){uint8_t *f=FLEET(0x3f+i);int id=ledgerBuild(12);if(id==NOSHIP)break;CALL(int,0x4dcc0,void*,int,int)(f,id,0);f[0x98]&=~9;f[0x78]=i*9;f[0x10]=20+i;typedef struct{int64_t x,y;}At;*(At*)(f+0x68)=VT(At,TOWN(i*9),8,void*)(TOWN(i*9));}      // 位置也要写，不然全落在海图外头，看不见
        LOG("[验] 造成后期：停船 %d 条",made);}
    else if(IS("enter"))hpEnter();else if(IS("leave"))hpLeave();
    else if(IS("report"))hpReport();else if(IS("peek"))hpPeek();else if(IS("snap"))hpSnap(hpWas);else if(IS("diff"))hpDiff();
    else if(IS("dump")){static uint8_t t[97][HP_DYN+HP_FIX];hpSnap(t);char f[1200];snprintf(f,sizeof f,"%s.towns%lld",getenv("DM_SAVE"),(long long)v[0]);FILE *o=fopen(f,"wb");if(o){fwrite(t,sizeof t,1,o);fwrite(hp.dyn,HP_DYN,1,o);fwrite(hp.fix,HP_FIX,1,o);fclose(o);}}   // 九十七座城＋台下那份，写在存档夹旁边，外面两趟对着比
    else if(IS("save")){usleep(1100000);bookSave(v[0]);}      // 档头的时间只到秒，隔开一秒，读档页才分得出哪份最新
    else if(IS("spam")){uint8_t *b=*AT(uint8_t**,0x549ab8);const uint64_t t=mach_absolute_time();for(int i=0;i<v[0];i++){*(uint32_t*)(b+HB_HEAD)=i;hpBook();}LOG("[验] 连记 %lld 条，每条 %.2f 毫秒",v[0],(mach_absolute_time()-t)/24e3/v[0]);}   // 像玩了很久，自动存档存了很多回
    else if(IS("load"))hpLoaded();                          // 挂上 73890 以后由它自己来
    else if(IS("seed")){CALL(void,0x8c4e0,int)(2);CALL(void,0x2b7370,unsigned)(v[0]);}   // 原程序自己的随机种子
    else if(IS("days")){for(int i=0;i<v[0]&&running();i++)CALL(int,0x177b60,void*)(W(0));}
    else if(IS("rest"))hpRest(v[0],n>1?v[1]:LAND_HOME);     // 歇几格、停在哪；不给第二个数就是停在自己家
    else if(IS("raw"))bookDays(v[0],v[1]);                  // 反证：不过 hpRest 那道门
    else if(IS("tired"))g[0x79]=v[0];
    else if(IS("larder")){int w=0,f=0,c=0;for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP){LBShip s;readShip(&s,g[0x20+k*16],0);w+=s.water;f+=s.food;c+=s.crew;}LOG("[验] 船队：水 %d 粮 %d 人 %d 疲劳 %d｜+78 现在 %x、过日子时 %x",w,f,c,g[0x79],g[0x78],hpDocked);}
    else if(IS("gold"))*ledgerGold()=v[0];
    // 金手指（play/cheat）：func 摊开真的功能页，按键从外头给；cheat 几号 几档；cheatdo 几号；cheats 报一遍眼下的样子；wound 给自己人添伤；earn 三个口子各给主角、给别家的人 100 点经验；duty 照值班那样过几天海上的日子
    else if(IS("func")){LOG("[验] 功能页摊开");CALL(void,0x76900,int)(0);LOG("[验] 功能页合上");}
    else if(IS("cheat"))cheat_set((int)v[0],(int)v[1]);
    else if(IS("cheatdo")){char t[160];const int ok=cheat_do((int)v[0],t,sizeof t);LOG("[验] 办 %lld：%d %s",v[0],ok,t);}
    else if(IS("cheats")){LBCheat c;cheat_read(&c);int w=0,f=0;for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP){LBShip s;readShip(&s,g[0x20+k*16],0);w+=s.water;f+=s.food;}LOG("[验] 金手指 开 %d%d%d%d 用过 %d｜钱 %lld 耐久 %d/%d 水手 %d/%d 伤 %d 疲劳 %d 水 %d 粮 %d 心情差 %d",c.on[0],c.on[1],c.on[2],c.on[3],cheatBk.used,(long long)c.gold,c.hp,c.hpMax,c.crew,c.cap,c.hurt,g[0x79],w,f,c.glum);}
    else if(IS("glum")){person(hero())[0xe]=4;LOG("[验] 主角心情变差");}
    else if(IS("clamp")){for(int k=0;k<5&&k<n;k++)if(g[0x20+k*16]!=NOSHIP&&v[k]>=0){LBShip s;readShip(&s,g[0x20+k*16],0);setShip(g[0x20+k*16],(int)v[k],s.crew);}}      // 第几条剩几点耐久
    else if(IS("wound")){for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP){LBShip s;readShip(&s,g[0x20+k*16],0);setShip(g[0x20+k*16],s.durMax/2,MAX(1,s.cap/3));}int n=0;for(int i=0;i<200&&n<3;i++){uint8_t *p=person(i);if(!cheatMine(p,i))continue;p[0xd]=2+n;p[0xe]=4;*(uint16_t*)(p+0x28)=7;n++;}LOG("[验] 弄伤 %d 人",n);}
    else if(IS("earn")){uint8_t *who[2]={person(hero()),NULL};for(int i=0;i<200&&!who[1];i++)if(i!=hero()&&!(CALL(int,0xe55a0,void*)(person(i))&1))who[1]=person(i);
        for(int k=0;k<2;k++){int64_t *x=(int64_t*)(who[k]+0x18),a=x[0],b=x[1];CALL(void,0xe56f0,void*,int64_t,int64_t,int)(who[k],100,10,0);CALL(void,0xe58c0,void*,int64_t,int)(who[k],100,0);CALL(void,0xe59b0,void*,int64_t,int)(who[k],100,0);LOG("[验] %s 经验 +%lld +%lld，如今 %lld %lld",k?"别家的人":"主角",(long long)(x[0]-a),(long long)(x[1]-b),(long long)x[0],(long long)x[1]);}}
    else if(IS("rich")){int64_t *x=(int64_t*)(person(hero())+0x18);x[0]=x[1]=v[0];}
    else if(IS("duty")){cheatBefore();bookDays((int)v[0],-1);cheatAfter();}
    else if(IS("omen")){char t[64];if(v[0]<0)for(int i=0;i<0x1a;i++){utf8(t,sizeof t,omenName(i));LOG("[验] 海上的事 %x：%s",i,t);}else{CALL(void,0xf27e0,void*,int)(POSTS,(int)v[0]);utf8(t,sizeof t,omenName(eventNow()));LOG("[验] 眼下海上的事 %x：%s",eventNow(),t);}}      // 海上的事硬起一件，走原函数；-1 把名字全报一遍
    else if(IS("lamp"))lampTry((int)v[0],n>1?v[1]:0);       // 三条终极收集线，做什么见 lampTry
    else if(IS("local")){                                   // local 第几支（0 到 5） 几号人带队 几条 停在哪座港 去哪座港 在干什么 头几条是捏的（图纸在 CRAFT_FILE）：编一支自家的地方舰队
        uint8_t *f=FLEET(0x3f+v[0]);char t[200]="";for(int k=0;k<v[2];k++){const int id=ledgerBuild(14);if(id==NOSHIP)break;CALL(int,0x4dcc0,void*,int,int)(f,id,k);if(k<v[6])craftFrom(id,getenv("CRAFT_FILE"),k+(int)v[0]);snprintf(t+strlen(t),sizeof t-strlen(t)," %d",id);}
        f[0x98]&=~9;f[0x78]=v[3];f[0x10]=v[1];f[0x7a]=v[5];f[0x7b]=v[4];typedef struct{int64_t x,y;}At;*(At*)(f+0x68)=VT(At,TOWN((int)v[3]),8,void*)(TOWN((int)v[3]));LOG("[验] 地方舰队 %d 号，商会 %d，船%s",0x3f+(int)v[0],CALL(int,0x4d2d0,void*)(f),t);}
    else if(IS("craft"))craftTry((int)v[0],n>1?v[1]:0,n>2?v[2]:0);       // 玩家捏的船，见 craftTry
    else if(IS("keel"))keelTry((int)v[0],n>1?v[1]:0);       // 船厂卖的新船，做什么见 keelTry
    else if(IS("errand")){LOG("[验] 翻开托付");loveBook();lb_read();atomic_store(&lbOpen,0);LOG("[验] 合上托付");}      // 日志里“托付”那一页
    else if(IS("love")){const int i=n>1&&v[1];LoveBook b=love_book(i);b.step=v[0];b.hero=hero()+1;love_set(i,b);}     // 爱情线走到哪一步（后面再写 1 是第二条），号码见 love.c 的 LOVE_ST_*
    else if(IS("unmet"))for(int i=v[0];i<=(n>1?v[1]:v[0]);i++)hpDyn(i)[0x10]&=~2;      // 这几座城当成没到过、没望见过
    else if(IS("figure")){const int id=n>2?(int)v[2]:g[0x20+(n>1?v[1]:0)*16];SHIP(id)[0x53]=v[0];LOG("[验] %d 号船装上 %lld 号船首像，物品 %d",id,v[0],CALL(int,0x1234d0,void*)(SHIP(id)));}      // 0 到 11，13 是没装；第三个数：直接点哪条船，停坞的也行
    else if(IS("split")){uint8_t *y=hpDyn(v[0]);for(int k=0;k<3;k++){const int on=n>2+k*2;y[0x18+k*2]=on?v[1+k*2]:HP_NOBODY;y[0x19+k*2]=on?v[2+k*2]:0;}y[0x10]|=3;char t[200]="";for(int k=6;k<8;k++){int c=0;for(int i=0;i<97;i++)c+=!!(CALL(int,0x143470,void*,int)(TOWN(i),k)&255);snprintf(t+strlen(t),sizeof t-strlen(t)," 有第 %d 种的 %d 座",k,c);}int no=0;for(int i=0;i<97;i++)no+=!((CALL(int,0x143470,void*,int)(TOWN(i),6)|CALL(int,0x143470,void*,int)(TOWN(i),7))&255);LOG("[验] 份额摆好；%s，两样都没有的 %d 座",t,no);}      // split 城 哪家 几成 …：这座城的份额照着分，最多三家
    else if(IS("wearit")){belong((int)v[1],0);LOG("[验] %lld 号第 %lld 格换上 %lld 号：%d",(long long)v[0],(long long)v[2],(long long)v[1],lb_equip((int)v[0],(int)v[2],(int)v[1]));}      // 谁、哪件、第几格（0 武器 1 防具 2–4 饰品）
    else if(IS("unwear")){const uint8_t *q=person((int)v[0]);int c=0;if(n<2)for(int k=0;k<5;k++)if(q[0x2b+k]!=NOITEM)belong(q[0x2b+k],0);for(int k=0;k<5;k++)c+=q[0x2b+k]!=NOITEM;LOG("[验] %lld 号身上 %d 件，在不在船上 %d",(long long)v[0],c,CALL(int,0xe67b0,const void*)(q)&255);}      // 把这人身上的都收回仓库；给第二个数就只看不收
    else if(IS("kit"))for(int i=0;i<n;i++){                  // kit 几号…：身上五格各是哪件、原程序认它归谁，宝物页列不列，他带着哪支船队
        const uint8_t *q=person((int)v[i]);char t[240]="";int led=-1;for(int k=0;k<5;k++){const int id=q[0x2b+k];if(id==NOITEM){snprintf(t+strlen(t),sizeof t-strlen(t)," 空");continue;}const Owner w=ownerOf(id);snprintf(t+strlen(t),sizeof t-strlen(t)," %d(归%d:%d 列%d)",id,w.kind,w.who,hpHolds(id));}
        for(int k=0;k<0x45;k++)if(k!=(int)meFleet()&&FLEET(k)[0x10]==v[i]&&VT(int,FLEET(k),4,void*)(FLEET(k))&255)led=k;int seen=0;char at[96]="";LBPerson pp;readPerson(&pp,(int)v[i]);lb_read();for(int k=0;k<5;k++)for(int j=0;j<lb.nItems;j++)if(lb.items[j].id==q[0x2b+k]&&lb.items[j].owner==v[i])seen++,utf8(at,sizeof at,lb.items[j].fleet);
        LOG("[验] %lld 号%s｜%s｜带着 %d 号船队｜能换装备 %d｜商会 %d｜日志里看得见 %d 件，写着「%s」｜%s，生命 %d/%d",(long long)v[i],hpSay(VT(const char*,q,2,const void*)(q)),t,led,CALL(int,0xe67b0,const void*)(q)&255,q[0xc],seen,at,hpSay(CALL(const char*,0xe5cd0,const void*)(q)),pp.hp,pp.hpmax);}
    else if(IS("info")){LOG("[验] 翻开日志");logbook_info();LOG("[验] 合上日志");}
    else if(IS("scrum")){                                     // scrum 我方第几支（63 起） 哪家商会：跟那家一支船队打到我方打光。仗是原程序替两支船队自己打的那一份（7d270，由 5f1ec 走日子时叫），只省掉碰面：要走完一步正好同在一点才碰得上，等起来几十格到几千格不定
        uint8_t *f=FLEET((int)v[0]);int k=-1,n=0;for(int i=0;i<0x3f&&k<0;i++)if(i!=(int)meFleet()&&VT(int,FLEET(i),4,void*)(FLEET(i))&255&&CALL(int,0x4d2d0,void*)(FLEET(i))==v[1])k=i;if(k<0){LOG("[验] RED 那家没有船队");return 0;}
        for(;n<200&&VT(int,f,4,void*)(f)&255&&VT(int,FLEET(k),4,void*)(FLEET(k))&255;n++)CALL(void,0x7d270,void*,void*)(FLEET(k),f);LOG("[验] 打了 %d 仗：我方 %lld 号船队在外 %d、旗舰 %d，对方 %d 号在外 %d",n,(long long)v[0],VT(int,f,4,void*)(f)&255,f[0x20],k,VT(int,FLEET(k),4,void*)(FLEET(k))&255);}
    else if(IS("stalls"))for(int i=0;i<6+n;i++){             // 大本营照着的六座城（后头写了号的也报）：柜台五格各是什么货、发展度到多少才摆、这样货开没开发出来、要拿哪件宝物开发
        const int t=i<6?HP_LIKE[i]:(int)v[i-6];const uint8_t *f=hpFix(t),*y=hpDyn(t);char b[700]="";for(int k=0;k<5;k++){const uint8_t *q=f+0x3c+k*6,*o;if(q[0]>=NOGOODS){snprintf(b+strlen(b),sizeof b-strlen(b),"｜空");continue;}o=goodOf(q[0]);snprintf(b+strlen(b),sizeof b-strlen(b),"｜%d %s 发展度 %d%s",q[0],hpSay(VT(const char*,o,2,const void*)(o)),*(const uint16_t*)(q+2),y[0x38+k*6]&1?" 这座城没开发":o[0x16]&1?"":" 没开发");if((y[0x38+k*6]&1||!(o[0x16]&1))&&o[0x15]<LB_ITEMS)snprintf(b+strlen(b),sizeof b-strlen(b),"（要 %d 号 %s）",o[0x15],hpSay((const char*)ITEM(o[0x15])+0x10));}
        LOG("[验] %d 号 %s 眼下 %d/%d%s",t,hpSay(townName(t)),*(const uint16_t*)(y+0x1e),*(const uint16_t*)(y+0x20),b);}
    else if(IS("chief"))for(int i=0;i<n;i++){uint8_t *q=person((int)v[i]);q[0xc]=meHouse();for(int k=0;k<6;k++)q[0xf+k]=100;*(int64_t*)(q+0x18)=*(int64_t*)(q+0x20)=60000;*(uint16_t*)(q+0x28)=skillOf(q,0,4);}      // 这几号人归我、练得够格当提督
    else if(IS("belong"))belong((int)v[0],0);              // 这一件放进仓库
    else if(IS("wear")){belong((int)v[0],0);const int o=g[0x20+(n>1?v[1]:0)*16];own((int)v[0],3,o);LOG("[验] %lld 号船首像得到了，照原函数装上第 %lld 条船（%d），归属 %d:%d",v[0],n>1?v[1]:0,o,ownerOf((int)v[0]).kind,ownerOf((int)v[0]).who);}
    else if(IS("mount")){                                    // 仓库里的 v0 经宝物页那条路装到船队第 v1 条，船上原有 v2（-1 没有）：和原函数一步步装的比，整份账该一字不差
        const int id=(int)v[0],o=g[0x20+(n>1?v[1]:0)*16],old=n>2?(int)v[2]:-1;static uint8_t at[0x20390],ours[0x20390];if(old>=0)belong(old,0),own(old,3,o);belong(id,0);memcpy(at,W(0),sizeof at);
        const int can=lb_can_mount(id),r=lb_mount(id,o);memcpy(ours,W(0),sizeof ours);LOG("[装像] 能装 %d，装 %d：船 %d 的像 %d，%d 号归属 %d:%d，原有的归属 %d:%d，耐久 %d／%d",can,r,o,CALL(int,0x1234d0,void*)(SHIP(o)),id,ownerOf(id).kind,ownerOf(id).who,old<0?-1:ownerOf(old).kind,old<0?-1:ownerOf(old).who,VT(int,SHIP(o),11,void*)(SHIP(o)),CALL(int,0x12d750,void*)(SHIP(o)));
        memcpy(W(0),at,sizeof at);if(old>=0)belong(old,old==LB_DEMON?6:0);own(id,3,o);int d=0;for(int i=0;i<0x20390;i++)d+=W(0)[i]!=ours[i];LOG("[装像] 和原版归属函数 7fc70 一步步记的比，差 %d 个字节；原先那份 %d 个",d,(int)({int m=0;for(int i=0;i<0x20390;i++)m+=at[i]!=ours[i];m;}));
    }
    else if(IS("unship")){                                   // 船首像 v0：得到、装上船队第 v1 条、拆下来，四个时刻整份账逐字节比。装、拆都走原函数
        const int id=(int)v[0],o=g[0x20+(n>1?v[1]:0)*16];static uint8_t was[4][0x20390];const char *T[]={"得到","装上","拆下","装上又拆下，和装上前比"};
        #define LOOK(k) memcpy(was[k],W(0),sizeof was[k]),LOG("[拆像] %s：归属 %d:%d，这条船的像 %d，耐久 %d／%d，船厂肯接 %d，盒子里有它 %d",k?T[k-1]:"起先",ownerOf(id).kind,ownerOf(id).who,CALL(int,0x1234d0,void*)(SHIP(o)),VT(int,SHIP(o),11,void*)(SHIP(o)),CALL(int,0x12d750,void*)(SHIP(o)),CALL(int,0x1234d0,void*)(SHIP(o))!=0x79,hpHolds(id))
        LOOK(0);belong(id,0);LOOK(1);own(id,3,o);LOOK(2);const int r=lb_unship(id);LOOK(3);LOG("[拆像] 回 %d",r);
        for(int k=0;k<4;k++){const uint8_t *a=was[k==3?1:k],*b=was[k==3?3:k+1];char t[900]="";int m=0;for(int i=0;i<0x20390;i++)if(a[i]!=b[i]){m++;const uint8_t *q=W(0)+i;const int64_t si=q-SHIP(0),it=q-ITEM(0);const size_t l=strlen(t);if(si>=0&&si<100*0xa8)snprintf(t+l,sizeof t-l,"　船%lld+%llx",si/0xa8,si%0xa8);else if(it>=0&&it<231*0x50)snprintf(t+l,sizeof t-l,"　物%lld+%llx",it/0x50,it%0x50);else snprintf(t+l,sizeof t-l,"　%x",i);const size_t e=strlen(t);snprintf(t+e,sizeof t-e," %02x→%02x",a[i],b[i]);}LOG("[拆像] %s：账上变了 %d 个字节%s",T[k],m,t);}
        #undef LOOK
    }
    else if(IS("date"))*(int*)W(0x10)=(int)(((v[0]-1)*365+(n>1?v[1]:1)-1)*48+20);      // 拨到第几年、那年第几天，只看版面用
    else if(IS("cue")){static uint16_t op;static const uint16_t *at;struct{void *a;const uint16_t *at;}q;op=0x6100|(v[0]&255);at=&op;q.a=NULL;q.at=at;CALL(int,0x4a100,void*)(&q);LOG("[验] 剧本叫放第 %lld 首",v[0]+2);for(int i=0;i<600&&lb_pump();i++);}      // 剧本里“换曲”那条指令，交给原函数 4a100 执行，听九秒
    else if(IS("mine")){const uint8_t *y=hp.on?hpDyn(hp.city):hp.dyn;char b[200]="";for(int k=0;k<5;k++)snprintf(b+strlen(b),sizeof b-strlen(b)," %d%s",(hp.on?hpFix(hp.city):hp.fix)[0x3c+k*6],y[0x38+k*6]&1?"(没开发)":"");LOG("[验] 家里五格货：%s，发展度 %d",b,*(const uint16_t*)(y+0x1e));}
    else if(IS("gone"))own((int)v[0],6,0);                  // 这件宝物用掉了
    else if(IS("heads")){char b[600]="";for(int i=0;i<100;i++){uint8_t *q=SHIP(i);if(!(VT(int,q,2,void*)(q)&255)||q[0x53]>=12)continue;char t[48]="海上";if(q[0x54]<0x61)utf8(t,sizeof t,townName(q[0x54]));snprintf(b+strlen(b),sizeof b-strlen(b)," %d号船:%d号像@%s/队%d",i,q[0x53],t,sailsIn(i));}LOG("[验] 船首像：%s",b);}      // 哪些船上装着，停在哪、编在哪支
    else if(IS("own")){uint8_t *y=hpDyn(v[0]);y[0x18]=n>1?(int)v[1]:meHouse();y[0x19]=100;y[0x1a]=y[0x1c]=HP_NOBODY;y[0x1b]=y[0x1d]=0;y[0x10]|=3;}      // 这座城的份额全归自己；第二个数：归那家商会
    else if(IS("wonders")){wonderTick();for(int k=0;k<WONDERS;k++)LOG("[验] 奇观 %d %s：第 %d 步，第 %d 天动的工，今天第 %d 天，盖到 %.3f",k,WONDER[k].name,wonderBk.w[k].state,wonderBk.w[k].since,wonderDay(),wonderPart(k,wonderBk.w[k].state,wonderBk.w[k].since,wonderDay()));}
    else if(IS("wonder")){typeof(wonderBk.w[0]) *w=wonderBk.w+v[0];w->state=v[1];w->since=wonderDay()-(n>2?(int)v[2]:0);}     // 第几座奇观到第几步、几天前动的工
    else if(IS("boons")){char t[80]="",sea[32]="无";for(int i=0;i<GEM_ALL;i++)snprintf(t+strlen(t),sizeof t-strlen(t)," %d",gem(i));const int a=CALL(int,0x1064b0,unsigned)(meFleet());if(a<7)utf8(sea,sizeof sea,*CALL(const char**,0x1110d0,unsigned)(a));LOG("[验] 好处 在 %d 号海（%s）：%s｜卖一万多得 %lld｜付一万退 %lld｜死一百保下 %d",a,sea,t+1,(long long)gemSale(10000),(long long)gemBack(10000),gemSaved(100));}      // 眼下这片海里七样各有几份
    else if(IS("sight")){const int a=wonderSea(SIGHT[v[0]].port);uint8_t *h=person(hero());int s[2][5];for(int k=0;k<2;k++){int w=0;for(int j=0;j<5;j++)if(g[0x20+j*16]!=NOSHIP){LBShip q;readShip(&q,g[0x20+j*16],0);w+=q.water+q.food;}const int x[5]={CALL(int,0x665f0,void*,int)(W(0x12aa8)+CALL(int,0x659c0,void)()*0x60,a),(int)*(int64_t*)(h+0x18),(int)*(int64_t*)(h+0x20),w,g[0x79]};memcpy(s[k],x,sizeof x);if(!k){sightSeen(1<<v[0]);sightSeen(1<<v[0]);}}
        char sea[32]="无";if(a<7)utf8(sea,sizeof sea,*CALL(const char**,0x1110d0,unsigned)(a));LOG("[验] 名胜 %lld %s（%s）：势力 +%d 经验 +%d +%d 水粮 +%d 疲劳 %d→%d",v[0],SIGHT[v[0]].name,sea,s[1][0]-s[0][0],s[1][1]-s[0][1],s[1][2]-s[0][2],s[1][3]-s[0][3],s[0][4],s[1][4]);}      // 望见第几处（报两遍，只该给一回）
    else if(IS("later"))*(int*)W(0x10)+=48*(int)v[0];     // 日历往后拨几天，不过日子
    else if(IS("doors")){char t[600]="";int k=0,open=0;for(int i=0;i<97;i++){const int r=CALL(int,0x143310,void*)(TOWN(i))&255;if(r>24)continue;const int on=*(uint32_t*)(TOWN(i)+0x14)>>9&7;open+=!!on;if(!on)k+=snprintf(t+k,sizeof t-k," %d",i);}LOG("[验] 主角 %d，遗迹的门开着 %d 座，关着的城：%s",hero(),open,t);}
    else if(IS("hear")){for(int i=0;i<v[0];i++){static LBTavern t;memset(&t,0,sizeof t);*(int*)W(0x10)+=48*3;lampHint(&t);}LOG("[验] 又进了 %lld 回酒馆",v[0]);}      // 隔三天进一回，只听闲话
    else if(IS("barrels"))LOG("[验] 找到水粮"),CALL(void,0x8fb60,void*,int,const char*,const char*)(person((int)v[0]),0x87c,CALL(const char*,0x133340,int64_t)(v[1]),CALL(const char*,0x133340,int64_t)(v[2]));      // 几号人说探险队找到几桶水、几桶粮食，照常弹对话
    else if(IS("asks")){if(n>1)ITEM(v[0])[0x4c]&=~2;asksTry((int)v[0]);}      // 请姑娘喝酒，还报不报这一件，见 hunt.h；再给一个数：先把“找到了”抹掉，装成旧存档
    else if(IS("mill"))millTry((int)v[0]);      // 哪一类说法，见 hunt.h
    else if(IS("whisper"))v[0]==-2?whisperFull():v[0]==-3?wordsTry():v[0]<0?whisperAll():whisperTry((int)v[0],(int)v[1],n>2?(int)v[2]:0);      // whisper -1：每件各拼三种，只比字；-2 每件都听说过；-3 带空的话全说一遍，记和不记逐字比； whisper 第几件宝物 几号人说 哪种说法，见 hunt.h
    else if(IS("rumors"))rumorsShow();                      // 传闻页上现在写着什么
    else if(IS("ills")){char b[300]="";int m=0;for(int i=0;i<200&&m<9;i++){const uint8_t *p=person(i);if(cheatMine((uint8_t*)p,i))m++,snprintf(b+strlen(b),sizeof b-strlen(b)," %d:%d:%d",i,p[0xd],*(const uint16_t*)(p+0x28));}char w[200]="";for(int k=0;k<7;k++){uint8_t *p=person(5);const uint8_t o=p[0xd];p[0xd]=k;snprintf(w+strlen(w),sizeof w-strlen(w)," %d%s",k,hpSay(CALL(const char*,0xe5cd0,void*)(p)));p[0xd]=o;}LOG("[验] 伤病%s",b);LOG("[验] 几级叫什么%s",w);}      // 我这边的人各是几号、伤病几级（4 濒死 3 重伤 2 轻伤）、生命多少
    else if(IS("onepiece")){uint8_t *b=questBook();*(int*)(b+0x190)=0;CALL(void,0xb7370,void*)(b);LOG("[验] 古老地图得过 %d 块",*(int*)(b+0x19c));}      // 真得一块残片，不管倒数
    else if(IS("homekeel")){hpEnter();const int go=stakeIn(hp.city);keelTry(12,0);hpLeave();LOG("[验] 家 %d 级，算不算投过 %d",home_level(),go);}      // 站在自己家里数一遍哪些新船在卖
    else if(IS("oldmap"))huntTry((int)v[0],n>1?(int)v[1]:0);              // 古老地图真凑几张，见 hunt.h
    else if(IS("ruins")){for(int t=0;t<97;t++){const int i=CALL(int,0x143310,void*)(TOWN(t))&255;if(i==255||i>24)continue;uint8_t *o=CALL(uint8_t*,0x177c80,void)()+i*0x10+8;char nm[64];utf8(nm,sizeof nm,VT(const char*,o,2,void*)(o));LOG("[验] 遗迹 %d %s 港号 %d，看过 %d",i,nm,t,o[8]&1);}}
    else if(IS("did"))for(int i=0;i<n;i++){uint32_t *q=CALL(uint32_t*,0x3cfa0,void*,int)(*AT(uint8_t**,0x5496f8)+8,(int)v[i]);if(q)*q|=1u<<30;}      // 这几段剧情算演过
    else if(IS("wish")){                                     // 酒馆姑娘第几位（那张表的次序）：交情摆成几档；档是 1 时，照原函数 98710 陪她聊到说出想要什么
        if(v[0]<0){char t[200]="";for(int i=0;i<21;i++){const uint8_t *g=AT(uint8_t*,0x49b328)+3*i;if(ITEM(g[2])[0x4c]&1)snprintf(t+strlen(t),sizeof t-strlen(t)," %d(%d 号城)",g[2],g[1]);}LOG("[验] 主角 %d，二十一件里眼下得知的：%s",hero(),t);return 0;}
        const uint8_t *q=AT(uint8_t*,0x49b328)+3*v[0];uint8_t *p=person(q[0]);p[0x2a]=v[1];int k=0;for(;v[1]==1&&k<200&&!(ITEM(q[2])[0x4c]&1);k++)CALL(void,0x98710,int,int,void*,void*)(0,q[1],p,ITEM(q[2]));char a[64],b[64];utf8(a,sizeof a,VT(const char*,p,8,void*)(p));utf8(b,sizeof b,(const char*)ITEM(q[2])+0x10);LOG("[验] %d 号城的%s，交情 %d，想要%s（%d 号），聊了 %d 回，得知 %d",q[1],a,p[0x2a],b,q[2],k,ITEM(q[2])[0x4c]&1);}
    else if(IS("kneel")){for(int i=0;i<25;i++)if(i!=meHouse()&&(v[0]<0||v[0]==i)&&(VT(int,ledgerHouse(i),4,void*)(ledgerHouse(i))&255)){CALL(void,0x66680,void*,unsigned)(ledgerHouse(i),meHouse());uint8_t *p=CALL(uint8_t*,0x66450,void*)(ledgerHouse(i));if(p&&n<2)CALL(void,0xe68a0,void*,int,int)(p,1,1);}}      // 第二个数：还没打过交道。第几家归到麾下，-1 全部；走原函数
    else if(IS("take")){int k=0;for(int t=0;t<97;t++){uint8_t *y=TOWN(t);for(int j=0;j<3;j++)for(int q=0;q<3;q++){const int h=y[0x18+q*2];if(h==0x1a||h==meHouse())continue;const int s=y[0x19+q*2],left=n>1&&h==v[1]&&(CALL(int,0x664d0,void*)(ledgerHouse(h))&255)==t?v[0]:0;if(s>left)CALL(int,0x1454c0,void*,unsigned,int,int,int)(y,h,left-s,0,1);}const int own=CALL(int,0x144270,void*,int)(y,meHouse())&255;int others=0;for(int q=0;q<3;q++)if(y[0x18+q*2]!=0x1a&&y[0x18+q*2]!=meHouse())others+=y[0x19+q*2];if(own+others<100)CALL(int,0x1454c0,void*,unsigned,int,int,int)(y,meHouse(),100-own-others,0,1);k+=own>0;}LOG("[验] 九十七座城都收过来");}      // 天下归一：别家的份额一座座拿走，走原函数；take 留几成 第几家：这一家的根据地给他留着
    else if(IS("giveone")){const int got=grantShare((int)v[0],(int)v[1],(int)v[2]);const uint8_t *y=TOWN((int)v[1]);LOG("[验] %lld 号城给第 %lld 家 %lld：到手 %d，城里 %d:%d %d:%d %d:%d",(long long)v[1],(long long)v[0],(long long)v[2],got,y[0x18],y[0x18]==0x1a?0:y[0x19],y[0x1a],y[0x1a]==0x1a?0:y[0x1b],y[0x1c],y[0x1c]==0x1a?0:y[0x1d]);}
    else if(IS("give")){int left=(int)v[2],got=0;for(int t=0;t<97&&left>0;t++){const int g=grantShare((int)v[0],t,(int)v[1]);if(g)left--,got+=g;}LOG("[验] 分给第 %lld 家，%lld 座，合计 %d",(long long)v[0],(long long)v[2]-left,got);}      // 给哪家、每座几成、几座
    else if(IS("only")){const int h=(int)v[0];uint8_t *H=ledgerHouse(h);for(int t=0;t<97;t++){uint8_t *y=TOWN(t);for(int q=0;q<3;q++)if(y[0x18+q*2]==h)y[0x18+q*2]=0x1a,y[0x19+q*2]=0;}      // only 哪家 几成 城…：这一家只在这几座城有份额，别的归我，根据地在头一座
        int near_=n>2?(int)v[2]:0;if(near_<0){int64_t best=1ll<<60;for(int t=0;t<97;t++){typedef struct{int64_t x,y;}Spot;const Spot q=VT(Spot,TOWN(t),8,const void*)(TOWN(t));const int64_t dx=q.x-*(int64_t*)(g+0x68),dy=q.y-*(int64_t*)(g+0x70);if(dx*dx+dy*dy<best)best=dx*dx+dy*dy,near_=t;}}      // 负数：离我船队最近的那座
        for(int i=2;i<n;i++){uint8_t *y=hpDyn(i==2?near_:(int)v[i]);const uint8_t six[6]={(uint8_t)meHouse(),(uint8_t)(100-v[1]),(uint8_t)h,(uint8_t)v[1],0x1a,0};memcpy(y+0x18,six,6);y[0x10]|=3;}H[10]=(uint8_t)near_;LOG("[验] 第 %d 家只剩 %d 座城",h,townsOf(h));}
    else if(IS("poor"))*(int64_t*)(ledgerHouse((int)v[0])+0x10)=v[1];      // 哪家、账上还有多少钱
    else if(IS("grab")){const int t=(int)v[1];uint8_t *y=TOWN(t);if(v[0]==0)CALL(int,0x1454c0,void*,unsigned,int,int,int)(y,meHouse(),(int)v[2],(int)v[3],(int)v[4]);if(v[0]==1)CALL(int,0x145970,void*,int)(y,meHouse());
        if(v[0]>1){uint64_t me[8]={0};void (*const pass)(void*,int)=oldDays;oldDays=hpStill;g[0x98]&=~8;g[0x78]=t;y[0x10]|=3;CALL(uint8_t*,0x177d40,void)()[0x1d90]=9;if(v[0]==2){if(!CALL(void*,0xf3650,void*,int)(POSTS,3)){uint8_t *o=CALL(uint8_t*,0x4c950,void*)(g+0x18);for(int b=0,put=0;b<31&&!put;b++)if(VT(int,o,8,void*,int)(o,b)==3||b==30){const int at=b==30?0:b;SHIP(g[0x20])[0x26+at]=20;CALL(void,0xf2670,void*,unsigned,int)(POSTS,at,30);put=1;}}      // 腾一间舱给会计师
            if(!CALL(void*,0xf3650,void*,int)(POSTS,3)){LOG("[验] 没有会计师，送不了礼");return 0;}CALL(void,0xa7f00,void*)(me);}else{CALL(void,0xf6850,void*,int)(W(0xbfb0+0x3530),1);CALL(void,0xa7b40,void*)(me);LOG("[验] 信还在：%d",CALL(int,0xf6830,void*)(W(0xbfb0+0x3530))==1);}oldDays=pass;}      // 2 送礼、3 交推荐信，都走原函数，只是不过那一天；先得站在那座城的街上
      // grab 走哪条路 城 …：0 加份额（几点 w3 w4） 1 攻下港口 2 送礼 3 交推荐信
        LOG("[验] 拿过了：%d 号城 %d:%d %d:%d %d:%d",t,y[0x18],y[0x19],y[0x1a],y[0x1b],y[0x1c],y[0x1d]);}
    else if(IS("plot")){uint8_t *q=(uint8_t*)W(0x1dd30);int i=0;while(i<24&&(VT(int,q+8+i*0x18,4,void*)(q+8+i*0x18)&255))i++;int by=hero();for(int k=0,top=0;k<0xeb;k++){const int a=(VT(int,person(k),4,void*)(person(k))&255)?CALL(int,0xe6630,void*,int)(person(k),8):0;if(a>top)top=a,by=k;}CALL(int,0x108e70,void*,int,int,int,int,int,int,int)(q+8+i*0x18,(int)v[0],meHouse(),n>3?(int)v[3]:by,(int)v[1],1,(int)v[2],0x1a);LOG("[验] 出计划 %lld，对付第 %lld 家，%lld 号城，第 %d 格，%d 号去办",v[0],v[1],v[2],i,by);}      // 自己定的计划，明天到，派全天下这项本事最高的人去：8 放谣言 9 收买经纪人
    else if(IS("reopen")){const int h=(int)v[0];uint8_t *H=ledgerHouse(h);char x[300]="";for(int f=0;f<0x45;f++)if(CALL(uint8_t*,0x4cf50,void*)(FLEET(f))&&FLEET(f)[0x10]==H[8])snprintf(x+strlen(x),sizeof x-strlen(x)," 当家的船队 %d 在 %d",f,VT(int,FLEET(f),4,void*)(FLEET(f))&255);uint8_t *p=person(H[8]);LOG("[验] 第 %d 家 活 %d 根据地 %d 当家 %d（在世 %d 归 %d）钱 %lld 主君 %d%s",h,VT(int,H,4,void*)(H)&255,H[10],H[8],VT(int,p,4,void*)(p)&255,p[0xc],*(long long*)(H+0x10),H[0x26],x);
        if(n>2){if(n>3&&v[3])p[0xc]=h;CALL(int,0x1454c0,void*,unsigned,int,int,int)(TOWN(v[1]),meHouse(),-(int)v[2],0,1);CALL(int,0x1454c0,void*,unsigned,int,int,int)(TOWN(v[1]),h,(int)v[2],0,1);if(n>3&&v[3]>1)for(int f=0;f<0x45;f++)if(FLEET(f)[0x10]==H[8]){const int a=CALL(int,0x567f0,void*,unsigned,unsigned)(FLEET(f),H[8],(unsigned)v[1])&255,b=CALL(int,0x4dcc0,void*,int,int)(FLEET(f),100+(int)v[3],0)&255;LOG("[验] 当家的重新出海：第 %d 支船队，编成 %d，配船 %d，在外 %d",f,a,b,VT(int,FLEET(f),4,void*)(FLEET(f))&255);break;}LOG("[验] 给了第 %d 家：活 %d 根据地 %d",h,VT(int,H,4,void*)(H)&255,H[10]);}}      // 试验：散了伙的那家还剩什么；再给他一座城几点，看活不活（第四个数：当家的也算回他家）
    else if(IS("peddle")){uint8_t *y=hpDyn((int)v[0]);y[0x7c]=(uint8_t)v[1];y[0x7d]=60;y[0x10]|=3;int k=0;for(int f=0;f<0x45;f++){uint8_t *q=FLEET(f);if(f==(int)meFleet()||!(VT(int,q,4,void*)(q)&255)||CALL(int,0x4d2d0,void*)(q)!=meHouse())continue;
        for(int i=0;i<5;i++)if(q[0x20+i*16]!=NOSHIP){uint8_t *o=CALL(uint8_t*,0x4c950,void*)(q+0x18+i*16),raw[16]={(uint8_t)v[1],2,0x62};*(int64_t*)(raw+8)=90;for(int c=0,m=CALL(int,0x12da70,void*,int)(o,10);c<m;c++)CALL(void,0x124e70,void*,unsigned,void*)(o,c,raw);}
        q[0x78]=q[0x7b]=(uint8_t)v[0];q[0x7a]=1;q[0x79]=0;q[0x98]&=~8;k++;}LOG("[验] %d 支派出去的船队满载 %lld 号货停在 %lld 号城",k,v[1],v[0]);}      // 城 流行货：我派出去的船队（adopt 来的）都到了，等着卖
    else if(IS("pawn")){own((int)v[0],4,(int)v[1]);int ids[256],k=CALL(int,0x8cd50,int*,int,int)(ids,4,(int)v[1]),on=0;for(int i=0;i<k;i++)on|=ids[i]==v[0];LOG("[验] %lld 号卖在 %lld 号城，归属 %d %d，柜台上 %d 件，有它 %d",v[0],v[1],ownerOf((int)v[0]).kind,ownerOf((int)v[0]).who,k,on);}      // 卖给哪座城的行会
    else if(IS("adopt")){int k=0;for(int f=0;f<0x45;f++){uint8_t *q=FLEET(f);if(f!=(int)meFleet()&&(VT(int,q,4,void*)(q)&255)&&CALL(int,0x4d2d0,void*)(q)==v[0]){CALL(void,0xe4ab0,void*,int)(CALL(uint8_t*,0x4cf50,void*)(q),meHouse());k++;}}LOG("[验] 第 %lld 家的 %d 支船队归我",v[0],k);}      // 当成我派出去的船队
    else if(IS("roam_"))for(int d=0;d<(int)v[1]&&running();d+=5){for(int i=0;i<240&&running();i++)CALL(int,0x177b60,void*)(W(0));for(int f=0;f<0x45;f++)if((VT(int,FLEET(f),4,void*)(FLEET(f))&255)&&CALL(int,0x4d2d0,void*)(FLEET(f))==v[0])LOG("[验] 第 %d 天 船队 %d 停 %d 去 %d 在干 %d",*(int*)W(0x10)/48,f,FLEET(f)[0x78],FLEET(f)[0x7b],FLEET(f)[0x7a]);}      // 哪家、几天：每五天看一眼他们的船在哪、去哪
    else if(IS("grant"))lb_grant((int)v[0]);                 // 翻开分给第几家的那一页
    else if(IS("houses")){char t[900]="";int n=0,at=0;for(int i=0;i<25;i++){uint8_t *h=ledgerHouse(i);if(!(VT(int,h,4,void*)(h)&255))continue;int c=0,s=0;for(int k=0;k<97;k++){const int q=CALL(int,0x144270,void*,int)(TOWN(k),i)&255;c+=q>0;s+=q;}int sea=0;for(int f=0;f<0x45;f++)sea+=(VT(int,FLEET(f),4,void*)(FLEET(f))&255)&&CALL(int,0x4d2d0,void*)(FLEET(f))==i&&FLEET(f)[0x98]>>3&1;n++;
        at+=snprintf(t+at,sizeof t-at," | %d%s 城%d 份%d 队%d(海%d) 势%d 钱%lldk",i,i==meHouse()?"我":(CALL(int,0x66670,void*)(h)&255)==meHouse()?"麾":"",c,s,CALL(int,0x633c0,void*,unsigned)(CALL(void*,0x177bd0,void)(),i),sea,CALL(int,0x66630,void*)(h),(long long)CALL(int64_t,0x66590,void*)(h)/1000);}LOG("[验] 第 %d 天，活着 %d 家%s",*(int*)W(0x10)/48,n,t);}
    else if(IS("dues"))dueDrill((int)v[0]);                  // 1 先在副本里摆出一件委托、两件剧情；0 照眼下有的，见 duerules.h
    else if(IS("raise"))risenTry((int)v[0],v[1],n>2?v[2]:0);      // 几位 战斗经验 航海经验，见 risen.h
    else if(IS("rage")){                                     // rage 城 货 几舱 信：这座城只流行这一种货、份额全归自己，船队的空舱里装上这么多；信 0 介绍信 1 推荐信 2 没有
        uint8_t *y=hpDyn(v[0]);y[0x18]=meHouse();y[0x19]=100;y[0x1a]=y[0x1c]=HP_NOBODY;y[0x1b]=y[0x1d]=0;y[0x10]|=3;TOWN(v[0])[0x7c]=v[1];TOWN(v[0])[0x7e]=NOGOODS;CALL(void,0xf6850,void*,int)(W(0xbfb0+0x3530),(int)v[3]);int left=(int)v[2];
        for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP){LBShip s;readShip(&s,g[0x20+k*16],0);uint8_t raw[16]={(uint8_t)v[1],3,0x62};for(int i=0;i<s.cargo&&left>0;i++)if(s.goods[i].id>=0x69)left--,CALL(void,0x124e70,void*,unsigned,void*)(SHIP(g[0x20+k*16]),i,raw);}
        LOG("[验] %lld 号城流行 %s，装了 %lld 舱，差 %d 舱没地方；手上的信 %d",v[0],hpSay(VT(const char*,goodOf(v[1]),2,void*)(goodOf(v[1]))),v[2],left,CALL(int,0xf6830,void*)(W(0xbfb0+0x3530)));}
    else if(IS("vogue")){int m=0;for(int t=0;t<97;t++){uint8_t *o=TOWN(t);if(!(o[0x10]&2))continue;if(m%v[0]==0){o[0x7c]=(uint8_t)(n>2?v[2]:t%0x60);o[0x7d]=(uint8_t)v[1];if(n>4)o[0x7e]=(uint8_t)v[3],o[0x7f]=(uint8_t)v[4];}m++;}LOG("[验] %d 座去过的城，每 %lld 座一座有货流行，走到 %lld",m,v[0],v[1]);}      // vogue 每几座 走到哪儿 [哪样货 [第二样 走到哪儿]]：造一批流行，看物价情报怎么标
    else if(IS("asked")){logbook_asked();}                  // 直接摊开“常有人问”
    else if(IS("quotes")){lb_read();marketPorts();logbook_market();LOG("[验] 物价情报收了，钱 %lld",(long long)*ledgerGold());}      // 直接摊开物价情报
    else if(IS("craze")){                                    // craze 几天 哪种走法（2：不走日子，头一个数是卖几舱，看数字跳多少）：每座开着的港都照广场发品牌商品那样造一种流行（148a00，从 1 数起），量它活几天。走法 0 原程序一格格走 1 海上当值（lb_watch，船停在原地不动）。内测 某位玩家
        static uint8_t good[97],was[97];static int up[97],high[97],end[97],jump[97],out[97];int made=0;memset(out,0,sizeof out);memset(end,0,sizeof end);memset(up,0,sizeof up);memset(high,0,sizeof high);memset(jump,0,sizeof jump);
        for(int c=0;c<97;c++){uint8_t *y=TOWN(c);good[c]=NOGOODS;if(!(VT(int,y,4,void*)(y)&255)||y[0x80]!=12)continue;for(int k=0;k<200&&good[c]==NOGOODS;k++){const int q=CALL(int,0x8c4e0,int)(NOGOODS);if(goodOf(q)[0x16]&1&&CALL(int,0x147770,void*,int)(y,q)==6)good[c]=q;}if(good[c]!=NOGOODS)y[0x7c]=NOGOODS,CALL(void,0x148a00,void*,int,int)(y,good[c],1),was[c]=1,made++;}
        if(n>1&&v[1]==2){for(int c=0;c<97;c++)if(good[c]!=NOGOODS){const uint8_t *l=CALL(uint8_t*,0x177d00,void)()+(CALL(int,0x143260,void*)(TOWN(c))&255)*0xe8;CALL(void*,0x148c80,void*,int,int)(TOWN(c),1,(int)v[0]);LOG("[验] 卖 %lld 舱 %d 档 %d 从 1 数到 %d",v[0],c,l[0x1a],TOWN(c)[0x7e]==good[c]?TOWN(c)[0x7f]:201);}return 0;}
        const uint32_t from=*(uint32_t*)W(0x10);int64_t x=*(int64_t*)(g+0x68),z=*(int64_t*)(g+0x70);
        for(int d=1;d<=v[0]&&running();d++){if(n>1&&v[1]){LBWatch w={.ticks=48,.x=(int)x,.y=(int)z};lb_watch(&w);}else for(int i=0;i<48;i++)CALL(int,0x177b60,void*)(W(0));
            for(int c=0;c<97;c++){if(good[c]==NOGOODS||end[c])continue;const uint8_t *y=TOWN(c);if(y[0x7e]!=good[c]){end[c]=d;out[c]=y[0x80]!=12?2:y[0x7e]!=NOGOODS;continue;}const int b=y[0x7f];if(b>20&&!up[c])up[c]=d;high[c]+=b>=40&&b<=160;jump[c]+=b-was[c]>5;was[c]=b;}}
        LOG("[验] 造了 %d 座，过了 %.2f 天",made,(*(uint32_t*)W(0x10)-from)/48.);
        for(int c=0;c<97;c++)if(good[c]!=NOGOODS){const uint8_t *l=CALL(uint8_t*,0x177d00,void)()+(CALL(int,0x143260,void*)(TOWN(c))&255)*0xe8;char s[48];utf8(s,sizeof s,townName(c));LOG("[验] 流行 %d %s 档 %d,%d｜城牌起头写还有 %d 天｜开始涨 %d 天，涨四成以上 %d 天，散场 %d，%s，数到 %d，一天跳过 5 以上 %d 回",c,s,l[0x19],l[0x1a],vogueDays(TOWN(c),1),up[c],high[c],end[c],!end[c]?"还没散":out[c]==2?"城里出了事":out[c]?"被别的流行顶掉":"数满散场",was[c],jump[c]);}}
    else if(IS("toast")){                                    // toast 城 份额 几回 隔几天：在这座城请全场喝酒，照 999e0 末尾那一串挨个问，数第几回才轮到说村庄。内测 某位玩家
        uint8_t *y=hpDyn(v[0]);y[0x18]=meHouse();y[0x19]=v[1];y[0x1a]=y[0x1c]=HP_NOBODY;y[0x1b]=y[0x1d]=0;g[0x98]&=~8;g[0x78]=v[0];_Alignas(16) uint8_t o[0x40]={0};static const char *const what[]={"宝物","船队","驶来的船队","停着的船队","城里的事"};int heard[6]={0};
        for(int k=0;k<v[2]&&running();k++){for(int i=0;i<v[3]*48;i++)CALL(int,0x177b60,void*)(W(0));g[0x98]&=~8;g[0x78]=v[0];const int c=(int)v[0];
            const int r=CALL(int,0x99de0,int,int)(c,c)&255?0:CALL(int,0x9a1b0,void*)(o)&255?1:CALL(int,0x9a600,void*,int)(o,c)&255?2:CALL(int,0x9a930,void*,int)(o,c)&255?3:CALL(int,0x9ab50,void*,int)(o,c)&255?4:5;heard[r]++;if(r==5){LOG("[验] 第 %d 回轮到村庄",k+1);const int was=lbSpent.pages;CALL(void,0x9ae10,void*,int)(o,c);LOG("[验] %s",lbSpent.pages>was?"说了":"没话说");}}
        for(int k=0;k<5;k++)LOG("[验] 说%s %d 回",what[k],heard[k]);LOG("[验] 轮到村庄 %d 回，共 %lld 回",heard[5],v[2]);}
    else if(IS("wares")){for(int i=0;i<0x69;i++)LOG("[验] 货 %d %s",i,hpSay(VT(const char*,goodOf(i),2,void*)(goodOf(i))));for(int k=0;k<WONDERS;k++)LOG("[验] 要料 %d %d号城 %d号货 %d舱 写作%s",k,WONDER[k].port,WONDER[k].good,WONDER[k].need,WONDER[k].what);}      // 货名全表，和九处奇观、运河要的料
    else if(IS("letter"))LOG("[验] 手上的信 %d（0 介绍信 1 推荐信 2 没有）",CALL(int,0xf6830,void*)(W(0xbfb0+0x3530)));
    else if(IS("been"))for(int k=0;k<n;k++)CALL(uint8_t*,0x177c80,void)()[MAP_RUIN[v[k]%12]*0x10+0x10]|=1;      // 当作去过：第几张去遗迹的图（0–11）指的那一处
    else if(IS("ruin")){static uint8_t o[0x100];memset(o,0,sizeof o);CALL(void,0xb3700,void*)(o);atomic_store(&lbOpen,0);const int a=wonderSea(portNow()),i=CALL(int,0x143310,void*)(TOWN(portNow()))&255;uint8_t *q=CALL(uint8_t*,0x177c80,void)()+i*0x10+0x10;const int was=CALL(int,0x665f0,void*,int)(W(0x12aa8)+CALL(int,0x659c0,void)()*0x60,a);if(n>1)*q|=1;const int b=*q&1;
        CALL(void,0xb4720,void*,void*,int)(o,o,(int)v[0]);LOG("[验] 走进遗迹 %d：看过 %d→%d，势力 +%d",i,b,*q&1,CALL(int,0x665f0,void*,int)(W(0x12aa8)+CALL(int,0x659c0,void)()*0x60,a)-was);}      // 原程序的遗迹场景 b4720，9 遗迹 10 教堂 11 城门；后面再写 1：当作早看过了
    else if(IS("pieces"))for(int k=0;k<2;k++)belong((int)v[0]+(k?26:19),0);      // 给这张海域地图（155–161）的两件小物，去码头走真剧情
    else if(IS("whose"))LOG("[验] %lld 号归属 %d，状态 %x，埋在 %lld,%lld，主角 %d 那套从 %d 起",v[0],ownerOf((int)v[0]).kind,ITEM(v[0])[0x4c],(long long)*(int64_t*)(ITEM(v[0])+0x38),(long long)*(int64_t*)(ITEM(v[0])+0x40),hero(),CALL(int,0xf6880,void*)(CALL(uint8_t*,0x177c40,void)()+0x3530));
    else if(IS("merge")){const int64_t t=mach_absolute_time();const int ok=mergeShow((int)v[0]);LOG("[验] 合图 %lld：%s，%.1f 秒",v[0],ok?"成":"不成",(mach_absolute_time()-t)/24e6);}
    else if(IS("proof")){                                  // 挖出一件霸者之证；第二个数：先给几件别的（6＝这是第七件）
        const int id=(int)v[0],from=CALL(int,0xf6880,void*)(CALL(uint8_t*,0x177c40,void)()+0x3530);int k=n>1?(int)v[1]:0;for(int i=from;i<from+7&&k;i++)if(i!=id)belong(i,0),k--;ITEM(id)[0x4c]|=1;int s[7],sea[7];const int had=proofs(s,sea,id);
        const int ok=lb_land(id);LOG("[验] 证 %d：%s，原有 %d 件，如今归属 %d，状态 %x",id,ok?"成":"不成",had,ownerOf(id).kind,ITEM(id)[0x4c]);}
    else if(IS("proofs")){CoreBooks *b=calloc(1,sizeof *b);proofTell(b);for(int i=0;i<7;i++)LOG("[验] 证 %s：%s 第 %d 天，%d 号",b->proof[i].sea,b->proof[i].item?b->proof[i].name:"没到手",b->proof[i].day,b->proof[i].item-1);free(b);}      // 家里那张单子上写什么
    else if(IS("spotted"))LOG("[验] 望见过 %x",wonderBk.found);
    else if(IS("gems"))for(int i=0;i<GAMBLERS;i++)casino_book()->who[i].state=v[0]>>i&1?GB_FRIEND:GB_BETTING;     // 到手哪几件珍宝，一位一件
    else if(IS("town")){uint8_t *y=hpDyn(v[0]);if(n>1)*(uint16_t*)(y+0x1e)=v[1];if(n>2)*(uint16_t*)(y+0x20)=v[2];}
    else if(IS("share")){uint8_t *y=hpDyn(v[0]);for(int k=0;k<3;k++)y[0x18+k*2]=n>1+k*2?(uint8_t)v[1+k*2]:HP_NOBODY,y[0x19+k*2]=n>2+k*2?(uint8_t)v[2+k*2]:0;y[0x10]|=3;}      // share 城 商会 份额 商会 份额 商会 份额：最多三家
    else if(IS("open")){hpDyn(v[0])[0x10]|=1;}
    else if(IS("deal"))hpDyn(v[0])[0x10]|=2;                // 签下合约
    else if(IS("fleet")){uint8_t *f=FLEET(v[0]);LOG("[验] 舰队 %lld 原来 空%d 停%d 海%d 去%d",v[0],f[0x98]&1,f[0x78],f[0x98]>>3&1,f[0x7b]);f[0x98]&=~9;f[0x78]=v[1];if(n>2)f[0x7b]=v[2];if(n>3)f[0x10]=v[3];}
    else if(IS("ship")){const int id=ledgerBuild(v[0]);if(id!=NOSHIP)SHIP(id)[0x54]=v[1];LOG("[验] 造了 %d 号船，停在 %lld",id,v[1]);}
    else if(IS("fill")){for(int k=0;k<(n>1?v[1]:5);k++)if(g[0x20+k*16]==NOSHIP){const int id=ledgerBuild(v[0]);CALL(int,0x4dcc0,void*,int,int)(g,id,6);}}   // 船队补到五条，第二个数：补到几条
    else if(IS("crew")){for(int k=0;k<5;k++){const int id=g[0x20+k*16];if(id==NOSHIP)continue;uint8_t *o=SHIP(id);*(uint16_t*)(o+0x46)=*(uint16_t*)(o+0x48)=90;VT(void,o,17,void*,int)(o,v[0]);}}
    // 打完一仗：prize 哪支舰队（-1 随便挑一支两条船以上的） 结果 俘几条的位 沉几条的位 其中友军俘的位；towsay 把该说的话说出来；towed 报拖着的和各地船坞里的
    else if(IS("prize")){int f=(int)v[0];for(int i=0;f<0&&i<0x3f;i++)if(i!=(int)meFleet()&&(VT(int,FLEET(i),4,void*)(FLEET(i))&255)&&FLEET(i)[0x30]!=NOSHIP&&CALL(int,0x4d2d0,void*)(FLEET(i))!=meHouse())f=i;
        static RulesOutcome q;CoreSpoils to;memset(&q,0,sizeof q);q.result=(int)v[1];int k=0;for(int j=0;j<5;j++)if(g[0x20+j*16]!=NOSHIP){LBShip s;readShip(&s,g[0x20+j*16],0);q.mine[k]=(RulesEnd){.fate=n>5&&v[5]>>k&1?SHIP_SUNK:n>6&&v[6]>>k&1?SHIP_TAKEN:!k&&v[1]==FIGHT_LOST?SHIP_SUNK:SHIP_AFLOAT,.hp=s.dur,.hpMax=s.durMax,.crew=s.crew};k++;}
        k=0;for(int j=0;j<5;j++){const int s=FLEET(f)[0x20+j*16];if(s==NOSHIP)continue;LBShip b;readShip(&b,s,0);q.foe[k]=(RulesEnd){.fate=v[2]>>k&1?SHIP_TAKEN:v[3]>>k&1?SHIP_SUNK:SHIP_AFLOAT,.hp=b.durMax-7*(k+1),.hpMax=b.durMax,.aided=n>4&&v[4]>>k&1};LOG("[验] 敌 %d 队第 %d 条：型 %d 满耐久 %d 船价 %lld 下场 %d",f,k,SHIP(s)[0x51],b.durMax,(long long)shipValue(s),q.foe[k].fate);k++;}
        const int64_t was=*ledgerGold();bookSettle(f,&q,&to);LOG("[验] 主角 %d，敌 %d 队 %d 条，结果 %d：钱 +%lld，其中缴获 %lld",hero(),f,k,q.result,(long long)(*ledgerGold()-was),(long long)to.gold);}
    else if(IS("idle")){hpIdle=1;return 1;}                 // 先交还给游戏，等街上闲下来、该说的话都说完了，再接着做后头的
    else if(IS("asif")){*(int*)(*AT(uint8_t**,0x549698)+0x7c)=(int)v[0];LOG("[验] 当作主角 %d，号 %d",(int)v[0],hero());return 0;}      // 当作几号主角：只给一句话里的规则用，接着就退
    else if(IS("after")){LBWatch w={.what=2,.arg=(int)v[0],.arg2=(int)v[1],.arg3=(int)v[2],.x=(int)*(int64_t*)(g+0x68),.y=(int)*(int64_t*)(g+0x70)};LOG("[验] 战后那一班");lb_watch(&w);LOG("[验] 这一班值完");}      // 打完一仗的那一班：哪支舰队、结果、没了哪几条
    else if(IS("towsay")){LOG("[验] 说话");towSay();LOG("[验] 说完");}
    else if(IS("yards")){char t[500]="";for(int i=0;i<97;i++)if(TOWN(i)[0x10]&1&&!(*(uint32_t*)(TOWN(i)+0x14)>>2&1))snprintf(t+strlen(t),sizeof t-strlen(t)," %d",i);LOG("[验] 开着、没有造船厂的城：%s",t);}
    else if(IS("towed")){int n=0,d=0;for(int i=8;i<100;i++){uint8_t *o=SHIP(i);if(o[0x51]==0x28)continue;const int t=*(int16_t*)(o+0x4e)<0;n+=t;d+=o[0x54]<97;LBShip s;readShip(&s,i,0);LOG("[验] 船 %d 型 %d 在 %d 拖 %d 耐久 %d/%d 水手 %d",i,o[0x51],o[0x54],t,s.dur,s.durMax,s.crew);}LOG("[验] 拖着 %d 条，停在船坞 %d 条，满五条没有 %d",n,d,g[0x60]!=NOSHIP);}
    else if(IS("hurt")){uint8_t *o=SHIP(g[0x20]);VT(void,o,15,void*,int)(o,v[0]);}
    else if(IS("load1")){uint8_t raw[16]={v[1],2,n>4?(uint8_t)v[4]:0x62};*(int64_t*)(raw+8)=n>3?v[3]:90;for(int k=0;k<v[2];k++)CALL(void,0x124e70,void*,unsigned,void*)(CALL(uint8_t*,0x4c950,void*)(g+0x18+v[0]*16),k,raw);}   // 第几条船、什么货、几舱、进价（不写 90，0 是战利品）、产地（不写就没有）
    else if(IS("roomy")){for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP){uint8_t *o=SHIP(g[0x20+k*16]);for(int i=24;i>=0;i--){const int n=CALL(int,0x12da70,void*,int)(o,10);if(n>=5)break;const uint8_t was=o[0x26+i];o[0x26+i]=10;if(CALL(int,0x12da70,void*,int)(o,10)<=n)o[0x26+i]=was;}}}      // 每条船改成五间货舱
    else if(IS("have"))for(int k=0;k<n;k++)belong((int)v[k],0);      // 这几件归主角
    else if(IS("lands"))for(int r=0;r<10;r++){char s[900]="";for(int i=0;i<97;i++)if(roomOf(i)==r)snprintf(s+strlen(s),sizeof s-strlen(s)," %s",hpSay(townName(i)));LOG("[验] 第 %d 地：%s",r,s);}      // 哪座港算哪一地
    else if(IS("rite")){LOG("[验] 在 %d 号港装 %lld 号船首像",portNow(),v[1]);logbook_rite((int)v[0],(int)v[1]);LOG("[验] 装完");}      // 船型、物品号
    else if(IS("holds")){char t[700]="";int n=0;for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP){LBShip s;readShip(&s,g[0x20+k*16],0);snprintf(t+strlen(t),sizeof t-strlen(t)," ｜%d 舱：",s.cargo);for(int i=0;i<s.cargo;i++)if(s.goods[i].id<0x69)n++,snprintf(t+strlen(t),sizeof t-strlen(t)," %d",s.goods[i].id);}LOG("[验] 货舱 %d 舱%s",n,t);}      // 每条船每一舱是什么货
    else if(IS("job")){uint8_t *j=CALL(uint8_t*,0x177d80,void)()+0x680;j[8]=59;j[9]=v[0];j[0xa]=v[1];*(uint16_t*)(j+0xc)=v[2];j[0xf]=v[3];j[0x11]=v[4];if(v[0]==11)j[0x10]=v[3];CALL(uint8_t*,0x177c40,void)()[0x35ac]&=~8;if(n>5)j[8]=v[5],CALL(uint8_t*,0x177c40,void)()[0x35ac]|=8;}   // 委托：类、货、数、送哪（找村庄的是第几个村庄）、找谁；再给一个数：是那座城托的，已经办妥，回去交差
    else if(IS("post")){                                     // post 城 类 哪个：往这座城的行会墙上贴一件，照 ffce0、ffc20、ffc80 那样填。哪个：找村庄的第几个村庄、找宝物的几号宝物、讨伐的几号提督
        uint8_t *J=CALL(uint8_t*,0x177d80,void)();for(int i=0;i<0x45;i++){uint8_t *o=J+8+i*0x18;if(VT(int,o,4,void*)(o)&255)continue;o[8]=v[0];o[9]=v[1];o[0xa]=0x6a;*(uint16_t*)(o+0xc)=0;o[0xe]=v[1]==9?v[2]:0xe8;o[0xf]=0x62;o[0x10]=v[1]==11?v[2]:0x19;o[0x11]=v[1]==10?v[2]:0xff;LOG("[验] 贴在第 %d 格",i);break;}}
    else if(IS("jobs")){                                     // 墙上贴着的、手上的委托，外加钱和那张藏宝图指着几号宝物
        uint8_t *J=CALL(uint8_t*,0x177d80,void)();char s[400]="";for(int i=0;i<=0x45;i++){uint8_t *o=J+8+i*0x18;if(VT(int,o,4,void*)(o)&255)snprintf(s+strlen(s),sizeof s-strlen(s),i==0x45?"｜手上 %d号城 类%d 村%d 宝%d 人%d":" 墙上 %d号城 类%d 村%d 宝%d 人%d",o[8],o[9],o[0x10],o[0xe],o[0x11]);}
        uint8_t *h=CALL(uint8_t*,0x177c40,void)();LOG("[验] 委托%s｜办妥 %d｜钱 %lld｜图指着 %d、归属 %d",s,h[0x35ac]>>3&1,(long long)*ledgerGold(),h[0x35b1],ownerOf(191).kind);}
    else if(IS("dug")){CALL(void,0x7fb20,void*)(ITEM(v[0]));CALL(void,0x7fed0,void*,int)(ITEM(v[0]),0);belong((int)v[0],0);if(n>1)CALL(uint8_t*,0x177c40,void)()[0x35b1]=v[0],belong(191,0);LOG("[验] %lld 号宝物挖走了，状态 %x",v[0],ITEM(v[0])[0x4c]);}      // 照登岸挖到那一段记；再给一个数，手上还留着指着它的藏宝图
    else if(IS("rout")){const int k=CALL(int,0x4a8c0,int,int)(0,(int)v[0]);if(k>=0&&k<0x45)CALL(void,0x56070,void*,int)(FLEET(k),0);LOG("[验] %lld 号提督的船队叫别人打光了，在外 %d",v[0],k>=0&&k<0x45?VT(int,FLEET(k),4,void*)(FLEET(k))&255:-1);}
    else if(IS("done"))LOG("[验] 委托 类%d 送%d 办妥 %d｜船上 %lld 号货 %d",CALL(uint8_t*,0x177d80,void)()[0x689],CALL(uint8_t*,0x177d80,void)()[0x68f],CALL(uint8_t*,0x177c40,void)()[0x35ac]>>3&1,v[0],CALL(int,0x4f900,void*,int)(g,v[0]));
    else if(IS("clerk")){uint8_t *o=SHIP(g[0x20]);const int no=noOne();       // 旗舰上找一间不是货舱的，改成会计室，派个人去：哪种舱、哪个岗位由原函数认
        for(int i=0;i<25&&CALL(int,0xf32e0,void*,int)(POSTS,3)==no;i++){const uint8_t was=o[0x26+i];if(was==10)continue;for(int c=11;c<24&&CALL(int,0xf32e0,void*,int)(POSTS,3)==no;c++){o[0x26+i]=c;for(int k=0;k<31;k++)if((CALL(int,0xf2640,void*,int)(POSTS,k)&255)==no){CALL(void,0xf2670,void*,unsigned,int)(POSTS,k,30);if(CALL(int,0xf32e0,void*,int)(POSTS,3)!=no)break;CALL(void,0xf2670,void*,unsigned,int)(POSTS,k,no);}}if(CALL(int,0xf32e0,void*,int)(POSTS,3)==no)o[0x26+i]=was;}
        LOG("[验] 会计 %d 号人",CALL(int,0xf32e0,void*,int)(POSTS,3));}
    else if(IS("wright")){uint8_t *o=SHIP(g[0x20]);const int no=noOne();int k=0;while(k<31&&!(o[0x26+k]>=12&&o[0x26+k]<=20&&(CALL(int,0xf2640,void*,int)(POSTS,k)&255)==no))k++;      // 旗舰上找一间空着的专用舱改成船匠室，派 30 号去，两样经验都定成 v
        if(k<31){o[0x26+k]=0xd;CALL(void,0xf2670,void*,unsigned,int)(POSTS,k,30);int64_t *x=(int64_t*)(person(30)+0x18);x[0]=x[1]=v[0];}char who[64];const int off=smithOff(who);LOG("[验] 船匠在第 %d 格，能力 %d，打 %d%%，叫 %s",k,CALL(int,0xe4bf0,void*)(person(30)),off,who);}
    else if(IS("knows"))person(ledgerHouse((int)v[0])[8])[0x2a]=1;      // 听说过 v0 号商会的当家人
    else if(IS("lords"))for(int t=0;t<97;t++){uint8_t *y=TOWN(t);const int cul=CALL(uint8_t*,0x179480,int)(t)[0x39];char s[300]="";for(int k=6;k<8;k++){uint8_t *q=CALL(uint8_t*,0x1495d0,void*,int)(y,k);char n[64]="";if(q)utf8(n,64,VT(const char*,q,8,void*)(q));snprintf(s+strlen(s),sizeof s-strlen(s),"｜%s %s 脸 %d",k==6?"王宫":"总督府",n,q?q[0x30]:-1);}LOG("[验] 主人 %d %s 文化 %d 有哪些店 %x%s",t,hpSay(townName(t)),cul,*(uint32_t*)(y+0x14),s);}      // 每座城的王宫、总督府坐着谁、原程序用哪张脸
    else if(IS("envoy")){lb_read();int cell=-1,best=-1,top=-1;for(int i=0;i<31&&cell<0;i++)if(dutyOf(i)==6)cell=i;for(int i=0;i<(int)lb.nPeople;i++){const int id=lb.people[i].id,s=CALL(int,0xe6630,void*,int)(person(id),7);if(id!=hero()&&(v[0]?s>top:best<0||s<top))top=s,best=id;}      // 让说服力最高（v0=1）、最低（0）的人当副官，看公会送文书给不给办
        if(n>1&&best>=0){int64_t *x=(int64_t*)(person(best)+0x18);x[0]=x[1]=v[1];top=CALL(int,0xe6630,void*,int)(person(best),7);}      // v1：经验，把他练到多高
        if(cell>=0&&best>=0){const int at=CALL(int,0xf3d60,void*,unsigned)(POSTS,best);if(at!=0x20)CALL(void,0xf26b0,void*,unsigned)(POSTS,at);CALL(void,0xf2670,void*,unsigned,int)(POSTS,cell,best);}char w[64]="";if(best>=0)utf8(w,64,VT(const char*,person(best),8,void*)(person(best)));LOG("[验] 副官 %s 说服力 %d",w,top);}
    else if(IS("cabins")){lb_read();for(int k=0;k<23;k++){uint8_t *q=CALL(uint8_t*,0x11ca0,unsigned)(k);char a[64],b[64];utf8(a,64,*(const char**)(q+8));utf8(b,64,k<21?*lbPost[k].name?lbPost[k].name:lbPost[k].cabin:"");LOG("[验] 舱 %d 原程序叫 %s｜本事 %d｜能派人 %d｜甲板页写 %s",k,a,q[0x10],CALL(int,0x11d70,unsigned)(k)&255,b);}      // 每一种舱：原程序的舱名、派不派得了人、甲板页写什么
        uint8_t *o=SHIP(g[0x20]);static const uint8_t all[]={7,8,9,10,11,12,13,14,15,16,17,18,19,20};for(int i=0,n_=0;i<31;i++)if(i>8&&i!=14&&i!=15&&o[0x26+i]<21&&n_<(int)sizeof all)o[0x26+i]=all[n_++];}      // 再把旗舰的舱改成各来一间，好开甲板页看
    else if(IS("deck")){lb_read();lb_deck_read();static LBDeck d;for(int pass=0;pass<2;pass++){d=dk;char t[1500]="";for(int i=0;i<d.n;i++)if(d.room[i].post)snprintf(t+strlen(t),sizeof t-strlen(t)," %d:%d",i,d.room[i].who);LOG("[验] 甲板%s%s",pass?"后":"前",t);if(pass)break;      // 开人事甲板，前后各报一遍哪间是谁；再报每个人能去哪几间（只问做不做得了，在不在岗不管）
            for(int w=0;w<lb.nPeople;w++){t[0]=0;for(int i=0;i<d.n;i++)if(d.room[i].post&&fits(d.room[i].slot,lb.people[w].id))snprintf(t+strlen(t),sizeof t-strlen(t)," %d",i);LOG("[验] 能去 %d：%s",lb.people[w].id,t);}
            char k[300]="";for(int i=0;i<d.nIdle;i++)snprintf(k+strlen(k),sizeof k-strlen(k)," %d",d.idle[i]);LOG("[验] 待命%s",k);deck();lb_deck_read();}}
    else if(IS("staff")){int who[64],to=n>0?30:20;for(int d=n>0?v[0]:3;d<(n>0?v[0]+1:6);d+=2)for(int k=0;k<31&&CALL(int,0xf2840,void*,int,int*)(POSTS,d,who)<1;k++)if((CALL(int,0xf2640,void*,int)(POSTS,k)&255)==noOne()){CALL(void,0xf2670,void*,unsigned,int)(POSTS,k,to);if(CALL(int,0xf2840,void*,int,int*)(POSTS,d,who)<1)CALL(void,0xf2670,void*,unsigned,int)(POSTS,k,noOne());else to++;}
        LOG("[验] 测量员 %d，舰长 %d",CALL(int,0xf2840,void*,int,int*)(POSTS,3,who),CALL(int,0xf2840,void*,int,int*)(POSTS,5,who));}      // 缺测量员、舰长就随便找两个人顶上：挨个舱位试
    else if(IS("bearing")){bookOut(NULL);static CoreBooks b;core_books(&b);LOG("[验] 船位 %.0f,%.0f 测量术 %d 缘故 %d（0 写经纬度 1 没派测量员 2 本事不够）",b.x,b.y,CALL(int,0xf3750,void*,int,int,int)(POSTS,4,3,-1),b.blind);}
    // 真走一仗的账：battle 几号提督 收场（0 赢 1 旗舰没了 2 脱离 3 他走脱） 我方每条船的下场（一位一条，旗舰在最高位；1 没事 2 沉了 3 被俘）。开战、换编制、结账、值班都是真的，只有仗不打。ail 几号人 伤病；awol 几号人：离队了
    else if(IS("battle")){const int k=CALL(int,0x4a8c0,int,int)(0,(int)v[0]);if(k<0||k>=0x45){LOG("[验] %lld 号提督不在外头",v[0]);return 0;}
        LBWatch p={.what=4,.arg=k,.x=(int)*(int64_t*)(g+0x68),.y=(int)*(int64_t*)(g+0x70)};lb_watch(&p);const int on=wFoe==k;p.what=23;lb_watch(&p);
        static RulesOutcome q;CoreSpoils to;memset(&q,0,sizeof q);q.result=(int)v[1];int m=0,top=1;for(int j=0;j<5;j++)m+=g[0x20+j*16]!=NOSHIP;for(int j=1;j<m;j++)top*=10;for(int j=0,i=0;j<5;j++)if(g[0x20+j*16]!=NOSHIP){LBShip s;readShip(&s,g[0x20+j*16],0);const int how=(int)(v[2]/top%10);top/=10;q.mine[i++]=(RulesEnd){.fate=how==2?SHIP_SUNK:how==3?SHIP_TAKEN:SHIP_AFLOAT,.hp=how==1?s.dur:0,.hpMax=s.durMax,.crew=s.crew};}
        for(int j=0;j<5;j++)q.foe[j].fate=q.result?SHIP_AFLOAT:SHIP_SUNK;for(int i=3;i+1<n&&q.nHurts<RULES_HANDS;i+=2){uint8_t *w_=person((int)v[i]);q.hurt[q.nHurts++]=(RulesHurt){.id=(int)v[i],.hp=MAX(1,*(uint16_t*)(w_+0x28)/4),.health=(int)v[i+1]};}
        bookSettle(k,&q,&to);LOG("[验] 开得成 %d，结完账：全军覆没 %d",on,to.wiped);if(to.wiped)return 0;LBWatch e={.what=2,.arg=k,.arg2=q.result,.arg3=q.result?0:31,.x=(int)*(int64_t*)(g+0x68),.y=(int)*(int64_t*)(g+0x70)};lb_watch(&e);}
    else if(IS("ail"))person((int)v[0])[0xd]=(uint8_t)v[1];else if(IS("awol"))person((int)v[0])[0xc]=0x19;
    // 编制：roster 0 报一遍；1 k 按各人所长自动派第 k 套；2 k 把眼下的存成第 k 套；3 k 套用第 k 套；4 照开战那一下；5 照打完那一下；6 k 把干第 k 岗的撤下来。每回都报眼下各岗是谁、四套存没存过
    else if(IS("roster")){const int how=(int)v[0],k=n>1?(int)v[1]:0;if(how==1){dk.plan[k]=0;lb_deck_plan(k);}if(how==2)lb_deck_keep(k);if(how==3)CALL(void,0xf5130,void*,unsigned)(POSTS,k);if(how==4)rosterFight();if(how==5)rosterBack();if(how==6)for(int i=0;i<31;i++)if(dutyOf(i)==k)CALL(void,0xf26b0,void*,unsigned)(POSTS,i);
        char t[600]="";for(int i=0;i<31;i++){const int who_=holder(i);if(who_>=0)snprintf(t+strlen(t),sizeof t-strlen(t)," %d=%d",dutyOf(i),who_);}lb_deck_read();LOG("[验] 编制 %d %d 存过 %d%d%d%d 岗位%s",how,k,dk.plan[0],dk.plan[1],dk.plan[2],dk.plan[3],t);
        *t=0;lb_read();for(int i=0;i<lb.nPeople;i++)snprintf(t+strlen(t),sizeof t-strlen(t)," %d/%d",lb.people[i].id,person(lb.people[i].id)[0xd]);char c_[80]="";for(int j=1;j<5;j++)if(g[0x20+j*16]!=NOSHIP){uint8_t *c=captainOf(g[0x20+j*16]);snprintf(c_+strlen(c_),sizeof c_-strlen(c_)," %d",c?CALL(int,0xe3d90,void*)(c):-1);}char i_[300]="";for(int i=0;i<dk.nIdle;i++)snprintf(i_+strlen(i_),sizeof i_-strlen(i_)," %d",dk.idle[i]);LOG("[验] 名册%s｜僚舰船长%s｜待命%s",t,c_,i_);}
    else if(IS("join")){for(int i=0;i<n;i++)person((int)v[i])[0xc]=meHouse();}      // 这几号人物算我这边的船员（原程序 e67b0 就看这个字节），凑剧情条件用
    // 谁在哪个岗：seats 报旗舰上各舱是什么、谁坐着；unseat 全撤下来；seat 舱里的摊号 人物号，坐进头一间那种舱（6 是副官室）
    else if(IS("seats")||IS("unseat")||IS("seat")){char t[400]="";int put=0;uint8_t *o=CALL(uint8_t*,0x4c950,void*)(FORCE+meFleet()*0xd8+0x20);for(int b=0;b<31;b++){const int kind=VT(int,o,8,void*,int)(o,b);if(IS("unseat"))CALL(void,0xf2670,void*,int,int)(POSTS,b,noOne());else if(IS("seat")&&!put&&kind==(int)v[0])put=1,person((int)v[1])[0xc]=meHouse(),CALL(void,0xf2670,void*,int,int)(POSTS,b,(int)v[1]);const int id=CALL(int,0xf2640,void*,int)(POSTS,b)&255;if(id!=noOne()||(kind&&IS("seats")))snprintf(t+strlen(t),sizeof t-strlen(t)," %d:%d=%d",b,kind,id==noOne()?-1:id);}LOG("[验] 岗 主角 %d 坐上 %d｜舱:摊=人%s",hero(),put,t);}
    else if(IS("mate"))CALL(uint8_t*,0x177c40,void)()[0x35ac]|=4;
    else if(IS("flag")||IS("undo")){uint32_t *e=CALL(uint32_t*,0x3cfa0,void*,int)(hpScene()+8,v[0]);if(*w=='f')*e|=1u<<31|1u<<30|1u<<15;else *e&=~(1u<<31|1u<<30|1u<<15);}      // 原程序演过一段记三位，立和擦都要一起
    else if(IS("loot"))lootTry(v);
    else if(IS("den"))denTry((int)v[0]);else if(IS("bet"))casino_sit((int)v[0]);else if(IS("crest")){logbook_crest();LOG("[验] 纹章收了，%d 件",crest_worn());}      // 直达：哪个小游戏、哪位赌徒的桌、画纹章
    else if(IS("sage")){CALL(void,0x3c9b0,void*,int,int)(hpScene()+0x10,4,(int)v[0]);LBSay q;int off=0;for(int i=0;i<0xe7;i++)off+=!lb_sage(i,&q)||!*q.text;for(int i=0x57;i<0x59;i++)LOG("[验] 懂行的人 %d 号 %s，像 %d，没话说的宝物 %d 件",i,hpSay((const char*)CALL(const char*,0xe3ed0,void*)(person(i))),person(i)[0x30],off);}      // 剧情记号 4：博物学者上了船
    else if(IS("past"))LOG("[验] 剧情 %lld 做过 %d",v[0],*CALL(uint32_t*,0x3cfa0,void*,int)(hpScene()+8,v[0])>>30&1);
    else if(IS("blue")){uint8_t *w_=CALL(uint8_t*,0x177ce0,void)()+0x87e0+v[0];LOG("[验] 图纸格 %lld：%d→%lld，前后 %d %d %d %d",v[0],*w_,v[1],w_[-1],w_[1],w_[2],w_[3]);*w_=(uint8_t)v[1];}      // 剧情条件 5xxxxxxx 认的那几格：第几格 几号图纸船
    // 船籍簿全部 207 号（100 起是图纸船）连末尾那张表逐字节：ledger 0 记下，ledger 1 和记下的比，哪一号哪一格从几变成几；船队那五格一起比；再报旗舰页上读得出的数
    else if(IS("ledger")){static uint8_t was[207][0xa8],line[0xd8],tail_[0x40];uint8_t *end_=CALL(uint8_t*,0x177ce0,void)()+0x87e0;int n_=0;if(!v[0]){memcpy(tail_,end_,0x40);for(int i=0;i<207;i++)memcpy(was[i],SHIP(i),0xa8);memcpy(line,g,0xd8);}else{for(int i=0;i<0x40;i++)if(tail_[i]!=end_[i])LOG("[验] 末尾表 %d：%d→%d",i,tail_[i],end_[i]);for(int i=0;i<207;i++){char t[600]="";int k=0;for(int j=0;j<0xa8;j++)if(was[i][j]!=SHIP(i)[j]&&k<560)k+=snprintf(t+k,sizeof t-k," %x:%02x>%02x",j,was[i][j],SHIP(i)[j]),n_++;if(k)LOG("[验] 船 %d 变了%s",i,t);}
        char t[600]="";int k=0;for(int j=0;j<0xd8;j++)if(line[j]!=g[j]&&k<560)k+=snprintf(t+k,sizeof t-k," %x:%02x>%02x",j,line[j],g[j]);LOG("[验] 船籍簿变了 %d 格；船队%s",n_,k?t:" 没变");}
        for(int j=0;j<5;j++)if(g[0x20+j*16]!=NOSHIP){LBShip q;const int id=g[0x20+j*16];readShip(&q,id,0);char nm[60];utf8(nm,sizeof nm,q.name);RulesShip r;shipBook(&r,id,!j);LOG("[验] 第 %d 条 %s %d 号 型 %d 耐久 %d/%d 水手 %d/%d 要 %d 储备 %d 炮 %d 炮门 %d 标志 %x 船首像 %d 桅 %x %x %x 终极 %d",j,nm,id,q.type,q.dur,q.durMax,q.crew,q.cap,q.need,q.stores,r.gun,r.banks,r.flags,r.figure,r.mast[0],r.mast[1],r.mast[2],lamp_which(id));}}
    // books [k]：把船籍簿占满（k=0 照我们造船的路，1 照船厂、俘船的路），都算我家的，停在这座城；报各段占了几号、名下几条
    else if(IS("books")){int made=0;for(;;made++){uint8_t *o=NULL;if(v[0]){if(!(o=CALL(uint8_t*,0x125050,void*)(W(0x14238))))break;CALL(int,0x124c80,void*,int,int)(o,101,g[0x78]);}else{const int id=ledgerBuild(1);if(id==NOSHIP)break;(o=SHIP(id))[0x54]=g[0x78];}}
        int n[3]={0},own=0;for(int i=0;i<100;i++)n[i<1?0:i<8?1:2]+=VT(int,SHIP(i),2,void*)(SHIP(i))&255;int out[100];own=freeShips(out);for(int j=0;j<5;j++)own+=g[0x20+j*16]!=NOSHIP;LOG("[验] 船籍簿添 %d 条到满：0 号 %d，1 到 7 号 %d，8 号起 %d；停着的加船队里的 %d",made,n[0],n[1],n[2],own);}
    else if(IS("tales"))taleCheck((int)v[0],n>1?(int)v[1]:9999);      // talecheck.h
    else if(IS("play")){uint8_t *c=hpScene();uint32_t *e=taleAt((int)v[0]);const int at=*e&0x8000?*e&0x3fff:*e>>16&0x3fff;LOG("[验] 直接演第 %lld 段",v[0]);*(int*)(c+0x88)=7;*(int*)(c+0x8c)=portNow();*(int*)(c+0x90)=3;*(int*)(c+0xb8)=1;CALL(void,0x3bff0,void*,int)(c,0);CALL(void,0x3e4c0,void*,int,void*,int)(c,at,e,1);CALL(void,0x3c3b0,void*)(c);*(uint8_t*)(c+0xb8)=0;LOG("[验] 剧情演完");}      // 不问条件
    // wreck k 号 指令：照从前那样把终极船 k 摆在低号上，指令不是 0 就让原函数直接写上去（内测 某位玩家 的老档）
    else if(IS("wreck")){static uint32_t op;const int from=lamp_book()->hull[v[0]]-1,at=(int)v[1];if(from>=0){memcpy(SHIP(at),SHIP(from),0xa8);SHIP(from)[0x51]=0x28;for(int j=0;j<5;j++)if(g[0x20+j*16]==from)g[0x20+j*16]=at;lamp_book()->hull[v[0]]=at+1;CALL(uint8_t*,0x177ce0,void)()[0x87e0+at]=100+LEGEND[v[0]].hull;op=(uint32_t)v[2];void *o[2]={*AT(uint8_t**,0x549d00)+0x10,&op};if(op)oldGrant(o);}LOG("[验] 终极船 %lld 从 %d 号摆到 %d 号，写上 %08x",v[0],from,at,op);}
    else if(IS("op")){static uint32_t op;op=v[0];void *o[2]={*AT(uint8_t**,0x549d00)+0x10,&op};CALL(void,0x4adc0,void*)(o);LOG("[验] 剧本动作 %08x",op);}
    else if(IS("room")||IS("come")||IS("port")){typedef struct{uint64_t v[5];}Ret;int key[6]={*w=='r'?7:*w=='p'?4:5,v[0],v[1]};uint64_t in[5]={0};LOG("[验] 剧情 %s %lld.%lld 开始",w,v[0],v[1]);(void)CALL(Ret,0x3c300,void*,void*,void*)(hpScene(),key,in);LOG("[验] 剧情演完");}   // 问一遍“在 v0 号城的 v1 号屋”“进 v0 号城”“从海上到 v0 号港”那一类剧情：条件、演出、扣钱、开港都是原程序自己的
    else if(IS("mark"))*(int*)(hpScene()+0x88)=0x7777;      // 剧情漏斗 3be20 每问一次都会改写这个字；没变就是一次都没问过
    else if(IS("asked"))LOG("[验] 剧情漏斗 %s（%x 城%d）",*(int*)(hpScene()+0x88)==0x7777?"一次没问":"问过",*(int*)(hpScene()+0x88),*(int*)(hpScene()+0x8c));
    else if(IS("ripe")){   // 此刻去 v0 号城，各类剧情里条件齐了的有几条。只问不演
        uint8_t *c=hpScene();int64_t d[8]={0};CALL(void,0x1781c0,void*,uint64_t)(d,*(uint32_t*)W(0x10));uint8_t keep[0x20];memcpy(keep,c+0x88,sizeof keep);
        int first=0;for(int k=0;k<4;k++)first+=CALL(int,0x3cf70,void*,int)(c+8,k);
        for(int k=4;k<8;first+=CALL(int,0x3cf70,void*,int)(c+8,k++))for(int room=0;room<(k==7?13:1);room++){*(int*)(c+0x88)=k;*(int*)(c+0x8c)=v[0];*(int*)(c+0x90)=room;const int m=CALL(int,0x3cf70,void*,int)(c+8,k);uint8_t *base=*(uint8_t**)(c+0x40),*q=base+(uint32_t)CALL(int,0x3cf80,void*,int)(c+8,k)+0x60;
            for(int e=0;e<m;e++){if(*(int32_t*)q>=0&&(CALL(int,0x3b1d0,void*,void*,void*)(c,q,d)&255))LOG("[验] %lld 号城条件齐了：剧情 %d（类%d 屋%d %s）",v[0],first+e,k,room,(q[6]&3)==0&&q[5]==255?"全城通用":(q[6]&3)==0?"点名":"按海域或文化");q+=(*(uint32_t*)(q+4)&255)*4;}}
        memcpy(c+0x88,keep,sizeof keep);}
    else if(IS("onland")){hpPage=(int)v[0];hpWhat=(int)v[1];}else if(IS("owe"))gainLater((int)v[0]);else if(IS("gain"))gainShow((int)v[0],NULL);else if(IS("volume")){lb_volume((int)v[0],(int)v[1],(int)v[2]);lb_levels();}      // owe：海上得的宝物，进港才揭幕
    else if(IS("played")){char t[200]="";for(int i=0;i<n;i++)snprintf(t+strlen(t),sizeof t-strlen(t)," %lld:%d",v[i],lovePlayed((int)v[i]));LOG("[验] 演过没有%s",t);}      // 原版剧本的第几段演过没有，最多一次问八段
    else if(IS("aboard"))LOG("[验] %lld 号在不在船队 %d",v[0],loveWith((int)v[0]));
    else if(IS("force")){                                   // force 段号：只留这一段的“在哪儿、碰见谁”，别的条件都去掉，同类别的段都算演过。考的是问不问得到，不考条件。报它是哪一类、认哪儿
        uint8_t *c=hpScene();int first=0,k=0,m=0;for(;k<9;first+=m,k++)if((m=CALL(int,0x3cf70,void*,int)(c+8,k))>v[0]-first)break;uint8_t *q=*(uint8_t**)(c+0x40)+(uint32_t)CALL(int,0x3cf80,void*,int)(c+8,k)+0x60;
        for(int e=0;e<m;e++,q+=q[4]*4)if(first+e==v[0]){*(uint32_t*)q&=~(1u<<31|1u<<30|1u<<15);*(uint32_t*)(q+4)&=0xc03fffff;LOG("[验] 第 %lld 段是类 %d，地 %d.%d",v[0],k,q[5],q[6]&3);}else *(uint32_t*)q|=1u<<31;}
    else if(IS("leapt")){LBWatch w={.what=3,.leapt=(int)v[0],.x=(int)v[1],.y=(int)v[2]};g[0x98]|=8;lb_watch(&w);LOG("[验] 落在 %lld,%lld，遇敌 %d",v[1],v[2],wFoe);}      // 瞬移到 v1,v2；v0 是 0 就当成普通的一班
    else if(IS("rival")){int k=-1;for(int i=0;i<0x45&&k<0;i++){uint8_t *f=FLEET(i);if(i!=(int)meFleet()&&f[0x20]!=NOSHIP&&(v[0]?CALL(int,0x4d2d0,void*)(f)==v[1]:f[0x10]==v[1]))k=i;}      // rival 0 提督 / 1 商会，摆到 v2,v3 的海上：让这一家有船队在外头
        if(k<0&&!v[0]){static uint32_t op;op=0x86000000u|(uint32_t)v[1]<<16;void *o[2]={*AT(uint8_t**,0x549d00)+0x10,&op};CALL(void,0x4adc0,void*)(o);k=CALL(int,0x4a8c0,int,int)(0,(int)v[1]);if(k>=0x45)k=-1;}
        if(k<0){LOG("[验] 找不到 %lld 家 %lld 的船队",v[0],v[1]);return 0;}uint8_t *f=FLEET(k);if(!(VT(int,f,4,void*)(f)&255)){static uint32_t op;op=0x86000000u|(uint32_t)f[0x10]<<16;void *o[2]={*AT(uint8_t**,0x549d00)+0x10,&op};CALL(void,0x4adc0,void*)(o);}
        f[0x98]=(f[0x98]|8)&~4;*(int64_t*)(f+0x68)=v[2];*(int64_t*)(f+0x70)=v[3];LOG("[验] %d 号船队 提督 %d 商会 %d 在外 %d，摆到 %lld,%lld",k,f[0x10],CALL(int,0x4d2d0,void*)(f),VT(int,f,4,void*)(f)&255,v[2],v[3]);}
    else if(IS("hamlet")){LBWatch w={.what=5,.arg=2,.arg2=97+(int)v[0]};uint8_t *y=CALL(uint8_t*,0x1721b0,void*,unsigned)(NULL,(unsigned)v[0]);typedef struct{int64_t x,y;}Spot_;const Spot_ at=VT(Spot_,y,7,void*)(y);w.x=(int)at.x+16;w.y=(int)at.y+16;g[0x98]|=8;lb_watch(&w);LOG("[验] 到 %lld 号村站外头，停一停",v[0]);}
    else if(IS("cruise")){                                   // cruise 段号 最多几天 x1 y1 x2 y2 [x3 y3]：照平常开船，一天 200 格，在这几处之间来回，半小时一班。第几天那段演了，沿途近过哪家的船队几回
        int64_t x=v[2],y=v[3];int to=1,day=0,met[25]={0};const int m=(n-2)/2,t0=*(int*)W(0x10);for(int i=0;i<v[1]*48&&running()&&!lovePlayed((int)v[0]);i++){const double dx=v[2+to*2]-x,dy=v[3+to*2]-y,l=hypot(dx,dy);if(l<6)to=(to+1)%m;else x+=(int64_t)lround(dx/l*200/48),y+=(int64_t)lround(dy/l*200/48);
            LBWatch w={.ticks=1,.x=(int)x,.y=(int)y};lb_watch(&w);for(int k=0;k<0x45;k++){uint8_t *f=FLEET(k);const int h=CALL(int,0x4d2d0,void*)(f);if(k!=(int)meFleet()&&h<25&&(VT(int,f,4,void*)(f)&255)&&f[0x98]>>3&1&&llabs(*(int64_t*)(f+0x68)-x)<96&&llabs(*(int64_t*)(f+0x70)-y)<96)met[h]++;}
            day=(*(int*)W(0x10)-t0)/48;}
        char t[200]="";for(int h=0;h<25;h++)if(met[h])snprintf(t+strlen(t),sizeof t-strlen(t)," %d家%d",h,met[h]);LOG("[验] 开了 %d 天，第 %lld 段演过 %d；挨近过（半小时一数）%s",day,v[0],lovePlayed((int)v[0]),t);}
    else if(IS("rival2")){uint8_t *f=FLEET(v[0]);f[0x98]|=8;*(int64_t*)(f+0x68)=v[1];*(int64_t*)(f+0x70)=v[2];}      // 只挪位置，别的不碰
    else if(IS("metbit")){uint8_t *f=FLEET(v[0]);LOG("[验] %lld 号船队 碰过 %d（%02x），在干 %d 停 %d 去 %d，位 %lld,%lld，跟前 %02x %02x %02x",v[0],f[0x98]>>2&1,f[0x98],f[0x7a],f[0x78],f[0x7b],(long long)*(int64_t*)(f+0x68),(long long)*(int64_t*)(f+0x70),FORCE[0x3a44],FORCE[0x3a48],FORCE[0x3a4c]);}
    else if(IS("berth")){CALL(void,0x5dee0,void*,int)(g,(int)v[0]);g[0x98]&=~8;g[0x78]=v[0];LOG("[验] 靠上 %lld 号港",v[0]);}      // 同 ashore 进港那一句：全部船队“碰过了”的记号一起清
    else if(IS("roam")){                                     // roam 段号 最多几天 哪片海（-1：这一段要碰见的那家的船队平常走的那片）：照平常跑生意，在这片海的港口之间来回，靠港歇一天，补满、修好。第几天那段演了、一路靠过几次港、挨近过那家几回
        uint32_t *q=taleAt((int)v[0]);const int who=((uint8_t*)q)[5],byHouse=((uint8_t*)q)[6]&3;int area=(int)v[2],home[8]={0},near=0,docks=0,day=0;
        for(int k=0;k<0x45;k++){uint8_t *f=FLEET(k);if(k==(int)meFleet()||f[0x20]==NOSHIP||(byHouse?CALL(int,0x4d2d0,void*)(f):f[0x10])!=who)continue;if(!(VT(int,f,4,void*)(f)&255)){static uint32_t op;op=0x86000000u|(uint32_t)f[0x10]<<16;void *o[2]={*AT(uint8_t**,0x549d00)+0x10,&op};CALL(void,0x4adc0,void*)(o);}home[CALL(int,0x1064b0,unsigned)(k)&7]++;}
        if(area<0){int most=0;for(int a=0;a<7;a++)if(home[a]>most)most=home[a],area=a;if(area<0){LOG("[验] 第 %lld 段：那一家一支船队也没有",v[0]);return 0;}}
        int port[40],np=0;for(int i=0;i<97;i++)if((CALL(int,0x147490,void*)(TOWN(i))&255)==area&&np<40)port[np++]=i;const int t0=*(int*)W(0x10);int at=port[CALL(int,0x8c4e0,int)(np)];float x,y;spotOf(TOWN(at),8,&x,&y);double px=x,py=y;
        while(running()&&!lovePlayed((int)v[0])&&day<v[1]){int to=at;while(to==at)to=port[CALL(int,0x8c4e0,int)(np)];float tx,ty;spotOf(TOWN(to),8,&tx,&ty);g[0x98]|=8;
            for(;running()&&!lovePlayed((int)v[0])&&hypot(tx-px,ty-py)>8&&day<v[1];){const double l=hypot(tx-px,ty-py);px+=(tx-px)/l*200/48;py+=(ty-py)/l*200/48;LBWatch w={.ticks=1,.x=(int)px,.y=(int)py};lb_watch(&w);day=(*(int*)W(0x10)-t0)/48;for(int k=0;k<0x45;k++){uint8_t *f=FLEET(k);if(k!=(int)meFleet()&&(byHouse?CALL(int,0x4d2d0,void*)(f):f[0x10])==who&&(VT(int,f,4,void*)(f)&255)&&f[0x98]>>3&1&&llabs(*(int64_t*)(f+0x68)-(int64_t)px)<96&&llabs(*(int64_t*)(f+0x70)-(int64_t)py)<96){near++;break;}}}
            if(lovePlayed((int)v[0]))break;CALL(void,0x5dee0,void*,int)(g,to);g[0x98]&=~8;g[0x78]=to;docks++;at=to;for(int i=0;i<48&&running();i++)CALL(int,0x177b60,void*)(W(0));for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP){uint8_t *s=SHIP(g[0x20+k*16]);LBShip b;readShip(&b,g[0x20+k*16],0);*(uint16_t*)(s+0x46)=*(uint16_t*)(s+0x48)=90;VT(void,s,17,void*,int)(s,90);CALL(void,0x12ee40,void*,int)(s,b.durMax-b.dur);}day=(*(int*)W(0x10)-t0)/48;}
        LOG("[验] 第 %lld 段：在海域 %d 跑了 %d 天，靠港 %d 次，挨近过那家 %d 格，演过 %d",v[0],area,day,docks,near,lovePlayed((int)v[0]));}
    else if(IS("aside")){                                    // 自动航行时三秒自己收的只该是风暴那三句，后头四句（坏血病、老鼠、传染病、漏水）要一直等人点。九种口气都说一遍：aside 1 只说风暴，aside 2 只说后四句
        static const uint32_t L[]={0x549d68,0x549d70,0x549d88,0x549e08,0x549d80,0x549d78,0x549e10};const int was=atomic_exchange(&lbGlass,2);wGlide=1;briefLearn();
        for(int k=v[0]==2?3:0;k<(v[0]==1?3:7);k++){const int *q=*AT(const int**,L[k]);for(int i=0;i<9;i++)if(q[i]>0){const char *s=CALL(const char*,0x8e9c0,int)(q[i]);char b[200];snprintf(b,sizeof b,"%s",s);LOG("[验] 口气 %x.%d 自己收 %d",L[k],i,brief(0,b));}CALL(void,0x902e0,int,void*,const char*,const char*)(7,*AT(void**,L[k]),"","");}
        wGlide=0;atomic_store(&lbGlass,was);}
    else if(IS("purse"))for(int i=0x3f;i<0x45;i++){uint8_t *f=FLEET(i),*q;if((VT(int,f,4,void*)(f)&255)&&(q=CALL(uint8_t*,0x4d660,void*)(f))){int64_t *m=(int64_t*)q;if(n==3)m[4]=v[0]+i,m[3]=v[1],m[5]=v[2];LOG("[验] 第 %d 支（在 %d）：本月收 %lld 支 %lld 投 %lld，上月结余 %lld",i,CALL(int,0x503d0,void*)(f),m[4],m[3],m[5],m[1]-m[0]-m[2]);}}      // 地方舰队的收支：给了三个数就照写（收入各支差一枚，好认），再报一遍
    else if(IS("tolls"))LOG("[验] 过河税：苏伊士 %u 巴拿马 %u，身上 %lld，第 %d 天",wonderBk.toll[0],wonderBk.toll[1],(long long)*(int64_t*)ledgerGold(),wonderDay());
    else if(IS("dues")){int n=0,most=0;long long all=0;for(int i=0;i<97;i++){const uint8_t *y=TOWN(i);if(y[0x18]==meHouse()&&y[0x19]>=100){const int v=*(uint16_t*)(y+0x1e)/10;n++;all+=v;if(v>most)most=v;}}LOG("[验] 份额占满的城 %d 座，一个月上缴 %lld，最多的一座 %d；第 %d 天，身上 %lld",n,all,most,wonderDay(),(long long)*(int64_t*)ledgerGold());}      // 原版每月上缴金的尺度，照 14a410
    else if(IS("wayto")){static CoreRoutes r;const uint64_t t0=mach_absolute_time();bookRoutes((int)v[0],&r);const double ms=(mach_absolute_time()-t0)/24e3;char t[160]="";for(int k=0;k<r.n[v[1]];k++)snprintf(t+strlen(t),sizeof t-strlen(t)," %d",r.leg[v[1]][k]);LOG("[验] 从 %lld 自动去 %lld：准不准 %d，依次停%s（算了 %.1f 毫秒）",v[0],v[1],r.code[v[1]],t,ms);}
    else if(IS("areas")){for(int k=0;k<24;k++){char t[400]="";for(int i=0;i<97;i++)if((CALL(int,0x147490,void*)(TOWN(i))&255)==k)snprintf(t+strlen(t),sizeof t-strlen(t)," %d",i);if(*t)LOG("[验] 海域 %d：%s",k,t);}}      // 哪些城归哪片，剧本的“地 几.2”认它
    else if(IS("cultures")){for(int k=0;k<24;k++){char t[400]="";for(int i=0;i<97;i++)if((CALL(int,0x143260,void*)(TOWN(i))&255)==k)snprintf(t+strlen(t),sizeof t-strlen(t)," %d",i);if(*t)LOG("[验] 文化 %d：%s",k,t);}}      // 哪些城归哪种文化，剧本的“地 几.1”认它
    else if(IS("folk")){       // 能改的人，各处看到的数：人物页读的、海战和白刃战拿的、技能
        int id[LB_PEOPLE],w[LB_PEOPLE][CF_ALL];const int m=cheat_folk(id,w,LB_PEOPLE);lb_read();bookOut("验");static CoreBooks b;core_books(&b);static CoreReport r;memset(&r,0,sizeof r);soulsOut(&r);
        for(int i=0;i<m;i++){LBPerson q;readPerson(&q,id[i]);int life=-1,lv=-1,sword=-1,own=-1;for(int k=0;k<r.nSouls;k++)if(r.soul[k].id==id[i])life=r.soul[k].hpMax,lv=r.soul[k].levels,sword=r.soul[k].sword[q.health<6?q.health:0];own=abilityOf(person(id[i]),5);
            LOG("[验] 人 %d 改 %d %d %d %d %d %d %d %d｜页 级%d 命%d/%d %d %d %d %d %d %d 剑%d｜船上 级%d 命%d 剑%d｜问原函数 剑%d",id[i],w[i][0],w[i][1],w[i][2],w[i][3],w[i][4],w[i][5],w[i][6],w[i][7],q.level,q.hp,q.hpmax,q.st[0],q.st[1],q.st[2],q.st[3],q.st[4],q.st[5],q.skill[5],lv,life,sword,own);}
        LOG("[验] 能改 %d 人，主角 %d，用过 %d",m,hero(),cheatBk.used);}
    else if(IS("remake")){int w[CF_ALL];for(int k=0;k<CF_ALL;k++)w[k]=(int)v[k+1];if(v[0]<0)v0=hero();else v0=v[0];uint8_t *p=person((int)v0);int now[CF_ALL];cfRead(p,now);for(int k=0;k<CF_ALL;k++)if(w[k]<0)w[k]=now[k];LOG("[验] 改 %lld：%d",(long long)v0,cheat_remake((int)v0,w));}      // remake 谁(-1 主角) 八个数(-1 不动)
    else if(IS("climb")){uint8_t *p=person(v[0]<0?hero():(int)v[0]);for(int t=0;t<2;t++)for(int j=0;j<v[1+t];j++){int64_t *e=(int64_t*)(p+0x18+t*8);const int l=cfLv(*e)+1;if(l>100)break;(t?oldExpSea:oldExpWar)(p,cfNeed(l)-*e,0);}int w[CF_ALL];cfRead(p,w);LOG("[验] 原函数自己升：%d %d %d %d %d %d %d %d 命%d",w[0],w[1],w[2],w[3],w[4],w[5],w[6],w[7],*(uint16_t*)(p+0x28));}      // climb 谁 战斗几级 航海几级
    else if(IS("learn")){uint8_t *p=person(v[0]<0?hero():(int)v[0]);CALL(void,0xe56f0,void*,int64_t,int64_t,int)(p,v[1],v[2],0);LOG("[验] 得经验 %lld %lld",(long long)v[1],(long long)v[2]);}      // 照平常那样得经验，过“经验加倍”
    else if(IS("lair")){       // lair 哪种 [多近]：照原程序冒头那两步（d8980 摆到跟前，624d0 登记成敌方）摆出来，再值一班让它自己碰上。202 怪鱼 203 大王乌贼 204 大鲨鱼 205 白鲸 206 幽灵船
        CALL(void,0xd8980,void*,int)(wScene,(int)v[0]);CALL(void,0x624d0,void*,int,int,int)(FORCE,0x3e,2,1);if(n>1){int64_t *a=(int64_t*)(FLEET(62)+0x68),*b=(int64_t*)(g+0x68);a[0]=b[0]+v[1];a[1]=b[1];}hpSail(1);}      // 第二个数：摆在多近
    else if(IS("clash")){      // clash 哪种：剧情里当场开打那样，直接进开战的口子，再报给海面
        CALL(void,0xd8980,void*,int)(wScene,(int)v[0]);CALL(void,0x624d0,void*,int,int,int)(FORCE,0x3e,2,1);wFoe=-1;wBeast=0;fight(wScene,62,meFleet(),0);LOG("[验] 开打 %llx：怪物 %x 敌队 %d",(long long)v[0],wBeast,wFoe);reply();wFoe=-1;wBeast=0;}
    else if(IS("sail"))hpSail((int)v[0]);                 // sail 几格：往外海直开，一格一班，数这些班里报没报出第 62 支
    else if(IS("ghosted"))parted(62,(int)v[0],1);         // 打完幽灵船：0 打赢 2 我方脱离
    else if(IS("slay")){lb_beast(-(int)v[0],1,0,0);LBWatch q={.x=(int)*(int64_t*)(g+0x68),.y=(int)*(int64_t*)(g+0x70)};lb_watch(&q);}      // 打赢了海上碰到的怪物，再值一班：202 怪鱼 203 大王乌贼 204 大鲨鱼 205 白鲸
    else if(IS("arrive")){int ok;const int stay=landing((uint8_t*)hpScene(),(int)v[0],&ok);LOG("[验] 靠上 %lld：换场 %d，留在海上 %d",v[0],ok,stay);}      // 只走内核这一段：从海上靠上这座港，剧情真演，看它把船放进去还是留在外头
    else if(IS("act")){static uint32_t op;void *o[2]={*AT(uint8_t**,0x549d00)+0x10,&op};op=(uint32_t)v[0];CALL(void,0x4adc0,void*)(o);LOG("[验] 剧本动作 %08x",op);}      // 照剧本办一件事：0x10009 亮起剧情记号 9，0x20011009 是 9 号上船
    // 剧情一段接一段地走，只走内核：street 从海上来、刚进到这座城（“城5”那一类），-1 是眼下停着的这座；局面 1 是照常玩着，别的数剧情一概不翻，door 推开第几扇门（0 码头 1 酒馆 5 王宫，13 是从店里回到街上）。对话由外头按过去
    else if(IS("street")){if(v[0]<0)v0=g[0x78]<97?g[0x78]:49,v=&v0;g[0x98]&=~8;g[0x78]=v[0];CALL(void,0xf2760,void*,int)(POSTS,(int)v[0]);int *at=(int*)(*AT(uint8_t**,0x549698)+0x10);at[0]=2;at[1]=(int)v[0];CALL(int,0x107f70,void*)(at-4);LOG("[验] 到了 %lld 的街上：场景 %d %d，局面 %d",v[0],at[0],at[1],at[30]);}
    else if(IS("door")){int *at=(int*)(*AT(uint8_t**,0x549698)+0x10);at[0]=2;at[1]=g[0x78];CALL(void,0x1079e0,void*,int)(hpScene(),(int)v[0]);LOG("[验] 推开第 %lld 扇门：场景 %d %d",v[0],at[0],at[1]);}
    else if(IS("hq")){((uint8_t*)CALL(void*,0x177ca0,void)())[v[0]*0x60+18]=(uint8_t)v[1];LOG("[验] 势力 %lld 的本据地放在 %lld",v[0],v[1]);}      // 杏太郎他们开局没有商会，剧情里有几段要等立起来
    else if(IS("mart")||IS("shelf")){                       // 海图牌子上写的货，和交易所货架对一遍（qa/海图/货单.py）。shelf：97 座全来，叫原程序摆货架的 1582a0、154650，不开店门；mart 城 [哪种店]：真进店，在里头翻开买卖那一页才有货架
        const int real=*w=='m';uint8_t *stage=*AT(uint8_t**,0x549698);int *at=(int*)(stage+0x10);const int was=*(int*)(stage+0x18);
        for(int c=real?(int)v[0]:0;c<(real?(int)v[0]+1:97);c++){static LBTown t;if(!real&&n>0)*(uint16_t*)(hpDyn(c)+0x1e)=v[0];lb_town(c,&t);g[0x98]&=~8;g[0x78]=c;CALL(void,0xf2760,void*,int)(POSTS,c);at[0]=2;at[1]=c;*(int*)(stage+0x18)=real&&n>1?(int)v[1]:1;memset(&tr,0,sizeof tr);
            if(real)LOG("[验] 店开 %d",n>1?(int)v[1]:1),hpInside(n>1?(int)v[1]:1);else{_Alignas(16) uint8_t o[0x800]={0};CALL(void,0x1543f0,void*)(o);CALL(void,0x1582a0,void*)(o);CALL(void,0x154650,void*)(o);tradeTown=CALL(int,0x14ef40,void)();tradeDeal=o;lb_trade_read();tradeDeal=NULL;CALL(void,0x154410,void*)(o);}
            char a[400]="",b[400]="";for(int k=0;k<5;k++)if(t.special[k]<NOGOODS){const int m=(int)strlen(a);snprintf(a+m,sizeof a-m,"%d%s",t.special[k],hpSay(t.good[k]));const int q=(int)strlen(a);snprintf(a+q,sizeof a-q,":%s:%s%d ",hpSay(t.kind[k]),t.star[k]?"★":"",t.grade[k]);}for(int k=0;k<tr.nWares;k++){const int m=(int)strlen(b);snprintf(b+m,sizeof b-m,"%d%s",tr.ware[k].id,hpSay(tr.ware[k].name));const int q=(int)strlen(b);snprintf(b+q,sizeof b-q,":%s:%s%d ",hpSay(tr.ware[k].kindName),tr.ware[k].star?"★":"",tr.ware[k].grade);}
            LOG("[验] 货单 %d %s 发展度 %d｜牌子 %s｜货架 %s｜店里是 %s",c,hpSay(t.name),t.dev,a,b,hpSay(tr.town));}
        *(int*)(stage+0x18)=was;}
    else if(IS("putout")){const int at=(int)v[0];g[0x98]&=~8;g[0x78]=at;putOut();LBWatch q={.x=(int)*(int64_t*)(g+0x68),.y=(int)*(int64_t*)(g+0x70),.ticks=1};lb_watch(&q);LOG("[验] 从 %d 出海，头一班完：停靠 %d 对手 %d 停在 %d",at,wDock,wFoe,g[0x78]);}      // 只走内核这一段：从这座港出海，值头一班
    else if(IS("spare")){for(int i=0;i<v[0];i++){const int id=ledgerBuild(n>1?(int)v[1]:14);if(id==NOSHIP)break;SHIP(id)[0x54]=portNow();LOG("[验] 这座港多了一条闲船 %d",id);}}      // spare 几条 [型]：停在眼下这座港、没编进船队的船，编地方舰队用
    else if(IS("squads")){for(int i=0x3f;i<0x45;i++){uint8_t *f=FLEET(i);if(VT(int,f,4,void*)(f)&255)LOG("[验] 地方舰队 %d 带队 %d 商会 %d 令 %d 去 %d 停 %d 旗舰 %d",i,f[0x10],CALL(int,0x4d2d0,void*)(f),f[0x7a],f[0x7b],f[0x78],f[0x20]);}}      // 各支地方舰队：谁带、哪家的、什么命令、去哪
    else if(IS("greets")||IS("leaves")){   // leaves 同 greets，问的是“刚出港”那一类（类6）；只给一个数，就问从这座城出去齐不齐（greets 只给一个数：认文化区的那些，当成靠上这座城问）；给了两个，就只留第几段、不问条件，别的都算演过。greets [城 剧本号]：这位主角“从海上到港”（类4，换场登记那一下就演）的剧情都在哪些城，条件齐没齐。只问不演。给了两个数，就把末一条换成“头一回到这座城，演第几段剧本”，不问条件，下回靠港就演（qa/长跑/近港入城.py 的“剧情”）
        uint8_t *c=hpScene();int64_t d[8]={0};CALL(void,0x1781c0,void*,uint64_t)(d,*(uint32_t*)W(0x10));uint8_t keep[0x20];memcpy(keep,c+0x88,sizeof keep);int first=0;const int kind=*w=='g'?4:6;for(int k=0;k<kind;k++)first+=CALL(int,0x3cf70,void*,int)(c+8,k);
        const int m=CALL(int,0x3cf70,void*,int)(c+8,kind);uint8_t *q=*(uint8_t**)(c+0x40)+(uint32_t)CALL(int,0x3cf80,void*,int)(c+8,kind)+0x60;
        for(int e=0;e<m;e++){if(n>1&&kind==6){if(first+e==v[1])*(uint32_t*)q&=~(3u<<30|1u<<15),q[5]=0xff,q[6]=0,q[7]=0xc0;else *(uint32_t*)q|=3u<<30;}else if(n>1&&e==m-1)*(uint32_t*)q=(uint32_t)v[1]<<16,q[4]=2,q[5]=(uint8_t)v[0],q[6]=0,q[7]=0xc0;const int port=(q[6]&3)==0?q[5]:-1;*(int*)(c+0x88)=kind;*(int*)(c+0x8c)=n==1&&(kind==6||port<0)?(int)v[0]:port<0||port>96?25:port;LOG("[验] %s剧情 %d 主角 %d 城 %d（%x %02x%02x%02x%02x）做过 %d 齐 %d",kind==4?"到港":"出港",first+e,hero(),port,*(uint32_t*)q,q[4],q[5],q[6],q[7],*(uint32_t*)q>>30&1,CALL(int,0x3b1d0,void*,void*,void*)(c,q,d)&255);q+=q[4]*4;}
        memcpy(c+0x88,keep,sizeof keep);}
    else if(IS("hex")){hpHex("江户动",hpDyn(95)+HP_HEAD,HP_DYN-HP_HEAD);hpHex("江户定",hpFix(95),HP_FIX);hpHex("台下动",hp.dyn+HP_HEAD,HP_DYN-HP_HEAD);hpHex("台下定",hp.fix,HP_FIX);}
    else if(IS("key"))LOG("[验] 钥匙 %016llx 账从 %d",hbKey(),hpFrom);
    else if(IS("die")){usleep(300000);kill(getpid(),SIGKILL);}
    // 海上替身：一共二十格，每支露面的船队五格，自家用头五格。报哪格被哪条船占着、自家每条船记着哪一格
    else if(IS("copies")){hpCopies("眼下");char w2[600];const int bad=hpStray(w2,sizeof w2);LOG("[验] %s没人认的 %d 个：%s",bad?"RED ":"",bad,w2);}
    else if(IS("jam")){uint8_t *t=CALL(uint8_t*,0x177c00,void)();if(v[0]==9){for(int k=1;k<4;k++){const int f=FORCE[0x3a40+k*4];if(f<0x45)FLEET(f)[0x98]|=1,LOG("[验] %d 号船队登着名，人先没了",f);}}      // jam 1、2、3：1 到 3 组各占掉一个位子，没人认；jam 9：登着名的船队当场撤掉，名没划、位子没还
        else for(int j=5;j<20;j+=5){int i=j;while(i<j+5&&t[8+i*0x38+0x18]!=NOSHIP)i++;if(i<j+5)t[8+i*0x38+0x18]=172;}char w2[600];LOG("[验] 摆成没人认的 %d 个：%s",hpStray(w2,sizeof w2),w2);}
    else if(IS("chase")){                                    // chase 从它东几 南几起 我每格往东、往南走百分之几 最多几格 几支 敌对不敌对：追逃。把我们摆到真在路上的船队旁边（它自己的路不动），别家怎么走、碰没碰上都由原程序判，我们只喂自己的船位
        if(v[6])for(int i=0;i<25;i++)if(i!=meHouse()&&(VT(int,ledgerHouse(i),4,void*)(ledgerHouse(i))&255))CALL(void,0x66e20,void*,unsigned,int,int)(ledgerHouse(i),meHouse(),2,0x1a);
        int done=0;for(int k=0;k<0x45&&done<v[5]&&running();k++){uint8_t *f=FLEET(k);if(k==(int)meFleet()||k==62||!(VT(int,f,4,void*)(f)&255)||!(f[0x98]>>3&1))continue;done++;
            const int64_t x0=*(int64_t*)(f+0x68)+v[0],y0=*(int64_t*)(f+0x70)+v[1];LBWatch z={.ticks=1,.x=(int)x0,.y=(int)y0};lb_watch(&z);
            int64_t px=*(int64_t*)(f+0x68),py=*(int64_t*)(f+0x70);double went=0;int i=0,met=wFoe;char s[900]="";const int was=f[0x7a],to=f[0x7b];
            for(i=1;met<0&&i<=v[4]&&running();i++){LBWatch w={.ticks=1,.x=(int)(x0+v[2]*i/100),.y=(int)(y0+v[3]*i/100)};lb_watch(&w);met=wFoe;const int64_t fx=*(int64_t*)(f+0x68),fy=*(int64_t*)(f+0x70);went+=hypot(fx-px,fy-py);px=fx;py=fy;const int dx=(int)(fx-w.x),dy=(int)(fy-w.y);
                if(i%8==0||met>=0)snprintf(s+strlen(s),sizeof s-strlen(s)," %d:%d,%d",i,dx,dy);if(abs(dx)>400||abs(dy)>400||!(f[0x98]>>3&1)||strlen(s)>840)break;}
            LOG("[追] %d 号 商会 %d 敌对 %d 在干 %d→%d 去 %d→%d 它一天 %.0f 我一天 %.0f %s %d 格｜%s",k,CALL(int,0x4d2d0,void*)(f),feud(f),was,f[0x7a],to,f[0x7b],went*48/MAX(i,1),hypot((double)v[2],(double)v[3])*48/100,met>=0?"碰上":f[0x98]>>3&1?"没碰上":"进港了",i,s);}
        LOG("[追] 一共 %d 支",done);}
    else if(IS("loose")){loose((int)v[0],(int)v[1]);LOG("[验] 放出海盗 %lld，派他 %llx",v[0],v[1]);}      // loose 几号提督 差事：和接下讨伐海盗那一刻同一句，见 watch.h 的 bountyOwed
    else if(IS("beside")){                                   // beside 前头几格 侧面几格 第几支 只要哪一家（26 是海盗，不给就都算）：各家都跟我们交战，挑一支真在路上、还能走一阵的，把我们摆到它航线前头、侧面。接着 save，拿去给真原版、真程序各开一遍
        for(int i=0;i<25;i++)if(i!=meHouse()&&(VT(int,ledgerHouse(i),4,void*)(ledgerHouse(i))&255))CALL(void,0x66e20,void*,unsigned,int,int)(ledgerHouse(i),meHouse(),2,0x1a);
        static int64_t was[0x45][2];static uint8_t sea0[0x45];for(int k=0;k<0x45;k++){uint8_t *f=FLEET(k);was[k][0]=*(int64_t*)(f+0x68);was[k][1]=*(int64_t*)(f+0x70);sea0[k]=f[0x98]>>3&1;}for(int i=0;i<12;i++)CALL(int,0x177b60,void*)(W(0));
        int nth=0;for(int k=0;k<0x45;k++){uint8_t *f=FLEET(k);if(k==(int)meFleet()||k==62||!sea0[k]||!(f[0x98]>>3&1)||!(VT(int,f,4,void*)(f)&255)||(CALL(int,0x50de0,void*)(f)&255)||f[0x7a]==6||f[0x98]>>2&1||(n>3&&CALL(int,0x4d2d0,void*)(f)!=v[3]))continue;const double dx=*(int64_t*)(f+0x68)-was[k][0],dy=*(int64_t*)(f+0x70)-was[k][1],l=hypot(dx,dy);if(l<20||l>200||nth++<v[2])continue;
            if(n>3&&v[3]==0x1a)f[0x7a]=9;      // 出来打劫的才碰上就打（d1860）
            const int64_t x=*(int64_t*)(f+0x68)+(int64_t)(dx/l*v[0]-dy/l*v[1]),y=*(int64_t*)(f+0x70)+(int64_t)(dy/l*v[0]+dx/l*v[1]);g[0x98]|=8;g[0x78]=0x62;*(int64_t*)(g+0x68)=x;*(int64_t*)(g+0x70)=y;
            LOG("[验] 旁边是 %d 号 商会 %d 敌对 %d 在干 %d 去 %d 位 %lld,%lld 朝 %.2f,%.2f 一天 %.0f；我们在 %lld,%lld",k,CALL(int,0x4d2d0,void*)(f),feud(f),f[0x7a],f[0x7b],(long long)*(int64_t*)(f+0x68),(long long)*(int64_t*)(f+0x70),dx/l,dy/l,l*4,(long long)x,(long long)y);break;}}
    else if(IS("prowl"))hpProwl((int)v[0],n>1?(int)v[1]:0);      // prowl 多少班 打不打：见 hpProwl
    else if(IS("clog")){uint8_t *f=FLEET(meFleet()),*q=CALL(uint8_t*,0x177c00,void)();CALL(uint64_t,0x4ddb0,void*,int)(f,0);for(int k=0;k<5;k++){f[0x21+k*16]=0x15;if(k>=v[0]&&q[k*0x38+8+0x18]!=NOSHIP)CALL(void,0x92d50,void*)(q+8+k*0x38);}}      // clog 几个：摆成“海上替身占着没还”，下一次值班该收掉、不停机
    else if(IS("go"))return 1;
    else if(!mendStep(w,v,n))LOG("[验] 不认识：%s",w);
    #undef IS
    return 0;
}
static void hpTest(void){                                  // 单子里的 “|” 是分段：头一段在读完档头一次进街时做，后一段等下一次进街、或在海上时做
    (void)worldNew;(void)hpShop;(void)home_name;(void)home_level;(void)home_rise;(void)home_guest;(void)home_invite;(void)home_shown;(void)home_show;static char all[4000],*p;static int once;const char *c=getenv("HP_TEST");static int busy;if(!c||busy||(once&&!p))return;busy=1;hpIdle=0;
    if(!once++){snprintf(all,sizeof all,"%s",c);p=all;}
    for(char *e,*s;p&&*p;p=e){e=p+strcspn(p,";|");const int part=*e=='|';if(*e)*e++=0;s=p;char w[32]="";int64_t v[9]={0};int n=0,at=0;
        if(sscanf(s," %31s%n",w,&at)==1){for(char *q=s+at,*r;n<9;q=r,n++){v[n]=strtoll(q,&r,0);if(r==q)break;}if(hpStep(w,v,n)){LOG("[验] 交还");p=*e?e:NULL;busy=0;return;}}      // 海上那一拍在店开着时也会来，busy 挡着
        if(part){LOG("[验] 交还");p=e;busy=0;return;}if(!running())break;}
    LOG("[验] 完");usleep(300000);_exit(0);
}
