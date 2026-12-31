// 三条终极收集线和原程序接的地方，由 bridge.c 引入，跟在 ledger.h 和爱情线后面，在 watch.h 前头。规则在 lamp.c，数在 goods.h
#pragma once
#include "lamp.c"
static const char *itemName(int id);static void sayPlain(int post,const char *u);static void gbk(char *d,size_t n,const char *u);static void soulOut(RulesPerson *r,int post,int berth,uint8_t *p);static uint32_t *trophies(void);static int wonderSea(int port);static int saveSailed;               // watch.h、hunt.h、wonder.h
static int lampDay(void){return *(int*)W(0x10)/48;}
static void lampSeas(void){uint8_t a[97];for(int i=0;i<97;i++)a[i]=CALL(int,0x147490,void*)(TOWN(i))&255;lamp_seas(a);for(int k=0;k<12;k++){const Owner o=ownerOf(162+k);char t[32]="";if(o.kind==4)utf8(t,sizeof t,townName(o.who));lamp_maps(MAP_RUIN[k],*t?t:NULL);}}
static void lampGold(int64_t v,const char *why){if(!v)return;*ledgerGold()+=v;lb_read();saveSoon=1;LOG("[黑市] %s %+lld，手上 %lld",why,(long long)v,(long long)*ledgerGold());}
static LampSeen lampSeen(void){                             // 走过哪些地方：名胜看奇观那本账，遗迹看原程序的记号，海怪看战利品墙那四位
    LampSeen s={.sights=wonderBk.found,.beasts=*trophies()>>24&15};const uint8_t *b=CALL(uint8_t*,0x177c80,void)()+8;if(s.sights>>15&1)s.sights|=1u<<14;      // 马夫拉盖好前后算一处
    for(int i=0;i<25;i++){s.ruins|=(uint32_t)(i!=1&&(b[i*0x10+8]&1))<<i;s.ruin[i]=9;}for(int i=0;i<15;i++)s.sight[i]=wonderSea(SIGHT[i].port);
    for(int i=0;i<97;i++){const int r=CALL(int,0x143310,void*)(TOWN(i))&255;if(r<25)s.ruin[r]=CALL(int,0x147490,void*)(TOWN(i))&255;}return s;
}
static void lampDoors(void){                                // 遗迹的门：听人说过的，照原函数打开。原程序记在城这条记录里，跟着原存档走
    static const uint8_t DOOR[25]={11,0,10,10,9,10,11,9,11,9,11,9,11,11,11,9,11,11,11,11,11,11,9,11,11};      // 每座走哪扇门（9 遗迹 10 教堂 11 城门），抄自后三位主角开局的世界
    const LampSeen s=lampSeen();const uint32_t d=lamp_doors(&s);if(!d)return;for(int i=0;i<97;i++){const unsigned r=CALL(int,0x143310,void*)(TOWN(i))&255;if(r<25&&d>>r&1&&!(*(uint32_t*)(TOWN(i)+0x14)>>DOOR[r]&1)){CALL(void,0x143490,void*,int,int)(TOWN(i),DOOR[r],1);saveSoon=1;LOG("[遗迹] 城 %d 的门开了，第 %d 处",i,r);}}
}
// ---------- 三艘终极船 ----------
static int lampFlag(void){uint8_t *f=FLEET(meFleet());return f[0x20]==NOSHIP?0:lamp_which(f[0x20]);}      // 旗舰是哪一艘，0 是平常的船
// 原函数手里的“船”有三种：船籍簿上的一条（100 号往后是各家共用的图纸船）；出海以后海面上的替身（177c00 那张表，一格 0x38，共 20 格），18 号函数问得出它是哪条；改造页上那条临时的
static int lampShipNo(void *o){                              // 船籍簿上几号，不在上头是 -1
    int64_t d=(uint8_t*)o-SHIP(0),size=SHIP(1)-SHIP(0);if(d>=0&&d<100*size&&d%size==0)return (int)(d/size);
    d=(uint8_t*)o-(CALL(uint8_t*,0x177c00,void)()+8);if(d<0||d>=20*0x38||d%0x38)return -1;const int id=VT(int,o,18,void*)(o);return id>=0&&id<100?id:-1;
}
static int lampOf(void *o){return o==RM?rfLegend:lamp_which(lampShipNo(o));}      // 是哪艘终极船，0 不是
static int keelStout(void *o);static int (*oldStout)(void*);static int stout(void *o){const int k=lampOf(o);if(k)return LEGEND[k].stout+oldStout(o)-oldStout(SHIP(100+LEGEND[k].hull));return oldStout(o)+keelStout(o);}      // 原函数 12d750：满耐久。终极船底子厚，装甲照原版往上加
// 原函数 12ee40：给一条船加减耐久，压在 0 到满耐久之间。暴风雨、撞险、修船、海怪、饿着走，二十二处都叫它；它自己抄了一份满耐久，不走 12d750，
// 一扣就把郑和宝船 260 压成底船的 80（内测 某位玩家）。照原样算，满数问 stout
static void (*oldMend)(void*,int);static void mend(void *o,int by){const int v=VT(int,o,11,void*)(o)+by,top=CALL(int,0x12d750,void*)(o);VT(void,o,15,void*,int)(o,v<=0?0:MIN(v,top));}
static const char *townU(int i){static char s[48];utf8(s,48,townName(i));return s;}
static int lampAt=-1;                                       // 刚到手的那条停进了哪座港的船坞，-1 是编进船队了
static int lampBuild(int which,int port){                   // 照那一型的图纸造一条，改名，编进船队；五条满了就停进船坞，在城里是眼下这座 port，在海上（-1）是上一座靠过的港；停补给站不改它，还没开港的城进不去，万一记着的是这样的，停里斯本。97 座城的码头都有船坞，存取船只不用造船厂（内测 某位玩家：当成取不出来，其实是没人说停在哪）
    lampAt=-1;const int id=ledgerBuild(LEGEND[which].hull);if(id==NOSHIP){LOG("[黑市] 船籍簿满了，%s 先记着",LEGEND[which].name);return 0;}uint8_t *o=SHIP(id),*q=FLEET(meFleet());
    char *name=(char*)VT(const char*,o,3,void*)(o);char gb[32];gbk(gb,sizeof gb,LEGEND[which].name);if((uint8_t*)name>o&&(uint8_t*)name<o+0x46)memcpy(name,gb,MIN(strlen(gb),18)+1);      // 名字就写在船这条记录里，最多九个字
    lamp_ship(which,id,lampDay());int slot[5],n=0;for(int k=0;k<5;k++)if((slot[k]=q[0x20+k*0x10])!=NOSHIP)n++;
    if(n<5){int to[5],m=0;for(int k=0;k<5;k++)to[k]=NOSHIP;for(int k=0;k<5;k++)if(slot[k]!=NOSHIP)to[m++]=slot[k];to[m]=id;reorder(q,to);o[0x50]=noOne();}
    else{if(port<0)port=CALL(int,0xf26f0,void*)(POSTS);o[0x54]=lampAt=port<97&&TOWN(port)[0x10]&1?port:11;}
    LBShip s;readShip(&s,id,0);VT(void,o,15,void*,int)(o,s.durMax);VT(void,o,17,void*,int)(o,n<5?s.need:0);*(uint16_t*)(o+0x46)=*(uint16_t*)(o+0x48)=n<5?50*s.stores:0;readShip(&s,id,0);
    LOG("[黑市] %s 到手：船 %d，型 %d，耐久 %d/%d，船队里原有 %d 条，%s %d %s",LEGEND[which].name,id,s.type,s.dur,s.durMax,n,lampAt<0?"编进船队":"停在",o[0x54],lampAt<0?"":townU(lampAt));saveSoon=1;return 1;
}
static void lampFeat(int which,const char *tag,const char *say){           // 得成就、得船那一整屏，和名胜、奇观同一种排法
    static SVSight p;memset(&p,0,sizeof p);p.built=2;snprintf(p.art,sizeof p.art,"%s",LEGEND[which].art);snprintf(p.tag,sizeof p.tag,"%s",tag);snprintf(p.name,sizeof p.name,"%s",LEGEND[which].name);if(lampAt<0)snprintf(p.say,sizeof p.say,"%s",say);else snprintf(p.say,sizeof p.say,"%s船队满了，先停在%s。要换上它，去那儿的码头，进船坞，选交换船舶。",say,townU(lampAt));
    snprintf(p.why,sizeof p.why,"成就　%s",LEGEND[which].feat);for(int i=0;i<2;i++)snprintf(p.gain[i],sizeof p.gain[i],"%s",LEGEND[which].gift[i]);logbook_ruin(&p);
}
static void lampLost(int hull){lamp_sunk(hull,lampDay());}      // ledger.h 除名的时候叫
// 已经被剧情换掉的（见 shells/door.h 的 grant）：小账上还记着那个号，那号上坐的却是剧情给的船。船型对不上，或者船型一样、名字是图纸上的本名（起船时一定写上终极船的名字）。
// 剧情那条留给玩家，变回平常的船；终极船当作丢了，今天就回来，走 lampCome 那条老路。改装、捏的样子、船首像已经被写没了，回来的是出厂的样子
static void lampSwapped(void){for(int k=1;k<=LG_SHIPS;k++){const int id=lamp_book()->hull[k]-1;if(id<1||id>4)continue;uint8_t *o=SHIP(id);const int there=VT(int,o,2,void*)(o)&255,plan=CALL(uint8_t*,0x177ce0,void)()[0x87e0+id];
    if(there&&o[0x51]==LEGEND[k].hull&&(plan<100||plan>0xce||strcmp(VT(const char*,o,3,void*)(o),VT(const char*,SHIP(plan),3,void*)(SHIP(plan)))))continue;
    lamp_sunk(id,lampDay());lamp_book()->back[k]=lampDay();if(there){const int top=CALL(int,0x12d750,void*)(o);if(VT(int,o,11,void*)(o)>top)VT(void,o,15,void*,int)(o,top);}LOG("[终极] %s的 %d 号早先被剧情写成了型 %d：那条留下，%s今天回来",LEGEND[k].name,id,o[0x51],LEGEND[k].name);}}
static int lampCome(void){const int k=lamp_home(lampDay());if(k&&lampBuild(k,-1)){char t[200];if(lampAt<0)snprintf(t,sizeof t,"提督，%s回来了！不知道是谁把它拖回来的，就停在外头。",LEGEND[k].name);else snprintf(t,sizeof t,"提督，%s回来了！不知道是谁把它拖回来的，停在%s。船队满了，要换上它，去那儿的码头，进船坞，选交换船舶。",LEGEND[k].name,townU(lampAt));sayPlain(2,t);return 1;}return 0;}
static int lampCost(void){                                  // 郑和宝船每个月的开销
    long long pay;const int k=lamp_month(lampDay(),(long long)*ledgerGold(),&pay);if(!k)return 0;if(pay)lampGold(-pay,"郑和宝船的开销");LOG("[黑市] 郑和宝船这个月：%d，欠 %d 个月",k,lamp_owed());if(k==1)return 0;
    char t[160];if(k==3)snprintf(t,sizeof t,"提督，郑和宝船欠的养船钱都补齐了，水手们干活又有劲了。");
    else{const int id=lamp_book()->hull[LG_RETURN]-1;if(id>=0){LBShip s;readShip(&s,id,0);VT(void,SHIP(id),15,void*,int)(SHIP(id),MAX(s.durMax/10,s.dur-s.durMax/10));}snprintf(t,sizeof t,"提督，这个月养郑和宝船的十五万金币，我们付不出来。没钱修，船又旧了一些。");}
    sayPlain(2,t);return 1;
}
// ---------- 七件宝贝作用在原程序里的两样，别的在海面和海战（标志字高位，goods.h） ----------
static int (*oldAbility)(void*,int);
static int ability(void *p,int what){                       // 原函数 e6630：这个人的某样本事。黑曜石镜照自家的伙伴，乌兹钢刀只认主角的剑术
    int v=oldAbility(p,what);if(!lamp_count()||v<=0||!(CALL(uint8_t,0xe55a0,void*)(p)&1))return v;const int flag=lampFlag();
    int up=lamp_pct(GD_MIRROR,flag);if(what==5&&(uint8_t*)p==person(hero()))up+=lamp_pct(GD_BLADE,flag);return v+v*up/100;
}
int lb_reach(void);LampSeen lbSeen;int lbFlag;static void lampShelf(void){lampSeas();lbSeen=lampSeen();lbFlag=lampFlag();}      // 翻开日志：收藏那一页要的
// ---------- 雨夜码头 ----------
static int lampTell(int part,int town,int how){LampSay s[LAMP_SAY];const int n=lamp_say(part,town,s);if(n)logbook_lamp(town,hero(),s,n,how);return running();}   // how 见 bridge.h 的 LH_*
static int lampNight(int port){                             // 从海上上岸，进城以前。暗号对上了就见那位商人，天亮才进城。演了返回 1
    const int on=lamp_on()&&coreAir.lamp==(unsigned)port+1;coreAir.lamp=0;if(!lamp_on())return 0;lampSeas();lampDoors();      // 老存档里早就听过的，进城时补开
    if(lamp_book()->deep==DEEP_NONE&&(*trophies()>>24&15)==15){lb_read();if(!lampTell(LL_FORKS,port,LH_FIRST|(on?0:LH_LAST)))return 1;lamp_book()->deep=DEEP_TOLD;lamp_book()->forks=4;saveSoon=1;LOG("[终极] 四支鱼叉齐了，城 %d",port);if(!on)return 1;}      // 四种海怪都打过：进的下一座城
if(!on||lamp_sky(port,0)<0)return 0;lb_read();
    const int good=lamp_sea(port);LOG("[黑市] 城 %d，%s的商人，%s，买过 %d 件",port,GOOD_SEA[good],GOOD[good].name,lamp_count());
    if(!lampTell(LL_NIGHT,port,LH_FIRST|LH_RAIN))return 1;lamp_met(port);const int buy=logbook_lamp_ware(good,(int64_t)*ledgerGold(),lamp_count());if(!running())return 1;
    if(!buy||!lamp_buy(port,(long long)*ledgerGold())){lampTell(LL_BYE,port,LH_RAIN);logbook_lamp_close();saveSoon=1;return 1;}
    lampGold(-GOOD[good].cost,GOOD[good].name);logbook_lamp_got(good,lamp_count());if(!running()||!lampTell(LL_SOLD,port,LH_RAIN))return 1;
    if(lamp_count()==GD_ALL){if(!lampTell(LL_WHOLE,port,LH_RAIN))return 1;logbook_lamp_close();lampBuild(LG_RETURN,port);lampFeat(LG_RETURN,"千金散尽还复来","船头盘着一条金龙，船尾盖着金顶楼阁，桅杆上挂满红帆。这样的宝船，世上只剩这一条，如今归你了。");}
    logbook_lamp_close();saveSoon=1;return 1;
}
// ---------- 太平洋正中那一仗：原版的船队表不动，另捏五条 ----------
// 两处终点和复活节岛在海图哪一格，和 play/landmark/marks.h 的 icebound、reef、rapanui 一致
enum{ICE_X=1475,ICE_Y=84,REEF_X=216,REEF_Y=588,ISLE_X=490,ISLE_Y=813};static int lampWait,kingBeat,kingFlag;static void kingWon(int won){kingBeat=won;}
static int lampNear(int x,int y,int cells){const uint8_t *q=FLEET(meFleet());int64_t dx=llabs(*(int64_t*)(q+0x68)-x*16);if(dx>20000)dx=40000-dx;const int64_t dy=*(int64_t*)(q+0x70)-y*16;return dx*dx+dy*dy<=(int64_t)cells*cells*256;}
// 这一仗的难易只动原版就有的两样本事。炮术 400：原版的式子里过了 300，射程加成从 4 格跳到 13 格，他能在我们够不着的地方先开炮；提到 500 宝船也打不过，压到 300 宝船毫发无伤。
// 手下四位船长剑术 120，不跟着主角涨：原先照提督的算，水手少的旗舰（荷兰人号）二三十秒就被接舷杀光。量过的局数见 交接/交付/终极收集.md
enum{KING_AIM=400,KING_MATE=120};
static void kingShip(RulesShip *h,int id,const RulesPerson *lord){shipBook(h,id,0);h->hp=h->hpMax;h->crew=lord?h->cap:MAX(h->need,(h->need+h->cap)/2);h->captain=lord?LAMP_LORD:-1;h->gunnery=lord?lord->aim[0]:100;h->fight=lord?lord->sword[0]:100;h->luck=lord?lord->quick:50;}
static void kingLord(RulesPerson *r,int nth,const char *name){       // 当家的本事照原版提督里剑术第几高的抄，人是我们自己的：不写回原版的人物表
    int who[8],sword[8],n=0;for(int f=0;f<0x45;f++){if(f==(int)meFleet()||f==62||!(VT(int,FLEET(f),4,void*)(FLEET(f))&255))continue;uint8_t *p=CALL(uint8_t*,0x4cf50,void*)(FLEET(f));if(!p)continue;const int v=abilityOf(p,5),id=CALL(int,0xe3d90,void*)(p);int i=n<8?n++:v>sword[7]?7:-1;if(i<0)continue;while(i>0&&sword[i-1]<v)who[i]=who[i-1],sword[i]=sword[i-1],i--;who[i]=id;sword[i]=v;}
    if(!n){*r=(RulesPerson){.id=-1,.bust=-1};return;}soulOut(r,-1,-1,person(who[nth<n?nth:n-1]));r->id=LAMP_LORD;r->health=0;
    r->hp=r->hpMax;r->bust=LAMP_BUST;snprintf(r->name,sizeof r->name,"%s",name);
}
static int lampSail(CoreReport *r){                        // 开战的那一班：旗舰是海上君王号，另外四条是他从各片海抢来的最好的船
    static const int HULL[5]={15,33,29,23,26},COURSE[5]={10,10,10,8,10};if(!lampWait)return 0;lampWait=0;kingFlag=lampFlag();CoreSail *s=&r->sail[0];memset(s,0,sizeof *s);s->as=SAIL_FOE;s->tale=1;RulesFleet *f=&s->fleet;f->id=LAMP_FOE+1;f->dx=60;f->dy=20;f->port=0;f->crest=-1;kingLord(&f->lord,0,"埃夫里");
    {RulesPerson me;soulOut(&me,-1,-1,person(hero()));RulesPerson *l=&f->lord;l->hpMax=l->hp=MIN(500,MAX(l->hpMax,me.hpMax*6/5));for(int h=0;h<6;h++){l->sword[h]=MIN(900,MAX(l->sword[h],me.sword[h]*6/5));l->aim[h]=MIN(900,MAX(l->aim[h],me.sword[h]*6/5));l->dazed[h]=MAX(l->dazed[h],l->sword[h]*3/4);}l->quick=MAX(l->quick,90);
        for(int h=0;h<6;h++)l->aim[h]=KING_AIM;}

    for(int k=0;k<5;k++){int id=-1;for(int j=100;j<=0xce;j++)if(SHIP(j)[0x51]==HULL[k]){id=j;break;}if(id<0)continue;RulesShip *h=&f->ship[f->nShips++];kingShip(h,id,&f->lord);if(k)h->fight=KING_MATE;h->hpMax=h->hp=h->hpMax+((~h->flags>>2&1)+(~h->flags>>3&1))*COURSE[k];h->flags|=12;h->gun=5;h->banks=MAX(h->banks,3);if(!k)h->hpMax=h->hp=LEGEND[LG_KING].stout,h->flags|=LG_KING<<LG_BIT,snprintf(h->name,sizeof h->name,"%s",LEGEND[LG_KING].name);}
    r->nSails=1;LOG("[终极] 开打：%d 条，耐久 %d %d %d %d %d，剑术 %d 炮术 %d 生命 %d 等级 %d",f->nShips,f->ship[0].hpMax,f->ship[1].hpMax,f->ship[2].hpMax,f->ship[3].hpMax,f->ship[4].hpMax,f->ship[0].fight,f->ship[0].gunnery,f->lord.hpMax,f->lord.levels);return 1;
}
// ---------- 海上、酒馆 ----------
static int lampScene(int part,int how){LOG("[终极] 演第 %d 段",part);if(!lampTell(part,0,LH_FIRST|how))return 0;return 1;}
static int lampEnd(void){                                   // 两处终点。冰里的荷兰人号；太平洋正中的五条船，一天只打一回
    LampBook *b=lamp_book();const int day=lampDay();
    if(b->far==FAR_TOLD&&lampNear(ICE_X,ICE_Y,4)){
        if(!lampScene(LL_ICE,0))return 1;logbook_lamp_close();if(!lampBuild(LG_DUTCH,-1))return 1;b->far=FAR_DONE;lampFeat(LG_DUTCH,"北边的冰裂开了，船浮了起来","八十年来，它的鬼魂在好望角外头托过路的船捎信，船身一直冻在冰里。现在冰裂了，它又能出海了。");fillStores();saveSoon=1;return 1;}
    if(b->deep==DEEP_TOLD&&lampNear(REEF_X,REEF_Y,4)&&day!=b->met_){b->met_=day;if(lampScene(LL_FLEET,LH_LAST))lampWait=1,kingBeat=0;return 1;}
    return 0;
}
static int lampFought(int result){                          // 和埃夫里打完了：0 拿下或击沉，别的是脱离、走脱
    LOG("[终极] 打完，结果 %d，赢 %d",result,kingBeat);LampBook *b=lamp_book();
    {uint8_t *q=FLEET(meFleet());char t[200]="";int k=0;for(int j=0;j<5;j++)if(q[0x20+j*0x10]!=NOSHIP){LBShip v;readShip(&v,q[0x20+j*0x10],0);k+=snprintf(t+k,sizeof t-k," 型%d %d/%d 水手 %d",v.type,v.dur,v.durMax,v.crew);}LOG("[终极] 我方剩：%s",t);}
if(result||!kingBeat){lampScene(kingFlag==LG_RETURN?LL_LOST:LL_SMALL,LH_LAST);return 1;}
    if(!lampScene(LL_WON,0))return 1;logbook_lamp_close();if(!lampBuild(LG_KING,-1))return 1;b->deep=DEEP_DONE;lampFeat(LG_KING,"太平洋正中，五条船都降了旗","英国人以为这条船早在船厂里烧掉了。埃夫里开着它又跑了二十八年，今天头一回打输。");fillStores();saveSoon=1;return 1;
}
static int wFoe,scTale;static int skillOf(uint8_t*,int,int);static void strike(int);static int lampDrill(void){                 // 测试用：LAMP_DRILL=1，出海第二班起就近挑一支船最多的别家船队开打，报每条船的满耐久（原函数算的）
    static int left=-1;if(left<0)left=getenv("LAMP_DRILL")!=NULL;if(!left||*(int*)W(0x10)<64)return 0;left=0;int n=0;
    for(int i=0;i<0x45;i++){uint8_t *f=FLEET(i);if(i==(int)meFleet()||i==62||!(VT(int,f,4,void*)(f)&255)||!CALL(uint8_t*,0x4cf50,void*)(f))continue;int k=0;for(int j=0;j<5;j++)k+=f[0x20+j*0x10]!=NOSHIP;if(k>n)n=k,wFoe=i;}
    if(!n)return 0;uint8_t *f=FLEET(wFoe);char t[160]="";int k=0;for(int j=0;j<5;j++)if(f[0x20+j*0x10]!=NOSHIP){uint8_t *o=SHIP(f[0x20+j*0x10]);k+=snprintf(t+k,sizeof t-k," 型%d %d/%d",o[0x51],VT(int,o,11,void*)(o),oldStout(o));}const int foe=wFoe;LOG("[验] 和船队 %d 开打：%s",foe,t);const uint8_t *q=FLEET(meFleet());f[0x98]|=8;f[0x78]=0x62;*(int64_t*)(f+0x68)=*(int64_t*)(q+0x68)+24;*(int64_t*)(f+0x70)=*(int64_t*)(q+0x70)+8;strike(foe);wFoe=foe;scTale=1;return 1;
}
static int lampShift(int what,int foe,int result,int open,int free){      // 一班快完的时候叫。说过话返回 1
    if(free&&lampDrill())return 1;
    if(!lamp_on())return 0;if(what==2&&foe>LAMP_FOE&&foe<LAMP_MATE)return lampFought(result);if(what||!free)return 0;if(lampCost()||(running()&&lampCome())||(running()&&lampEnd()))return 1;if(!running())return 0;
    LampBook *b=lamp_book();const LampSeen s=lampSeen();const int part=lamp_next(&s,open);if(part>=0){LOG("[终极] 海上第 %d 段，走过 %d 处，海怪 %x",part,lamp_places(&s),s.beasts);if(!lampScene(part,LH_LAST))return 1;
        if(part==LL_GHOST)b->far=FAR_ONCE;else if(part==LL_CLOSE)b->far=FAR_TWICE;else if(part==LL_LETTER)b->far=FAR_TOLD;else b->forks=part-LL_FORK1+1;saveSoon=1;return 1;}
    if(s.sights>>9&1&&lampNear(ISLE_X,ISLE_Y,8)&&(!b->isle||lampDay()-b->isle>=5)&&fillStores()){b->isle=lampDay();saveSoon=1;sayPlain(2,"提督，岛上的人又送来了甘薯和鸡，水桶也灌满了。");return 1;}      // 复活节岛离哪座港都是十七八天，回回来都补得上
    return 0;
}
static void lampHint(LBTavern *t){                          // 酒馆里有人漏一句
    static const char *const TELLER[]={"角落里的客人","喝多了的炮手","补帆的老头","捕鲸人","跑船的","领航的","没了一只手的水手"};
    lampSeas();const int port=CALL(int,0x14ef40,void)(),day=lampDay();const LampSeen s=lampSeen();int what;const char *say=lamp_hear(port<0||port>96?11:hpLike(port),day,&s,&what);if(!say||t->nSaid>=LB_SAID)return;
    LBWord *w=&t->said[t->nSaid++];memset(w,0,sizeof *w);w->bust=-1;gbk(w->who,sizeof w->who,TELLER[(day/3+what)%7]);gbk(w->say,sizeof w->say,say);saveSoon=1;LOG("[闲话] 第 %d 件：%s",what,say);lampDoors();
}
// 验证台（play/homeport/swaptest.h 的 lamp 一步）：1 半夜在这座城上岸 2 过几天再值一班（四周开阔） 3 直接到手一艘 4 旗舰沉了 5 报数 6 哪艘终极船坐镇，挪到头一条 7 名胜和遗迹走过头几处 8 海怪打赢过哪几种 9 挪到冰里（1）、太平洋正中（2）、复活节岛（3） 10 和埃夫里打完，0 赢 11 平平常常进这座城 12 天涯走到第几步 13 太平洋走到第几步 14 七件都买下 15 话全听过，翻开日志 16 满耐久和原函数对数 17 船各扣掉几点，在村里修 18 改造第几条 19 配成后期玩家的船队 20 把荷兰人号停到这座港的船坞 21 上一座靠过的港硬改成这个 22 停靠一回这处补给站
static int standIn(void);static void standDown(int mine);
static void lampTry(int what,int64_t v){
    uint8_t *q=FLEET(meFleet());
    if(what==1){coreAir.lamp=(uint32_t)v+1;lampNight((int)v);}else if(what==11){coreAir.lamp=0;LOG("[验] 进城 %lld，演了 %d",(long long)v,lampNight((int)v));}else if(what==2){*(int*)W(0x10)+=(int)v*48;LOG("[验] 过 %lld 天，说话 %d",(long long)v,lampShift(0,0,0,1,1));}else if(what==3){lampBuild((int)v,-1);lampFeat((int)v,"验","验");}
    else if(what==20){const int id=lamp_book()->hull[LG_DUTCH]-1;if(id>=0)SHIP(id)[0x54]=v;LOG("[验] 荷兰人号是 %d 号船，摆在 %lld，有没有造船厂 %d",id,(long long)v,TOWN((int)v)[0x14]>>2&1);}
    else if(what==21){POSTS[0x29]=v;LOG("[验] 上一座靠过的港硬改成 %lld，开港没有 %d",(long long)v,v<97?TOWN((int)v)[0x10]&1:0);}
    else if(what==22){const int a=POSTS[0x29];LBWatch w={.what=5,.arg2=(int)v,.x=(int)*(int64_t*)(q+0x68),.y=(int)*(int64_t*)(q+0x70)};lb_watch(&w);LOG("[验] 停靠补给站 %lld：上一座靠过的港 %d→%d",(long long)v,a,POSTS[0x29]);}
    else if(what==4){for(int j=0;j<5;j++)if(q[0x20+j*0x10]!=NOSHIP&&lamp_which(q[0x20+j*0x10])){strikeOff(q,j);break;}}
    else if(what==6){int id[5],n=0;const int me=lamp_book()->hull[v]-1;for(int k=0;k<5;k++)id[k]=NOSHIP;id[n++]=me;for(int k=0;k<5;k++){const int s=q[0x20+k*0x10];if(s!=NOSHIP&&s!=me&&n<5)id[n++]=s;}reorder(q,id);}
    else if(what==7){uint8_t *b=CALL(uint8_t*,0x177c80,void)()+8;wonderBk.found=(1u<<MIN(15,(int)v))-1;for(int i=0,n=(int)v-15;i<25;i++)if(i!=1)b[i*0x10+8]=n-->0?b[i*0x10+8]|1:b[i*0x10+8]&~1;}
    else if(what==8)*trophies()=(*trophies()&~(15u<<24))|(uint32_t)v<<24;else if(what==9){static const int P[4][2]={{0},{ICE_X,ICE_Y},{REEF_X,REEF_Y},{ISLE_X,ISLE_Y}};*(int64_t*)(q+0x68)=P[v][0]*16;*(int64_t*)(q+0x70)=P[v][1]*16;}
    else if(what==23){                                      // 加减耐久和原函数对：图纸船全部、各家船队的每一条，各拿五种眼下耐久、九种加减
        int n=0,bad=0,own=0;for(int id=0;id<=0xce;id++){uint8_t *o=SHIP(id);if(!(VT(int,o,2,void*)(o)&255)&&id<100)continue;const int was=VT(int,o,11,void*)(o),top=CALL(int,0x12d750,void*)(o),mine=top!=oldStout(o);own+=mine;
            for(int a=0;a<5;a++)for(int b=0;b<9;b++){static const int BY[9]={-300,-40,-3,-1,0,1,7,60,400};const int at=a*top/4;VT(void,o,15,void*,int)(o,at);mend(o,BY[b]);const int x=VT(int,o,11,void*)(o);VT(void,o,15,void*,int)(o,at);if(!mine)oldMend(o,BY[b]);const int y=mine?MAX(0,MIN(top,at+BY[b])):VT(int,o,11,void*)(o);n++;if(x!=y&&bad++<4)LOG("[验] RED 船 %d 型 %d：%d%+d 得 %d，该 %d",id,o[0x51],at,BY[b],x,y);}
            VT(void,o,15,void*,int)(o,was);}LOG("[验] 加减耐久：%d 样，不对的 %d；满数是我们自己定的船 %d 条",n,bad,own);}
    else if(what==12)lamp_book()->far=v;else if(what==13)lamp_book()->deep=v,lamp_book()->forks=4;else if(what==14)lamp_book()->bought=v?v:127;else if(what==15){memset(lamp_book()->heard,9,sizeof lamp_book()->heard);lampShelf();logbook_info();}      // 话全听过，翻开日志
    else if(what==10){kingWon(!v);kingFlag=lampFlag();lampFought((int)v);}
    else if(what==16){                                      // 满耐久和原函数对：图纸船全部，各家船队的每一条；海面上有替身的连替身一起
        int n=0,bad=0,m=0;for(int j=100;j<=0xce;j++){const int a=CALL(int,0x12d750,void*)(SHIP(j)),b=oldStout(SHIP(j));n++;if(a!=b)bad++,LOG("[验] RED 图纸船 %d 型 %d 满耐久 %d，原函数 %d",j,SHIP(j)[0x51],a,b);}
        for(int f=0;f<0x45;f++){if(f==(int)meFleet()||!(VT(int,FLEET(f),4,void*)(FLEET(f))&255))continue;for(int k=0;k<5;k++){const int id=FLEET(f)[0x20+k*0x10];if(id==NOSHIP)continue;RulesShip r;shipBook(&r,id,0);const int b=oldStout(SHIP(id));m++;if(!lamp_which(id)&&(r.hpMax!=b||r.hp>b))bad++,LOG("[验] RED 船队 %d 第 %d 条 %d 号 %d/%d，原函数 %d",f,k,id,r.hp,r.hpMax,b);
            uint8_t *o=FLEET(f)[0x21+k*0x10]==0x15?0:CALL(uint8_t*,0x4c9a0,void*)(FLEET(f)+0x18+k*0x10);if(o&&CALL(int,0x12d750,void*)(o)!=oldStout(o))bad++,LOG("[验] RED 船队 %d 第 %d 条的替身",f,k);}}
        LOG("[验] 满耐久和原函数对：图纸船 %d，各家船队 %d 条，不同 %d",n,m,bad);}
    else if(what==17){                                      // 自家的船各扣掉 v，在村里修（dbe00）：替身的满数、修完的耐久都要等于真船的满数
        for(int j=0;j<5;j++)if(q[0x20+j*0x10]!=NOSHIP){uint8_t *o=SHIP(q[0x20+j*0x10]);VT(void,o,15,void*,int)(o,CALL(int,0x12d750,void*)(o)-(int)v);}
        const int made=standIn();int top[5]={0};for(int j=0;j<5;j++)if(q[0x20+j*0x10]!=NOSHIP&&q[0x21+j*0x10]!=0x15)top[j]=CALL(int,0x12d750,void*)(CALL(uint8_t*,0x4c9a0,void*)(q+0x18+j*0x10));CALL(void,0xdbe00,void)();standDown(made);
        for(int j=0;j<5;j++)if(q[0x20+j*0x10]!=NOSHIP){uint8_t *o=SHIP(q[0x20+j*0x10]);LOG("[验] 村里修船 第 %d 条 型 %d：修完 %d，满 %d，替身的满数 %d",j,o[0x51],VT(int,o,11,void*)(o),CALL(int,0x12d750,void*)(o),top[j]);}}
    else if(what==19){                                      // 后期玩家的船队：不是终极船的全换战列舰，五条都两层装甲、最重的炮、水手配满，僚舰派上船长
        for(int i=0;i<200;i++){uint8_t *p=person(i);if(i!=hero()&&!(i>30&&i<35)&&!(CALL(uint8_t,0xe55a0,void*)(p)&1))continue;for(int g=0;g<4000&&CALL(int,0xe4bf0,void*)(p)<60;g++)CALL(void,0xe58b0,void*,int,int)(p,100,g&1);*(uint16_t*)(p+0x28)=skillOf(p,0,4);if(i==hero())LOG("[验] 主角 等级 %d 剑术 %d 生命 %d",CALL(int,0xe4bf0,void*)(p),abilityOf(p,5),skillOf(p,0,4));}      // 人也练到两项合计六十级
        int id[5];for(int j=0;j<5;j++){id[j]=q[0x20+j*0x10];if(id[j]==NOSHIP||(!lamp_which(id[j])&&SHIP(id[j])[0x51]!=15))id[j]=ledgerBuild(15);}reorder(q,id);
        for(int j=0;j<5;j++){uint8_t *o=SHIP(id[j]);rfLegend=lamp_which(id[j]);RO=o;memcpy(RM,o,0xa8);for(int g=2;g<4;g++)if(rValue(RM,RF_GEAR+g)!=g)rApply(RF_GEAR+g,g);rApply(RF_GUN,5);memcpy(o,RM,0xa8);
            if(j){o[0x50]=30+j;person(30+j)[0xc]=meHouse();}VT(void,o,15,void*,int)(o,CALL(int,0x12d750,void*)(o));VT(void,o,17,void*,int)(o,CALL(int,0x12e960,void*)(o));*(uint16_t*)(o+0x46)=*(uint16_t*)(o+0x48)=90;
            RulesShip z;shipBook(&z,id[j],!j);LOG("[验] 备战 第 %d 条 型 %d 耐久 %d/%d 水手 %d/%d 炮 %d 炮门 %d 标志 %x 炮术 %d 剑术 %d",j,z.type,z.hp,z.hpMax,z.crew,z.cap,z.gun,z.banks,z.flags,z.gunnery,z.fight);}}
    else if(what==18){uint8_t *o=SHIP(q[0x20+(int)v*0x10]);const int a=VT(int,o,11,void*)(o);refit(q[0x20+(int)v*0x10]);LOG("[验] 改造 型 %d：耐久 %d→%d，满 %d",o[0x51],a,VT(int,o,11,void*)(o),CALL(int,0x12d750,void*)(o));}
    char s[400];int k=0;s[0]=0;for(int j=0;j<5;j++)if(q[0x20+j*0x10]!=NOSHIP){LBShip b;readShip(&b,q[0x20+j*0x10],0);char t[60];utf8(t,sizeof t,b.name);RulesShip r;shipBook(&r,b.id,!j);k+=snprintf(s+k,sizeof s-k," %s(%d号 型%d %d/%d 标志%x)",t,b.id,b.type,b.dur,b.durMax,r.flags);}
    uint8_t *me=person(hero());const LampSeen e=lampSeen();LOG("[验] 天涯 %d 鱼叉 %d 太平洋 %d 等着开打 %d",lamp_book()->far,lamp_book()->forks,lamp_book()->deep,lampWait);LOG("[验] 黑市 钱 %lld 件 %d 欠 %d 旗舰 %d｜剑术 %d 命中 %d 探索 %d｜走过 %d 海怪 %x｜%s",(long long)*ledgerGold(),lamp_count(),lamp_owed(),lampFlag(),abilityOf(me,5),abilityOf(me,6),lb_reach(),lamp_places(&e),e.beasts,s);
}
