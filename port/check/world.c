// 第三关的剧本：把 bridge.c 整个包进来编（原文件不动），页面层换成按剧本自动答的，其余全是原程序和我们真在用的规则代码。
// 内核一到标题，就在游戏自己的线程上从头做完十来步；每步把世界、随机数、存档原样写出来，原生和译文两边逐字节比。
#define logbook_install realInstall
#define logbook_title_here scriptNone
#define logbook_title scriptTitle
#define logbook_heroes scriptHeroes
#define logbook_street scriptStreet
#define logbook_menu scriptMenu
#define logbook_trade scriptTrade
#define logbook_tavern scriptTavern
#define logbook_tavern_pick scriptTavernPick
#define logbook_say scriptSay
#define logbook_name scriptName
#define logbook_landing scriptLanding
#define logbook_goods scriptGoods
#define logbook_slots scriptSlots
#define logbook_crew scriptCrew
#define logbook_gift scriptGift
#define logbook_card scriptCard
#define logbook_people scriptPeople
#define logbook_oldmap scriptOldmap
#define logbook_hall scriptHall
#define logbook_hall_pick scriptHallPick
#define logbook_hall_night scriptHallNight
#include "bridge.c"
#undef logbook_install
#undef logbook_title_here
#undef logbook_title
#undef logbook_heroes
#undef logbook_slots
#undef logbook_street
void logbook_title_here(void);int logbook_title(LBMenu*);int logbook_heroes(LBHeroes*);void logbook_street(void);
void logbook_install(void){realInstall();if(getenv("SCRIPT_OUT")){*AT(uint8_t*,0x376d470)=1;CALL(void,0x2b7370,unsigned)(20261224);}}      // 原版头一次掷骰子（8c4e0）拿当前时间当种子：开机就先定死
#include <sys/stat.h>
#include <mach/mach.h>
uint64_t dm_guest_frame(void);
static const char *outDir(void){return getenv("SCRIPT_OUT");}
#define SAID(...) do{fprintf(stderr,"[剧本] ");fprintf(stderr,__VA_ARGS__);fputc('\n',stderr);}while(0)
// ---------- 自动答 ----------
static void seedNow(unsigned v){CALL(void,0x8c4e0,int)(2);CALL(void,0x2b7370,unsigned)(v);}
static int want[32],nWant,wantAt,saidN;static FILE *words;     // 菜单依次选哪一项（id），用完就取消
int scriptMenu(LBMenu *m){
    int r=-1;if(wantAt<nWant)r=want[wantAt++];else if(m->cancel>=0)r=m->cancel;else for(int i=m->n-1;i>=0&&r<0;i--)if(m->item[i].on)r=m->item[i].id;
    if(words){fprintf(words,"menu %d",r);for(int i=0;i<m->n;i++)fprintf(words,"|%d%s%s",m->item[i].id,m->item[i].on?"+":"-",m->item[i].text);fputc('\n',words);}SAID("菜单 %s 共 %d 项，选 %d",m->title?m->title:"",m->n,r);return r;
}
void scriptSay(const LBSay *s,int(*ask)(void*),void *with,int *got){saidN++;if(words)fprintf(words,"say %s: %s\n",s->who,s->text);if(ask)*got=ask(with);atomic_store(&lbOpen,0);}
int scriptName(LBName *n){return 1;}
int scriptCrew(LBCrew *c){lb_crew_auto(1,c);SAID("分水手：平均");return 1;}void scriptGift(int k,LBItem *t){}void scriptCard(LBPerson *p){}int scriptPeople(LBFolk *f){return -1;}void scriptOldmap(LBOldMap *m){}
int scriptLanding(LBFind *f){return 0;}
int scriptGoods(LBGoods *g){return 0;}
int scriptTavernPick(LBTavern *t,LBMenu *m){return -1;}
static int tavernGo[16],nTav,tavAt;
int scriptTavern(LBTavern *t){if(t->asking){SAID("酒馆问：%d，答应",t->asking);return TV_YES;}const int r=tavAt<nTav?tavernGo[tavAt++]:TV_LEAVE;if(r==TV_CREW)t->goal=TG_FULL;SAID("酒馆动作 %d（水手 %d，要 %d，满 %d，能不能 %d %s）",r,t->crew,t->need,t->cap,r<TV_ACTS?t->on[r]:1,r<TV_ACTS&&t->why[r][0]?t->why[r]:"");return r;}
static int hallGo[16],nHall,hallAt;                          // 店里依次点哪一行（那一行的 act），点完就走
int scriptHall(LBHall *h){if(h->asking)return HL_YES;if(hallAt>=nHall)return -1;const int a=hallGo[hallAt++];for(int i=0;i<h->n;i++)if(h->row[i].act==a){SAID("店 %d 点「%s」%s",h->place,hpSay(h->row[i].name),h->row[i].on?"":"（灰）");return h->row[i].on?i:-1;}SAID("店 %d 没有这一行 %d",h->place,a);return -1;}
int scriptHallPick(LBHall *h,LBMenu *m){return -1;}int scriptHallNight(LBHall *h){return 0;}
static int buyN,sellN;static int64_t dealt[4];
void scriptTrade(void){                                    // 买：头一样货买 buyN 舱；卖：头一条船头一格卖 sellN 舱
    SAID("交易所 %s：货 %d 样，船 %d 条，钱 %lld",hpSay(tr.town),tr.nWares,tr.nShips,(long long)tr.gold);for(int i=0;i<tr.nWares;i++)SAID("  货 %d %s 价 %lld 剩 %d 行情 %d",tr.ware[i].id,hpSay(tr.ware[i].name),(long long)tr.ware[i].price,tr.ware[i].left,tr.ware[i].rate);
    for(int i=0;i<buyN;i++)lb_trade_do(0,T_BUY+i%(tr.nWares?tr.nWares:1));for(int i=0;i<sellN;i++)lb_trade_do(0,T_SELL);
    dealt[0]=tr.buy;dealt[1]=tr.sell;const int ok=lb_trade_close(buyN||sellN);SAID("  买 %lld 卖 %lld 成交 %d",(long long)dealt[0],(long long)dealt[1],ok);if(!ok)lb_trade_close(0);
}
// ---------- 记下来 ----------
int dm_guest_as_contains(uintptr_t a);static uint64_t asBase(void){static uint64_t b;if(!b){uint64_t p=*AT(uint64_t*,0x549698);if(!dm_guest_as_contains(p))p=*AT(uint64_t*,0x5499e0);for(b=p&~0xfffffull;dm_guest_as_contains(b-0x100000);b-=0x100000);while(dm_guest_as_contains(b-0x4000))b-=0x4000;}return b;}
static uint64_t flat(uint64_t v){                         // 指针换成“哪一块＋多远”：两边装的地址不同，内容要能比
    for(int i=0;i<g_nmod;i++)if(v-(uint64_t)g_mod[i].base<g_mod[i].size)return 0xa000000000000000ull|(uint64_t)i<<48|(v-(uint64_t)g_mod[i].base);
    if(v>>32&&dm_guest_as_contains(v))return 0xb000000000000000ull|(v-asBase());return v;
}
static int stepN;static uint64_t stepAt;
static void song(void){                                    // SCRIPT_SONG：每做完一步换一首（score.h 用的就是这两个函数），隔一步先淡出。开、收解码线程的都在这里头
    static int k;if(!getenv("SCRIPT_SONG"))return;uint8_t *bank=*AT(uint8_t**,0x549900);if(k%2)CALL(void,0x130590,void*,int)(bank,200);
    CALL(void,0x1302b0,float,void*,int,int,int)(0,bank,4+k%7,0,1);CALL(void,0x130430,float,void*,int,int,int)(0,bank,20+k%5,2,1);k++;
}
static void put(const char *name,const void *p,size_t n){char f[1200];snprintf(f,sizeof f,"%s/%02d-%s",outDir(),stepN,name);FILE *o=fopen(f,"wb");if(!o)die("写不了 %s",f);fwrite(p,1,n,o);fclose(o);}
static void mark(const char *name){                        // 一步做完：世界（船队、人物、物品、城、船、商会、订单……整段）和全程序别的数据区
    char f[64];const uint64_t t=clock_gettime_nsec_np(CLOCK_MONOTONIC);static uint64_t w[0x25000/8*2];const uint64_t *s=(uint64_t*)W(0);const size_t n=sizeof w/16;for(size_t i=0;i<n;i++)w[i]=s[i],w[n+i]=flat(s[i]);      // 前半原样，后半把指针换算过：两样有一样相同就是同（有的数据碰巧长得像指针）
    snprintf(f,sizeof f,"世界-%s",name);put(f,w,sizeof w);
    uint8_t *g=FLEET(meFleet());int64_t v[]={*(int*)W(0x10),*(int64_t*)ledgerGold(),g[0x78],g[0x79],hero(),saidN,CALL(int,0x2b7380,void)()};      // 末一个：掷一次原程序的骰子，两边的骰子走到哪也得一样
    put("数",v,sizeof v);SAID("%02d %s：第 %lld 天，钱 %lld，在 %lld，疲劳 %lld，说过 %lld 句，骰子 %lld，用了 %.1f 毫秒",stepN,name,(long long)v[0]/48,(long long)v[1],(long long)v[2],(long long)v[3],(long long)v[5],(long long)v[6],stepAt?(t-stepAt)/1e6:0);
    song();if(words){fflush(words);}stepN++;stepAt=clock_gettime_nsec_np(CLOCK_MONOTONIC);
}
static void live(int n,int port){bookDays(48*n,port);}
static void shop(int place,const int *pick,int n){memcpy(hallGo,pick,n*sizeof *pick);nHall=n;hallAt=0;uint8_t *stage=*AT(uint8_t**,0x549698);const int was=*(int*)(stage+0x18);*(int*)(stage+0x18)=place;hpInside(place);*(int*)(stage+0x18)=was;nHall=0;}
static void quotes(void){                                  // 97 座城、105 种货：买价、两档卖价、涨跌
    static int64_t q[97][0x69][4];memset(q,0,sizeof q);int n=0;
    for(int t=0;t<97;t++)for(int g=0;g<0x69;g++){uint8_t *o=TOWN(t);if(!(goodOf(g)[0x16]&1)||goodOf(g)[0x14]>=LB_KINDS)continue;n++;q[t][g][0]=CALL(uint64_t,0x1487e0,void*,unsigned,int)(o,g,5);q[t][g][1]=CALL(uint64_t,0x1484b0,void*,unsigned,int)(o,g,1);q[t][g][2]=CALL(uint64_t,0x1484b0,void*,unsigned,int)(o,g,3);q[t][g][3]=CALL(int,0x148980,void*,unsigned)(o,g)&255;}
    put("各港货价",q,sizeof q);SAID("查价 %d 处，里斯本头几样 %lld %lld %lld",n,(long long)q[0][0][0],(long long)q[0][1][0],(long long)q[0][2][0]);
}
static void slotBytes(int slot,const char *name){          // 存档文件原样抄出来
    char d[1100],p[1200];snprintf(d,sizeof d,"%s",getenv("DM_SAVE"));for(int k=0;k<2;k++){snprintf(p,sizeof p,"%s%s/sc_slot%02d",d,k?".work":"",slot);struct stat s;FILE *f=stat(p,&s)?NULL:fopen(p,"rb");if(!f)continue;void *b=malloc(s.st_size);fread(b,1,s.st_size,f);fclose(f);put(name,b,s.st_size);SAID("存档 %s %lld 字节",p+strlen(d)-4,(long long)s.st_size);free(b);return;}
    SAID("存档没找到 %s",d);put(name,"",0);
}
static void loadSlot(int slot){uint8_t *stage=*AT(uint8_t**,0x549698);*(int*)(stage+0x80)=slot;SAID("读档返回 %lld",(long long)CALL(int64_t,0x73890,void*)(stage)&255);}
void scriptNone(void){if(!outDir())logbook_title_here();else SAID("到标题");}
int scriptTitle(LBMenu *m){if(!outDir())return logbook_title(m);const int load=getenv("SCRIPT_LOAD")!=NULL;for(int i=0;i<m->n;i++)SAID("选单 %d %s",m->item[i].id,m->item[i].on?"":"（灰）");return load?0:1;}      // 0 载入，1 开新局：照编号挑，菜单里的次序会换
static int hero0(void){return getenv("SCRIPT_HERO")?atoi(getenv("SCRIPT_HERO")):0;}
int scriptHeroes(LBHeroes *q){if(!outDir())return logbook_heroes(q);q->at=hero0();SAID("选主角 %d",q->at);seedNow(20261224);return 1;}
int scriptSlots(LBSlot *s,int n,int saving,int at){for(int i=0;i<n;i++)if(s[i].used){SAID("选第 %d 格",i);return i;}return -1;}
static uint64_t spent(void){thread_basic_info_data_t b;mach_msg_type_number_t n=THREAD_BASIC_INFO_COUNT;thread_info(pthread_mach_thread_np(pthread_self()),THREAD_BASIC_INFO,(thread_info_t)&b,&n);return ((uint64_t)(b.user_time.seconds+b.system_time.seconds)*1000000+b.user_time.microseconds+b.system_time.microseconds)*1000;}      // Rosetta 下 CLOCK_THREAD_CPUTIME_ID 的单位是错的，向内核要
static void scriptHere(void);void scriptStreet(void){if(!outDir()){logbook_street();return;}static int once;if(!once++)scriptHere();}
static void scriptHere(void){
    char f[1200];snprintf(f,sizeof f,"%s/99-话",outDir());words=fopen(f,"w");atomic_store(&lbOpen,0);logbook_knock(0);usleep(400000);SAID("剧本开始");stepAt=clock_gettime_nsec_np(CLOCK_MONOTONIC);
    *AT(int*,0x374f7b0+0x88)=1;                             // 总循环的状态：1 是玩着。标题里不是 1，原函数一看就收工
    const int D=getenv("SCRIPT_DAYS")?atoi(getenv("SCRIPT_DAYS")):30;
    seedNow(20261224);static uint8_t sd[0x100];*(int*)(*AT(uint8_t**,0x549698)+0x7c)=hero0();memset(sd,0,sizeof sd);CALL(void,0x7c460,void*,int)(sd,hero0());CALL(void,0x176600,void*,void*)(W(0),sd);mark("开新航程");
    quotes();mark("查货价");const int home=portNow();
    *(int64_t*)ledgerGold()+=20000;lb_read();SAID("主角 %d 在 %s，船 %d 条",hero(),hpSay(townName(home)),lb.nShips);
    buyN=4;sellN=0;shop(1,(int[]){0},1);mark("买货");
    if(getenv("SCRIPT_SLIP"))CALL(int,0x2b7380,void)();      // 验尺子用：故意多掷一次骰子
    live(1,home);mark("过一天");
    tavernGo[0]=TV_CREW;nTav=1;tavAt=0;shop(4,NULL,0);mark("招水手");
    buyN=0;sellN=2;shop(1,(int[]){0},1);mark("卖货");
    bookSave(3);slotBytes(3,"存档一");mark("存档");
    live(3,-1);mark("海上三天");loadSlot(3);mark("读回来");bookSave(4);slotBytes(4,"存档二");mark("再存一份");
    live(D,home);mark("过一个月");quotes();bookSave(5);slotBytes(5,"存档三");mark("月底");
    double all=0,top=0;for(int k=0;k<100;k++){const uint64_t a=clock_gettime_nsec_np(CLOCK_MONOTONIC);live(1,home);const double ms=(clock_gettime_nsec_np(CLOCK_MONOTONIC)-a)/1e6;all+=ms;if(ms>top)top=ms;}mark("再过一百天");
    uint64_t c0=clock_gettime_nsec_np(CLOCK_PROCESS_CPUTIME_ID),t0=spent();const uint64_t f0=dm_guest_frame(),w0=clock_gettime_nsec_np(CLOCK_MONOTONIC);while(clock_gettime_nsec_np(CLOCK_MONOTONIC)-w0<3000000000ull)lb_pump();
    const double fr=dm_guest_frame()-f0;task_vm_info_data_t vi;mach_msg_type_number_t vn=TASK_VM_INFO_COUNT;task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&vi,&vn);
    SAID("量 格 %.5f 最重一天 %.2f 帧主线程 %.3f 帧全程序 %.3f 帧率 %.1f 占用 %.0f",all/4800,top,(spent()-t0)/1e6/fr,(clock_gettime_nsec_np(CLOCK_PROCESS_CPUTIME_ID)-c0)/1e6/fr,fr/3,vi.phys_footprint/1048576.);
    fclose(words);SAID("剧本做完");_exit(0);
}
