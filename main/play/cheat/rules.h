// 金手指在游戏线程上怎么起作用。由 bridge.c 引入，在 ledger.h 后头。改数都走原程序自己的函数，封顶也由它封
#pragma once
static int skillOf(uint8_t*,int,int);                   // watch.h
static uint8_t *purseOf(void);                         // bridge.c
// ---------- 开关 ----------
// 海上每一班开头记下各船的水粮，收班时补回去：这一班里得来的（下雨、上岸找到）照样留着，两样加起来不超过储备舱
static struct{int id,water,food;}cheatHold[5];
static void cheatBefore(void){if(!cheatOn(CH_STORES))return;uint8_t *q=FLEET(meFleet());for(int k=0;k<5;k++){const int id=cheatHold[k].id=q[0x20+k*0x10];if(id==NOSHIP)continue;cheatHold[k].water=*(uint16_t*)(SHIP(id)+0x46);cheatHold[k].food=*(uint16_t*)(SHIP(id)+0x48);}}
static void cheatAfter(void){
    uint8_t *q=FLEET(meFleet());if(cheatOn(CH_TIRED))q[0x79]=0;if(!cheatOn(CH_STORES))return;
    for(int k=0;k<5;k++)for(int j=0;j<5;j++){                // 这一班里沉了船，后头的会往前挪，按船号认
        const int id=q[0x20+k*0x10];if(id==NOSHIP||cheatHold[j].id!=id)continue;uint8_t *o=SHIP(id);const int full=100*CALL(int,0x12da70,void*,int)(o,9);int w=MAX(*(uint16_t*)(o+0x46),cheatHold[j].water),f=MAX(*(uint16_t*)(o+0x48),cheatHold[j].food);
        if(w+f>full){w=MAX(cheatHold[j].water,MIN(w,full-cheatHold[j].food));f=MAX(cheatHold[j].food,MIN(f,full-w));}*(uint16_t*)(o+0x46)=w;*(uint16_t*)(o+0x48)=f;break;}
}
// 经验都从这三处进：两样一起给的 e56f0，只给航海的 e58c0，只给战斗的 e59b0。只乘自己人的，等级和 300000 的顶由原函数管
static int64_t cheatExp(uint8_t *p,int64_t v){return v>0&&cheatOn(CH_EXP)&&CALL(int,0xe55a0,void*)(p)&1?v*CH_TIMES[cheatOn(CH_EXP)]:v;}
static void (*oldExpBoth)(uint8_t*,int64_t,int64_t,int);static void expBoth(uint8_t *p,int64_t a,int64_t b,int how){oldExpBoth(p,cheatExp(p,a),cheatExp(p,b),how);}
static void (*oldExpSea)(uint8_t*,int64_t,int);static void expSea(uint8_t *p,int64_t v,int how){oldExpSea(p,cheatExp(p,v),how);}
static void (*oldExpWar)(uint8_t*,int64_t,int);static void expWar(uint8_t *p,int64_t v,int how){oldExpWar(p,cheatExp(p,v),how);}
void cheat_set(int what,int step){
    if(what<0||what>=CH_SWITCH||step<0||step>CH_MOST[what])return;cheatBk.on[what]=(uint8_t)step;if(step)cheatBk.used=1;
    if(step&&what==CH_TIRED)FLEET(meFleet())[0x79]=0;if(step&&what==CH_STORES)fillStores(),cheatBefore();      // 打开的当时先歇好、装满：空着船打开，不减也没有用
    saveSoon=1;lb_read();LOG("[金手指] 开关 %d 拨到 %d",what,step);
}
// ---------- 点一下办一次 ----------
static int cheatMine(uint8_t *p,int i){return (i==hero()||CALL(int,0xe55a0,void*)(p)&1)&&p[0xd]<6;}      // 自己人，还活着
static int cheatWeak(uint8_t *p){return p[0xd]||p[0xe]||*(uint16_t*)(p+0x28)<skillOf(p,0,4);}
void cheat_read(LBCheat *c){
    memset(c,0,sizeof *c);for(int k=0;k<CH_SWITCH;k++)c->on[k]=cheatOn(k);c->gold=(int64_t)*ledgerGold();uint8_t *q=FLEET(meFleet());
    for(int k=0;k<5;k++)if(q[0x20+k*0x10]!=NOSHIP){LBShip s;readShip(&s,q[0x20+k*0x10],0);c->hp+=s.dur;c->hpMax+=s.durMax;c->crew+=s.crew;c->cap+=s.cap;}
    {int id[LB_PEOPLE],v[LB_PEOPLE][CF_ALL];c->folk=cheat_folk(id,v,LB_PEOPLE);}
    for(int i=0;i<200;i++){uint8_t *p=person(i);if(!cheatMine(p,i)||!cheatWeak(p))continue;if(p[0xd]||*(uint16_t*)(p+0x28)<skillOf(p,0,4))c->hurt++;else c->glum++;}      // 和 cheat_do 数的是同一批人
}
int cheat_do(int what,char *say,size_t n){
    int done=0;
    if(what==CH_GOLD){
        const int64_t was=(int64_t)*ledgerGold();CALL(void,0x665a0,void*,int64_t)(purseOf(),CH_PURSE);const int64_t more=(int64_t)*ledgerGold()-was;done=more>0;      // 99,999,999 的顶由原函数封
        if(more==CH_PURSE)snprintf(say,n,"加了一百万金币。");else if(more>0)snprintf(say,n,"金币加到顶了。");else snprintf(say,n,"金币已经到顶，加不进去了。");
    }else if(what==CH_FLEET){
        uint8_t *q=FLEET(meFleet());int fixed=0,men=0;
        for(int k=0;k<5;k++){const int id=q[0x20+k*0x10];if(id==NOSHIP)continue;LBShip s;readShip(&s,id,0);if(s.dur<s.durMax)fixed++;if(s.crew<s.cap)men+=s.cap-s.crew;if(s.dur<s.durMax||s.crew<s.cap)setShip(id,MAX(s.dur,s.durMax),MAX(s.crew,s.cap));}
        done=fixed||men;if(fixed&&men)snprintf(say,n,"修好了 %d 条船，添了 %d 个水手。",fixed,men);else if(fixed)snprintf(say,n,"修好了 %d 条船。",fixed);else if(men)snprintf(say,n,"添了 %d 个水手。",men);else snprintf(say,n,"船都没有伤，水手也住满了。");
    }else if(what==CH_HEAL){
        int k=0;for(int i=0;i<200;i++){uint8_t *p=person(i);if(!cheatMine(p,i)||!cheatWeak(p))continue;p[0xd]=p[0xe]=0;CALL(void,0xe55d0,void*,int)(p,500);k++;}      // 生命补到这个人自己的上限，由原函数算
        done=k>0;if(k)snprintf(say,n,"%d 个人都养好了。",k);else snprintf(say,n,"大家都好好的。");
    }
    if(done){cheatBk.used=1;saveSoon=1;lb_read();}LOG("[金手指] 办 %d：%s",what,done?"成":"用不着");return done;
}
// ---------- 改船员 ----------
// 等级原版不存，是经验算出来的：经验除以 30 再开平方，封在 100；经验封在 300,000。人物 +0x18 战斗、+0x20 航海，能力从 +0xf 起六格，封在 100。原版人物里最低的能力是 1，再低生命上限会变成零
static int64_t cfNeed(int l){return l==1?60:(int64_t)l*l*30;}      // 升到这一级要多少经验。1 级要 60：原函数 8c680 开方，碰到 1 原样还回来，不是 256
static int cfLv(int64_t e){int l=0;while(l<100&&cfNeed(l+1)<=e)l++;return l;}
static void cfRead(uint8_t *p,int v[CF_ALL]){for(int t=0;t<2;t++)v[t*4]=cfLv(*(int64_t*)(p+0x18+t*8));for(int k=0;k<6;k++)v[k+1+k/3]=p[0xf+k];}
int cheat_folk(int *id,int (*v)[CF_ALL],int most){
    int all[256],n=0;const int m=CALL(int,0xf30f0,void*,unsigned,int*)(W(0x20+0x3a50),0x1f,all);
    for(int i=0;i<m&&n<most;i++){uint8_t *p=person(all[i]);int k=0;while(k<n&&id[k]!=all[i])k++;if(k<n||!cheatMine(p,all[i])||(all[i]!=hero()&&!(CALL(int,0xe67b0,void*)(p)&1)))continue;id[n]=all[i];cfRead(p,v[n++]);}
    return n;
}
static int cfRoom(uint8_t *p){return CALL(int,0xe6250,void*,int,int)(p,0,0);}      // 生命上限，e55d0 用的那个
int cheat_remake(int id,const int want[CF_ALL]){
    uint8_t *p=person(id);int was[CF_ALL];cfRead(p,was);if(!memcmp(was,want,sizeof was)||!cheatMine(p,id))return 0;
    uint16_t *const life=(uint16_t*)(p+0x28);const int hp=*life;int grew=0;
    // 玩家自己拉过的，拉到多少就是多少，等级带来的不往上加
    #define CF_SET for(int k=0;k<6;k++){const int i=k+1+k/3;if(want[i]!=was[i])p[0xf+k]=(uint8_t)MAX(1,MIN(100,want[i]));}
    CF_SET
    for(int t=0;t<2;t++){
        int64_t *e=(int64_t*)(p+0x18+t*8);const int to=MAX(0,MIN(100,want[t*4])),at=cfLv(*e);if(to<at)*e=cfNeed(to);      // 原版没有降级：退到那一级刚够的经验，能力不动
        for(int l=at+1;l<=to;l++){       // 一级一级喂给原函数，那三项由它照星座掷骰子长；不过“经验加倍”那道钩子
            const int64_t need=cfNeed(l)-*e;uint8_t old[6],grown[6];memcpy(old,p+0xf,6);if(t)oldExpSea(p,need,0);else oldExpWar(p,need,0);CF_SET
            memcpy(grown,p+0xf,6);const int full=cfRoom(p);memcpy(p+0xf,old,6);const int more=full-cfRoom(p);memcpy(p+0xf,grown,6);grew+=MAX(0,more);}      // 生命照原版只补能力长出来的那截，玩家自己拉过的不算
    }
    #undef CF_SET
    const int now=cfRoom(p),top=MIN(now,CALL(int,0xe6630,void*,int)(p,0));*life=(uint16_t)(hp?MAX(1,MIN(top,hp+grew)):0);      // 压到上限以内；人物页上那个上限还算心情和伤病，两个都不越过
    cheatBk.used=1;saveSoon=1;lb_read();int got[CF_ALL];cfRead(p,got);LOG("[金手指] 改 %d：级 %d+%d→%d+%d，能力 %d %d %d %d %d %d→%d %d %d %d %d %d，生命 %d→%d/%d",id,was[0],was[4],got[0],got[4],was[1],was[2],was[3],was[5],was[6],was[7],got[1],got[2],got[3],got[5],got[6],got[7],hp,*life,now);
    return 1;
}
