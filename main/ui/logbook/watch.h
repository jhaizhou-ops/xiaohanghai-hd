#include <sys/mman.h>
// 海上值班。高清海面每走半小时叫醒这边一次，由原程序自己走日子、掷骰、说话：粮水疲劳、随机事件、村庄、遇见别的舰队、探索。
// 判断、数值、台词全用原函数，次序照原版海上主循环 cdd00。原来的场景对象没有了，给一个空的顶上；只有开战这一步换成把对手交给高清海面。
extern _Atomic int lbGlass;                                // 0 平常 1 底子透明，睡着 2 值班中，画出来的都给海面看
static uint64_t wScene[0x80],wView[0x40],wPaint[0x40];static void *wNone[64];static uint64_t wNothing(void){return 0;}
static int rosterSaid;static int wFort,wForts[3]={-1},wLeave,wLeaveTo;
static int wFoe=-1,wNow,wBeast,wDock=-1,wState=0x1b;static _Alignas(16) uint8_t wBrush[32];static int wPort=-1;
static void *stageAt(void){return *AT(uint8_t**,0x549698);}
enum{WHALE=62,GHOST_HULL=6};                               // 第 62 支不是船队，是怪物；幽灵船借 6 号大型西班牙方形帆船的样子
#define STAGE(o) (*(int*)((uint8_t*)stageAt()+(o)))
static int eventNow(void){return CALL(int,0xf27c0,void*)(POSTS);}
static int eventFrom(void){return CALL(int,0xf27d0,void*)(POSTS);}
static const char *omenName(int e){return CALL(const char*,0xf0950,int,const char*)(e,"");}      // 原版侧栏上的叫法
static void say(int post,int line,const char *a,const char *b){CALL(void,0x902e0,int,void*,const char*,const char*)(post,*AT(void**,line),a,b);}
static void glassOn(void){                                 // 原程序的底图抽掉，之后只剩它自己画的东西
    if(atomic_load(&lbGlass))return;for(int i=0;i<64;i++)wNone[i]=(void*)wNothing;
    wScene[0]=wPaint[0]=wView[0]=(uint64_t)wNone;wScene[0xb0/8]=(uint64_t)wView;wView[0xd8/8]=(uint64_t)wPaint;*(int*)((uint8_t*)wScene+0xa4)=0x19;
    CALL(void,0x8240,void*,int,int,uint32_t)(wBrush,0,1,0xffff00ff);CALL(void,0x8720,void*,void*)(*AT(void**,0x5496e8),wBrush);atomic_store(&lbGlass,1);for(int i=0;i<4;i++)lb_pump();
}
static void strayBerths(void);
static void glassOff(void){if(!atomic_load(&lbGlass))return;for(int k=1;k<4;k++)if(FORCE[0x3a40+k*4]!=0x46)CALL(void,0x62150,void*,unsigned)(FORCE,k);CALL(void,0x8890,void*)(*AT(void**,0x5496e8));atomic_store(&lbGlass,0);}
static int carries(uint8_t *q,int figure){for(int k=0;k<5;k++){int id=q[0x20+k*0x10];if(id!=NOSHIP&&VT(int,SHIP(id),10,void*)(SHIP(id))==figure)return 1;}return 0;}
// 原函数 d8b10：开战。原版在这里先演「开战前」的剧情，再报一句敌情；仗由高清海面打，这边记下对手。
static int fight(void *o,unsigned foe,unsigned me,int64_t *hail){
    if(STAGE(0x14)!=1)CALL(void,0x107a60,void*,unsigned)(o,foe);int on=      // 剧情说好的仗不再翻「开战前」（d8c14）
        STAGE(0x14)==1,put=STAGE(0x10);scTale=((uint8_t*)stageAt())[0x28];if(!on&&(STAGE(0x14)||STAGE(0x18)))CALL(void,0x107ab0,void*,int,int)(o,0,5);
    if(put!=2)STAGE(0x10)=STAGE(0x14)=STAGE(0x18)=0;if(!on)return 0;
    if(hail)CALL(void,0x902e0,int,int64_t,int64_t,int64_t)(7,hail[0],hail[1],hail[2]);
    int ids[64],n=CALL(int,0xf2840,void*,int,int*)(POSTS,2,ids);for(int i=0;i<n&&i<64;i++)CALL(void,0xe56f0,void*,int64_t,int64_t,int)(person(ids[i]),5,5,1);
    if(foe!=0x46)strayBerths();
    if(foe!=0x46)for(int i=0;i<0x45;i++){                 // 附近有同一家商会的另一支船队，就赶来助战，只来一支
        uint8_t *q=FLEET(i),*own=FLEET(meFleet());if(!(VT(int,q,4,void*)(q)&255)||(CALL(int,0x4d1f0,void*)(q)&255)||!(CALL(int,0x4d240,void*)(q)&255)||q[0x7a]==6)continue;
        int64_t a[2]={*(int64_t*)(own+0x68),*(int64_t*)(own+0x70)},b[2]={*(int64_t*)(q+0x68),*(int64_t*)(q+0x70)};if(CALL(int,0x8be70,void*,void*,void*)(a,b,0)||!(CALL(int,0x624d0,void*,unsigned,unsigned,int)(FORCE,i,1,0)&255))continue;
        void *p=CALL(void*,0x4cf50,void*)(q);say(1,0x54a760,VT(const char*,p,8,void*)(p),0);break;}
    if(foe==0x46)wFort=1;else if(foe==WHALE&&FLEET(foe)[0x20]-0xcau<4)wBeast=FLEET(foe)[0x20];else wFoe=(int)foe;      // 第 62 支不是船队，是怪物：旗舰那一格 ca 怪鱼 cb 大王乌贼 cc 大鲨鱼 cd 白鲸 ce 幽灵船
    int grim=0;for(int i=0;i<4;i++)if(FORCE[0x3a40+i*4]<0x45&&FORCE[0x3a41+i*4]<2)grim|=carries(FLEET(FORCE[0x3a40+i*4]),10);      // 怪鱼像：敌方各队提督当场「混乱」（d8f04）；掉人和起逃意在海面那边
    if(grim)for(int i=1;i<4;i++){int k=FORCE[0x3a40+i*4];if(k<0x45&&(FORCE[0x3a41+i*4]&0xfe)==2){void *p=CALL(void*,0x4cf50,void*)(FLEET(k));if(p)CALL(void,0xe5fa0,void*,int)(p,5);}}
    return 1;
}
// 敌对商会的港口。原函数 dccc0 每走一格找最近的敌港，进了射程就开炮；这里只把是哪一座、武装多少、守军多硬气报给海面，
// 高清海面的岸炮台离船多远由它自己量，够得着了递 what 6 过来，才照原样说话、开战。硬气的那条式子在 d5280：每掉一成掷一次，掷中就投降
#define PORT(i) (CALL(uint8_t*,0x177c60,void)()+(i)*0x88+8)
static int hostile(int i){uint8_t *o=PORT(i);if(!(VT(int,o,4,void*)(o)&255)||!(CALL(int,0x143410,void*)(o)&255))return 0;
    int h=CALL(int,0x143a70,void*)(o)&255,me=CALL(int,0x4d2d0,void*)(FLEET(meFleet()));return h!=0x1a&&h!=me&&CALL(int,0x667f0,void*,int)(ledgerHouse(h),me)==2;}
typedef struct{int64_t x,y;}WAt;
static void fortOut(int i){wForts[0]=i;wForts[1]=CALL(int,0x146c80,void*,int)(PORT(i),1)&0xffff;wForts[2]=(CALL(int,0xf3750,void*,int,int,int)(POSTS,1,7,0)+CALL(int,0xf3750,void*,int,int,int)(POSTS,0,7,0))/20;}
static void portFight(void *o){                            // 顶掉 dccc0
    int best=-1;int64_t least=(int64_t)400*400;uint8_t *own=FLEET(meFleet());wForts[0]=-1;
    for(int i=0;i<97;i++){uint8_t *p=PORT(i);WAt at=VT(WAt,p,8,void*)(p);int64_t dx=(at.x-*(int64_t*)(own+0x68)+60000)%40000-20000,dy=at.y-*(int64_t*)(own+0x70),d=dx*dx+dy*dy;if(d<least&&hostile(i))least=d,best=i;}
    if(best>=0)fortOut(best);
}
static void besiege(int port){                             // 进了射程
    uint8_t *p=PORT(port);wFort=0;if(!hostile(port)||!(CALL(int,0x146c80,void*,int)(p,1)&0xffff))return;
    say(1,0x54a868,VT(char*,p,2,void*)(p),0);fight(wScene,0x46,meFleet(),0);
}
// 战后的剧情认对手：第几支、哪家商会、谁带队、是不是怪物（stage 的 +18、+1c、+20、+24，原函数 1077f0 开战时填）。仗在海面上打，隔了一班才报回来，那几格早还原了，
// 所以要照对手再填一遍，而且赶在除名之前。2026-12-27 以前没填，凡是认商会、认提督的战后剧情一段都不演
static void against(int foe){_Alignas(16) uint8_t d[0x40]={0};CALL(void,0x1077f0,void*,int)(d,foe);memcpy((uint8_t*)stageAt()+0x10,d+8,0x19);}
static int wreckage(int foe,int result,unsigned lost);
static void besieged(int port,int result,int left,const char *more){scTale=0;        // 打完了：原函数 147670 扣武装，dfdd0 改份额，d71e0 收尾。result 0 攻下 1 我旗舰沉没 2 脱离 3 炮台没降，守港船队的旗舰先没了：也算赢，份额不动（d5280 走 d9b80）
// 港口的“主人”（143a70）是独占十成份额的商会；攻下一回，原程序是对方掉十二点、我添十点，不是整座易主
    uint8_t *p=PORT(port);int was=CALL(int,0x146c80,void*,int)(p,1)&0xffff,mine=CALL(int,0x4d2d0,void*)(FLEET(meFleet()));
    if(left<was)CALL(void,0x147670,void*,int)(p,left-was);
    if(!result){say(1,0x54a8c8,VT(char*,p,2,void*)(p),0);CALL(int,0x145970,void*,int)(p,mine);}
    int id,how;unsigned lost;const char *l=strstr(more,"guard ");      // 出来守港的那支
    if(l&&sscanf(l,"guard %d %d %x",&id,&how,&lost)==3&&id>=0&&id<0x45&&(VT(int,FLEET(id),4,void*)(FLEET(id))&255)){const int rover=CALL(int,0x4d2d0,void*)(FLEET(id))==0x1a;if(rover)against(id);const int all=wreckage(id,how,lost);if(rover)CALL(void,0x107ab0,void*,int,int)(wScene,0,how);      // 够着炮台的同时撞上海盗，两仗并一仗打：剧本里讨伐的那位也要认得出来（原函数 d5280 走 d9b80）
        LOG("[当值] 守港船队 %d，结果 %d，敌失 %x，%s",id,how,lost,all?"没了":"还在");}
    against(0x46);CALL(void,0x107ab0,void*,int,int)(wScene,0,result==3?0:result);if(STAGE(0x10)!=2&&STAGE(0x14)==1&&STAGE(0x18)<0x45)wFoe=STAGE(0x18);
    LOG("[当值] 港口 %d 打完，结果 %d，武装 %d→%d，份额 %d:%d %d:%d %d:%d",port,result,was,CALL(int,0x146c80,void*,int)(p,1)&0xffff,p[0x18],p[0x19],p[0x1a],p[0x1b],p[0x1c],p[0x1d]);
}
static void place(uint8_t *own,int64_t x,int64_t y){
    x=(x%40000+40000)%40000;y=y<0?0:y>19999?19999:y;*(int64_t*)(own+0x68)=x;*(int64_t*)(own+0x70)=y;
    if(own[0x21]!=0x15&&own[0x20]!=NOSHIP){uint8_t *o=CALL(uint8_t*,0x4c9a0,void*)(own+0x18);if(o){*(int64_t*)(o+0x20)=x<<7;*(int64_t*)(o+0x28)=y<<7;}}
}
// 海面上的东西：怪气泡、龙卷风、漩涡、暗礁各是几个点，存在 177c00 那张单子里；白鲸是第 62 支船队
static uint8_t *perils(void){return CALL(uint8_t*,0x177c00,void)();}
static void coast(int shore);
// 原程序有一批函数按船在海面上的替身（4c9a0）找自己的船，找不到就不声不响地跳过：撞上东西扣耐久，探索死人，停村修船、招水手。值班时没有替身，叫它们之前摆上，完了收走。
// 替身另存一份耐久和水手，收走时才写回真船，所以不能整班都摆着：别处直接改真船，会被它盖掉
// 自家的替身只有头五格，一条船一格。佐伯开局就在海上，原程序给他的旗舰先摆了一个、登在战位 0 上；原版等他靠港的那一场来收，我们没有那一场，就一直占着。
// 换过旗舰、又有五条船时少一格，第五条摆不下，原函数往空地址写，当场崩，存下来的档读一回崩一回。所以出海时、每次摆之前，先把旧的收干净；不写回真船：那上头的耐久、水手早过时了
static int standing;                                        // 正摆着：里头再叫 standIn 的，用外头那份
static void strayCopies(void){
    uint8_t *own=FLEET(meFleet()),*t=perils();if(standing)return;int n=0;
    for(int i=0;i<5;i++)if(t[8+i*0x38+0x18]!=NOSHIP)CALL(void,0x92d50,void*)(t+8+i*0x38),n++;
    for(int k=0;k<5;k++)own[0x21+k*0x10]=0x15;
    if(FORCE[0x3a40]!=0x46)FORCE[0x3a40]=0x46,*(uint16_t*)(FORCE+0x3a41)=0x605,FORCE[0x3a43]=4;      // 同原函数 62150
    if(n)LOG("[替身] 收掉没人认的 %d 个",n);
}
// 别家的船队也一样：望得见的最多三支，登在战位 1 到 3，每支五格。格子占着、却没有登着名的船队认领，下一支满编五条船的登进来就少一格，4ddb0 往空地址写，当场崩，存下来的档走到那儿还崩（内测 某位玩家）。
// 谁漏的没查到，收掉时把格子里的船号和那一组登着谁写进日志。登着名、人已经没了的也先划掉：它的格子原函数 62150 不还，那个位子还会一直占着
static void strayBerths(void){
    uint8_t *t=perils();const int me=(int)meFleet();
    for(int j=1;j<4;j++){const int f=FORCE[0x3a40+j*4];if(f!=0x46&&(f>=0x45||!(VT(int,FLEET(f),4,void*)(FLEET(f))&255))){LOG("[替身] 第 %d 组登着 %d 号船队，已经没了，划掉",j,f);FORCE[0x3a40+j*4]=0x46;*(uint16_t*)(FORCE+0x3a41+j*4)=0x605;FORCE[0x3a43+j*4]=4;}}
    for(int f=0;f<0x45;f++)for(int k=0;k<5&&f!=me;k++){uint8_t *q=FLEET(f)+0x20+k*0x10;if(q[1]<20&&(FORCE[0x3a40+q[1]/5*4]!=f||t[8+q[1]*0x38+0x18]!=q[0]))q[1]=0x15;}      // 记着的格子早归了别人：不改掉，它散伙时会把人家的收走
    for(int i=5;i<20;i++){uint8_t *o=t+8+i*0x38;const int f=FORCE[0x3a40+i/5*4];int ok=o[0x18]==NOSHIP;for(int k=0;k<5&&!ok&&f<0x45;k++)ok=FLEET(f)[0x21+k*0x10]==i;if(!ok){LOG("[替身] 第 %d 组第 %d 格占着没人认，船 %d，这组登着 %d 号船队，收掉",i/5,i%5,o[0x18],f);CALL(void,0x92d50,void*)(o);}}
}
static int standIn(void){
    uint8_t *own=FLEET(meFleet());const int none=!standing;if(none){strayCopies();standing=1;CALL(uint64_t,0x4ddb0,void*,int)(own,0);FORCE[0x3a40]=(uint8_t)meFleet();FORCE[0x3a41]=0;}      // 战位 0 登记成我的船队、我方，同原函数 61fc0：不登记，撞上东西找管船的人就找到船队表外头去，读到空的当场崩
    for(int k=0;k<5;k++)if(own[0x20+k*0x10]!=NOSHIP&&own[0x21+k*0x10]!=0x15){uint8_t *o=CALL(uint8_t*,0x4c9a0,void*)(own+0x18+k*0x10);if(o){*(int64_t*)(o+0x20)=*(int64_t*)(own+0x68)<<7;*(int64_t*)(o+0x28)=*(int64_t*)(own+0x70)<<7;}}
    return none;
}
static void standDown(int mine){if(mine){CALL(void,0x4e270,void*)(FLEET(meFleet()));standing=0;FORCE[0x3a40]=0x46;*(uint16_t*)(FORCE+0x3a41)=0x605;}}
static void perilHit(void){                                // 原函数 d4400：撞上了照原样说话、扣耐久、死水手
    if(!perils()[0x1ccc])return;const int s=standIn();coast(0);CALL(void,0xd4400,void*)(wScene);standDown(s);
}
static void village(void){const int s=standIn();CALL(void,0xd12d0,void*)(wScene);standDown(s);}
static void eventAfter(void){                              // 原函数 cffa0 演经过，cfc00 收尾。画面归海面，这里只留话和结果
    int now=eventNow(),age=*(int*)W(0x10)-eventFrom();
    if(now!=wState){
        if(wState==2||wState==4)CALL(void,0x524f0,void*,int,int,int)(FLEET(meFleet()),10,0,1);    // 下雨接水
        if(wState==0xd){int ids[64],n=CALL(int,0xf2840,void*,int,int*)(POSTS,2,ids);for(int i=0;i<n&&i<64;i++)CALL(void,0xe56f0,void*,int64_t,int64_t,int)(person(ids[i]),0,200,1);CALL(void,0xf2810,void*)(POSTS);say(0xf,0x54a630,0,0);now=eventNow();}
        scWeather(now);LOG("[当值] 海上的事 %x→%x",wState,now);wState=now;perils()[0x1ccc]=0;}
    strayBerths();                                         // 下面的 cffa0 也会往里登
    if(now==9||now==10||now==0x19){if(!age)wBeast=now==9?0xcb:now==10?0xca:0xcc;}
    else if(now==5||now==6||now==0xb||now==0x18)CALL(uint64_t,0xcffa0,void*)(wScene);
    else if(now>=0xe&&now<=0x13){if(!age){coast(0);CALL(uint64_t,0xcffa0,void*)(wScene);}perilHit();}
    else if(now==0xc){if(age==3)say(7,0x54a678,0,0);else if(age==0x78){CALL(void,0x130f40,void*,int,int64_t)(scBank(),SE_MERMAID,0);say(7,0x54a688,0,0);}}
}
static int feud(uint8_t*);static int afloat(int k){return k<0x45&&(VT(int,FLEET(k),4,void*)(FLEET(k))&255);}
static void company(void){                                 // 原函数 d16b0 走远的除名、cf1a0 望得见的记名、d1860 碰上了照关系办
    CALL(void,0xd16b0,void)();strayBerths();CALL(void,0xcf1a0,void*,int)(wScene,0);const int far=gem(GEM_DIAMOND)?96+96*GEM_PCT[GEM_DIAMOND][gem(GEM_DIAMOND)-1]/100:0;
    for(int i=0;i<3;i++){const int k=FORCE[0x3a44+i*4];const int foe=far&&afloat(k)&&!feud(FLEET(k));gemFoe[i][0]=foe?*(int64_t*)(FLEET(k)+0x68):-1;gemFoe[i][1]=foe?*(int64_t*)(FLEET(k)+0x70):0;}      // 钻石：敌船隔得更远就找上来
    gemWide=far;CALL(void,0xd1860,void*)(wScene);gemWide=0;
}
// 打仗的经验。原程序打中一轮炮（debe0）、炮手走运打出重炮（dedb0，只认我旗舰）、击沉一条（de580）各给一次；它按船在海面上的替身认人，值班时没有替身：用一下就摆上，用完收走
static void deeds(const char *more){
    for(const char *l=more;*l;l=strchr(l,'\n')?strchr(l,'\n')+1:""){
        char who[8];int s,h,t,n,put=0,made,k=0;if(sscanf(l,"deed %7s %d %d %d %d %d",who,&s,&h,&t,&n,&put)<5)continue;const int mine=!strcmp(who,"me"),id=mine?(int)meFleet():atoi(who);if(id<0||id>=0x45||!(VT(int,FLEET(id),4,void*)(FLEET(id))&255))continue;
        int64_t *exp=(int64_t*)(CALL(uint8_t*,0x177c40,void)()+0x3548),had=*exp;uint8_t *q=FLEET(id);
        if(!mine){uint8_t *p=CALL(uint8_t*,0x4cf50,void*)(q);if(p&&q[0x10]!=0xc5)for(int i=0;i<h+n&&i<400;i++)CALL(void,0xe56f0,void*,int64_t,int64_t,int)(p,i<h?15:50,0,0);continue;}   // 别家的船都记在提督名下
        while(k<5&&q[0x20+k*0x10]!=s)k++;uint8_t *late=0;if(mine&&k==5)for(int i=0;i<5;i++)if(gone[i].ship==s){late=gone[i].who;if(late==person(hero()))k=0;}      // 打完就除名了，照当时管船的人记；沉的是旗舰，归主角和炮手，换到新旗舰上记
        if(k){                                               // 僚舰的归船长（12eb50、123410）。只有旗舰在海上有替身，所以直接按船号找人；没派船长的不记
            void *p=late?late:k<5?CALL(void*,0x123410,void*)(CALL(uint8_t*,0x177ce0,void)()+s*0xa8+8):0;if(p&&(CALL(int,0xe55a0,void*)(p)&255))for(int i=0;i<h+n&&i<400;i++)CALL(void,0xe56f0,void*,int64_t,int64_t,int)(p,i<h?15:50,0,0);
            if(p&&(CALL(int,0xe55a0,void*)(p)&255))for(int i=0;i<put&&i<99;i++)CALL(void,0xe58b0,void*,int,int)(p,20,1);      // 扑灭了火（5ffdc）
            LOG("[当值] 战功，第 %d 条%s：打中 %d 轮，击沉 %d，灭火 %d",k,p?"":"（没派船长）",h,n,put);continue;}
        for(int i=0;i<put&&i<99;i++)CALL(void,0xf3ab0,void*,int,int)(POSTS,20,0),CALL(void,0xe58b0,void*,int,int)(person(hero()),20,1);
        made=standIn();uint8_t *o=CALL(uint8_t*,0x4c9a0,void*)(q+0x18);if(o&&CALL(int,0x92c30,void*)(o)!=id)o=0;
        if(o){for(int i=0;i<h&&i<400;i++)CALL(void,0xdebe0,void*)(o);for(int i=0;i<t&&i<400;i++)CALL(void,0xdedb0,void*)(o);for(int i=0;i<n&&i<10;i++)CALL(void,0xde580,void*)(o);}
        standDown(made);LOG("[当值] 战功，旗舰%s：打中 %d 轮，重炮 %d，击沉 %d，主角经验 %lld→%lld",o?"":"（没有替身）",h,t,n,(long long)had,(long long)*exp);
    }
}
static void allies(const char *more){                      // 友军打完：原函数 e0b50 对阵营 1 那一支的收尾，沉了的除名，旗舰没了僚舰顶上，一条不剩整队撤掉
    int id,lost,beaten;const char *l=strstr(more,"ally ");if(!l||sscanf(l,"ally %d %d %d",&id,&lost,&beaten)!=3||id<0||id>=0x45||!(VT(int,FLEET(id),4,void*)(FLEET(id))&255))return;uint8_t *q=FLEET(id);int gone=0,at=0,hp,men;
    sscanf(l,"ally %*d %*d %*d%n",&at);for(int k=0,n=0;at&&k<5;k++)if(q[0x20+k*0x10]!=NOSHIP){int go=0;if(sscanf(l+at,"%d,%d%n",&hp,&men,&go)!=2)break;at+=go;if(!(lost>>n++&1))hurtShip(q[0x20+k*0x10],hp,men);}      // 来助战的是自家另一支船队，伤记到真船上
    for(int k=0,n=0;k<5;k++)if(q[0x20+k*0x10]!=NOSHIP&&(lost>>n++&1))CALL(void,0x4e390,void*,int)(q,k);
    for(int i=1;i<4;i++)if(FORCE[0x3a40+i*4]==id)CALL(void,0x62150,void*,int)(FORCE,i);
    if(q[0x20]==NOSHIP&&!(CALL(int,0x511d0,void*)(q)&255)){CALL(void,0x56070,void*,int)(q,0);gone=1;}else{CALL(int,0x4e450,void*)(q);if(beaten&&CALL(int,0x4d2d0,void*)(q)!=0x1a)CALL(void,0x50220,void*)(q);}
    LOG("[当值] 友军 %d，没了 %x，%s",id,lost,gone?"全队没了":"还在");
}
static int wreckage(int foe,int result,unsigned lost){      // 敌队打完剩下什么，两家的交情怎么变（e0b50）；返回整队没了没有
    uint8_t *f=FLEET(foe),*own=FLEET(meFleet());
    int house=CALL(int,0x4d2d0,void*)(f),mine=CALL(int,0x4d2d0,void*)(own),gone=0;void *all=CALL(void*,0x177ca0,void)();
    if(!result){                                           // 敌旗舰拿下或击沉：货舱清空；公会委托讨伐的正是这个海盗（种类 10、提督对得上），记作达成，这一队撤掉
        uint8_t *me=CALL(uint8_t*,0x177d80,void)();CALL(void,0x4ec70,void*)(f);
        if((VT(int,me+0x680,4,void*)(me+0x680)&255)&&me[0x689]==10&&!(CALL(uint8_t*,0x177c40,void)()[0x35ac]>>3&1)&&f[0x10]==me[0x691]){*(uint32_t*)(CALL(uint8_t*,0x177c40,void)()+0x35ac)|=8;CALL(void,0x56070,void*,int)(f,0);gone=1;}
    }
    if(!gone){                                             // 原函数 e0b50：没了的船当场除名，旗舰没了僚舰顶上，一条不剩整队撤掉
        for(int k=0,n=0;k<5;k++)if(f[0x20+k*0x10]!=NOSHIP&&(lost>>n++&1))CALL(void,0x4e390,void*,int)(f,k);
        for(int i=1;i<4;i++)if(FORCE[0x3a40+i*4]==foe)CALL(void,0x62150,void*,int)(FORCE,i);
        if(f[0x20]==NOSHIP&&!(CALL(int,0x511d0,void*)(f)&255)){CALL(void,0x56070,void*,int)(f,0);gone=1;}
        else{
            const int left=CALL(int,0x4e450,void*)(f);if(house!=0x1a&&!result)CALL(void,0x50220,void*)(f);
            if(house==0x1a&&result==1)for(int i=0;i<nPrize&&left+i<5;i++)CALL(int,0x4dcc0,void*,int,int)(f,100+prize[i],left+i),LOG("[当值] 海盗俘去一条，船型 %d，编在第 %d 条",prize[i],left+i);      // 只有海盗这样：俘去的按船型样板（100 号起）配一条，满五条为止
        }
    }
    if(result<2&&house!=0x1a&&mine!=0x1a){                 // 胜负一分，两家的交情和附近港口的势力跟着变
        uint8_t *h=(uint8_t*)all+house*0x60+8;int64_t at[2]={*(int64_t*)(own+0x68),*(int64_t*)(own+0x70)};
        if(VT(int,h,4,void*)(h)&255){int up=result?house:mine,down=result?mine:house;
            CALL(void,0x14c010,void*,int,void*,int)(CALL(void*,0x177c60,void)(),down,at,up);CALL(void,0x6ce70,void*,int,int)(all,up,down);}
    }
    return gone;
}
static void risenDrill(int what);static void towSay(void){                                  // 战后关于拖船、赔偿的三句，原程序的话，照原来的先后说
    if(nationPaid){char s[32];snprintf(s,sizeof s,"%s",CALL(const char*,0x133340,int64_t)(nationPaid));CALL(void,0x8f6a0,int,const char*)(0x141,s);}
    if(nTow)CALL(void,0x8f6a0,int)(0x143);if(towLost)CALL(void,0x8f6a0,int)(0x144);nationPaid=nTow=towLost=0;
}
// 打赢了怪物，原版照样翻战后剧情，认的是哪一种（第 62 支，提督一格是 c5）：怪鱼打赢得怪鱼像，马六甲、哈瓦那公会托的两件也等着这一句
static void beastStory(void){
    if(!slew)return;const int at[6]={0,1,WHALE,0x1a,0xc5,slew-0xca};slew=0;memcpy((uint8_t*)stageAt()+0x10,at,sizeof at);((uint8_t*)stageAt())[0x28]=0;
    CALL(void,0x107ab0,void*,int,int)(wScene,0,0);if(STAGE(0x10)!=2)STAGE(0x10)=STAGE(0x14)=STAGE(0x18)=0;
}
static void parted(int foe,int result,unsigned lost){scTale=0;      // 打完一仗，照原函数 d9b80、d71e0 收尾。result：0 拿下或击沉敌旗舰 1 我旗舰沉没 2 我方脱离 3 敌旗舰走脱；lost 按位，敌方第几条船没了
    uint8_t *own=FLEET(meFleet());against(foe);int gone=1;if(foe==WHALE)beastGone();else if(owedLate&&owedBk.struck)gone=!(VT(int,FLEET(foe),4,void*)(FLEET(foe))&255);else gone=wreckage(foe,result,lost);owedBk.struck=1;      // 幽灵船也归 de790 收
    CALL(void,0x107ab0,void*,int,int)(wScene,0,result);
    if(STAGE(0x10)!=2&&STAGE(0x14)==1&&STAGE(0x18)!=foe&&STAGE(0x18)<0x45)wFoe=STAGE(0x18),scTale=1;      // 剧情接着又来一仗
    LOG("[当值] 与 %d 打完，结果 %d，敌失 %x，敌队%s，我位 %lld,%lld",foe,result,lost,gone?"没了":"还在",*(int64_t*)(own+0x68),*(int64_t*)(own+0x70));
}
static void strike(int foe){
    if(foe==WHALE){if(eventNow()==0xb)wBeast=0xcd,CALL(void,0xf2810,void*)(POSTS);return;}      // 追上了白鲸；原函数 d71e0：打过就算了结，不论输赢                                // 海面上追过去先动手：照 d1860 打不是敌人的那一支，开战前剧情照演，交情照跌
    uint8_t *f=FLEET(foe);if(!(VT(int,f,4,void*)(f)&255))return;f[0x98]|=4;if(!fight(wScene,foe,meFleet(),0))return;
    int h=CALL(int,0x4d2d0,void*)(f),me=CALL(int,0x4d2d0,void*)(FLEET(meFleet()));if(h==0x1a||h==me)return;
    void *o=ledgerHouse(h);if(CALL(int,0x667f0,void*,int)(o,me)!=2){CALL(void,0x66e20,void*,int,int,int)(o,me,2,0x1a);CALL(void,0x672b0,void*,int,int)(o,me,-25);}
}
static int skillOf(uint8_t *p,int x,int y){int v=(p[0xf+x]+p[0xf+y])*(100+MIN(200,CALL(int,0xe4bf0,void*)(p)))/150;return MIN(500,v);}   // 原函数 d9040 那条式子，海面开局也用它
static void soulOut(RulesPerson *r,int post,int berth,uint8_t *p){  // 白刃战要用的一个人。剑术（5）、统率力（1）、命中力（6）随伤病变，六种伤病各问一遍原函数 e6630，问完伤病放回原处
    const uint8_t was=p[0xd],mood=p[0xe];*r=(RulesPerson){.id=CALL(int,0xe3d90,void*)(p),.bust=p[0x30],.berth=berth,.post=post,.hp=*(uint16_t*)(p+0x28),.hpMax=skillOf(p,0,4),.health=was,.quick=p[0x14],.levels=CALL(int,0xe4bf0,void*)(p),.nerve=CALL(int,0xe4cb0,void*)(p)};
    for(int h=0;h<6;h++){p[0xd]=h;r->sword[h]=abilityOf(p,5);r->lead[h]=abilityOf(p,1);r->aim[h]=abilityOf(p,6);p[0xe]=5;r->dazed[h]=abilityOf(p,5);p[0xe]=mood;}p[0xd]=was;utf8(r->name,sizeof r->name,CALL(const char*,0xe3dc0,void*)(p));
}
static void soulsOut(CoreReport *r){                        // 我方旗舰 31 个舱位上的人（f2640）和岗位（f2840 照这样问船）：7 冲锋队长 2 甲板主管 1 了望手。主角不在舱位上也报
    uint8_t *o=flagship();int seen=0;r->hero=hero();if(!o)return;
    for(int b=0;b<31;b++){int id=CALL(int,0xf2640,void*,int)(POSTS,b)&255;if(id==noOne())continue;seen|=id==hero();soulOut(&r->soul[r->nSouls++],VT(int,o,8,void*,int)(o,b),b,person(id));}
    if(!seen)soulOut(&r->soul[r->nSouls++],0,-1,person(hero()));
}
static int feud(uint8_t *q){                               // 和这支船队的关系，0 是敌对
    const int house=CALL(int,0x4d2d0,void*)(q),me=CALL(int,0x4d2d0,void*)(FLEET(meFleet())),deed=q[0x7a];if(house<0||house>0x1a)return 1;
    if(house==0x1a?deed<10&&(0x301>>deed&1):house!=me&&CALL(int,0x667f0,void*,int)(ledgerHouse(house),me)==0&&CALL(int,0x67800,void*)(ledgerHouse(house))==2&&CALL(int,0x67810,void*)(ledgerHouse(house))==me)return 0;return CALL(int,0x4d3f0,void*)(q);
}
static void eyeOut(CoreSail *r,uint8_t *q,uint8_t *p){           // 和这支船队什么关系（0 敌对，碰上就打：交战的商会、专找我们的商会、出来打劫的海盗，照 d1860），了望手望见它怎么喊：句子照原程序按了望手的口吻取（d1860、902e0），方位留着 %s 由海面那边填
    const int kind=feud(q),house=CALL(int,0x4d2d0,void*)(q),deed=q[0x7a];if(house<0||house>0x1a)return;const int rover=house==0x1a;
    void *who=person(CALL(int,0xf33e0,void*,int)(POSTS,7)&255),*table=*AT(void**,rover?deed==8?0x54a6a8:0x54a6a0:0x54a6b8);const int line=CALL(int,0x8fd50,void*,void*)(who,table);
    const char *name=rover?p?CALL(const char*,0xe3fb0,void*)(p):"":VT(const char*,ledgerHouse(house),2,void*)(ledgerHouse(house));
    char form[256],say[512];snprintf(form,sizeof form,"%s",CALL(const char*,0x8e9c0,int)(line));snprintf(say,sizeof say,form,"%s",name);for(char *c=say;*c;c++)if(*c=='\n')*c=' ';utf8(r->hail,sizeof r->hail,say);r->kind=kind;
}
static void sailOut(CoreReport *r,int as,int id){         // 是谁、带哪几条船、本事如何，海战照这个来
    CoreSail *s=&r->sail[r->nSails++];RulesFleet *f=&s->fleet;uint8_t *q=FLEET(id),*own=FLEET(meFleet()),*p=id==WHALE?NULL:CALL(uint8_t*,0x4cf50,void*)(q);
    static const int way[8]={0,0,3,3,1,3,0,3},prey[8]={2,1,1,2,2,0,1,0};const int h=CALL(int,0x4d2d0,void*)(q),t=p?MIN(7,p[10]):0;
    s->as=as;s->kind=1;s->tie=CALL(int,0x4d3f0,void*)(q)&7;s->tale=as==SAIL_FOE&&scTale;s->now=as==SAIL_FOE&&wNow;s->pace=id<0x45?(int)CALL(int64_t,0x57580,void*)(q):0;*f=(RulesFleet){.id=id,.dx=(*(int64_t*)(q+0x68)-*(int64_t*)(own+0x68)+60000)%40000-20000,.dy=*(int64_t*)(q+0x70)-*(int64_t*)(own+0x70),.port=q[0x78]<97?q[0x78]:0,.way=way[t],.prey=prey[t],
        .crest=h>=0&&h<25?h*2+!CALL(int,0x51070,void*)(q):-1,.fatigue=q[0x79],.lord.id=-1};
    int guests=0;if(p)soulOut(&f->lord,-1,-1,p);for(int k=0;k<5;k++)if(q[0x20+k*0x10]!=NOSHIP){RulesShip *h=&f->ship[f->nShips++];shipBook(h,q[0x20+k*0x10],0);keelGuest(h,id,k,f->port,&guests);h->captain=f->lord.id;h->gunnery=p?abilityOf(p,6):100;h->fight=p?abilityOf(p,5):100;h->luck=p?p[0x14]:50;}      // 别家的船全队照提督的本事（937d0）
    if(id==WHALE){s->kind=0;s->tale=1;cp(f->lord.name,sizeof f->lord.name,"幽灵船");cp(s->hail,sizeof s->hail,"在%s有一条奇怪的船！");for(int k=0;k<f->nShips;k++){f->ship[k].type=GHOST_HULL;cp(f->ship[k].name,sizeof f->ship[k].name,"幽灵船");}return;}      // 只有幽灵船走到这里；它在原版是第 38 号船型，没有我们的模型，借一条老式盖伦船
    eyeOut(s,q,p);
}
static int sunkAll(void){if(STAGE(0x88)!=3||STAGE(0x98))return 0;const uint8_t *g=FLEET(meFleet());for(int k=0;k<5;k++)if(g[0x20+k*16]!=NOSHIP)return 0;return 1;}      // 原程序判了输（88 是 3，98 是 0；98 是 1 的是通关），而且队里一条船也没有了
static void reply(void){
    static CoreReport r;const int e=eventNow();r=(CoreReport){.event=e,.eventFrom=eventFrom(),.beast=wBeast,.dock=wDock,.leave=wLeave,.leaveTo=wLeaveTo,.fort={wForts[0],wForts[1],wForts[2],wFort},.roster=rosterSaid};rosterSaid=0;soulsOut(&r);if(e>=0&&e<=0x19)utf8(r.omen,sizeof r.omen,omenName(e));
    if(lampSail(&r));                                        // 太平洋正中那支船队，不在原版的船队表里
    else if(wFoe>=0){sailOut(&r,SAIL_FOE,wFoe);for(int i=1;i<4;i++){int k=FORCE[0x3a40+i*4];if(k!=wFoe&&FORCE[0x3a41+i*4]==1&&afloat(k)){sailOut(&r,SAIL_ALLY,k);break;}}}   // 阵营 1 是我方
    else for(int i=1;i<4;i++){int k=FORCE[0x3a40+i*4];if(afloat(k)&&FLEET(k)[0x98]>>3&1)sailOut(&r,SAIL_PASS,k);}
    uint8_t *own=FLEET(meFleet()),*m=perils();int64_t x=*(int64_t*)(own+0x68)<<7,y=*(int64_t*)(own+0x70)<<7;
    if(r.event>=0xe&&r.event<=0x13)for(int i=0;i<6;i++)if(m[0x1ccc]>>i&1){int64_t *q=(int64_t*)(m+0x1cd0+i*0x10);r.peril[r.nPerils].kind=i;r.peril[r.nPerils].dx=((q[0]-x+7680000)%5120000-2560000)/128.;r.peril[r.nPerils++].dy=(q[1]-y)/128.;}
    if(r.event==0xb&&afloat(WHALE)){r.whale=1;r.whaleX=(*(int64_t*)(FLEET(WHALE)+0x68)-*(int64_t*)(own+0x68)+60000)%40000-20000;r.whaleY=*(int64_t*)(FLEET(WHALE)+0x70)-*(int64_t*)(own+0x70);}
    if(getenv("NPC_LOG")){char s[120]="";for(int i=1;i<4;i++){const int k=FORCE[0x3a40+i*4];if(k!=0x46)snprintf(s+strlen(s),sizeof s-strlen(s)," %d(%d)%lld,%lld",k,!(afloat(k)&&FLEET(k)[0x98]>>3&1),k<0x45?*(long long*)(FLEET(k)+0x68):0,k<0x45?*(long long*)(FLEET(k)+0x70):0);}LOG("[附近]%s",s);}      // 括号里 1：进了港，还没除名，不标；后头是它的位置，原版单位
    if(wBeast)beastOut=1;
    logbook_report(&r);
}
// 原程序要看船边是陆是海（探索、开阔海面上才起的两件事）；海陆由高清海面判断，给它一张全陆或全海的图
static void coast(int shore){
    static uint16_t *land,*sea;if(!land){size_t n=2500*1252*2;land=mmap(0,n,3,MAP_ANON|MAP_PRIVATE,-1,0);sea=mmap(0,n,3,MAP_ANON|MAP_PRIVATE,-1,0);for(size_t i=0;i<n/2;i++)land[i]=0x20;}
    wScene[0x90/8]=(uint64_t)((shore?land:sea)+2500);
}
// 先动手要先问。原函数 ccd60 选中一支船队时：自家的、盟友和上下级商会的拦下；已经敌对的、没有商会的直接打；其余的由船员问一句能不能宣战，答是，对方提督回一句。改关系、扣交情在 strike() 里
static void challenge(int foe){
    wLeaveTo=foe;wLeave=1;if(foe<0||foe>=0x45||foe==WHALE)return;uint8_t *f=FLEET(foe);if(!(VT(int,f,4,void*)(f)&255)){wLeave=2;return;}
    const int h=CALL(int,0x4d2d0,void*)(f),me=CALL(int,0x4d2d0,void*)(FLEET(meFleet()));if(h==0x1a)return;
    if(h==me){CALL(void,0x8fe30,void*,void*)(CALL(void*,0x4cf50,void*)(f),*AT(void**,0x54a590));wLeave=2;return;}
    uint8_t *o=ledgerHouse(h);const int tie=CALL(int,0x667f0,void*,int)(o,me);
    if(tie==1||CALL(int,0x66670,void*)(ledgerHouse(me))==h||CALL(int,0x66670,void*)(o)==me){CALL(void,0x8f6a0,int)(0x140);wLeave=2;return;}
    if(tie==2)return;
    void *lead=CALL(void*,0x66450,void*)(o);const int met=CALL(int,0xe6890,void*)(lead);
    if(!((met?CALL(int,0x904c0,int,void*,const char*)(1,*AT(void**,0x54a5a0),VT(const char*,o,2,void*)(o)):CALL(int,0x904c0,int,void*)(1,*AT(void**,0x54a5a8)))&255)){wLeave=2;return;}
    if(!met)CALL(void,0xe68a0,void*,int)(lead,1);
    CALL(void,0x8fe30,void*,void*)(lead,*AT(void**,0x54a5b0));
}
// 主动攻打港口。原函数 ccd60 选中一座城时：自家有份额的不理；和我结盟、上下级的商会在那儿有份额，拦下；问一句，答应了就开战。
// 停在港里、在这城有份额的别家船队各掷三分之一出来守，每家提督都喊一句；621e0 每次先把别的腾空，所以真正出战的只有最后那一支
static void raid(int port){
    if(port<0||port>=97)return;uint8_t *p=PORT(port);const int me=CALL(int,0x4d2d0,void*)(FLEET(meFleet()));
#define SHARE(h) (CALL(int,0x144270,void*,int)(p,h)&255)
    if(!(VT(int,p,4,void*)(p)&255)||SHARE(me)>0)return;
    for(int h=0;h<25;h++)if(SHARE(h)&&(CALL(int,0x66670,void*)(ledgerHouse(me))==h||CALL(int,0x66670,void*)(ledgerHouse(h))==me||CALL(int,0x667f0,void*,int)(ledgerHouse(me),h)==1)){CALL(void,0x8f6a0,int)(0x13f);return;}
    if(!(CALL(int,0x904c0,int,void*,const char*)(1,*AT(void**,0x54a5b8),VT(const char*,p,2,void*)(p))&255))return;
    int guard=-1;
    for(int i=0;i<0x45;i++){uint8_t *f=FLEET(i);if(!(VT(int,f,4,void*)(f)&255)||(CALL(int,0x503d0,void*)(f)&255)!=port)continue;
        const int h=CALL(int,0x4d2d0,void*)(f);if(h==0x1a||SHARE(h)<1||dice(3))continue;
        if(!(CALL(int,0x621e0,void*,unsigned,int)(FORCE,i,2)&255))break;
        CALL(void,0x8fe30,void*,void*)(CALL(void*,0x4cf50,void*)(f),*AT(void**,0x54a5c0));guard=i;}
#undef SHARE
    CALL(void,0x143450,void*,int)(p,1);fortOut(port);      // 城里人从此记仇（143440 那一位）
    LOG("[当值] 进攻港口 %d，武装 %d，守港船队 %d",port,wForts[1],guard);
    if(!fight(wScene,0x46,meFleet(),0))return;
    if(!wForts[1]){wFort=0;besieged(port,0,0,"");return;}  // 没有武装的城，一开战就降（d5280）
    wFoe=guard;
}
static void explore(int shore){
    coast(shore);int64_t p[2]={*(int64_t*)(FLEET(meFleet())+0x68),*(int64_t*)(FLEET(meFleet())+0x70)};
    int r=lb_reach();for(int i=0;i<231;i++){uint8_t *o=ITEM(i);int64_t x=*(int64_t*)(o+0x38),y=*(int64_t*)(o+0x40);if(!KNOWN(i)||TAKEN(i)||x<0||y<0)continue;int64_t dx=llabs(x-p[0]);if(dx>20000)dx=40000-dx;if(dx*dx+(y-p[1])*(y-p[1])<=r*r){atomic_store(&lbGlass,2);lb_land(i);return;}}
    {const int s=standIn();CALL(void,0xdadd0,void*,int)(wScene,r);standDown(s);}
}
static void gbk(char *d,size_t n,const char *u){CFStringRef s=CFStringCreateWithCString(NULL,u,kCFStringEncodingUTF8);*d=0;if(s){CFStringGetCString(s,d,n,kCFStringEncodingGB_18030_2000);CFRelease(s);}}
// 头一回望见我们加的站，照原版发现村庄那一段（db7e0）：水手喊一声、响一声、「发现了某某」，甲板上当班的人各长 50 经验
static void sighted(const LBWatch *w){
    if(!w->site||siteSeen>>(w->site-RULES_SITES)&1)return;
    siteSeen|=1u<<(w->site-RULES_SITES);saveSoon=1;
    char name[64];gbk(name,sizeof name,w->place);say(7,0x54a828,0,0);lb_sound(0x31);CALL(void,0x8f6a0,int,const char*)(0x138,name);
    int ids[64],n=CALL(int,0xf2840,void*,int,int*)(POSTS,1,ids);for(int i=0;i<n&&i<64;i++)CALL(void,0xe56f0,void*,int64_t,int64_t,int)(person(ids[i]),0,0x32,1);
    LOG("[当值] 发现 %d %s，%d 人长经验",w->site,w->place,n);
}
// 自己掌舵头一回望见一座港，照原版 db470：水手喊一声、响一声、「发现了某某」，甲板上当班的人两种经验各长 30。望没望见听海面的（courseMet 读的那一行）
static void portsMet(void){
    char *s=core_course_kept(),*at=s?strstr(s,"\nfound "):NULL;if(at)at+=7;
    for(int i=0;at&&i<97&&(at[i]=='0'||at[i]=='1')&&running();i++){
        uint8_t *o=TOWN(i);if(at[i]!='1'||!(VT(int,o,4,void*)(o)&255)||CALL(int,0x143410,void*)(o)&1)continue;
        CALL(void,0x143420,void*,int)(o,1);saveSoon=1;say(7,0x54a820,0,0);lb_sound(0x31);CALL(void,0x8f6a0,int,const char*)(0x138,VT(const char*,o,2,void*)(o));
        int ids[64],n=CALL(int,0xf2840,void*,int,int*)(POSTS,1,ids);const int64_t *p=n>0?(const int64_t*)(person(ids[0])+0x18):NULL,was[2]={p?p[0]:0,p?p[1]:0};
        for(int k=0;k<n&&k<64;k++)CALL(void,0xe56f0,void*,int64_t,int64_t,int)(person(ids[k]),0x1e,0x1e,1);
        LOG("[当值] 望见 %d 号港，%d 人长经验，头一个 %lld→%lld、%lld→%lld",i,n,(long long)was[0],p?(long long)p[0]:0,(long long)was[1],p?(long long)p[1]:0);
    }
    free(s);
}
static int inSight(const LBWatch *w){                      // 多近算望见：原版是探索半径再加 16，量到村口
    const uint8_t *own=FLEET(meFleet());const int64_t r=lb_reach()+16,dy=*(int64_t*)(own+0x70)-w->sy-16;int64_t dx=llabs(*(int64_t*)(own+0x68)-w->sx-16);if(dx>20000)dx=40000-dx;return dx*dx+dy*dy<=r*r;
}
// 我们加在海图上的站（rules.h 的 RULES_SITES 往后），原版的村庄表里没有，走到了它不会出来问。这里照 d12d0 停靠村庄那一段再问一遍，
// 办事的还是它那几个函数：补给、住宿、修船、招水手、出港。哪几项开门按站号定，也是它的规矩。船和人的数字照原样改，存档里不多一样东西。
// 它停完还会按村号去翻剧情（3c570），我们的站没有剧情，不翻。
static void station(int site,const char *place){
    char name[64];gbk(name,sizeof name,place);
    if(!(CALL(int,0x904c0,int,void*,const char*)(1,*AT(void**,0x54a690),name)&255))return;
    CALL(void,0xf2790,void*)(POSTS);                       // 记下哪天停过
    static const uint32_t word[4][5]={{0x3f44c0,0x3fa5d9,0x3e92b3,0x3f098e,0x3ee52e},{0x3edb64,0x3f22f6,0x3fa5de,0x3ef186,0x3f989c},{0x3f7745,0x3e63af,0x3f1835,0x3fb271,0x3f0a21},{0x3fbfdb,0x3e63b4,0x3ee752,0x3fcbb2,0x3f98a1}};
    const int k=site-RULES_PORTS,tongue=CALL(int,0x72c00,void)()&255?0:CALL(int,0x72be0,void)()&255?1:CALL(int,0x72c20,void)()&255?2:3;const uint8_t open[5]={1,!(k&1),k%3==0,k%5==0,1};
    struct{const char *word;uint8_t open,shown;int more;}row[5];for(int i=0;i<5;i++){row[i].word=AT(const char*,word[tongue][i]);row[i].open=open[i];row[i].shown=1;row[i].more=0;}
    while(running()){
        mooring=1;const unsigned at=CALL(unsigned,0x8e200,void*,int,void*)(row,5,NULL);mooring=0;
        if(at==4){CALL(void,0xdc1c0,void)();break;}
        if(at<4){static const uint32_t deed[4]={0xdbb40,0xdbcf0,0xdbe00,0xdbfc0};CALL(void,deed[at],void)();row[at].open=0;}
    }
    LOG("[当值] 停靠 %d %s",site,place);
}
// ---- 船上的事：正闹着什么，谁管，用什么 ----
// 坏血病、老鼠、传染病原程序不会让它自己过去（588c0 那个掩码 0x800803），得靠港或用药；别的三到十一天自己了结
static int omenAsk(void *m){return logbook_menu(m);}
static int omenTalk(void){                                 // 返回接着翻哪一页，0 不翻
    static const struct{int event,item,post,deck;const char *say;}   // post 是岗位号，不是舱室号：原函数 11c80 把 4 测量员 10 神父 11 船医 12 大厨 15 甲板主管换成舱室 3、18、14、15、2
        R[]={{0,21,11,1,"坏血病不会自己好，拖下去病倒的人越来越多。得赶快靠港，不然就用莱姆。"},{1,20,12,1,"老鼠不会自己走，天天在啃我们的粮食。得赶快靠港，不然就把猫放出去。"},{0x17,23,11,1,"传染病不会自己过去，拖下去会一个接一个倒下。得赶快靠港，不然就用中药。"},
        {2,22,10,0,"暴风雨自己会停，长的要十来天。会祈祷的人能让它早点停。"},{0x18,-1,4,0,"没有风，帆使不上劲，船只能慢慢漂。过两天才会再刮起来。"},{0x14,-1,15,1,"水手们闹起来了。"},{0x15,-1,15,1,"船上乱成一团。"},{0x16,-1,15,0,"船底在进水，得赶快靠港修。"}};
    const int e=eventNow();if(e<0||e>0x19)return 0;const typeof(R[0]) *r=NULL;for(unsigned i=0;i<sizeof R/sizeof*R;i++)if(R[i].event==e)r=R+i;
    uint8_t *p=person(CALL(int,0xf33e0,void*,int)(POSTS,r?r->post:6)&255);LBSay q={.bust=p[0x30]};cp(q.who,64,CALL(const char*,0xe3ed0,void*)(p));      // 没人在这个岗上，原函数给一个水手
    char t[400],g[128];utf8(t,sizeof t,omenName(e));if(!r)strlcat(t,"。过些日子自己会过去。",sizeof t);gbk(q.text,sizeof q.text,r?r->say:t);
    LBMenu m={.talk=1,.side=-1,.at=0};
    if(r&&r->item>=0&&lb_usable(r->item)){m.item[m.n].id=1;m.item[m.n].on=1;utf8(t,sizeof t,itemName(r->item));char u[80];snprintf(u,sizeof u,"用%s",t);gbk(g,sizeof g,u);cp(m.item[m.n++].text,128,g);}
    if(r&&r->deck){m.item[m.n].id=2;m.item[m.n].on=1;gbk(g,sizeof g,"上甲板看看");cp(m.item[m.n++].text,128,g);}
    m.item[m.n].id=0;m.item[m.n].on=1;gbk(g,sizeof g,"知道了");cp(m.item[m.n++].text,128,g);m.cancel=0;
    int got=0;logbook_say(&q,omenAsk,&m,&got);if(got==1)lb_remedy(r->item);return got==2?10:0;
}
static void sayPlain(int post,const char *u){               // 我们自己的一句话，由这个岗位上的人说
    uint8_t *p=person(CALL(int,0xf33e0,void*,int)(POSTS,post)&255);LBSay q={.bust=p[0x30]};cp(q.who,64,CALL(const char*,0xe3ed0,void*)(p));gbk(q.text,sizeof q.text,u);logbook_say(&q,NULL,NULL,NULL);
}
// 仗要自己挑：别家商会不会先来惹（交接/交付/海上世道.md）。头一回望见别家商会的船队时说一回，连后果一起说。自家的、盟友和上下级的、没有商会的不算；已经跟哪家交战着，就是打过了，不说
static void foeHint(int foe){
    if(logbook_told(0))return;const int me=CALL(int,0x4d2d0,void*)(FLEET(meFleet()));uint8_t *mine=ledgerHouse(me);
    for(int i=0;i<0x1a;i++){uint8_t *o=ledgerHouse(i);if(i!=me&&VT(int,o,4,void*)(o)&255&&CALL(int,0x667f0,void*,int)(o,me)==2){logbook_told(1);LOG("[指引] 已经跟第 %d 家交战，宣战那句不说了",i);return;}}
    if(foe<0||foe>=0x45||foe==WHALE||!(VT(int,FLEET(foe),4,void*)(FLEET(foe))&255))return;const int h=CALL(int,0x4d2d0,void*)(FLEET(foe));if(h==me||h<0||h>=0x1a)return;
    uint8_t *o=ledgerHouse(h);if(CALL(int,0x667f0,void*,int)(o,me)==1||CALL(int,0x66670,void*)(mine)==h||CALL(int,0x66670,void*)(o)==me)return;
    char s[512],how[64];const char *k=hand_word(ACT_HUNT);if(*k)snprintf(how,sizeof how,"按 %s",k);else strcpy(how,"点底下的“追击”");
    snprintf(s,sizeof s,"提督，前面那支是别家商会的船队。想打的话%s，先向他们宣战，再追上去。不过打了哪一家，那一家的船队以后见了我们就会动手。",how);logbook_told(1);sayPlain(1,s);LOG("[指引] 说了可以宣战，对着第 %d 家",h);
}
static void spyglass(int id){                              // 望远镜看海面上那支船队。原函数 cd390：自家的随时看得；别家的，了望台有一个位子空着就看不了（f3fd0 找头一个空位，0x20 是没有），队里没有提督也看不了
    if(id<0||id>=0x45||!(VT(int,FLEET(id),4,void*)(FLEET(id))&255)){sayPlain(7,"看不清是谁家的船。");return;}
    if(!(CALL(int,0x4d240,void*)(FLEET(id))&255)&&CALL(int,0xf3fd0,void*,int)(POSTS,1)!=0x20){sayPlain(7,CALL(int,0xf32e0,void*,int)(POSTS,7)==noOne()?"没有了望手，看不清对面的底细。":"了望台上还有位子空着，看不清对面的底细。");return;}
    if(!CALL(void*,0x4cea0,void*)(FLEET(id))){sayPlain(7,"看不出是谁在带队。");return;}
    fleetPage(id,0,0,0);
}
// 号单：海面那头交一班、翻一页，说的都是一个号（LBWatch 的 what，openPage:，lb_aboard），两头共用这一张。加新的先在这儿占一行，撞了号编过也照不出来，main-build 会拿 qa/修这批/翻页号.py 对两头的代码。
// 页：海上翻开一页，lb_aboard 认它。班：办一件事，lb_watch 认它。插：也走 openPage 那条路，可不翻页，lb_watch 自己办
//   1 班 放小艇探索
//   2 班 打完一仗：账已经由 bookSettle 记过，这里办战功、交情和剧情
//   3 班 在海上只走日子，不起事
//   4 班 追上去先动手
//   5 班 停不停靠 arg2 这处补给站（RULES_SITES 往后是我们加的）
//   6 班 够着港口
//   7 班 港口打完，more 里 guard 一行是出来守的那支
//   8 页 日志
//   9 班 靠着歇，arg 是哪座城；LAND_HOME 大本营；-1 补给站，照在海上过
//   10 页 甲板
//   11 页 分配水手
//   12 页 功能
//   13 页 眼下的事
//   14 页 各家的地盘和舰队
//   15 页 望远镜看 arg 这支船队
//   16 插 要追 arg2 这支船队，先问能不能打
//   17 班 大本营的单子：arg 买下、升级、领税，arg2 哪一处或升到几级，place 城名
//   18 班 进攻 arg2 这座港
//   19 页 回主菜单
//   20 页 退出游戏
//   21 插 头一回望见别家船队，要不要教一句宣战
//   22 班 打着仗开甲板
//   23 班 仗摆开了，换战斗那套编制
//   24 页 还没办完的事
//   25 页 常有人问
void lb_aboard(int what,int arg){                                   // 海上翻开一页，号见上头。原函数 d6750，这几项它都不设条件
    if(what==13)what=omenTalk();if(what==8)logbook_info();if(what==10)deck();if(what==11)crew(0,0x191);if(what==14)chart();if(what==15)spyglass(arg);if(what==25)logbook_asked(),atomic_store(&lbOpen,0);if(what==24)dueOpen();
    if(what==12){aboardNow=1;CALL(void,0x76900,int)(0);aboardNow=0;atomic_store(&lbOpen,0);}
    if(what==19){aboardNow=1;if(leaveAsk(0,0))*(int*)(*AT(uint8_t**,0x549698)+0x88)=0;aboardNow=0;atomic_store(&lbOpen,0);}      // 0 是回标题，和「功能」里选同一条路（76900 的 76ba0）
    if(what==20){aboardNow=1;leaveGame(0);aboardNow=0;atomic_store(&lbOpen,0);}
}
// 原函数 108620：总循环按种类挑场景来跑，0 航海 1 选港 2 城里。海上归高清海面，所以原版的航海场景从这里一次拦死，不管是哪条路要来的（一开局就在海上的杏太郎、海上存的老档、
// 城里的剧情直接送出海），都换成选港那一场，由 ashore 睡下交接。它进门要做的两件事留给头一班办：翻“刚到海上”的剧情（107f70，读档进来的不翻），剧情里说好的仗
static int bornTale,bornFoe=-1,bornNow,saveSailed;      // saveSailed：开场演完，存成“出海那一份”，打输了从这里重来
static int nextScene(uint8_t *stage,int first){             // first：新开的局。+0x38 是上一场的样子，读档进来两份一样
    if(!*(int*)(stage+0x10)){
        bornTale=first&255||memcmp(stage+0x10,stage+0x38,12);bornFoe=*(int*)(stage+0x14)==1?*(int*)(stage+0x18):-1;LOG("[出海] 场景要直接出海：%s，对手 %d",bornTale?"新到海上":"读档",bornFoe);
        *(int*)(stage+0x10)=1;*(int*)(stage+0x14)=((uint8_t*)CALL(void*,0x177bf0,void)())[0x1e];*(int*)(stage+0x18)=0;if(logbook_atsea())logbook_drift();      // 单独在城里试玩时没有海面，就留在选港页
    }
    return CALL(int,0x108620,void*,int)(stage,first);
}
// 从港里出海：原版进海面那一场（cf380），头一件事就是翻“刚出这座港”的剧情，七位主角一共四十来段。2026-12-28 以前只有一开局就在海上的才翻，
// 从城里出海的从来不翻，那几十段一段都不来（内测 某位玩家，弗利奥说克莉丝汀娜在伦敦）。条件认港、认海域，看的是船队停在哪座港那一格，值班时那格写着“在海上”，翻的时候还给它
static void putOut(void){bornTale=!getenv("TOWN_TEST")||getenv("OUT_TALES");}      // 只管进出城的老走查没人点对话，不翻；要考这一类的带上 OUT_TALES
// 拉斐尔、赫德拉姆的 128 段是头一回出海的教学，别的段都不等它。以前存的档没演过，走了两个月以上的就算演过，免得老船长又从头学掌舵
static uint32_t *taleAt(int e);static void taleStale(void){uint32_t *a=STAGE(0x7c)<2&&*(int*)W(0x10)/48>60?taleAt(128):NULL;if(a&&!(*a>>30&1))*a|=3u<<30,LOG("[当值] 出海的教学不补了");}
static void bornAtSea(int dock){
    if(bornTale){uint8_t *own=FLEET(meFleet());const uint8_t sea=own[0x78];bornTale=0;own[0x78]=dock;taleStale();LOG("[当值] 刚出港 %d，翻剧情",dock);CALL(int,0x107f70,void*)(stageAt());own=FLEET(meFleet());own[0x78]=sea;saveSailed=1;if(!STAGE(0x10)&&STAGE(0x14)==1)bornFoe=STAGE(0x18);}
    if(bornFoe<0||!running()||STAGE(0x10)==2)return;const int foe=bornFoe;bornFoe=-1;STAGE(0x14)=1;STAGE(0x18)=foe;((uint8_t*)stageAt())[0x28]=1;wNow=bornNow&&foe<0x45;bornNow=0;fight(wScene,foe,meFleet(),0);
}
// 到港。原函数 108240：从海上换到城里，先翻这座港“靠上就演”的剧情，剧情可以把去处改掉。改成还在海上，它就回 0，船没进港，
// 说好的那一仗（+14 是 1，+18 是对手）等着海上那一场来打。打完再靠一回港，才真进城。返回 1 就是留在海上了。
// 2026-12-27 以前这个 0 没人理：仗丢了，人落在上一座港，后头要等这一仗的剧情永远不来（内测 某位玩家，赫德拉姆在绿角收不到塞拉）
// 那时候卡住的存档：靠港那段记成演过，仗没打过。凡打过，不论输赢逃，等它的那一段必定演过（条件是任何结果），所以两样一比就认得出来，把靠港那段的记号擦掉（3be20 演完记三位：30 演过、31 不再演、15 等条件落空再说，少擦一位都不会重演），条件由原程序再查一遍。别的几段丢了仗，后头的照样走得到，不补
static uint32_t *taleAt(int e){uint8_t *c=*AT(uint8_t**,0x5496f8);return c&&*(void**)(c+0x40)?CALL(uint32_t*,0x3cfa0,void*,int)(c+8,e):NULL;}
static void taleOwed(void){
    static const struct{int hero,met,won;}R[]={{1,38,15},{4,40,28}};      // 赫德拉姆：非洲的奴隶船 → 船上救下塞拉；佐伯：雅典外头的史特科 → 打完说话
    for(unsigned i=0;i<sizeof R/sizeof*R;i++){if(STAGE(0x7c)!=R[i].hero)continue;uint32_t *a=taleAt(R[i].met),*b=taleAt(R[i].won);if(a&&b&&*a>>30&1&&!(*b>>30&1)){*a&=~(1u<<31|1u<<30|1u<<15);LOG("[出海] 第 %d 段演过，那一仗没打成，再演一回",R[i].met);}}
}
// 剧本里的讨伐（前四位主角，在行会托你去抓某个海盗，一共二十四件）。照原版：开战前演一段“见到他”，打赢了演一段“抓到他”，那段才算办妥。打赢是他的旗舰沉了或拿下了，僚舰跑没跑不管。
// 2026-12-27 以前打完仗认不出对手，“抓到他”从来不演；他的船队打光了又除了名，人再也找不着，委托就卡死（内测 某位玩家）。
// 接了、没抓到、船队却没了的，照剧本自己那两条动作把他再放出来，再打赢一回就结。let 托你那一段，got 抓到那一段，who 提督，does 放出来以后干什么、去哪座城
// 行会墙上贴的讨伐（委托种类 10）也一样：先把他打光了再接，或者接了以后他叫别人打光，原程序都不再放他出来（内测 某位玩家 顺出来的）。放出来后照原程序接单那样，在托事那座城的海里转
static int loose(int who,int does){                        // 把 who 号提督的船队放出来，照剧本自己那两条动作；回：真在外头了没有。本来就在外头的回 -1
    const int k=CALL(int,0x4a8c0,int,int)(0,who);if(k<0||k>=0x45||VT(int,FLEET(k),4,void*)(FLEET(k))&255)return -1;
    static uint32_t op;void *o[2]={*AT(uint8_t**,0x549d00)+0x10,&op};op=0x86000000u|(uint32_t)who<<16;CALL(void,0x4adc0,void*)(o);if(does){op=0x84000000u|(uint32_t)who<<16|(uint32_t)does;CALL(void,0x4adc0,void*)(o);}
    const int out=(VT(int,FLEET(k),4,void*)(FLEET(k))&255)!=0;LOG("[当值] 讨伐 %d 号提督还没办妥，他的船队却没了：再放出来，%s",who,out?"在外头了":"放不出来");return out;
}
static void bountyOwed(void){
    const uint8_t *job=CALL(uint8_t*,0x177d80,void)()+0x680;if(job[9]==10&&!(CALL(uint8_t*,0x177c40,void)()[0x35ac]>>3&1))loose(job[0x11],0x800|job[8]);
    static const struct{uint8_t hero,who;uint16_t let,got,does;}R[]={
        {0,74,275,30,0x723},{0,75,279,31,0x711},{0,77,282,32,0x738},{0,81,285,33,0x753},{0,83,288,34,0x83d},{0,82,291,35,0x815},
        {1,75,268,21,0x711},{1,77,272,22,0x738},{1,78,275,23,0x74e},{1,80,278,24,0x728},{1,84,281,25,0x811},{1,85,284,26,0x829},{1,192,288,27,0x83f},{1,83,27,28,0},
        {2,76,269,16,0x751},{2,77,272,17,0x738},{2,80,275,18,0x728},{2,79,278,19,0x742},{2,82,281,20,0x815},
        {3,76,239,23,0x751},{3,80,242,24,0x728},{3,79,245,25,0x742},{3,83,248,26,0x83d},{3,84,251,27,0x811}};
    for(unsigned i=0;i<sizeof R/sizeof*R;i++){if(STAGE(0x7c)!=R[i].hero)continue;uint32_t *a=taleAt(R[i].let),*b=taleAt(R[i].got);if(!a||!b||!(*a>>30&1)||*b>>30&1)continue;
        loose(R[i].who,R[i].does);}
}
static int landing(uint8_t *s,int port,int *ok){
    int was[7];memcpy(was,(uint8_t*)stageAt()+0x10,sizeof was);taleOwed();bornTale=0;STAGE(0x10)=0;      // 按「从海上来」登记，到港的剧情才会触发，而且就在这一句里演完才回来：什么时候露面归 sealink.m 管，交班那一刻就等着了
    *ok=sceneTo(s,port);const int stay=!*ok&&STAGE(0x88)==1&&!STAGE(0x10),foe=stay&&STAGE(0x14)==1?STAGE(0x18):-1;memcpy((uint8_t*)stageAt()+0x10,was,sizeof was);if(!stay)return 0;
    bornTale=0;bornFoe=foe;bornNow=1;uint8_t *own=FLEET(meFleet());own[0x98]|=8;CALL(void,0xf2760,void*,int)(POSTS,port);STAGE(0x14)=((uint8_t*)CALL(void*,0x177bf0,void)())[0x1e];      // 从这座港外头接着走
    LOG("[出海] 到港 %d 的剧情把船留在海上，对手 %d",port,foe);return 1;
}
// 一班。ticks 半小时一格；x、y 船的位置（原版单位）；what 见 lb_aboard 上头那张号单
// 瞬间移动落地（play/cheat/leap.inc）。有些剧情要在海上碰见某家的船队才演（类 3，七位主角三十段），一路瞬移的人永远碰不上。落点那片海里有哪支船队，条件齐了、碰见就该演，就把它挪到跟前，照平常碰见那样办（cf1a0 第二个数给 1 是只登记贴到跟前的，d1860 照关系办），完了放回原处；要打起来的不放回。
// 条件全由原程序判（3b1d0），不齐的不动
static void leapMeet(void){
    uint8_t *c=*AT(uint8_t**,0x5496f8),*own=FLEET(meFleet());if(!c||!*(void**)(c+0x40)||!running()||wFoe>=0||wBeast||wDock>=0)return;
    const int here=CALL(int,0x1064b0,unsigned)(meFleet()),m=CALL(int,0x3cf70,void*,int)(c+8,3);uint8_t keep[0x20];int64_t date[8]={0};memcpy(keep,c+0x88,sizeof keep);CALL(void,0x1781c0,void*,uint64_t)(date,*(uint32_t*)W(0x10));int foe=-1;double least=1e18;
    for(int k=0;k<0x45;k++){uint8_t *f=FLEET(k);if(k==(int)meFleet()||f[0x20]==NOSHIP||!(VT(int,f,4,void*)(f)&255)||!(f[0x98]>>3&1)||CALL(int,0x1064b0,unsigned)(k)!=here)continue;
        const double dx=*(int64_t*)(f+0x68)-*(int64_t*)(own+0x68),dy=*(int64_t*)(f+0x70)-*(int64_t*)(own+0x70);if(dx*dx+dy*dy>=least)continue;
        int key[6]={0};CALL(void,0x3ae00,void*,unsigned,int)(key,k,3);memcpy(c+0x88,key,sizeof key);uint8_t *q=*(uint8_t**)(c+0x40)+(uint32_t)CALL(int,0x3cf80,void*,int)(c+8,3)+0x60;
        for(int e=0;e<m;e++,q+=q[4]*4)if(*(int32_t*)q>=0&&CALL(int,0x3b1d0,void*,void*,void*)(c,q,date)&255){foe=k;least=dx*dx+dy*dy;break;}}
    memcpy(c+0x88,keep,sizeof keep);if(foe<0)return;uint8_t *f=FLEET(foe);const int64_t x=*(int64_t*)(f+0x68),y=*(int64_t*)(f+0x70);
    place(f,(*(int64_t*)(own+0x68)+60)%40000,*(int64_t*)(own+0x70)+30);f[0x98]&=~4;LOG("[当值] 瞬移到这片海，%d 号船队该碰上了",foe);CALL(void,0xd16b0,void)();strayBerths();CALL(void,0xcf1a0,void*,int)(wScene,1);CALL(void,0xd1860,void*)(wScene);if(wFoe!=foe)place(f,x,y);
}
static int loveWaits(void){if(!love_on())return 0;const LoveNow w=loveNow(LP_HOME);return love_next(&w)>=0;}
// 这一班跨进新的一个月：各支地方舰队会一支支报收支。把带队的人按次序告诉画页那边，趁玩家看着上一句先备好脸。收支报告在月底最后一格说，过河税在月初头一格。只读，不改账
static void monthAhead(int ticks){
    lb_sayNext(NULL,0);const uint32_t date=*(uint32_t*)W(0x10);int into=0;if((date+ticks+1)/48==date/48)return;for(int k=1;k<=ticks+1&&!into;k++){int64_t d[8]={0};CALL(void,0x1781c0,void*,uint64_t)(d,date+k);into=!((int*)d)[8];}if(!into)return;
    int face_[8],n=0;for(int i=0x3f;i<0x45;i++){uint8_t *f=FLEET(i);if(!(VT(int,f,4,void*)(f)&255)||f[0x10]>=0xc5)continue;face_[n++]=person(f[0x10])[0x30];}lb_sayNext(face_,n);
}
static void lb_watch(const LBWatch *w){
    const uint64_t t0=now_ns();lbSpent=(struct LBSpent){0};lbUpAt=0;
    seaOwn=w->own&&w->what!=3&&w->what!=9;if((wGlide=w->glide))briefLearn();
    cheatBefore();
    if(w->seen){wonderSeen(w->seen&((1<<VISTA_SIGHT)-1));sightSeen(w->seen>>VISTA_SIGHT);}
    if(w->what==9){wFoe=wDock=-1;wBeast=wFort=0;wForts[0]=-1;const int day=*(int*)W(0x10)/48;hpRest(w->ticks,w->arg);if(*(int*)W(0x10)/48!=day)saveSoon=1;cheatAfter();bookOut(NULL);reply();return;}
    // 打着仗开甲板。原版随时能开（d6750 第 1 项不问是不是在打），仗停着等，不走日子；换的是岗位表，规则现读它，当场算数。先收下这一仗已经受的伤，页上看见的才对
    if(w->what==22){wFoe=wDock=-1;wBeast=wFort=0;wForts[0]=-1;for(const char *l=w->more;l&&*l;l=strchr(l,'\n')?strchr(l,'\n')+1:NULL){RulesHurt h;if(sscanf(l,"hurt %d %d %d %d",&h.id,&h.hp,&h.health,&h.dazed)==4)hurtBook(&h);}
        glassOn();atomic_store(&lbGlass,2);deck();atomic_store(&lbGlass,1);coreAir.up=0;LOG("[当值] 战中开过甲板");cheatAfter();bookOut(NULL);reply();return;}
    if(w->what==23){wFoe=wDock=-1;wBeast=wFort=0;wForts[0]=-1;if(rosterFight()){rosterSaid=1;bookOut(NULL);}reply();return;}      // 仗摆开了：换战斗那套编制，不走日子
    if(w->what==17){wFoe=wDock=-1;wBeast=wFort=0;wForts[0]=-1;hpRest(w->ticks,LAND_HOME);
        if(w->arg==HD_DOOR||w->arg==HD_TABLE){glassOn();atomic_store(&lbGlass,2);if(w->arg==HD_TABLE)hpLast();else{if(loveScenes(LP_HOME))saveSoon=1;if(casino_due(home_met()))hpLast();}atomic_store(&lbGlass,1);coreAir.up=0;}else hpDeed(w->arg,w->arg2,w->place);cheatAfter();bookOut(NULL);reply();return;}      // 办没办成，海面从账上看
    uint8_t *own=FLEET(meFleet()),*world=W(0);static uint8_t stage[0x30];memcpy(stage,(uint8_t*)stageAt()+8,0x30);STAGE(0x10)=STAGE(0x14)=STAGE(0x18)=0;   // 原版航行中这三格都是 0，不然随机事件只剩暴风雨一种
    glassOn();wFoe=wDock=-1;wNow=wBeast=wTalk=wFort=0;atomic_store(&lbGlass,2);uint8_t flag=own[0x98],dock=own[0x78];own[0x98]=flag|8;own[0x78]=0x62;
    if(beastOut)beastGone();                               // 没打赢、它自己走了的，海面不报账，在这儿收
    if(w->more[0])deeds(w->more);                          // 沉了的船还没除名的时候算
    bornAtSea(dock);
    lootPage(w->what,w->arg);                              // 刚打赢：挑俘来的船上的货，见 loot.h
    beastStory();                                          // 刚打赢怪物
    cubStory();                                            // 刚打赢大鲨鱼：幼鲨那段剧情，见 hunt.h
    monthAhead(w->ticks);
    {static int asked=-1;const int today=*(int*)(world+0x10)/48;if(asked!=today)asked=today,bountyOwed();}      // 一天看一回
    const int spry=gem(GEM_BOWL)>1?own[0x79]:255;gemCalm();   // 茶碗送了人：这一班里不添疲劳
    coast(w->what||w->arg);                                // 平常的一班：arg 0 表示四周是开阔海面
    static int64_t px=-1,py;if(px<0||w->what==3)px=w->x,py=w->y;int64_t dx=(w->x-px+60000)%40000-20000,dy=w->y-py;int day=*(int*)(world+0x10)/48;
    // 帆令就是原版那两位（状态 +0x3a58：第 0 位半开、第 1 位停泊，f25e0 读、f2600 拨）。读它的：暴风雨里的受损（5fb74）、停泊不长本事（600e8）、天气的话（5a20c）、问港问村（cdebc）。
    // 只在过日子这几格里写着，过完还原：翻日志、存档都在后头，档里不多出东西
    uint8_t *const helm=(uint8_t*)POSTS+8;const uint8_t canvas=*helm;*helm=(canvas&~3)|(w->sails&3);
    for(int i=1;i<=w->ticks&&running()&&!sunkAll()&&wFoe<0&&!wBeast&&wDock<0;i++){
        place(own,px+dx*i/w->ticks,py+dy*i/w->ticks);if(w->what==3){CALL(int,0x177b60,void*)(world);continue;}
        if(w->near&&w->near<RULES_SITES)*(int*)((uint8_t*)wScene+0xa4)=w->near-RULES_PORTS;      // 这一处海面会叫它问，进出一回只问一遍：路过村口时别再问
        if(!(w->sails&2))village();if(!running())break;      // 停泊着不问停不停靠，照 cdee4
        if(w->site&&inSight(w))sighted(w);
        if(seaOwn&&i==w->ticks)portsMet();
        gemOmens();CALL(int,0x177b60,void*)(world);eventAfter();
        if(!wBeast)company();if(STAGE(0x10)==2)wDock=STAGE(0x14);
    }
    *helm=(*helm&~3)|(canvas&3);
    // 最后一条船也沉在风暴里：原版判游戏结束、回标题。可自动存的那份停在沉没前一天，读回来还得再沉一次；照海战的全军覆没办，从上次出海重来，见 bridge.c 的 ashore
    if(sunkAll()){LBSay q={.bust=-1};gbk(q.text,sizeof q.text,"全军覆没。回到上次出海的时候。");logbook_say(&q,NULL,NULL,NULL);saveSoon=0;atomic_store(&lbGlass,1);coreAir.up=0;LOG("[当值] 船都沉了，日期 %d",*(int*)(world+0x10));return;}
    coast(1);
    place(own,px=w->x,py=w->y);if(w->leapt)leapMeet();
    wLeave=0;if(w->what==16&&running()&&wFoe<0&&!wBeast&&wDock<0)challenge(w->arg2);
    if(w->what==1&&running()){aye=1;explore(w->arg);aye=0;}
    if((w->what==8||(w->what>9&&w->what<16)||w->what==19||w->what==20||w->what==24||w->what==25)&&running()&&wFoe<0&&!wBeast&&wDock<0){own[0x98]=flag;own[0x78]=dock;lb_aboard(w->what,w->arg2);own[0x98]=flag|8;own[0x78]=0x62;eventAfter();}      // 玩家在海上翻日志；用了道具，海上的事可能就此了结
    aye=w->what==5&&w->arg==2;                              // 点着那处站开过来的；只是路过的照原版问停不停
    if(w->what==5&&w->arg2>=RULES_SITES&&running()){sighted(w);const int s=standIn();station(w->arg2,w->place);standDown(s);}
    else if(w->what==5&&w->arg2>=RULES_PORTS&&running()){    // 原版的村庄要离村口 32 以内才问，我们的锚地都在 36 开外：问的时候算船就在村口。头一回到，它先报发现、下一遍才问，所以给两遍
        uint8_t *v=CALL(uint8_t*,0x1721b0,void*,unsigned)(NULL,w->arg2-RULES_PORTS);const WAt at=VT(WAt,v,7,void*)(v);int *asked=(int*)((uint8_t*)wScene+0xa4);*asked=0x19;
        for(int i=0;i<2&&*asked==0x19&&running();i++){place(own,at.x+16,at.y+16);village();}
        place(own,w->x,w->y);
    }
    aye=0;
    if(w->more[0]&&running())allies(w->more);
    if(running())towSay();
    risenDrill(w->what);
    if(w->what==2)logbook_told(1);          // 打过仗的不用再教
    if(w->what==21&&running()&&wFoe<0&&!wBeast&&wDock<0)foeHint(w->arg2);
    if(w->what==2&&w->arg>=0&&w->arg<0x45&&running())parted(w->arg,w->arg2,w->arg3);
    else if(owedLate&&w->what!=2&&w->what!=7&&running()&&wFoe<0&&!wBeast&&wDock<0){      // 上回打完没等报上来就关了游戏，见 owed.h
        const OwedBook b=owedBk;LOG("[当值] 上回跟 %d 那一仗的结果还没报，补办：结果 %d，敌失 %x",b.foe,b.result,b.lost);if(b.struck||VT(int,FLEET(b.foe),4,void*)(FLEET(b.foe))&255)parted(b.foe,b.result,b.lost);owed_slot_none();}
    if(w->what==7&&w->arg>=0&&w->arg<97&&running())besieged(w->arg,w->arg2,w->arg3,w->more);
    if((w->what==2||w->what==7)&&running())owed_slot_none();
    if(w->what==6&&w->arg>=0&&w->arg<97&&running())besiege(w->arg);
    if(running())portFight(0);
    if(w->what==18&&running()&&wFoe<0&&!wBeast&&wDock<0)raid(w->arg2);
    if(w->what==4&&w->arg>=0&&w->arg<0x45&&running())strike(w->arg);
    if(own[0x79]>spry)own[0x79]=spry;
    cheatAfter();                                          // 金手指：不累、水粮不减（play/cheat/rules.h）
    if(STAGE(0x10)==2)wDock=STAGE(0x14);                   // 剧情把人带进了城
    if(running()&&lampShift(w->what,w->arg,w->arg2,!w->arg,wFoe<0&&!wBeast&&wDock<0&&!wFort))wTalk=1;      // 终极船的开销和去处（play/lantern）
    if(wTalk)CALL(void,0xd59b0,void)();                    // 说过话，把天气声续上（d1ba4、db368）
    if(rosterOut&&running()&&wFoe<0&&!wBeast&&!wFort&&rosterBack())rosterSaid=2,saveSoon=1;      // 仗打完、经验也算过了才换；接着又来一仗的，打完再换
    craftTell=0;const int told=w->what||wTalk||*(int*)(world+0x10)/48!=day;if(told)saveSoon=1;bookOut(told?"当值":NULL);
    scrapTold=wDock;memcpy((uint8_t*)stageAt()+8,stage,0x30);own[0x98]=flag;own[0x78]=dock;if(saveSailed)saveSailed=0,bookSoon(SLOT_SAILED);atomic_store(&lbGlass,1);coreAir.up=0;reply();
    if(told){const uint64_t all=now_ns()-t0;LOG("[当值] 过 %d 格，日期 %d，位 %lld,%lld，说话 %d，事 %x，遇敌 %d，海怪 %x，进城 %d；算 %.1f 毫秒，画 %d 页 %.0f，最久 %.0f，露面 %.0f，连等人点 %.0f",w->ticks,*(int*)(world+0x10),px,py,wTalk,eventNow(),wFoe,wBeast,wDock,(all-lbSpent.wait)/1e6,lbSpent.pages,lbSpent.paint/1e6,lbSpent.worst/1e6,lbUpAt?(lbUpAt-t0)/1e6:0,all/1e6);}
}
// 走查用：了望手望见 who 号提督时喊的是谁，海面纸条上写的又是谁（内测 某位玩家）。照 d1860 挨近了那一下：同一张句子表、同一个取名字的函数，从开战的入口进
static void lookTry(int who){
    uint8_t *own=FLEET(meFleet());own[0x98]|=8;int k=CALL(int,0x4a8c0,int,int)(0,who);if(k<0||k>=0x45||!(VT(int,FLEET(k),4,void*)(FLEET(k))&255)){static uint32_t op;op=0x86000000u|(uint32_t)who<<16;void *o[2]={*AT(uint8_t**,0x549d00)+0x10,&op};CALL(void,0x4adc0,void*)(o);k=CALL(int,0x4a8c0,int,int)(0,who);}
    if(k<0||k>=0x45){LOG("[验] 了望 %d 没有船队",who);return;}uint8_t *f=FLEET(k);f[0x7a]=0;LBWatch w={.ticks=0,.x=(int)*(int64_t*)(own+0x68),.y=(int)*(int64_t*)(own+0x70)};lb_watch(&w);
    const int rover=CALL(int,0x4d2d0,void*)(f)==0x1a;const int h=CALL(int,0x4d2d0,void*)(f);*said.say=0;const int64_t hail[3]={*AT(int64_t*,rover?0x54a6a0:0x54a6b8),(int64_t)"\xce\xf7",rover?CALL(int64_t,0xe3fb0,void*)(person(who)):VT(int64_t,ledgerHouse(h),2,void*)(ledgerHouse(h))};
    fight(hpScene(),k,meFleet(),(int64_t*)hail);wFoe=-1;char a[600],n[120];utf8(a,sizeof a,said.say);for(char *c=a;*c;c++)if(*c=='\n')*c=' ';utf8(n,sizeof n,CALL(const char*,0xe3fb0,void*)(person(who)));static CoreSail r;memset(&r,0,sizeof r);eyeOut(&r,f,person(who));LOG("[验] 了望 %d 真名 %s｜喊 %s｜纸条 %s",who,n,*a?a:"没喊",r.hail);
}
// 走查用（HP_TEST 的 gnaw 一步，只对存档副本用）。原函数真咬：gnaw 哪种海怪（202 怪鱼 203 大墨鱼 204 鲨鱼） 船每拍走多少 开头隔几格 几拍。海怪怎么走、咬不咬、掉多少全由原函数 d2960、d3280 定，船照直开；拍子也照它的，三拍走一格
static void gnaw(const int64_t *v,int n){
    uint8_t *g=FLEET(meFleet()),*q=FLEET(62),was[0xd8];static uint8_t marks[0x4000];int *clock_=(int*)((uint8_t*)CALL(void*,0x177bf0,void)()+0x10);const int gate=*clock_,runs=n>4&&v[4]>0?(int)v[4]:1;
    double sum=0,all=0,near_=0,first=0;int bit=0,sunk=0,ran=0;char line[700]="";int at=0;double by[40]={0};
    for(int r=0;r<runs;r++){
        glassOn();const int s=standIn();coast(0);const uint8_t aim=perils()[0x1d30];perils()[0x1d30]=(uint8_t)meFleet();memcpy(was,q,0xd8);wView[0xe0/8]=(uint64_t)marks;
        CALL(void,0xd8980,void*,int)(wScene,(int)v[0]);CALL(void,0x624d0,void*,int,int,int)(FORCE,0x3e,2,1);      // 原版海怪冒头就是这两步：摆到跟前，登记成敌方
        uint8_t *mine=CALL(uint8_t*,0x4c9a0,void*)(g+0x18),*fish=CALL(uint8_t*,0x4c9a0,void*)(q+0x18);
        if(!mine||!fish||VT(int,mine,12,void*)(mine)<1)LOG("[验] RED 替身没摆上，或者船上没人");
        else{
            const int full=CALL(int,0x12d750,void*)(mine);int lost=0,from=-1;double far=0;const uint64_t turn=(uint64_t)CALL(int,0x8c4e0,int)(4);fish[0x30]=(uint8_t)CALL(int,0x8c4e0,int)(256);if(v[2]){static const int way[4][2]={{1,0},{-1,0},{0,1},{0,-1}};for(int k=0;k<2;k++)*(int64_t*)(fish+0x20+k*8)=*(int64_t*)(mine+0x20+k*8)+v[2]*128*way[turn][k];}
            for(int b=0;b<v[3];b++){
                if(b%3==0)++*clock_;*(int64_t*)(mine+0x28)-=v[1];const int64_t fx=*(int64_t*)(fish+0x20),fy=*(int64_t*)(fish+0x28);CALL(void,0xd2960,void*)(wScene);far+=hypot((double)(*(int64_t*)(fish+0x20)-fx),(double)(*(int64_t*)(fish+0x28)-fy));
                VT(void,mine,15,void*,int)(mine,full);CALL(void,0xd3280,void*)(wScene);const int d=full-VT(int,mine,11,void*)(mine);lost+=d;if(d&&from<0)from=b;
                const double dx=(*(int64_t*)(fish+0x20)-*(int64_t*)(mine+0x20))/128.,dy=(*(int64_t*)(fish+0x28)-*(int64_t*)(mine+0x28))/128.;near_+=dx*dx+dy*dy<=225;if((b+1)%60==0&&b/60<40)by[b/60]+=lost;}
            ran++;sum+=lost;all+=far/v[3];if(from>=0)bit++,first+=from;sunk+=lost>=90;VT(void,mine,15,void*,int)(mine,full);}
        CALL(void,0x4e270,void*)(q);memcpy(q,was,0xd8);FORCE[0x3a44]=0x46;*(uint16_t*)(FORCE+0x3a45)=0x605;FORCE[0x3a47]=4;*clock_=gate+(r+1)*37;perils()[0x1d30]=aim;standDown(s);glassOff();}
    *clock_=gate;if(!ran)return;for(int k=0;k<v[3]/60&&k<40&&at<650;k++)at+=snprintf(line+at,sizeof line-at," %.0f",by[k]/ran);
    LOG("[验] 原函数真咬 %llx，船每拍 %lld，%lld 拍，%d 局平均：海怪每拍 %.1f，贴着 %.0f 拍，%d 局咬到，头一口在第 %.0f 拍，掉 %.1f 点，掉满九十点的 %d 局；每 60 拍累计%s",v[0],v[1],v[3],ran,all/ran,near_/ran,bit,bit?first/bit:0,sum/ran,sunk,line);
}
