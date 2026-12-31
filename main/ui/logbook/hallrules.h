// 交易所、行会、旅馆、码头、广场店铺的规则一侧，由 bridge.c 引入。五处的原函数照走：价钱、条件、日子、台词全是它；
// 只把它弹菜单、弹对话框的地方换成一屏：能办的事一条条写在纸上，点过头的问话照着答，别的一律交给玩家。
LBHall hall;
static int hTown,hSecond,hSupply,hPicked,hNew,hSleep,hUp;static uint8_t *hSelf;static int64_t hHad;
static void (*oldMart)(void*,void*,void*),(*oldGuild)(void*,void*,void*),(*oldInn)(void*,void*,void*),(*oldShop)(void*,void*,void*);static int (*oldWake)(void*,int,int);
enum{HK_MUTE,HK_YES,HK_KINDS};
static struct{int kind,id;char s[200];}hLine[48];static int hLines;
static void hLearnOne(int kind,const short *a){for(;*a;a++){hLine[hLines].kind=kind;hLine[hLines].id=*a;cp(hLine[hLines++].s,200,CALL(const char*,0x8e9c0,int)(*a));}}
static void hLearnMany(int kind,uint32_t at){const int *t=*AT(const int**,at);for(int i=0;i<9;i++)if(t[i]>0&&t[i]<0xff9){const short one[]={t[i],0};hLearnOne(kind,one);}}      // 按说话人口气各有一句的那种表
static void hLearn(int place){                             // 纸上已经写着的话不用再说一遍；纸上已经点了头的问话照着答「是」
    static const short mute[5][8]={{0x377,0x38a,0x38b,0x20},{0x4f5,0x504},{0x578,0x57a},{0x1e,0x3bf,0x5c},{0}},yes[5][20]={{0},{0x4f7,0x505,0xb33,0xb34,0xb35,0xb36,0xb37,0xb38,0xb39,0xb3a,0xb3b,0xb3c,0xb3d,0xb3e,0xb3f,0xb40},{0x576,0x579,0x58d},{0x36,0x3be,0x3c1},{0}};
    hLines=0;hLearnOne(HK_MUTE,mute[place]);hLearnOne(HK_YES,yes[place]);if(place==HL_MART)hLearnMany(HK_YES,0x54af28);      // 买卖单上盖过「决定成交」，柜台上那句「这样可以吧」照着答是
}
static int hKind(const char *f,int *id){for(int i=0;i<hLines;i++)if(!strcmp(f,hLine[i].s)){*id=hLine[i].id;return hLine[i].kind;}return -1;}
static int hEntry(void){return under(0x1585cc,0x1585d0)||under(0xa4948,0xa494c)||under(0xa6d08,0xa6d0c);}   // 刚进门触发的剧情照原样演
static int hallTalk(int64_t ask,uint8_t *who,const char *fmt,void *args,int *r){   // 返回 1：这句话在页里说完了
    if(!hOn||yPass||hEntry())return 0;
    int id=0,k=hKind(fmt,&id);uint64_t va[4];memcpy(va,args,32);CALL(int,0x2b6cb0,char*,const char*,void*)(AT(char*,0x376f9a2),fmt,va);CALL(void,0x90d30,char*,const char*,void*)(AT(char*,0x376f881),AT(const char*,0x376f9a2),who);
    const char *s=AT(const char*,0x376f881);LBHall *h=&hall;LOG("[厅堂] %s：%s",ask?"问":"说",s);*r=0;lb_read();
    if(h->place==HL_DOCK&&!hSupply&&under(0xb2c10,0xb3030)){*r=ask!=0;return 1;}   // 进码头先问补给：水粮写在纸上，出海时一并办
    if(k==HK_MUTE||(ask&&k==HK_YES))return 1;if(h->place==HL_DOCK&&h->act==DK_SAIL&&!ask&&under(0xb2a10,0xb2ad4))return 1;   // 出海前那几句提醒，纸上早写着了
    if(under(0x1572d0,0x1575b0)&&!ask)cp(tr.hint,256,s);                          // 正在货架前：这句话写在货架那一页上
    if(h->nSaid==LB_SAID){memmove(h->said,h->said+1,sizeof *h->said*(LB_SAID-1));h->nSaid--;if(h->from)h->from--;if(h->told)h->told--;}
    LBWord *w=&h->said[h->nSaid-1];if(h->place==HL_SHOP&&h->nSaid&&!strcmp(w->say,s))return 1;w=&h->said[h->nSaid++];memset(w,0,sizeof *w);who=hpWho(who);cp(w->who,64,who?VT(const char*,who,8,void*)(who):"");cp(w->say,512,s);w->bust=who?who[0x30]:-1;w->ask=ask!=0;
    if(ask){h->asking=1;int yes=logbook_hall(h)==HL_YES;h->asking=0;h->told=h->nSaid;atomic_store(&lbOpen,1);*r=!yes;LOG("[厅堂] 答%s",yes?"是":"否");}
    return 1;
}
static LBLine *hRow(int act,int ref,const char *name,int64_t pay,const char *why,const char *note){   // why：办不到的原因
    LBHall *h=&hall;if(h->n==HL_ROWS)return &h->row[HL_ROWS-1];LBLine *d=&h->row[h->n++];memset(d,0,sizeof *d);d->act=act;d->ref=ref;d->pay=pay;d->on=!why;cp(d->name,96,name?name:"");snprintf(d->note,sizeof d->note,"%s",why?why:note?note:"");return d;
}
static const char *hText(const LBMenu *m,int id){for(int i=0;i<m->n;i++)if(m->item[i].id==id)return m->item[i].text;return NULL;}
static int hOnOf(const LBMenu *m,int id){for(int i=0;i<m->n;i++)if(m->item[i].id==id)return m->item[i].on;return 0;}
static int64_t victual(uint8_t *f,uint8_t *y,LBHall *h){   // 补足水粮要多少钱，算法照 b2c10
    int cap=CALL(int,0x520d0,void*)(f),cur[2]={0};CALL(void,0x51f40,void*,int*)(f,cur);int pct=h->ratio=W(0xbfb0)[0x35b0];h->hold=cap;h->water=cur[0];h->food=cur[1];h->wantW=cap*pct/100;h->wantF=cap*(100-pct)/100;
    unsigned dry=CALL(int,0x143260,void*)(y)-9;int a=dry<4?CALL(int,0x143120,void*)(y)==1?1:2:0,b=CALL(int,0x147450,void*)(y)==2?5:2;int w=h->wantW,g=h->wantF;int64_t fee=(int64_t)MAX(0,w-h->water)*a+(int64_t)MAX(0,g-h->food)*b;h->part=fee>(int64_t)lb.gold;
    if(h->part){int p=lb.gold*100/fee;w=w*p/100;g=g*p/100;fee=(int64_t)MAX(0,w-h->water)*a+(int64_t)MAX(0,g-h->food)*b;}h->getW=w;h->getF=g;return fee;   // 钱不够：按整百分点补一部分
}
// 自家没份额，买卖做不了：眼下该怎么办（内测 某位玩家）。签得了的去签约；份额分完、签不了的，原版还认信（a7b40）：先给百分之一，大港只认推荐信；已经有三家的，信也不收
static const char *hBarred(uint8_t *y,const LBCourt *c){
    static char t[96];if(!c->full||!c->shut)return "没有份额，先去签合约";if(c->parties==3)return "已经有三家签了约，进不去";
    snprintf(t,sizeof t,"份额分完了，拿%s去%s",CALL(int,0x143120,void*)(y)&255?"推荐信":"介绍信",ming(CALL(int,0x14ef40,void)())?"衙门":CALL(int,0x143470,void*,int)(y,6)&255?"王宫":"总督府");return t;
}
// 投的钱月初一并算进发展度（146dc0）：第几个一千里，一点就是几个二十金币，独占的城减半；零头也算一点。照它的整数算，投以前就写得出到多少
static int grown(const uint8_t *y,int64_t put,int sole){
    int dev=*(const uint16_t*)(y+0x1e);const int per=sole?10:20;put+=*(const int64_t*)(y+0x28);
    while(put>0){const int step=dev/1000+1,room=step*1000-dev,n=MIN(room,MAX(1,(int)(put/(step*per))));put-=(int64_t)n*step*per;dev+=n;}
    return MIN(9999,dev);
}
// 柜台上还差哪几样：一样是发展度没到；一样是这座城还没开发过，要拿那件宝物来交易所（1577c0 一进门就问，投多少都不顶事，内测 某位玩家）。
// 后一样只在自己家说：那六座城是照真城抄来的，原程序没有别处可打听；别的城照旧由玩家自己碰上
static void hStalls(LBHall *h,uint8_t *y){
    memset(h->next,0,sizeof h->next);const int dev=*(uint16_t*)(y+0x1e);int need=1<<30,id=NOGOODS;char g[48],t[48];
    for(int k=0;k<5;k++){const uint8_t *f=CALL(const uint8_t*,0x143350,void*,int)(y,k);if(f[0]>=NOGOODS)continue;const int due=*(const uint16_t*)(f+2),raw=CALL(int,0x147690,void*,int)(y,k)&1;
        if(!raw&&goodOf(f[0])[0x16]&1&&due>dev&&due<need)need=due,id=f[0];
        if(raw&&hpShop()&&!*h->next[1]&&goodOf(f[0])[0x15]<LB_ITEMS){const int it=goodOf(f[0])[0x15];const Owner w=ownerOf(it);utf8(g,sizeof g,VT(const char*,goodOf(f[0]),2,void*)(goodOf(f[0])));utf8(t,sizeof t,(const char*)ITEM(it)+0x10);const int have=ITEM(it)[0x4c]>>2&1;
            char lack[64]="";if(due>dev)snprintf(lack,sizeof lack,"发展度还要涨到 %d，",due);
            if(w.kind==6&&TAKEN(it))snprintf(h->next[1],sizeof *h->next,"%s要有%s才开得出来，那一件已经用掉了。",g,t);
            else if(have&&!w.kind)snprintf(h->next[1],sizeof *h->next,due>dev?"%s%s要用%s开发，东西已经在手里。":"%s%s要用%s开发，东西已经在手里，再进一次门，掌柜就会问。",lack,g,t);
            else snprintf(h->next[1],sizeof *h->next,"%s这儿也能出产，%s要找到%s，带到这间交易所来开发。",g,lack,t);}
    }
    if(id<NOGOODS){utf8(g,sizeof g,VT(const char*,goodOf(id),2,void*)(goodOf(id)));snprintf(h->next[0],sizeof *h->next,"发展度涨到 %d，柜台上多一样%s，还差 %d。",need,g,need-dev);}
    for(int n=0;n<=20;n++)h->grow[n]=grown(y,h->c.pay[CT_ARMS]*n,h->c.mine?h->c.mine+h->c.get[n]>=100:y[0x18]!=0x1a&&y[0x19]==100);
}
static void hMart(const LBMenu *m){
    LBHall *h=&hall;uint8_t *y=YARD;shareRead(&h->c);int64_t unit=CALL(int,0x146c90,void*,int)(y,0);h->c.pay[CT_ARMS]=unit;hStalls(h,y);
    hRow(0,0,hText(m,0),0,h->c.mine?NULL:hBarred(y,&h->c),h->c.t.good[0][0]?"看货、装舱、结账":"柜台上的货和船上的货");
    hRow(1,0,hText(m,1),unit,lb.gold<unit?"钱不够":NULL,NULL);      // 旁注见 court.h 的 cvGrow
    hRow(2,0,hText(m,2),0,NULL,"每看一座城收一次钱");
}
static const char *hAbout(uint8_t *o){                      // 委托要什么、去哪儿，一眼看得到；全文在委托那一页
    static char t[96];int k=o[9];*t=0;if(k==1||k==2)snprintf(t,96,"%s %d",VT(const char*,goodOf(o[0xa]),2,void*)(goodOf(o[0xa])),*(uint16_t*)(o+0xc));else if(k>=7&&k<=9)cp(t,96,(const char*)ITEM(o[0xe])+0x10);else if(k==0||k==4)cp(t,96,townName(o[0xf]));else if(k==12||k==13){char u[96];snprintf(u,96,"交易所里一回卖 %d 舱流行货",k==13?LETTER_BIG:LETTER_SMALL);gbk(t,96,u);}else if(k==10)cp(t,96,VT(const char*,person(o[0x11]),2,void*)(person(o[0x11])));else if(k==11){char u[96];snprintf(u,96,"算在%s这片海",villageSea(o[0x10]));gbk(t,96,u);}return t;
}
static int hDone(void){return W(0xbfb0)[0x35ac]>>3&1;}      // 手上的委托办妥了，还没领报酬
static void hGuild(const LBMenu *m){
    LBHall *h=&hall;uint8_t *J=CALL(uint8_t*,0x177d80,void)(),*on=J+0x680;h->job=(VT(int,on,4,void*)(on)&255)!=0;
    if(h->job){h->jobPay=CALL(int64_t,0x9ff40,void*)(on);cp(h->jobName,96,VT(const char*,on,2,void*)(on));h->jobDone=hDone();cp(h->jobHome,sizeof h->jobHome,townName(on[8]));hRow(GD_JOB,0x45,h->jobName,0,NULL,hAbout(on));}
    else for(int i=0;i<*(int*)(hSelf+0x1c)&&i<LB_JOBS;i++){int id=((int*)(hSelf+0x10))[i];uint8_t *o=J+id*0x18+8;hRow(GD_TAKE,i,VT(const char*,o,2,void*)(o),0,NULL,hAbout(o))->earn=CALL(int64_t,0x9ff40,void*)(o);}
    int ids[256],n=0;n=CALL(int,0x8cd50,int*,int,int)(ids,4,hTown);h->sale=0;
    for(int i=0;i<*(int*)(hSelf+0x1c);i++){const uint8_t *o=J+((int*)(hSelf+0x10))[i]*0x18+8;if(o[9]!=7)continue;int k=0;for(int j=0;j<n;j++)if(ids[j]!=o[0xe])ids[k++]=ids[j];n=k;break;}      // 墙上贴着“运送宝物”的那一件不卖给人，照购买页 9e850：只看头一张
    for(int i=0;i<n&&h->sale<3;i++)if(ids[i]>=0&&ids[i]<NOITEM)h->saleId[h->sale++]=ids[i];h->nSale=n;
    char t[96];snprintf(t,96,"柜台上摆着 %d 件",n);hRow(GD_BUY,0,hText(m,0),0,n>0?NULL:"眼下没有货",t);
    n=CALL(int,0x8cd50,int*,int,int)(ids,0,0x62);CALL(void,0x80c80,int*,int*)(ids,&n);CALL(void,0x80d50,int*,int*)(ids,&n);snprintf(t,96,"手上有 %d 件能卖",n);hRow(GD_SELL,0,hText(m,1),0,n>0?NULL:"手上没有能卖的宝物",t);
    hRow(GD_LETTER,0,hText(m,2)?hText(m,2):"\xb7\xa2\xcb\xcd\xbd\xbb\xc9\xe6\xce\xc4\xca\xe9",1000,hOnOf(m,2)?NULL:lb.gold<1000?"钱不够":"要有人担任副官","给别家势力送信");
    if(h->job){int64_t fine=CALL(int,0xe4bf0,void*)(W(0xbfb0)+0x3530)*200+200;if(on[9]==5&&W(0xbfb0)[0x35ac]>>3&1)fine+=CALL(int64_t,0x101d70,const char*)(CALL(const char*,0x101d90,unsigned)(on[0x11]));hRow(GD_QUIT,0,hText(m,4),fine,NULL,"违约金");}
}
static int hIll(void){int id[256],k=0;const int n=CALL(int,0xf30f0,void*,int,int*)(POSTS,0x1f,id);for(int i=0;i<n&&i<256;i++)if(id[i]!=noOne()){const int h=person(id[i])[0xd];k+=h>=2&&h<=4;}return k;}      // 旅馆过夜治的就是这一批人（a5560）：2 轻伤 3 重伤 4 濒死
static void hInn(const LBMenu *m){
    static const int N[]={1,3,10,30};static const char *const A[]={"\xd7\xa1\xd2\xbb\xcd\xed","\xd7\xa1\xc8\xfd\xcc\xec","\xd7\xa1\xca\xae\xcc\xec","\xd7\xa1\xc8\xfd\xca\xae\xcc\xec"};(void)m;for(int i=0;i<4;i++)hRow(i,N[i],A[i],N[i],lb.gold<(uint64_t)N[i]?"钱不够":NULL,i?"随时可以起身":"歇到明天");
}
static void hDock(const LBMenu *m){
    LBHall *h=&hall;uint8_t *f=FLEET(meFleet()),*y=YARD;h->nShips=h->short_=h->worn=h->empty=0;int crew=0;h->fill=victual(f,y,h);h->tired=f[0x79];
    for(int i=0;i<5;i++){uint8_t *s=CALL(uint8_t*,0x4c950,void*)(f+0x18+i*0x10);if(!s)continue;LBShip v;shipFrom(&v,s);h->shipType[h->nShips]=faceNo(s);cp(h->ship[h->nShips++],48,*v.name?v.name:v.typeName);
        int c=VT(int,s,12,void*)(s);crew+=c;h->empty+=!c;h->short_+=c<CALL(int,0x12e880,void*)(s);h->worn+=VT(int,s,11,void*)(s)<=CALL(int,0x12d750,void*)(s)*7/10;}
    h->days=crew?MIN(h->water,h->food)*10/crew:0;h->daysFull=crew?MIN(MAX(h->water,h->getW),MAX(h->food,h->getF))*10/crew:0;int low=h->water<h->wantW||h->food<h->wantF;h->low=low;
    const char *why=!h->nShips?"港里没有船":h->empty?"船上没有水手，先去酒馆招人":NULL;char t[96];static uint8_t hold[0x400];
    if(low){snprintf(t,96,h->part?"钱不够补足，补到够走 %d 天":"先补足水粮，够走 %d 天",h->daysFull);hRow(DK_SAIL,1,hText(m,0),h->fill,why,t);snprintf(t,96,"不补水粮，够走 %d 天",h->days);hRow(DK_SAIL,0,"\xbe\xcd\xd5\xe2\xd1\xf9\xb3\xf6\xb8\xdb",0,why,t);}
    else{snprintf(t,96,"水粮备足了，够走 %d 天",h->days);hRow(DK_SAIL,0,hText(m,0),0,why,t);}
    hRow(DK_AUTO,low,"\xd7\xd4\xb6\xaf\xd2\xc6\xb6\xaf",low?h->fill:0,why,"选好一座城，自己开过去");hRow(DK_RATIO,0,"\xcb\xae\xc1\xb8\xb1\xc8\xc0\xfd",0,NULL,"");
    hRow(DK_SHIPS,0,hText(m,1),0,NULL,"存放和取出船只");hRow(DK_LOAD,0,hText(m,2),0,CALL(int,0x4e550,void*,void*)(f,hold)<1?"船上没有货":NULL,"在各船之间调整");
}
static void hallRead(const LBMenu *m){
    LBHall *h=&hall;lb_read();h->n=0;h->tired=FLEET(meFleet())[0x79];h->ill=h->place==HL_INN?hIll():0;cp(h->town,48,townName(hTown));if(!m)return;
    if(h->place==HL_MART)hMart(m);if(h->place==HL_GUILD)hGuild(m);if(h->place==HL_INN)hInn(m);if(h->place==HL_DOCK)hDock(m);
}
static void hallBegin(int place,void *self){
    LBHall *h=&hall;memset(h,0,sizeof *h);h->place=place;h->fresh=1;h->act=-1;h->bags=1;hSelf=self;hTown=CALL(int,0x14ef40,void)();h->room=roomOf(hTown);static const int K[]={1,5,8,3,0};
    uint8_t *k=hpKeep(YARD,K[place]);h->keeper=k?k[0x30]:-1;cp(h->keeperName,64,k?VT(const char*,k,8,void*)(k):"");hSecond=hSupply=hPicked=hSleep=hUp=0;hLearn(place);hallRead(NULL);hOn=1;
}
static int aheadTown=-1;                                   // 这座港的图备过了；出海时图都放掉，改回 -1
static void hallAhead(void){
    const int town=CALL(int,0x14ef40,void)();if(!logbook_atsea()||town==aheadTown||town<0||town>=0x61)return;aheadTown=town;atomic_store(&lbMing,ming(town));plazaSoon(town);const uint8_t *k=hpKeep(YARD,3);uint8_t *f=FLEET(meFleet());int type[5],n=0;
    for(int i=0;i<5;i++){uint8_t *s=CALL(uint8_t*,0x4c950,void*)(f+0x18+i*0x10);if(!s)continue;LBShip v;shipFrom(&v,s);type[n++]=v.type;}logbook_ahead(roomOf(town),k?k[0x30]:-1,type,n);
}
// 停战文书送不了的缘由。原版（9f160、9f870）四样都齐才把“停战”列出来：副官说服力满 120、对方正和我交战、它的当家人我们听说过（65940）、它在这片海有份额。缺哪样它不说，玩家只看见没有这一项（内测 某位玩家）
static void truceHint(const LBMenu *m,char to[320]){
    *to=0;if(hTown<0||hTown>=0x61||hText(m,3))return;char foes[120]="";int nFoe=0,near=0,dark=0,here[100],k=CALL(int,0x6cb10,void*,int*,int)(CALL(void*,0x177ca0,void)(),here,CALL(int,0x147490,void*)(TOWN(hTown)));
    for(int i=0;i<25;i++){uint8_t *h=HOUSE(i);if(i==meHouse()||!(VT(int,h,4,void*)(h)&255)||(CALL(int,0x667f0,void*,unsigned)(h,meHouse())&255)!=2)continue;if(CALL(int,0x65940,void*)(h)<1){dark++;continue;}for(int j=0;j<k;j++)near|=here[j]==i;if(nFoe++<3){char n[64];utf8(n,64,VT(const char*,h,2,void*)(h));snprintf(foes+strlen(foes),sizeof foes-strlen(foes),"%s%s",nFoe>1?"、":"",n);}}
    if(!nFoe&&!dark)return;const int who=CALL(int,0xf32e0,void*,int)(POSTS,1),s=who==noOne()?0:CALL(int,0xe6630,void*,int)(person(who),7);char n[64]="";if(who!=noOne())utf8(n,64,VT(const char*,person(who),8,void*)(person(who)));
    if(s<120)snprintf(to,320,"要送停战文书，副官的说服力得满 120，%s现在是 %d。",n,s);else if(!nFoe)snprintf(to,320,"文书送不到不认识的商会手里。和我们交战的 %d 家，当家的是谁我们还没听说过。",dark);else if(!near)snprintf(to,320,"停战文书只送给在这片海有份额的商会。和我们交战的%s%s，要到它们占着份额的那片海去送。",foes,nFoe>3?"等":"");
}
static void hallEnd(void){hOn=0;atomic_store(&lbOpen,0);}
static int hallMenu(LBMenu *m){
    LBHall *h=&hall;const char *t=m->title?m->title:"";int main=!strcmp(t,"交易所")||!strcmp(t,"同业公会")||!strcmp(t,"旅馆")||!strcmp(t,"码头");
    if(!strcmp(t,"接受委托")){int i=hSecond++?-1:h->ref;return i>=0&&i<m->n?m->item[i].id:m->cancel;}
    if(!strcmp(t,"住几天"))return hSecond++?m->cancel:h->act-1;
    if(!strcmp(t,"出海"))return h->act==DK_AUTO?1:0;
    if(!main){*h->hint=0;if(!strcmp(t,"外交"))truceHint(m,h->hint);int r=logbook_hall_pick(h,m);*h->hint=0;atomic_store(&lbOpen,1);return r;}
    for(;;){
        int64_t had=hHad;hSleep=0;hallRead(m);hHad=lb.gold;if(!h->fresh)LOG("[厅堂] 动作 %d：钱 %lld → %lld",h->act,(long long)had,(long long)lb.gold);
        if(!h->fresh&&h->place==HL_MART){h->c.gain=h->act==1?h->c.mine-h->mine:0;h->pose=had!=(int64_t)lb.gold;LOG("[厅堂] 份额 %d → %d 发展度 %d",h->mine,h->c.mine,h->c.t.dev);}
        if(!h->fresh&&h->place==HL_GUILD)h->pose=(h->act==GD_TAKE&&h->job)||(h->act==GD_LETTER&&had!=(int64_t)lb.gold);
        h->mine=h->c.mine;counterOn();int go=logbook_hall(h);counterOff();atomic_store(&lbOpen,1);h->fresh=0;h->from=h->told=h->nSaid;h->pose=0;h->c.gain=0;hSecond=hPicked=0;if(go<0)h->act=-1;if(!running()||go<0)return m->cancel>=0?m->cancel:m->item[m->n-1].id;
        LBLine *d=&h->row[go];h->act=d->act;h->ref=d->ref;
        if(h->place==HL_MART)return d->act;
        if(h->place==HL_INN){h->nights=d->ref;h->slept=0;h->was=h->tired;hSleep=1;return d->act?1:0;}
        if(h->place==HL_GUILD){if(d->act==GD_JOB){quest(0,0x45,0,0x191);atomic_store(&lbOpen,1);continue;}static const int id[]={3,0,1,2,4};return id[d->act];}
        if(d->act==DK_RATIO){W(0xbfb0)[0x35b0]=h->ratio;hLearn(HL_DOCK);continue;}   // 原窗口 fdba0 也只改这一个数，四成到六成
        if((d->act==DK_SAIL||d->act==DK_AUTO)&&d->ref){hSupply=1;CALL(int,0xb2c10,void*)(hSelf);hSupply=0;}
        return d->act==DK_SHIPS?1:d->act==DK_LOAD?2:0;
    }
}
static int hallItem(int *ids,int n,int *tab,int mode){if(hPicked)return NOITEM;int r=goods(ids,n,0,tab,mode);hPicked=1;atomic_store(&lbOpen,1);return r;}   // 买卖完一件，回到柜台前听他说话；原函数会接着问下一件，回答「没有了」
static int64_t hallPurse(int64_t unit,int64_t max){int64_t n=max/unit;if(n>hall.bags)n=hall.bags;LOG("[厅堂] %lld 袋 × %lld",(long long)n,(long long)unit);return n*unit;}
static void hallNight(void){if(hOn&&hSleep){hall.slept++;lb_read();hall.tired=FLEET(meFleet())[0x79];hall.ill=hIll();hall.pose=1;if(logbook_hall_night(&hall))hUp=1;}}   // 过了一夜：灯下的日子翻一页；按一下返回、点一下哪儿都起身
static int upEarly(void *pad,int a,int b){int r=oldWake(pad,a,b);if(hOn&&hSleep&&hUp){hUp=0;return 1;}return r;}   // 原函数 7df0：连住时每天看一眼有没有按键
static void martIn(void *o,void *s,void *t){hallBegin(HL_MART,o);oldMart(o,s,t);hallEnd();}       // 原函数 158530
// 进行会先把办不妥的理掉。原程序贴出来的时候挑过，往后就不再看：贴着没接，玩家自己先把村庄找到了、把宝物挖走了，再接就办不妥（办妥只认“发现”那一刻；宝物那种还发一张指着空坑的图，一直占着，往后再也不贴）。
// 贴着的照它自己撤“购买宝物”那样（a0430）撤下来，换别的；手上的，村庄早就找到了就算办妥，回托事的城领钱（内测 某位玩家 顺出来的）
static void jobsMend(void){
    uint8_t *J=CALL(uint8_t*,0x177d80,void)()+8,*hero=CALL(uint8_t*,0x177c40,void)();void *book=CALL(void*,0x177d60,void)();
    for(int i=0;i<=0x45;i++){uint8_t *o=J+i*0x18;const int k=o[9],found=k==11&&o[0x10]<24&&CALL(int,0x172080,void*)(CALL(uint8_t*,0x1721b0,void*,unsigned)(book,o[0x10]))&255;
        if(i<0x45){if(found||(k==9&&o[0xe]<HEARD_ITEMS&&TAKEN(o[0xe])))o[9]=0xf,LOG("[委托] 墙上第 %d 件撤下：%s",i,found?"村庄已经找到了":"宝物已经挖走了");}
        else if(found&&!hDone())*(uint32_t*)(hero+0x35ac)|=8,LOG("[委托] 手上要找的村庄早找到了，算办妥");}
    const int at=hero[0x35b1];if(at<HEARD_ITEMS&&TAKEN(at)&&J[0x45*0x18+9]!=9)hero[0x35b1]=0xe8,belong(191,6),LOG("[委托] 藏宝图指着的 %d 号宝物早挖走了，图收回去",at);
}
static void guildIn(void *o,void *s,void *t){jobsMend();hallBegin(HL_GUILD,o);oldGuild(o,s,t);hallEnd();}    // 原函数 a4920
static void innIn(void *o,void *s,void *t){hallBegin(HL_INN,o);oldInn(o,s,t);hallEnd();}          // 原函数 a6cd0
extern _Atomic int townQuay;                               // 画面停稳、画布还掉了，由上屏那条线去叫海面开造（towns/host/town.m）
static int dockIn(void *o,void *s){if(ledgerBoot)return dockPage(o,s);loveScenes(LP_DOCK);hallBegin(HL_DOCK,o);LOG("[厅堂] 翻开码头");atomic_store(&townQuay,1);int r=oldDock(o,s);atomic_store(&townQuay,0);if(logbook_atsea()&&(hall.act==DK_SAIL||hall.act==DK_AUTO))logbook_plot(plotOut=hall.act==DK_AUTO),atomic_store(&lbStay,1),lb_tidy();else logbook_tell(CORE_QUAY,0);hallEnd();return r;}   // 原函数 b33a0
static void shopIn(void *o,void *b,void *t){               // 原函数 a95e0：店主答一句。想接着听就再问一句
    if(hOn){LOG("[厅堂] 店里又要开一家，不理");return;}      // 一回只开一家：账和页都只有一份
    int g=*(int*)((uint8_t*)o+0x98);if(g<0||g>=NOGOODS){oldShop(o,b,t);return;}hallBegin(HL_SHOP,o);LBHall *h=&hall;h->goods=g;cp(h->kindName,24,CALL(const char*,0x165e70,unsigned)(goodOf(g)[0x14]));
    for(int k=0;;k++){oldShop(o,b,t);h->pose=k&1;lb_read();h->n=0;hRow(0,0,"\xd4\xd9\xce\xca\xd2\xbb\xbe\xe4",0,NULL,"");int go=logbook_hall(h);atomic_store(&lbOpen,1);h->fresh=0;h->from=h->nSaid;if(go<0||!running())break;}
    hallEnd();
}
