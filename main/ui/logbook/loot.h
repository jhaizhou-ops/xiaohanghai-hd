// 打赢以后挑俘来的船上的货（原函数 fd680、f9820）。七位主角都有。
// 能搬几舱，两头取小的：自己俘来的船（友军俘的不算）一共几间货舱；对方船队带着几舱货（4e550）。海盗不带货，照 fa220 现抽。记账那一刻先算好，那时对方的船和货都还在；页面等战报看完、轮到这边说话时再翻
static struct{int foe,n;uint8_t was[100],goods[25][16];}loot={.foe=-1};
static int towed(int i){return SHIP(i)[0x51]!=0x28&&*(int16_t*)(SHIP(i)+0x4e)<0;}      // 标志字最高位：正拖着
static int lootGrab(uint8_t *to,int rooms){                 // fa220：抽一种货，来上几舱，直到装满
    int n=0;while(n<rooms){
        const int r=dice(5),kind=r<2?6:r==2?dice(3)?13:12:r==3?dice(2)?16:5:dice(19);int can[0x69],m=0;for(int g=0;g<0x69;g++)if(goodOf(g)[0x14]==kind&&goodOf(g)[0x16]&1)can[m++]=g;if(!m)continue;
        const int g=can[dice(m)],t=dice(10),lv=!t?1:t<4?dice(3)?3:2:dice(3)?5:4;
        for(int k=!t?2+dice(2):t<4?3+dice(2):3+dice(3);k>0&&n<rooms;k--,n++){uint8_t *q=to+n*16;memset(q,0,16);q[0]=g;q[1]=lv;}
    }
    return n;
}
static void lootHolds(int foe,const RulesOutcome *q){
    uint8_t *f=FLEET(foe);int rooms=0;loot.n=0;loot.foe=foe;for(int i=0;i<100;i++)loot.was[i]=towed(i);
    for(int j=0,k=0;j<5;j++){const int s=f[0x20+j*0x10];if(s==NOSHIP)continue;const RulesEnd *e=&q->foe[k++];if(e->fate==SHIP_TAKEN&&!e->aided)rooms+=CALL(int,0x12da70,void*,int)(SHIP(s),10);}
    if(rooms<1)return;rooms=MIN(rooms,25);
    static uint8_t all[256][16];int n=(int)CALL(int64_t,0x4e550,void*,void*)(f,all);const int had=n;
    if(n>0){n=MIN(n,rooms);memcpy(loot.goods,all,n*16);}else if(CALL(int,0x4d2d0,void*)(f)==0x1a)n=lootGrab(loot.goods[0],rooms);else n=0;
    for(int i=0;i<n;i++)loot.goods[i][2]=0x62,*(int64_t*)(loot.goods[i]+8)=0;      // 没有产地、没有进价：战利品
    loot.n=n;LOG("[缴获] 船队 %d：俘来的船 %d 间货舱，对方带着 %d 舱，搬得走 %d 舱",foe,rooms,had,n);
}
static void lootPage(int what,int foe){                    // what 见 lb_watch：2 打完一仗。攻守港口的仗原版不搬货
    if(what!=2&&what!=7)return;const int n=what==2&&loot.foe==foe?loot.n:0;loot.n=0;loot.foe=-1;if(!n||!running())return;
    int tow[100],nt=0,room=0;for(int i=8;i<100;i++)if(towed(i)&&!loot.was[i])tow[nt++]=i,room+=CALL(int,0x12da70,void*,int)(SHIP(i),10);      // 这一仗刚拖上的
    static uint8_t left[25][16];const int m=loadBy(loot.goods[0],n,3,left[0],room);if(!running())return;
    int at=0;for(int t=0;t<nt;t++)for(int k=0,c=CALL(int,0x12da70,void*,int)(SHIP(tow[t]),10);k<c&&at<m;k++)CALL(void,0x124e70,void*,unsigned,void*)(SHIP(tow[t]),k,left[at++]);
    wTalk=1;LOG("[缴获] 剩 %d 舱，%d 舱留在拖着的船上",m,at);
}
// 验证台（HP_TEST 的 loot）：打赢一仗，翻挑货那一页：loot 哪支舰队（-1 随便一支带货的，-2 同上，货改照海盗那样抽，第三个数是几舱，不写 20） 俘几条的位。先看能搬几舱、都是什么，挑完看各船舱里和拖着的船上
static void lootTry(const int64_t *v){
    uint8_t *g=FLEET(meFleet());int f=(int)v[0];uint8_t t[256][16];for(int i=0;f<0&&i<0x45;i++)if(i!=(int)meFleet()&&i!=62&&(VT(int,FLEET(i),4,void*)(FLEET(i))&255)&&FLEET(i)[0x30]!=NOSHIP&&CALL(int,0x4d2d0,void*)(FLEET(i))!=meHouse()&&CALL(int64_t,0x4e550,void*,void*)(FLEET(i),t)>2)f=i;
    if(f<0){LOG("[验] 没有合适的船队");return;}static RulesOutcome q;CoreSpoils to;memset(&q,0,sizeof q);q.result=FIGHT_WON;for(int j=0,k=0;j<5;j++)if(g[0x20+j*16]!=NOSHIP){LBShip s;readShip(&s,g[0x20+j*16],0);q.mine[k++]=(RulesEnd){.hp=s.dur,.hpMax=s.durMax,.crew=s.crew};}
    for(int j=0,k=0;j<5;j++){const int s=FLEET(f)[0x20+j*16];if(s==NOSHIP)continue;LBShip b;readShip(&b,s,0);LOG("[验] 敌 %d 队第 %d 条：货舱 %d 间，%s",f,k,b.cargo,v[1]>>k&1?"俘来":"没俘");q.foe[k]=(RulesEnd){.fate=v[1]>>k&1?SHIP_TAKEN:SHIP_AFLOAT,.hp=b.durMax-7,.hpMax=b.durMax};k++;}
    bookSettle(f,&q,&to);if(v[0]==-2)memset(loot.goods,0,sizeof loot.goods),loot.n=lootGrab(loot.goods[0],v[2]?(int)v[2]:20);for(int i=0;i<loot.n;i++)LOG("[验] 可搬 %s %d 级",hpSay(VT(const char*,goodOf(loot.goods[i][0]),2,void*)(goodOf(loot.goods[i][0]))),loot.goods[i][1]);if(getenv("LOOT_TOW")){uint8_t *o=CALL(uint8_t*,0x125050,void*)(W(0x14238));CALL(int,0x124c80,void*,int,int)(o,FLEET(f)[0x20],0x62);*(uint16_t*)(o+0x4e)|=0x8000;}lootPage(2,f);      // LOOT_TOW：当作头一条拖上了
    for(int i=0;i<100;i++){uint8_t *o=SHIP(i);int own=0;for(int k=0;k<5;k++)own|=g[0x20+k*16]==i;if(o[0x51]==0x28||!(own||towed(i)))continue;char b[200]="";int n=0;for(int k=0;k<5;k++)if(o[0x58+k*16]<NOGOODS)n+=snprintf(b+n,sizeof b-n," %s",hpSay(VT(const char*,goodOf(o[0x58+k*16]),2,void*)(goodOf(o[0x58+k*16]))));LOG("[验] %s船 %d：%s",towed(i)?"拖着的":"自家",i,b);}
}
