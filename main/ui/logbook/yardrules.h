// 造船厂的规则一侧，由 bridge.c 引入：原来那串菜单（b6ce0）换成一屏。价钱、工期、名单、结算全调原函数；
// 界面上已经选好船、点过头，原函数再问「哪一艘」「可以吗」时照着答，它说的话收下来交给店主在页里说。
LBYard yard;
enum{KEEL_ID_=1000};static void keelMake(void);static int keelSold(int k,int town),keelBuy(void *scene,void *y,int k);static int64_t keelPrice(int k,void *y);static uint8_t *keelPlan(int k);static int keelPick,keelAct,keelAgain(void **scene,void *y,int id),keelDays(void *o,void *plan);      // 船厂卖的新船：play/shells/door.h
static int yPass,ySaid;static void *yScene[4];
static void (*oldDays)(void*,int);
static int yAsk(uint8_t *who,const char *s){who=hpWho(who);cp(yard.sayWho,64,who?VT(const char*,who,8,void*)(who):"");yard.sayBust=who?who[0x30]:yard.keeper;cp(yard.say,512,s);int r=logbook_yard_ask(&yard);atomic_store(&lbOpen,1);yard.say[0]=0;return r;}
// 原程序的文字表共用一块缓存，要先抄下来再比。前一组是「请选一艘船」之类，页里已经选好了，不必再说；后一组在纸上写明、盖过火漆，等于已经答了「是」。
// 别的问话（剩下的货要不要、多余的水和粮食扔不扔）一律交给玩家答。
static const short yMute[]={0x105,0x107,0x3a2,0x3a4,0x5dc,0x10f},ySealed[]={0x101,0x136,0x3a5,0x3b1,0x3b3,0x3b4,0x3b5,0x5c6};
static char yLine[16][160],yFire[160];static int pickFired;
static void prompts(void){cp(yFire,160,CALL(const char*,0x8e9c0,int)(0x10a));for(int i=0;i<6;i++)cp(yLine[i],160,CALL(const char*,0x8e9c0,int)(yMute[i]));for(int i=0;i<8;i++)cp(yLine[6+i],160,CALL(const char*,0x8e9c0,int)(ySealed[i]));}
static int among(const char *f,int from,int n){for(int i=from;i<from+n;i++)if(!strcmp(f,yLine[i]))return 1;return 0;}
static int yardTalk(int64_t ask,uint8_t *who,const char *fmt,void *args,int *r){   // 返回 1：这句话在造船厂页里说完了
    if(!yOn||yPass)return 0;if(ask&&!pickFired&&!strcmp(fmt,yFire)){*r=1;return 1;}      // 名单上只是不选了，不是要解雇舰长
    uint64_t va[4];memcpy(va,args,32);CALL(int,0x2b6cb0,char*,const char*,void*)(AT(char*,0x376f9a2),fmt,va);CALL(void,0x90d30,char*,const char*,void*)(AT(char*,0x376f881),AT(const char*,0x376f9a2),who);
    const char *s=AT(const char*,0x376f881);LOG("[船厂] %s：%s",ask?"问":"说",s);*r=0;
    if(!ask&&who&&under(0x9d890,0x9dc30)){for(int i=0;i<0xf4;i++)if(person(i)==who){pickNoWho=i;cp(pickNo,sizeof pickNo,s);}return 1;}      // 不肯去
    if(!ask){if(!among(fmt,0,6)){who=hpWho(who);cp(yard.sayWho,64,who?VT(const char*,who,8,void*)(who):"");yard.sayBust=who?who[0x30]:yard.keeper;cp(yard.say,512,s);ySaid=1;}return 1;}
    if(!yYes||!among(fmt,6,8)){char t[1024];snprintf(t,sizeof t,"%s%s%s",ySaid?yard.say:"",ySaid?"\n":"",s);ySaid=0;*r=!yAsk(who,t);}return 1;
}
static int said1(int64_t,int,uint8_t*,const char*,void*);
// 页上已经定下的，原程序接着又问同一件事：照着答是。后果写在页上。广场免费发货（挑货那一页有「发放」「不发了」）；地方舰队的提督、自己去掌哪条船（刚在名单上点了「就这位」）
static int settled(void){return under(0xabb20,0xabc20)||(under(0x9d350,0x9dc30)&&!under(0x106790,0x106d40));}      // 106790：编好以后接着下命令，攻城、宣战那几句是真要问的
static void unstay(void){int one=1;atomic_compare_exchange_strong(&lbStay,&one,0);}   // 出港路上还有人说话：码头整页照常收，别挡着
static int offSure;                                        // 宝物页上写明了拆恶魔的像会怎样，原函数那一问不再问，见 lb_unship
static int talk(int64_t ask,const char *fmt,void *args){   // 原函数 8f3f0：没有头像的话
    if(ask&&settled()){LOG("[确认] 页上定过了，照着答是");return 0;}if(ask){if(offSure){offSure=0;return 0;}if(slotSure&&under(0x73000,0x73840)){slotSure=0;return 0;}if(fEnd&&under(0x76b30,0x76c50)){fEnd=0;return 0;}askSide=-1;}   // 日记上已经盖过火漆，不再问一遍
    int r=0;if(yardTalk(ask,NULL,fmt,args,&r)||tavernTalk(ask,NULL,fmt,args,&r)||courtTalk(ask,NULL,fmt,args,&r)||hallTalk(ask,NULL,fmt,args,&r))return r;int on=(yOn||tOn||pOn||hOn||fOn)&&atomic_exchange(&lbOpen,0);unstay();r=said1(ask,0,NULL,fmt,args);if(on)atomic_store(&lbOpen,1);return r;
}
static void days(void *scene,int n){yPass++;oldDays(scene,n);yPass--;hallNight();}   // 原函数 14ed60：过日子时冒出来的事照原样演
#define YARD CALL(void*,0x14f030,void)()
static int inList(const int *a,int n,int id){for(int i=0;i<n;i++)if(a[i]==id)return 1;return 0;}
static int64_t shipValue(int id){return VT(int64_t,SHIP(id),5,void*)(SHIP(id));}
static void deed(LBBerth *b,int k,int on,int64_t pay,int d,const char *why){LBDeed *q=&b->deed[k];q->shown=1;q->on=on;q->pay=pay;q->days=d;cp(q->why,96,on?"":why);}
static int hurt(int id){int v=CALL(int,0x12d750,void*)(SHIP(id))-VT(int,SHIP(id),11,void*)(SHIP(id));return v>0?v:0;}
static int64_t trimmed(int64_t v){return v-v*yard.smith/100;}
static void locals(void){if(hpShop()){memset(yard.local,0,sizeof yard.local);yard.guild=0;return;}                                  // 地方舰队三件事此刻能不能办，条件照原菜单 9e010
    int own[256],men[256],on[8],town=CALL(int,0x14ef40,void)(),n;uint8_t *me=HOUSE(meHouse());CALL(int,0x4d7a0,void*,int*,int,int)(FLEET(meFleet()),own,0,1);
    n=CALL(int,0x9d130,int*,int,int)(men,0,0x96);int free_=CALL(int,0x750e0,int*,int)(own,town);yard.guild=n<1?2:free_<1?3:1;yard.local[0]=n>0&&free_>0&&(VT(int,me,4,void*)(me)&255);
    yard.local[1]=yard.local[2]=CALL(int,0x9e380,int,int*)(town,on)>0;
}
static void yardRead(int keep){                            // keep：看完以后停在哪艘船上
    static int own[256],dock[256],stock[256],fix[256],sell[256],same[256],refits[256];   // 原函数按 208 格写
    void *y=YARD;int town=CALL(int,0x14ef40,void)();uint8_t *f=FLEET(meFleet());
    lb_read();keelMake();yard.n=yard.fixN=0;yard.fixWas=0;memset(yard.count,0,sizeof yard.count);cp(yard.town,48,townName(town));
    {uint8_t *k=hpKeep(y,2);yard.keeper=k?k[0x30]:0;cp(yard.keeperName,64,k?VT(const char*,k,8,void*)(k):"");}
    yard.smith=smithOff(yard.smithName);
    int nf=CALL(int,0x4d7a0,void*,int*,int,int)(f,own,0,1),nd=freeShips(dock),nk=CALL(int,0x149470,void*,int*,int)(y,stock,4),nx=CALL(int,0xb6480,void*,void*,int*)(yScene,f,fix),
        ns=CALL(int,0xb5540,int*,int,int)(sell,town,0),nr=CALL(int,0xb5540,int*,int,int)(refits,town,1),nm=CALL(int,0xb4a90,void*,int*)(yScene,same),room=CALL(void*,0x125050,void*)(W(0x14238))!=NULL;
    yard.fleet=nf;int64_t gold=lb.gold;
    for(int g=0;g<3;g++){int *L=g==0?own:g==1?dock:stock,n=g==0?nf:g==1?nd:nk;for(int i=0;i<n&&yard.n<LB_YARD;i++){
        int id=L[i];if(g==1&&inList(own,nf,id))continue;LBBerth *b=&yard.b[yard.n];memset(b,0,sizeof *b);readShip(&b->s,id,g);slipOf(&b->slip,SHIP(id),VT(int,SHIP(id),10,void*)(SHIP(id)));b->slip.crest=g<2;if(g<2)craftSlip(&b->slip,id);b->group=g;b->flag=!g&&!i;yard.count[g]++;if(id==keep)yard.at=yard.n;yard.n++;
        int64_t v=shipValue(id),w=v*2;CALL(void,0x149410,void*,int64_t*)(y,&w);
        if(g==2){b->s.crew=0;deed(b,YD_BUY,room&&gold>=w,w,0,room?"钱不够":"名下的船已经满了，要先卖掉一艘");continue;}
        uint8_t *cap=g?NULL:CALL(uint8_t*,0x123410,void*)(SHIP(id));if(cap)cp(b->captain,64,VT(const char*,cap,8,void*)(cap));
        int h=hurt(id);int64_t p=trimmed(h*10LL);if(inList(fix,nx,id)){yard.fixN++;yard.fixWas+=h*10LL;}
        deed(b,YD_FIX,inList(fix,nx,id)&&gold>=p,p,1,!h?"没有伤":g?"先编进船队才能修":"钱不够");
        deed(b,YD_REFIT,inList(refits,nr,id),0,0,"现在不能改");
        if(!g){deed(b,YD_CREW,1,0,0,"");deed(b,YD_CAPTAIN,nf>1,0,0,"船队里只有一艘船");}else deed(b,YD_JOIN,1,0,0,"");
        const int legend=lamp_which(id),keel=keelAt(SHIP(id)),can=!legend&&(keel?keelSold(keel,town):inList(same,nm,id));deed(b,YD_SAME,can&&room&&gold>=w,w,!can?0:keel?keelDays(SHIP(id),keelPlan(keel)):CALL(int,0xb51e0,void*,void*)(yScene,SHIP(id)),legend?"天下只有这一艘":!can?"这家船厂不造这种船":room?"钱不够":"名下的船已经满了");
        int m=CALL(int,0x147450,void*)(y)&255;deed(b,YD_SELL,!legend&&inList(sell,ns,id),m==3?v*12/10:m==4?v*8/10:v,0,legend?"这条船，出多少钱都不卖":"你正掌舵的船不能卖");}}
    for(int k=KEEL_KING+1;k<KEEL_ALL&&yard.n<LB_YARD;k++){if(!keelSold(k,town))continue;      // 原版那几种现货后面，接着摆新船
        LBBerth *b=&yard.b[yard.n];memset(b,0,sizeof *b);shipFrom(&b->s,keelPlan(k));b->s.id=KEEL_ID_+k;b->s.group=2;b->s.crew=0;slipOf(&b->slip,keelPlan(k),13);b->group=2;yard.count[2]++;if(b->s.id==keep)yard.at=yard.n;yard.n++;
        const int64_t w=keelPrice(k,y);deed(b,YD_BUY,room&&gold>=w,w,0,room?"钱不够":"名下的船已经满了，要先卖掉一艘");}
    yard.fixAll=trimmed(yard.fixWas);yard.fixOk=yard.fixN&&gold>=yard.fixWas;yard.room=room;locals();if(yard.at>=yard.n)yard.at=yard.n-1;
}
static void posts(int (*go)(void)){                        // 旗舰换过之后，把岗位照原来的人重新派一遍（原菜单 9e5d0 的前后两步）
    int who[64],at[64],n=CALL(int,0xf2920,void*,int,int*,int*)(POSTS,0xf,who,at);if(!(go()&255))return;CALL(void,0xf1a40,void*)(POSTS);
    for(int i=0;i<n&&i<64;i++){if(at[i]==0x18)continue;int d=CALL(int,0xf3fd0,void*,int)(POSTS,at[i]);if(d!=0x20&&hero()!=who[i])CALL(void,0xf2670,void*,int,int)(POSTS,d,who[i]);}
}
static const char *plain(void){LBBerth *b=&yard.b[yard.at];return b->group==2&&*b->s.name&&strlen(b->s.name)<=18?b->s.name:b->s.typeName;}   // 不另起名就叫这个
static void yardDo(int go,int id){
    void *s=yScene;int k=yard.act;if(go!=YG_DO)yard.act=-1;ySaid=0;yard.say[0]=0;yPick=id;yYes=go==YG_ALL||(go==YG_DO&&k!=YD_CREW&&k!=YD_CAPTAIN);
    if(go==YG_ALL){CALL(void,0xb6780,void*)(s);}
    else if(go==YG_SQUAD){yPick=-1;posts(squadSwap);}
    else if(go>=YG_LOCAL){yPick=-1;yYes=0;if(go==YG_LOCAL){const int64_t had=*ledgerGold();CALL(void,0x9d350,void*)(s);if(*ledgerGold()<had)yard.say[0]=0;}else if(go==YG_LOCAL+1)CALL(void,0x9dc30,void)();else CALL(void,0x9dec0,void*)(s);}
    else if(k==YD_FIX)CALL(void,0xb62c0,void*)(s);else if(k==YD_REFIT)CALL(void,0xb6bc0,void*)(s);else if(k==YD_CREW)CALL(int,0x3a240,int,int64_t)(0,0x191);else if(k==YD_CAPTAIN)CALL(void,0x9cba0,void)();
    else if(k==YD_SELL)CALL(void,0xb58f0,void*)(s);
    else if(k==YD_BUY&&id>=KEEL_ID_){yName=yard.name[0]?yard.name:plain();keelBuy(s,YARD,id-KEEL_ID_);yName=NULL;}
    else if(k==YD_SAME&&keelAt(SHIP(id))){yName=yard.name[0]?yard.name:plain();keelAgain(s,YARD,id);yName=NULL;}
    else if(k==YD_SAME||k==YD_BUY){yName=yard.name[0]?yard.name:plain();CALL(void,k==YD_BUY?0xb4bd0:0xb4de0,void*)(s);yName=NULL;}
    yPick=-1;yYes=0;atomic_store(&lbOpen,1);
}
void lb_yard_say(int k){                                  // 成交前店主照原句问一声；k<0 是全部修好
    LBBerth *b=&yard.b[yard.at];int64_t v=k<0?yard.fixWas:b->deed[k].pay;int d=k<0?0:b->deed[k].days;char f[256],n[40];cp(n,40,CALL(const char*,0x133340,int64_t)(k==YD_SAME?d:v));
    cp(f,256,CALL(const char*,0x8e9c0,int)(k<0?0x3b3:k==YD_FIX?0x3b1:k==YD_SELL?0x3a5:k==YD_BUY?0x101:d?0x3b4:0x3b5));
    if(k==YD_SAME)snprintf(yard.say,512,f,b->s.name,n);else snprintf(yard.say,512,f,n);cp(yard.sayWho,64,yard.keeperName);yard.sayBust=yard.keeper;
}
// 一张单子卖几条（内测 某位玩家）：还是原程序一条一条卖，剩下的人和货怎么分照它问。先卖停坞的，没人没货，一句也不用问；随行的从队尾卖起。哪一条没卖成（玩家答了不），后头的就不卖了
static void yardSellAll(void){
    int ids[LB_YARD],n=0;int64_t told=0;for(int i=0;i<yard.n;i++)if(yard.tick[i])told+=yard.b[i].deed[YD_SELL].pay;for(int i=0;i<yard.n;i++)if(yard.b[i].group==1&&yard.tick[i]&&yard.b[i].deed[YD_SELL].on)ids[n++]=yard.b[i].s.id;for(int i=yard.n-1;i>=0;i--)if(!yard.b[i].group&&yard.tick[i]&&yard.b[i].deed[YD_SELL].on)ids[n++]=yard.b[i].s.id;
    const int64_t had=lb.gold;yard.sold=0;for(int i=0;i<n&&running();i++){yard.act=YD_SELL;yardDo(YG_DO,ids[i]);if(VT(int,SHIP(ids[i]),2,void*)(SHIP(ids[i]))&255)break;yard.sold++;}
    lb_read();yard.soldFor=lb.gold-had;LOG("[船厂] 一张单子勾了 %d 艘，卖了 %d 艘，单子上写 %lld，到手 %lld",n,yard.sold,(long long)told,(long long)yard.soldFor);
}
static void yardHall(void *self,void *scene){             // 原函数 b6ce0
    ((void**)self)[1]=scene;if(CALL(int,0x14efa0,void*)(scene)&255)return;yScene[0]=*(void**)self;yScene[1]=scene;yOn=1;prompts();yard.at=0;yard.act=-1;yard.name[0]=yard.say[0]=0;yardRead(-1);yard.fresh=1;
    if(yard.fixOk)lb_yard_say(-1);                          // 有伤又修得起，进门时店主照旧先提一句，按 X 就修，不拦路
    if(keelPick){for(int i=0;i<yard.n;i++)if(yard.b[i].s.id==(keelPick<0?-1-keelPick:KEEL_ID_+keelPick)){yard.at=i;yard.act=keelPick<0?keelAct:YD_BUY;const LBDeed *q=&yard.b[i].deed[yard.act];LOG("[验] 那一行：能点 %d，%lld 金币，%d 天，%s",q->on,(long long)q->pay,q->days,q->why);if(!yard.b[i].deed[yard.act].on)break;yardDo(YG_DO,yard.b[i].s.id);break;}yOn=0;atomic_store(&lbOpen,0);return;}      // 走查
    while(*AT(int*,0x374f7b0+0x88)==1){
        counterOn();int go=logbook_yard(&yard);counterOff();atomic_store(&lbOpen,1);yard.fresh=0;if(!go||!running())break;
        int id=yard.b[yard.at].s.id,k=yard.act,was=yard.n;int64_t had=lb.gold;int before[LB_YARD];for(int i=0;i<was;i++)before[i]=yard.b[i].s.id;
        if(go==YG_NAME){LBName q={.title="船名",.n=1};q.f[0].max=18;q.f[0].must=1;cp(q.f[0].text,32,yard.name[0]?yard.name:plain());if(logbook_name(&q))cp(yard.name,32,q.f[0].text);atomic_store(&lbOpen,1);continue;}
        int ticks=0;if(go==YG_DO&&k==YD_SELL)for(int i=0;i<was;i++)ticks+=yard.tick[i];const int first=yard.b[0].s.id;yard.sold=0;
        if(ticks>1){yardSellAll();if(!running())break;yard.at=0;yardRead(first);yard.say[0]=0;}else{yardDo(go,id);if(!running())break;yardRead(id);}memset(yard.tick,0,sizeof yard.tick);yard.done=1;
        if(ticks<2&&go==YG_DO&&k==YD_SELL&&yard.n<was){yard.say[0]=0;if(yard.at&&yard.b[yard.at].group==2)yard.at--;}   // 原函数卖完会再问下一艘，那句「不能再卖」不是说给这一笔的
        if(go==YG_DO&&(k==YD_BUY||k==YD_SAME))for(int i=0;i<yard.n;i++)if(yard.b[i].group<2&&!inList(before,was,yard.b[i].s.id)){yard.at=i;yard.act=yard.b[i].group?YD_JOIN:YD_CREW;yard.name[0]=0;}   // 新船没有水手，下一步就在手边
        LOG("[船厂] 动作 %d.%d 船 %d：钱 %lld → %lld，船 %d → %d",go,go==YG_DO?k:-1,id,(long long)had,(long long)lb.gold,was,yard.n);
    }
    yOn=0;atomic_store(&lbOpen,0);
}
