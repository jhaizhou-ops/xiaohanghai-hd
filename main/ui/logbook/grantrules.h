// 把自家的占有率分给麾下（作者 2026-12-30 点头：威压以后海上只剩自己，没意思）。由 bridge.c 引入，跟在 duerules.h 后面。
// 原版没有这道手续，但份额一进一出是现成的一个函数 1454c0（城、哪家、加减几成、w3 1 是谁家的都抢 0 只抢交战的、w4 1 守城的船队挡得住）：
// 排位、势力值、根据地搬家、一座城都不剩就散伙，全是它往下办。这里只先减自家、再加给他，中间空出来的正好够他拿。
#pragma once
#define SHARE(t,h) (CALL(int,0x144270,void*,int)(TOWN(t),h)&255)
#define MOVE(t,h,n) CALL(int,0x1454c0,void*,unsigned,int,int,int)(TOWN(t),h,n,0,1)
// 自家至少留一成（GRANT_KEEP）：城里的店、停船、自动航行照旧用得
static int vassal(int h){return h!=meHouse()&&h<LB_HOUSES&&(VT(int,HOUSE(h),4,void*)(HOUSE(h))&255)&&(CALL(int,0x66670,void*)(HOUSE(h))&255)==meHouse();}
static int grantRoom(int h,int t){                         // 这座城最多能分给他几成（百分之几），0 分不了：自家没有多的，或者城里已经站着三家
    const uint8_t *y=TOWN(t);const int own=SHARE(t,meHouse()),his=SHARE(t,h);int full=1;for(int k=0;k<3;k++)full&=y[0x18+k*2]!=0x1a;return own<=GRANT_KEEP||(full&&!his)?0:own-GRANT_KEEP;
}
static int grantShare(int h,int t,int n){                  // 真给，返回他到手几成
    if(!vassal(h)||n<=0||n>grantRoom(h,t))return 0;const int was=SHARE(t,h),own=SHARE(t,meHouse());if(!(MOVE(t,meHouse(),-n)&255))return 0;MOVE(t,h,n);const int got=SHARE(t,h)-was;if(got<n)MOVE(t,meHouse(),n-got);
    LOG("[分给麾下] %d 号城给第 %d 家 %d：自家 %d→%d，他 %d→%d",t,h,n,own,SHARE(t,meHouse()),was,SHARE(t,h));saveSoon=1;return got;
}
static void houseCalled(int h,char *to,size_t n){          // 没打过交道的，原函数只给一个问号
    utf8(to,n,CALL(const char*,0x657c0,void*)(HOUSE(h)));const int base=CALL(int,0x664d0,void*)(HOUSE(h))&255;if(!strcmp(to,"？")&&base<97){char b[48];utf8(b,sizeof b,townName(base));snprintf(to,n,"%s的商会",b);}
}
static LBGrant grantPage;
static void grantRead(int h){
    LBGrant *g=&grantPage;memset(g,0,sizeof *g);g->house=h;char u[64];houseCalled(h,u,sizeof u);gbk(g->name,64,u);
    cp(g->mine,64,CALL(const char*,0x657c0,void*)(HOUSE(meHouse())));
    for(int t=0;t<97;t++){const int his=SHARE(t,h),most=grantRoom(h,t);g->towns+=his>0;if(most<GRANT_STEP)continue;LBGrantTown q={.at=spotTown(t),.own=SHARE(t,meHouse()),.his=his,.most=most};if(q.own>=100)q.due=*(uint16_t*)(TOWN(t)+0x1e)/10;
        int at=g->n++;while(at>0&&!g->c[at-1].his&&(his||(q.at.area==ch.start&&g->c[at-1].at.area!=ch.start)))g->c[at]=g->c[at-1],at--;g->c[at]=q;}      // 他们已经站着脚的排前头，接着是船队在的这片海
}
void lb_grant(int h){                                       // 航线图“商会地盘”里选中一家麾下，点“分占有率”
    if(!vassal(h))return;const int on=atomic_load(&lbOpen);int t,n;for(lb_read(),lb_chart_read(),grantRead(h);running()&&logbook_grant(&grantPage,&t,&n);grantRead(h))grantShare(h,t,n);atomic_store(&lbOpen,on);
}
