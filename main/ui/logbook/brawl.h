// 广场上的路人，和他动手时的陆上单挑。谁来、说什么、打不打、每局输赢、赔钱受伤全是原程序自己算；这里只报它走到哪一步，画面没演完就让它等着。
// 原版规矩见 交接/单挑规则.md 第九节；画面在 towns/host/passer.inc。
// 广场场景 +0xe8 管路人（+0x29 能不能来人，+0x418 是谁，+0x41c 走向：1 右 3 左 4 停），+0x100 是他的小人。横坐标 -112 到 1212 走完一趟，每拍 4。
static LBPasser pass;static _Atomic float passGoal;           // passGoal：画面上的人走完了几成，原程序的小人跟着他走
static _Atomic uint64_t passBeat;                             // 画面最后一次来问的时刻：没有画面时原程序照自己的步子走
static struct{int what[16];_Atomic unsigned asked,done;}play; // 要画面演的，按次序；演完一样 done 加一
static int passSeen(void){return clock_gettime_nsec_np(CLOCK_UPTIME_RAW)-atomic_load(&passBeat)<200000000ull;}
void lb_passer(LBPasser *p,int serial,float along){*p=pass;if(serial==pass.serial)atomic_store(&passGoal,along);atomic_store(&passBeat,clock_gettime_nsec_np(CLOCK_UPTIME_RAW));}
int lb_play(void){unsigned n=atomic_load(&play.done);return n==atomic_load(&play.asked)?0:play.what[n%16];}
void lb_played(void){atomic_fetch_add(&play.done,1);}
// 有没有画面在演。只看时刻会被一次卡顿骗过去（重画一张纸、读一次盘都可能超过 0.2 秒），所以隔久了先走十二帧等它来问，还不来才算没有；
// 认定没有以后就不再每一步都等，直到它又来
static int passLive(uint8_t *m){
    static uint64_t gone;const uint64_t b=atomic_load(&passBeat);
    if(passSeen())return 1;if(b==gone)return 0;
    for(int i=0;i<12;i++){CALL(void,0x171a00,void*)(m);if(passSeen())return 1;}
    gone=atomic_load(&passBeat);return 0;
}
static void act(int what,int wait){
    uint8_t *m=*AT(uint8_t**,0x5499e0),was=m[0x94];m[0x94]=1;       // 等的时候不收按键，和原程序自己等动画一样
    if(!passLive(m)){m[0x94]=was;return;}
    unsigned n=atomic_load(&play.asked);play.what[n%16]=what;atomic_store(&play.asked,n+1);
    while(wait&&(int)(atomic_load(&play.done)-n)<=0&&passLive(m))CALL(void,0x171a00,void*)(m);
    m[0x94]=was;
}
static int passThere(uint8_t *w){return *(uint64_t*)(w+*(int64_t*)(*(uint8_t**)w-0x20)+0x30)!=0;}
static void (*oldPasser)(uint8_t*);
static void passer(uint8_t *e){
    uint8_t *w=*(uint8_t**)(*(uint8_t**)(e+0x18)+0x100);int *way=(int*)(e+0x41c);
    if(!passThere(w)){
        pass.on=0;oldPasser(e);if(!passThere(w))return;
        pass.woman=CALL(int,0xe4a60,void*)(person(*(int*)(e+0x418)))!=0;pass.serial++;pass.on=1;atomic_store(&passGoal,0);
        const int to=pass.woman?3:1;                          // 画好的行人里男的朝右、女的朝左走：来的那一刻按这个定从哪边进
        if(*way!=to&&passSeen()){int64_t at[2]={to==1?-112:1212,500};*way=to;VT(void,w,5,void*,int64_t*)(w,at);CALL(void,0x167b0,void*,int)(w+8,to==1);}
        return;
    }
    if(!passSeen()){oldPasser(e);return;}
    const float g=atomic_load(&passGoal);
    for(int n=0;n<340&&passThere(w);n++){const int64_t x=*(int64_t*)(w+0x38);const float s=*way==1?(x+112)/1324.f:(1212-x)/1324.f;if((g<1&&s>=g)||(*way!=1&&*way!=3))break;oldPasser(e);}
    if(!passThere(w))pass.on=0;
}
static void (*oldMeet)(uint8_t*,int);
static void meet(uint8_t *v,int who){act(LB_MEET,1);oldMeet(v,who);act(LB_BYE,0);}
// 出战的人照原程序的次序挑（acca0–acd98），剑术和能不能出战都问它的函数
static int champion(void){
    const int none=CALL(int,0x72c20,void)()&255?0xf4:0xec;int who=CALL(int,0xf32e0,void*,int)(W(0x20+0x3a50),8);
    if(who!=none)return who;
    who=CALL(int,0xf32e0,void*,int)(W(0x20+0x3a50),1);
    if(who!=none&&CALL(int,0xe70c0,void*)(person(who))&255&&CALL(int,0xe6630,void*,int)(person(who),5)>CALL(int,0xe6630,void*,int)(person(hero()),5))return who;
    return hero();
}
static void (*oldBrawl)(uint8_t*);
static void brawl(uint8_t *v){pass.hero=hero();pass.fighter=champion();LOG("[陆上单挑] 出战 %d 主角 %d",pass.fighter,pass.hero);act(LB_OPEN,0);oldBrawl(v);act(LB_SHUT,0);}
static void brawlFoe(uint8_t *v){act(LB_FOE,1);CALL(void,0xac840,void*)(v);}
static void brawlRun(void *a,void *b,void *c,void *d,int n){act(LB_COME,0);CALL(void,0xb0f10,void*,void*,void*,void*,int)(a,b,c,d,n);act(LB_STAY,1);}
static void brawlSet(void *a,void *b,void *c){if(pass.fighter==pass.hero)act(LB_COME,0);CALL(void,0xb1080,void*,void*,void*)(a,b,c);act(LB_STAY,1);}
static void brawlLost(void *s,int n){CALL(void,0x15e70,void*,int)(s,n);LOG("[陆上单挑] 输一局");act(LB_LOST,1);}
static void brawlWon(void *s,int n){CALL(void,0x16760,void*,int)(s,n);LOG("[陆上单挑] 赢一局");act(LB_WON,1);}
static void dateStrip(unsigned);
static void brawlEnd(void *e){                             // 钱刚结清。原程序进广场时画过一次右上角就不再管，这里重画
    dateStrip(CALL(int,0x14ef40,void)());act(LB_LEAVE,1);CALL(void,0xb0140,void*)(e);}
