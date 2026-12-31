// 奇观的规则：在王宫、总督府里一步步走。份额满了首领才开口，说完心事要一样东西；东西运到，摊开图纸；付一次钱就动工，往后自己一天天长。由 courtrules.h 引入
#pragma once
static int talk(int64_t ask,const char *fmt,void *args);static int hush,wTalk;                                    // hunt.h
static int wonderAt(int town){int at=-1;if(wonder_on())for(int k=0;k<WONDERS;k++)if(WONDER[k].port==town){at=k;if(wonderBk.w[k].state<WS_BUILT)break;}return at;}      // 一座港两桩的（亚历山大）：头一桩办完，才说第二桩
static int wonderHold(int good,int take){                  // 船队里这样货有几舱；take：卸掉这么多舱，从僚舰卸起
    uint8_t *f=FLEET(meFleet());int n=0;for(int k=4;k>=0;k--){const int id=f[0x20+k*16];if(id==NOSHIP)continue;for(int j=0;j<5;j++){uint8_t *g=SHIP(id)+0x58+j*16;if(g[0]!=good)continue;n++;if(take>0){*(uint16_t*)g=0x16a;g[2]=0x62;*(int64_t*)(g+8)=0;take--;}}}return n;
}
static int wonderSea(int port){return CALL(int,0x147490,void*)(TOWN(port<97?port:66))&255;}      // 这座港在七片海的哪一片；喀劳那样的补给站照新大陆算
static void seaFame(int port,int more){const int area=wonderSea(port);if(area<7)CALL(void,0x66600,void*,int,int)(W(0x12aa8)+CALL(int,0x659c0,void)()*0x60,area,more);}      // 这片海的势力值，和遗迹、登岸寻宝加的是同一个数
// 海面照这份画
static void wonderTick(void){for(int k=0;k<WONDERS;k++)if(wonderBk.w[k].state==WS_BUILDING&&wonderDay()-wonderBk.w[k].since>=WONDER[k].days){wonderBk.w[k].state=WS_BUILT;seaFame(WONDER[k].port,WONDER_FAME);saveSoon=1;LOG("[奇观] %s 落成",WONDER[k].name);}}      // 盖好了没有：进王宫、海上换账时都问一遍
static void wonderTell(CoreBooks *b){
    if(!wonder_on())return;wonderTick();const int day=wonderDay();
    for(int k=0;k<WONDERS;k++){typeof(wonderBk.w[0]) *w=wonderBk.w+k;b->wonder[k].state=w->state;b->wonder[k].left=w->state==WS_BUILDING?WONDER[k].days-(day-w->since):0;b->wonder[k].part=wonderPart(k,w->state,w->since,day);}
    b->sights=wonderBk.found;
}
int wonderBoon(int gem){                                    // 船队眼下在的这片海，有没有落成的奇观给这样好处。原函数 1064b0：在港里照港算，在海上照位置算，不在七片海里是 7
    if(!wonder_on())return 0;for(int k=0;k<WONDERS;k++)if(WONDER[k].boon==gem&&wonderBk.w[k].state>=WS_BUILT)return CALL(int,0x1064b0,unsigned)(meFleet())==wonderSea(WONDER[k].port);return 0;
}
static void sightSeen(int bits){                            // 海面报来头一回望见的几处：记下，给奖。照原函数办的几步都不许它另弹话
    for(int k=0;k<SIGHTS;k++)if(bits>>k&1&&!(wonderBk.found>>k&1)){
        const Sight *s=SIGHT+k;wonderBk.found|=1u<<k;saveSoon=1;seaFame(s->port,s->fame);hush=1;if(s->gift==SG_SKILL)CALL(void,0xd8a60,int64_t,int64_t)(SIGHT_SKILL,SIGHT_SKILL);hush=0;const int more=s->gift==SG_STORES?fillStores():0;if(s->gift==SG_REST)FLEET(meFleet())[0x79]=0;
        LOG("[名胜] %s：势力值 +%d（第 %d 片海），%s，补 %d 桶",s->name,s->fame,wonderSea(s->port),SIGHT_GAIN[s->gift],more);}
}
static void wonderSeen(int bits){for(int k=0;k<WONDERS;k++)if(bits>>k&1&&wonderBk.w[k].state==WS_BUILT){wonderBk.w[k].state=WS_SEEN;saveSoon=1;LOG("[奇观] %s 落成那一屏看过了",WONDER[k].name);}}
static char *wonderNum(char *to,long long v){              // 三位一逗号
    char d[24];const int n=snprintf(d,sizeof d,"%lld",v);char *p=to;for(int i=0;i<n;i++){if(i&&(n-i)%3==0)*p++=',';*p++=d[i];}*p=0;return to;
}
// 每过半小时问一遍（1779a0 走完以后）。每月头一格收：原版也在这一格给各城的上缴金、说那一句，这里接着它往下报。
// 只有真走过那一格才给，所以读旧档不会重发，也不会补一笔；快进、住店跨了几个月就是几回
static int64_t wonderMonthly(void){int64_t all=0;if(wonder_on())for(int i=0;i<WONDERS-GRANDS;i++)if(wonderBk.w[GRANDS+i].state==WS_SEEN)all+=CANAL_TOLL[i];return all;}
static int wToll;                                       // 正说这一句：自动航行时它三秒自己收，见 ui/logbook/hunt.h 的 brief
static void wonderToll(void){
    if(!wonder_on())return;int64_t d[8]={0};CALL(void,0x1781c0,void*,uint64_t)(d,*(uint32_t*)W(0x10));if(((int*)d)[8])return;
    long long all=0;int n=0;char say[200]="",num[24];for(int i=0;i<WONDERS-GRANDS;i++)if(wonderBk.w[GRANDS+i].state==WS_SEEN){all+=CANAL_TOLL[i];wonderBk.toll[i]+=CANAL_TOLL[i];const size_t at=strlen(say);snprintf(say+at,sizeof say-at,n++?"，%s %s 枚金币":"这个月收到过河税：%s %s 枚金币",WONDER[GRANDS+i].name,wonderNum(num,CANAL_TOLL[i]));}
    if(!n)return;CALL(void,0x665a0,void*,int64_t)(HOUSE(meHouse()),all);saveSoon=1;LOG("[过河税] 第 %d 天：收 %lld，身上 %lld，累计 苏伊士 %u 巴拿马 %u",wonderDay(),all,(long long)*(int64_t*)ledgerGold(),wonderBk.toll[0],wonderBk.toll[1]);
    if(!running())return;strcat(say,"。");char gb[200]="";CFStringRef s=CFStringCreateWithCString(NULL,say,kCFStringEncodingUTF8);if(s){CFStringGetCString(s,gb,sizeof gb,kCFStringEncodingGB_18030_2000);CFRelease(s);}
    uint64_t none[4]={0};wTalk=1;wToll=1;talk(0,gb,none);wToll=0;           // 原版那句上缴金也从这个口子出来：城里、店里、海上各走各的摆法。字里不许有百分号
}
static void wonderRead(LBCourt *c,int town){               // 王宫那张纸上多的一行
    wonderTick();const int k=wonderAt(town);c->wonder=k+1;c->shown[CT_WONDER]=k>=0;if(k<0)return;const Wonder *w=WONDER+k;const int s=wonderBk.w[k].state,have=wonderHold(w->good,0);c->wState=s;c->pay[CT_WONDER]=s==WS_GIVEN?w->cost:0;c->on[CT_WONDER]=1;*c->why[CT_WONDER]=0;
    #define WORD(...) snprintf(c->wWord,sizeof c->wWord,__VA_ARGS__)
    #define ASIDE(...) snprintf(c->wAside,sizeof c->wAside,__VA_ARGS__)
    if(s==WS_NONE){WORD(c->wStep?"接着听他说":"听他说心事");if(c->mine<100){c->on[CT_WONDER]=0;ASIDE("这里的份额占满了，他才肯说");}else ASIDE("他好像有话要说");}
    else if(s==WS_TOLD){WORD("交上%s %d 舱",w->what,w->need);if(have<w->need){c->on[CT_WONDER]=0;ASIDE(have?"船上只有 %d 舱，还差 %d 舱":"他要的东西，船上还没有",have,w->need-have);}else if(have>w->need)ASIDE("船上有 %d 舱，交完还剩 %d 舱",have,have-w->need);else ASIDE("他要的东西齐了");}
    else if(s==WS_GIVEN){WORD("看图纸");ASIDE("%s",w->name);}
    else if(s==WS_BUILDING){WORD("问问工地");const int p=(int)(wonderPart(k,s,wonderBk.w[k].since,wonderDay())*100);ASIDE(isCanal(k)?"%s，挖到百分之 %d":"%s，盖到百分之 %d",w->name,isCanal(k)?(int)(p/WONDER_DUG):p);}
    else{WORD(isCanal(k)?"说说那条运河":"说说那座奇观");if(isCanal(k)&&s==WS_SEEN){char a[24],b[24];ASIDE("每月收税 %s，一共收了 %s 金币",wonderNum(a,CANAL_TOLL[k-GRANDS]),wonderNum(b,wonderBk.toll[k-GRANDS]));}else ASIDE("%s",w->gift);}
    #undef WORD
    #undef ASIDE
}
static void wonderSay(LBCourt *c,const char *u){            // 首领说一句
    if(c->nSaid==LB_SAID){memmove(c->said,c->said+1,sizeof *c->said*(LB_SAID-1));c->nSaid--;if(c->from)c->from--;}
    LBWord *w=&c->said[c->nSaid++];memset(w,0,sizeof *w);cp(w->who,64,c->lordName);CFStringRef s=CFStringCreateWithCString(NULL,u,kCFStringEncodingUTF8);if(s){CFStringGetCString(s,w->say,sizeof w->say,kCFStringEncodingGB_18030_2000);CFRelease(s);}w->bust=-1;
}
static void wonderAct(LBCourt *c){                         // 点了那一行。钱在这里扣，海面和页面都不碰
    const int k=c->wonder-1;if(k<0)return;const Wonder *w=WONDER+k;typeof(wonderBk.w[0]) *b=wonderBk.w+k;c->from=c->nSaid;c->pose=CP_SIT;const int had=wonderHold(w->good,0);
    if(b->state==WS_NONE&&c->mine>=100){wonderSay(c,w->tell[c->wStep]);if(++c->wStep==3){c->wStep=0;b->state=WS_TOLD;saveSoon=1;}}
    else if(b->state==WS_TOLD&&wonderHold(w->good,0)>=w->need){wonderHold(w->good,w->need);b->state=WS_GIVEN;c->pose=CP_GLAD;wonderSay(c,w->thank);saveSoon=1;}
    else if(b->state==WS_GIVEN&&hpPay(w->cost)){b->state=WS_BUILDING;b->since=wonderDay();c->pose=CP_GRANT;wonderSay(c,isCanal(k)?"好，今天就动工。你下回路过，看看挖到哪儿了。":"好，今天就动工。你下回路过，看看盖到哪儿了。");saveSoon=1;}
    else if(b->state==WS_BUILDING)wonderSay(c,w->work);else if(b->state>=WS_BUILT){c->pose=CP_GLAD;wonderSay(c,w->stand);}
    LOG("[奇观] %s：点的是“%s，%s”，到第 %d 步，身上 %lld，船上%s %d→%d 舱",w->name,c->wWord,c->wAside,b->state,(long long)*(int64_t*)ledgerGold(),w->what,had,wonderHold(w->good,0));
}
