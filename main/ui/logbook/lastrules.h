// 拿走麾下最后一座城的占有率以前，先问一声（作者 2026-12-30）：一座城都不剩，原函数 6abe0 当场叫他们散伙，请不回来；只剩一座、钱又不到一千，也多半散。由 bridge.c 引入，跟在 grantrules.h 后面。
// 玩家动手的路都从两个原函数过，就拦在这两处：1454c0 加减份额（卖流行货、军事投资、合约、推荐信、送礼、广场推销、公会谢礼、放谣言、收买经纪人），145970 攻下港口。海战不用拦：对麾下一开战，原程序当场就不算他是麾下了。
// 份额会变成怎样不另写算法：叫原函数在那六个字节上算一遍再放回去（同 courtrules.h 的 shareRead）。
// 派出去的船队自己做买卖、自己攻港（都在 5f1d0 走日子里头）没人可问：就不碰那最后一座。剧情里写死的照演，别家抢他们的也不管。
#pragma once
static int lastTown,lastHouse=-1,lastDay;                   // 刚答过“照样拿”的：同一天、同一座城、同一家不再问第二遍
static int townsOf(int h){return CALL(int,0x149b20,void*,unsigned,int)(CALL(void*,0x177c60,void)(),h,8);}
static int doomed(int h,int left){return !left||(left==1&&*(int64_t*)(HOUSE(h)+0x10)<1000);}
static int fellow(void){return CALL(int,0xf33e0,void*,int)(POSTS,3)&255;}      // 账上的事，会计师来说；没人在这个岗上，原函数给一个水手
static int lastAsk(int h,int t,int left,int fight){         // 1 照样拿
    const int today=*(int*)(W(0)+0x10)/48;if(lastHouse==h&&lastTown==t&&lastDay==today)return 1;
    if(under(0x5f1d0,0x61ad0)){LOG("[散伙] 派出去的船队在 %d 号城，第 %d 家的最后一点占有率不碰",t,h);return 0;}
    char a[64],b[48],u[400];houseCalled(h,a,sizeof a);utf8(b,sizeof b,townName(t));uint8_t *p=person(fellow());LBSay q={.bust=p[0x30]};cp(q.who,64,CALL(const char*,0xe3ed0,void*)(p));
    if(left)snprintf(u,sizeof u,"%s丢了%s，就只剩一座城，账上也没钱了，多半要散伙，请不回来。",a,b);
    else if(fight)snprintf(u,sizeof u,"这一仗打赢，%s连%s也保不住，一座城都不剩，就散伙了，请不回来。",a,b);
    else snprintf(u,sizeof u,"%s只剩%s这一座城了。再拿走，他们就散伙了，请不回来。",a,b);
    gbk(q.text,sizeof q.text,u);LBMenu m={.talk=1,.side=-1,.at=0,.cancel=0,.n=2};for(int i=0;i<2;i++){m.item[i].id=i;m.item[i].on=1;gbk(m.item[i].text,128,i?"照样拿":"算了");}
    LOG("[散伙问] %s",u);const int on=atomic_load(&lbOpen);int got=0;logbook_say(&q,omenAsk,&m,&got);atomic_store(&lbOpen,on);LOG("[散伙] %d 号城，第 %d 家，还剩 %d 座：%s",t,h,left,got==1?"照样拿":"算了");
    if(got!=1)return 0;lastHouse=h;lastTown=t;lastDay=today;return 1;
}
static int lastSafe(uint8_t *y,unsigned who,int n,int w3,int w4){     // 给 who 加减 n 之前问：1 能办
    const int t=(int)((y-TOWN(0))/0x88);uint8_t was[6],now[6],*at=y+0x18;memcpy(was,at,6);
    if(n>0)CALL(int64_t,0x144350,void*,unsigned,int,int,int)(y,who,n,w3,w4);else CALL(int64_t,0x1452f0,void*,unsigned,int)(y,who,-n);
    int gone[3],left[3],k=0;for(int j=0;j<3;j++){const int h=was[j*2];if(h!=0x1a&&vassal(h)&&was[j*2+1]&&!SHARE(t,h)){left[k]=townsOf(h);if(doomed(h,left[k]))gone[k++]=h;}}
    memcpy(now,at,6);memcpy(at,was,6);for(int i=0;i<k;i++)if(!lastAsk(gone[i],t,left[i],0))return 0;return 1;
}
static uint8_t *plot;static void (*oldPlot)(void*);static void plotRun(void *e){plot=e;oldPlot(e);plot=NULL;}      // 10cf10：一条计划到了日子。+8 哪一种，+9 谁出的主意，+b 对付谁，+c 哪座城
static int lastNo;                                          // 刚答了“算了”：人家谢礼里那句“给你点占有率”不说
static int (*oldShare)(uint8_t*,unsigned,int,int,int);
static int shareMove(uint8_t *y,unsigned h,int n,int w3,int w4){
    const unsigned me=meHouse();const int mine=(h==me&&n>0)||(n<0&&plot&&plot[9]==me&&vassal(h));
    lastNo=0;if(mine&&!under(0x4adc0,0x4c1f0)&&!lastSafe(y,h,n,w3,w4)){lastNo=1;return 0;}return oldShare(y,h,n,w3,w4);
}
static int (*oldTaken)(uint8_t*,unsigned);
static int portTaken(uint8_t *y,unsigned h){                // 攻下港口：城里每一家掉十二点（几家平摊），攻下的添十点
    if(h==(unsigned)meHouse()){const int t=(int)((y-TOWN(0))/0x88);int c=0;for(int j=0;j<3;j++)c+=y[0x18+j*2]!=0x1a;
        for(int j=0;j<3;j++){const int k=y[0x18+j*2];if(k!=0x1a&&vassal(k)&&y[0x19+j*2]<=12/c){const int left=townsOf(k)-1;if(doomed(k,left)&&!lastAsk(k,t,left,1))return 0;}}}
    return oldTaken(y,h);
}
// 这几处是先扣东西再加份额，得在扣之前问：交推荐信（a7b40），送礼和广场推销答了“是”的那一刻（a7fec、a800c、ab5dc、ab6ac），给经纪人付钱那一问（10cc34）
static void (*oldLetter)(void*);
static void letterIn(void *s){uint8_t *y=CALL(uint8_t*,0x14f030,void)();const int t=(int)((y-TOWN(0))/0x88),k=CALL(int,0xf6830,void*)(W(0xbfb0+0x3530));if(!lastSafe(y,meHouse(),!SHARE(t,meHouse())?1:k==1?10:5,1,1))return;oldLetter(s);}
static int offerAsk(int post,void *fmt,const char *a,const char *b){
    const int gift=under(0xa7f00,0xa8580);if(!(CALL(int,0x904c0,int,void*,const char*,const char*)(post,fmt,a,b)&255))return 0;return lastSafe(CALL(uint8_t*,0x14f030,void)(),meHouse(),gift?2:1,1,!gift);
}
static int bribeAsk(int msg){                              // 收买：最多抢六点。先说清后果，答“算了”就等于不付钱
    if(plot&&plot[9]==meHouse()&&plot[0xc]<97&&vassal(plot[0xb])&&!lastSafe(TOWN(plot[0xc]),plot[0xb],-6,0,1))return 0;return CALL(int,0x8f780,int)(msg);
}
static void shareThanks(void *who,int msg){if(lastNo)lastNo=0;else CALL(void,0x8fb60,void*,int)(who,msg);}      // a2f94：求官员给份额，办成办不成各一句
