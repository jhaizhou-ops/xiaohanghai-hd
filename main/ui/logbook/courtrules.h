// 王宫、总督府的规则一侧，由 bridge.c 引入。原函数 a8ae0 照走：谁该准、扣钱、过日子、份额归谁全是它；只换掉它弹菜单、弹对话框、
// 弹投资窗和宝物窗的地方：页里已经定好几袋钱、哪一件，它问到时照着答，别的问话一律交给玩家。
LBCourt court;
static int pGive;static void (*oldCourt)(void*,void*);
static const short pMute[]={0x553,0x55a,0x55f},pPay=0x55c,pNo[]={0x548,0x549,0x54a,0x54c,0x54e,0x554,0x557,0x558,0x564},pGrant[]={0x555,0x556,0x559,0x563,0x565,0x566,0x574},pGlad[]={0x55b,0x55d,0x55e,0x573};
enum{PL_MUTE,PL_PAY,PL_NO,PL_GRANT,PL_GLAD,PL_KINDS};
static struct{int kind;char s[200];}pLine[24];static int pLines;
static void pLearnOne(const short *a,int n,int kind){for(int i=0;i<n;i++){pLine[pLines].kind=kind;cp(pLine[pLines++].s,200,CALL(const char*,0x8e9c0,int)(a[i]));}}
static void pLearn(void){pLines=0;pLearnOne(pMute,3,PL_MUTE);pLearnOne(&pPay,1,PL_PAY);pLearnOne(pNo,9,PL_NO);pLearnOne(pGrant,7,PL_GRANT);pLearnOne(pGlad,4,PL_GLAD);}
static int courtTalk(int64_t ask,uint8_t *who,const char *fmt,void *args,int *r){   // 返回 1：这句话在殿上说完了
    if(!pOn||yPass)return 0;int k=-1;for(int i=0;i<pLines;i++)if(!strcmp(fmt,pLine[i].s))k=pLine[i].kind;
    uint64_t va[4];memcpy(va,args,32);CALL(int,0x2b6cb0,char*,const char*,void*)(AT(char*,0x376f9a2),fmt,va);CALL(void,0x90d30,char*,const char*,void*)(AT(char*,0x376f881),AT(const char*,0x376f9a2),who);
    const char *s=AT(const char*,0x376f881);LOG("[王宫] %s：%s",ask?"问":"说",s);LBCourt *c=&court;*r=0;lb_read();if(k==PL_MUTE)return 1;
    if(k==PL_NO)c->pose=CP_NO;if(k==PL_GRANT)c->pose=c->act==CT_ARMS&&!c->mine?CP_SIT:CP_GRANT;if(k==PL_GLAD)c->pose=CP_GLAD;
    if(ask&&((k==PL_PAY&&c->act==CT_SHOW)||c->act==CT_GIFT))return 1;
    if(c->nSaid==LB_SAID){memmove(c->said,c->said+1,sizeof *c->said*(LB_SAID-1));c->nSaid--;if(c->from)c->from--;}
    int face=who?who[0x30]:-1;who=mingLord(who,&face);LBWord *w=&c->said[c->nSaid++];memset(w,0,sizeof *w);cp(w->who,64,who?VT(const char*,who,8,void*)(who):"");cp(w->say,512,s);w->bust=face;w->ask=ask!=0;
    if(ask){c->asking=1;int yes=logbook_court(c)==CT_YES;c->asking=0;atomic_store(&lbOpen,1);*r=!yes;LOG("[王宫] 答%s",yes?"是":"否");}
    return 1;
}
static void pDeed(int k,int shown,int64_t pay,const char *why){LBCourt *c=&court;c->shown[k]=shown;c->pay[k]=pay;c->on[k]=!why;cp(c->why[k],96,why?why:"");}
static int pList(int lent,LBItem *to){static int ids[256];int n=CALL(int,0x8cd50,int*,int,int)(ids,lent,0x62);CALL(void,0x80c80,int*,int*)(ids,&n);CALL(void,0x80d50,int*,int*)(ids,&n);int m=0;for(int i=0;i<n&&m<LB_SHOWN;i++)if(ids[i]>=0&&ids[i]<NOITEM)readItem(&to[m++],ids[i]);return m;}
static void shareRead(LBCourt *c){                        // 这座城归谁；交易所投资时也要写
    int me=meHouse();uint8_t *y=YARD;lb_town(CALL(int,0x14ef40,void)(),&c->t);c->full=CALL(int,0x143410,void*)(y)&255;c->free=100;c->parties=0;
    for(int k=0;k<3;k++){uint8_t *s=CALL(uint8_t*,0x146c60,void*,unsigned)(y,k);if(!s)continue;c->free-=s[1];c->parties++;}
    c->mine=CALL(int,0x144270,void*,int)(y,me);if(c->free<0)c->free=0;c->shut=c->parties==3||!c->free;c->rebate=gemPct(GEM_BROTHERS);
    // 投几袋会怎样：先占空着的；空的占完了，正在交战、在这儿有份额的那几家，一袋少百分之一，几家平摊。没交战的、同盟的一点不动；本据地在这座城的要留底（他有几支船队就留百分之几）。
    // 直接叫原函数 144350 在那六个字节上算一遍，再放回去，不另写一份算法
    uint8_t was[6],*at=y+0x18;memcpy(was,at,6);for(int n=1;n<=20;n++){CALL(int64_t,0x144350,void*,unsigned,int,int,int)(y,me,n,0,1);c->get[n]=(CALL(int,0x144270,void*,int)(y,me)&255)-c->mine;for(int k=0;k<3;k++)c->cut[n][k]=was[k*2]==0x1a||was[k*2]==me?0:was[k*2+1]-(CALL(int,0x144270,void*,int)(y,was[k*2])&255);memcpy(at,was,6);}
}
#include "../../play/landmark/wonder.h"
static void courtRead(const LBMenu *m){
    LBCourt *c=&court;int town=CALL(int,0x14ef40,void)(),me=meHouse();uint8_t *y=YARD,*house=HOUSE(me);lb_read();int64_t gold=lb.gold;cp(c->town,48,townName(town));
    c->mayor=*(int*)(*AT(uint8_t**,0x549698)+0x18)==7;static const uint8_t king[]={0,0,0,0,1,1,1,2,3,3,4,4,3,5,6,6,7,8,9,10,10},mayor[]={11,11,11,11,12,12,12,12,13,13,14,14,13,15,16,16,17,18,19,20,20};
    int cul=CALL(uint8_t*,0x179480,int)(town)[0x39];if(cul>20)cul=4;c->room=c->mayor?mayor[cul]:king[cul];
    c->ming=cul==16||cul==17;{int face;uint8_t *k=mingLord(CALL(uint8_t*,0x1495d0,void*,int)(y,c->mayor?7:6),&face);cp(c->lordName,64,k?VT(const char*,k,8,void*)(k):"");}
    shareRead(c);
    int64_t sign=(CALL(int,0x146c80,void*,int)(y,0)+CALL(int,0x146c80,void*,int)(y,1))/4,arms=CALL(int,0x146c90,void*,int)(y,1);if(!*(int*)(*AT(uint8_t**,0x549698)+0x7c))arms=arms*8<10?1:arms*8/10;
    c->letter=CALL(int,0xf6830,void*)(W(0xbfb0+0x3530));if(c->letter>1)c->letter=-1;   // 0 介绍信 1 推荐信 -1 没有
    c->home=CALL(int,0x664d0,void*)(house)==town;c->nLent=c->home?pList(1,c->it):0;c->n=c->nLent+(c->home?pList(0,c->it+c->nLent):0);if(c->at>=c->n)c->at=c->n?c->n-1:0;
    pDeed(CT_SIGN,!c->mine,sign,gold<sign?"钱不够":NULL);      // 签不签得了是 c->shut，照原函数 a7290：已经有三家，或份额加起来满了，就不签
    pDeed(CT_ARMS,1,arms,gold<arms?"钱不够":NULL);pDeed(CT_LETTER,1,0,c->letter<0?"手上没有交易所开的信":NULL);
    pDeed(CT_SHOW,1,0,!c->home?"只有自己的本据地才收":c->n?NULL:"手上没有能陈列的宝物");
    int gift=0;for(int i=0;i<m->n;i++)if(m->item[i].id==6)gift=m->item[i].on;pDeed(CT_GIFT,gift,0,NULL);
    if(gift){uint8_t *g=W(0x1df80)+CALL(uint8_t*,0x177d40,void)()[0x1d90]*0x48;cp(c->gift,64,VT(const char*,g,2,void*)(g));}
    wonderRead(c,town);
}
static int courtMenu(LBMenu *m){                          // 原函数 a8580 弹的菜单：0 合约 1 军事投资 2 推荐信 3 介绍信 4 借出 5 收回 6 送礼 7 离开
    LBCourt *c=&court;static int64_t had;c->was=c->mine;courtRead(m);if(!c->fresh){c->gain=c->mine-c->was;c->paid=had-lb.gold;if(c->act==CT_ARMS&&!c->gain)c->pose=CP_SIT;LOG("[王宫] 动作 %d：钱 %lld → %lld，份额 %d → %d，空 %d，宝物 %d 陈列 %d",c->act,(long long)had,(long long)lb.gold,c->was,c->mine,c->free,c->n,c->nLent);}
    int go;while((counterOn(),go=logbook_court(c),counterOff(),go)==CT_WONDER&&running()){atomic_store(&lbOpen,1);c->fresh=0;c->act=go;c->gain=0;wonderAct(c);lb_read();const int pose=c->pose;c->was=c->mine;courtRead(m);c->pose=pose;}      // 奇观的事自己办，不惊动原程序
    atomic_store(&lbOpen,1);c->fresh=0;c->from=c->nSaid;c->pose=0;c->gain=0;had=lb.gold;if(!running()||go>=CT_ACTS)return 7;c->act=go;pGive=0;
    if(go==CT_LETTER)return c->letter?2:3;if(go==CT_SHOW){pGive=1;return c->at<c->nLent?5:4;}return go==CT_SIGN?0:go==CT_ARMS?1:6;
}
static int courtItem(void){int r=pGive&&court.at<court.n?court.it[court.at].id:NOITEM;pGive=0;return r;}   // 原函数办完一件会接着问下一件，回答「没有了」
static int64_t courtPurse(int64_t unit,int64_t max){int64_t n=max/unit;if(n>court.bags)n=court.bags;LOG("[王宫] %lld 袋 × %lld",(long long)n,(long long)unit);return n*unit;}
static void courtIn(void *self,void *scene){              // 原函数 a8ae0
    LBCourt *c=&court;memset(c,0,sizeof *c);c->fresh=1;c->act=-1;c->bags=1;pLearn();pOn=1;oldCourt(self,scene);pOn=0;atomic_store(&lbOpen,0);
}
