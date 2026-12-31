// 酒馆的规则一侧，由 bridge.c 引入。原函数 9c4b0 照走：进门的事、掌柜招呼、扣钱、传闻、交情、募人、过日子全是它；
// 只把它弹菜单、弹对话框的地方换成一屏：话收下来记在纸上，页里已经点过头的问话照着答，别的一律交给玩家。
LBTavern tavern;
static int tOn,tHerId;static uint8_t *tHall;static void (*oldTavern)(void*,void*);
enum{TL_MORE,TL_TREAT,TL_HIRE,TL_SHORT,TL_EXTRA,TL_GIFT,TL_GIVE,TL_KINDS};   // 再喝一杯；请全场；花钱募人；还不够开船，接着募吗；够了，还募吗；收到礼物说的话；要送给她吗
static char tLine[TL_KINDS][9][200];
static void tLearn(void){                                   // 文字表共用一块缓存，先抄下来。后几组按说话人的口气各有八句，-1 是没有
    static const uint32_t at[]={0,0x54a230,0x54a258,0x54a268,0x54a270};static const int gift[]={0x499,0x49b,0x49a,0x3eb,0x49c};memset(tLine,0,sizeof tLine);
    cp(tLine[TL_MORE][0],200,CALL(const char*,0x8e9c0,int)(0x40));cp(tLine[TL_GIVE][0],200,CALL(const char*,0x8e9c0,int)(0x3ea));for(int i=0;i<5;i++)cp(tLine[TL_GIFT][i],200,CALL(const char*,0x8e9c0,int)(gift[i]));
    for(int k=TL_TREAT;k<=TL_EXTRA;k++){const int *t=*AT(const int**,at[k]);for(int i=0;i<9;i++)if(t[i]>0&&t[i]<0xff9)cp(tLine[k][i],200,CALL(const char*,0x8e9c0,int)(t[i]));}
}
static int tKind(const char *f){for(int k=0;k<TL_KINDS;k++)for(int i=0;i<9;i++)if(tLine[k][i][0]&&!strcmp(f,tLine[k][i]))return k;return -1;}
static int under(uint32_t lo,uint32_t hi){int k=0;for(uint64_t *f=__builtin_frame_address(0);f&&!((uintptr_t)f&7)&&k<40;f=(uint64_t*)f[0],k++){uint64_t a=f[1]-(uint64_t)lbBase;if(a>=lo&&a<hi)return 1;if((uint64_t*)f[0]<=f)break;}return 0;}
static int loveAway(uint8_t *who,const char *s);           // 在 play/tavern/door.h：她跟船走了，这家酒馆里轮到她的话都不说
static int tavernTalk(int64_t ask,uint8_t *who,const char *fmt,void *args,int *r){   // 返回 1：这句话在酒馆页里说完了
    if(!tOn||yPass||under(0x9c4d8,0x9c4dc))return 0;        // 刚进门触发的剧情、过日子冒出来的事照原样演
    int k=tKind(fmt);uint64_t va[4];memcpy(va,args,32);CALL(int,0x2b6cb0,char*,const char*,void*)(AT(char*,0x376f9a2),fmt,va);CALL(void,0x90d30,char*,const char*,void*)(AT(char*,0x376f881),AT(const char*,0x376f9a2),who);
    const char *s=AT(const char*,0x376f881);LOG("[酒馆] %s：%s",ask?"问":"说",s);if(!ask&&under(0x9ae10,0x9b000))villSaid(s);LBTavern *t=&tavern;*r=0;lb_read();   // 说到这句时钱和日子可能已经变了
    if(loveAway(who,s)){*r=ask!=0;return 1;}                 // 问的那句（再喝一杯吗）当作答了不
    if(ask&&k==TL_MORE&&t->act==TV_HER){t->more=1;return 1;}
    if(ask&&((t->act==TV_TREAT&&k==TL_TREAT)||(t->act==TV_CREW&&(k==TL_HIRE||(k==TL_SHORT&&t->goal!=TG_ONCE)||(k==TL_EXTRA&&t->goal==TG_FULL)))))return 1;
    if(ask&&t->act==TV_CREW&&t->goal!=TG_FULL&&(k==TL_SHORT||k==TL_EXTRA)){*r=1;return 1;}
    if(t->nSaid==LB_SAID){memmove(t->said,t->said+1,sizeof *t->said*(LB_SAID-1));t->nSaid--;if(t->from)t->from--;}
    LBWord *w=&t->said[t->nSaid++];who=hpWho(who);cp(w->who,64,who?VT(const char*,who,8,void*)(who):"");cp(w->say,512,s);w->bust=who?who[0x30]:-1;w->her=tHerId>=0&&who==person(tHerId);w->ask=ask!=0;
    if(w->her){t->tier=who[0x2a];t->pose=k==TL_GIFT?TP_GIFT:t->pose==TP_GIFT?TP_GIFT:t->tier>1&&t->more?TP_TALK:TP_POUR;}
    if(ask){t->asking=k==TL_MORE?2:k==TL_GIVE?3:1;int yes=logbook_tavern(t)==TV_YES;t->asking=0;atomic_store(&lbOpen,1);*r=!yes;if(k==TL_MORE&&yes)t->more=1;LOG("[酒馆] 答%s",yes?"是":"否");}
    return 1;
}
static void tDeed(int k,int shown,int64_t pay,const char *why){LBTavern *t=&tavern;t->shown[k]=shown;t->pay[k]=pay;t->on[k]=!why;cp(t->why[k],96,why?why:"");}
static int roomOf(int town){static const uint8_t room[]={0,0,0,0,1,1,1,2,2,2,3,3,2,4,5,5,6,7,8,9,9};int c=CALL(uint8_t*,0x179480,int)(hpLike(town))[0x39];return c<21?room[c]:1;}   // 这座城用哪一地的场景
static void tavernRead(const LBMenu *m){
    LBTavern *t=&tavern;int town=CALL(int,0x14ef40,void)(),plan=0;uint8_t *y=YARD,*f=FLEET(meFleet());lb_read();cp(t->town,48,townName(town));int64_t gold=lb.gold;
    {uint8_t *k=hpKeep(y,4);t->keeper=k?k[0x30]:-1;cp(t->keeperName,64,k?VT(const char*,k,8,void*)(k):"");}
    t->room=roomOf(town);
    t->rich=tHall[0x10];t->treated=tHall[0x11];t->crew=CALL(int,0x51810,void*)(f);t->need=CALL(int,0x51a20,void*)(f);t->cap=CALL(int,0x51c10,void*)(f);
    uint8_t *g=CALL(uint8_t*,0x5660,int)(town);tHerId=g?g[0]:-1;t->her=-1;if(g){uint8_t *w=person(tHerId),*o=ITEM(g[2]);t->gift=g[2];cp(t->giftName,48,(const char*)o+0x10);t->her=w[0x30];t->tier=w[0x2a];cp(t->herName,64,VT(const char*,w,8,void*)(w));}
    int no=noOne(),a=CALL(int,0xf32e0,void*,int)(POSTS,2);t->mate=-1;if(a!=no){t->mate=person(a)[0x30];cp(t->mateName,64,VT(const char*,person(a),8,void*)(person(a)));}
    int64_t cup=t->rich?10:5,her=t->rich?20:10,grow=CALL(int,0x146c80,void*,int)(y,0);for(int i=0;i<m->n;i++)if(m->item[i].id==3)plan=m->item[i].on;
    tDeed(TV_DRINK,1,cup,gold<cup?"钱不够":NULL);tDeed(TV_HER,t->her>=0,cup+her,gold-cup<20?"钱不够":NULL);t->cup=her;
    tDeed(TV_TREAT,1,grow/25+100,gold<grow/25+100?"钱不够":NULL);tDeed(TV_CREW,1,grow/5+500,t->crew>=t->cap?"船上已经满员":gold<grow/5+500?"钱不够":NULL);
    tDeed(TV_PLOT,1,1000,plan?NULL:a==no?"船队里没有参谋":gold<1000?"至少要带一千枚金币":"眼下没有合适的计策");
}
#include "../../play/tavern/door.h"
#include "../../play/casino/door.h"
static int tavernMenu(LBMenu *m){                         // 原函数 9c140 弹的菜单：0 喝一杯 1 请喝酒 2 募集水手 3 拟定计划 4 离开
    LBTavern *t=&tavern;static int64_t had;if(!t->fresh)had=lb.gold;tavernRead(m);if(!t->fresh)LOG("[酒馆] 动作 %d：钱 %lld → %lld，水手 %d，交情 %d",t->act,(long long)had,(long long)lb.gold,t->crew,t->tier);
    if(t->fresh)lampHint(t);
    int go;for(;;){loveRow(t);casinoRow(t);counterOn();go=logbook_tavern(t);counterOff();if(go!=TV_LOVE&&go!=TV_CASINO)break;t->act=go;t->fresh=0;if(go==TV_LOVE)loveTalk();else{casino_sit(casinoHere());tavernRead(m);atomic_store(&lbOpen,1);}if(!running())return 4;}   // 爱情线、赌桌自己演，不惊动原程序
    atomic_store(&lbOpen,1);t->fresh=0;t->from=t->nSaid;t->pose=0;t->more=0;if(!running())return 4;
    static const int id[]={0,0,1,2,3};return go<TV_ACTS?id[t->act=go]:4;
}
static int tavernPick(LBMenu *m){int r=hOn?logbook_hall_pick(&hall,m):logbook_tavern_pick(&tavern,m);atomic_store(&lbOpen,1);return r;}
static int (*oldFoe)(int*,int,unsigned),(*oldPort)(int*,int,unsigned);   // 拟计划要挑势力、挑城市，原来各弹一张老名单；返回的是第几个
static int tNames(const char *title,int *ids,int n,int port){
    static LBMenu m;memset(&m,0,sizeof m);m.title=title;m.cancel=-1;m.n=n<64?n:64;
    for(int i=0;i<m.n;i++){m.item[i].id=i;m.item[i].on=1;cp(m.item[i].text,128,port?townName(ids[i]):CALL(const char*,0x657c0,void*)(HOUSE(ids[i])));}
    int r=n>0?tavernPick(&m):-1;LOG("[挑选] %s 共 %d 选 %d",title,n,r);return r;
}
static int foePick(int *ids,int n,unsigned f){return (tOn||hOn)&&!yPass?tNames(hOn?"给哪一家":"对付哪一家",ids,n,0):oldFoe(ids,n,f);}   // 原函数 117850
static int portPick(int *ids,int n,unsigned f){return (tOn||hOn)&&!yPass?tNames("哪座城市",ids,n,1):oldPort(ids,n,f);}    // 原函数 1174a0
static void tavernIn(void *self,void *scene){             // 原函数 9c4b0
    LBTavern *t=&tavern;memset(t,0,sizeof *t);t->fresh=1;t->act=-1;t->keeper=t->her=t->mate=-1;tHall=self;tHerId=-1;{uint8_t *g=CALL(uint8_t*,0x5660,int)(CALL(int,0x14ef40,void)());if(g)tHerId=g[0];}
    if(love_on()){const LoveNow w=loveNow(LP_TAVERN);love_visit(&w);}
    tLearn();tOn=1;oldTavern(self,scene);tOn=0;atomic_store(&lbOpen,0);
}
