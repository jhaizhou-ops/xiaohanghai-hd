// 寻宝的规则一侧，由 bridge.c 引入：听到的传闻、登岸挖宝。判断和记账全用原函数，画面在 rumors.h、landing.h。
LBRumors lbRumors;
// ---- 传闻：谁说起一件还没找到的宝物，就把那句原话记下 ----
typedef struct{char who[48],town[48],say[300];int year,month,day;}Said;static Said said;      // 刚说完的那一句，拼好的字
#define KNOWN(i) (ITEM(i)[0x4c]&1)
#define TAKEN(i) (ITEM(i)[0x4c]&2)
static const char *itemName(int i){return VT(const char*,ITEM(i),2,void*)(ITEM(i));}
static int naming(const char *s,const char *n){for(int k=*n?1:0;k&&*s;s+=(uint8_t)*s>0x80&&s[1]?2:1)if(!strncmp(s,n,strlen(n)))return 1;return 0;}   // 国标双字节，一个字一个字往后比
static const char *manName(int i){return CALL(const char*,0xe3ed0,void*)(person(i));}
static const char *areaName(int i){return *(const char**)CALL(const uint8_t*,0x111180,unsigned)(i);}
static void wordsKeep(int back){static uint8_t was[0x263b];uint8_t *b=AT(uint8_t*,0x376d488);if(back)memcpy(b,was,sizeof was);else memcpy(was,b,sizeof was);}      // 原程序取一句话、拼一句话用的那几块地方：借用完照原样还回去
static int lineOf(const char *fmt){                       // 这是原程序第几句话。刚取出来的，它那一块一定还在手边两块里，只在这两块里找；认不出回 -1
    char f[1024];cp(f,sizeof f,fmt);uint8_t *b=AT(uint8_t*,0x376d488);const int on[2]={b[0],b[1]};const uint16_t *t=AT(const uint16_t*,0x40db5c);int got=-1;wordsKeep(0);      // 40db5c：简体那张分块表，三十七块，每块头一句的号
    for(int k=0;k<2&&got<0;k++)if(on[k]<0x25)for(int i=t[on[k]*2],end=on[k]<0x24?t[on[k]*2+2]:HEARD_LINES;i<end&&got<0;i++)if(!strcmp(CALL(const char*,0x8e9c0,int)(i),f))got=i;
    wordsKeep(1);return got;
}
#include "retold.h"
static const char *(*oldDegrees)(const int64_t*);
static const char *spotSaid;static int spotItem=-1;     // 刚写成经纬度的那几个字，是哪件宝物的。只认指针：为了认它再去拼字，会把原程序手边的字挤掉
static const char *degrees(const int64_t *at){          // 原函数 8bc10：把一处地方写成经纬度，说话时用
    const int64_t *to=at,*q;spotItem=-1;for(size_t i=0;i<sizeof RETOLD/sizeof *RETOLD;i++)if(at[0]==RETOLD[i].x&&at[1]==RETOLD[i].y){static int64_t there[2];there[0]=RETOLD[i].tx;there[1]=RETOLD[i].ty;to=there;}
    for(int i=0;i<HEARD_ITEMS&&at[0]>=0;i++)if(q=(const int64_t*)(ITEM(i)+0x38),q[0]==at[0]&&q[1]==at[1]&&(spotItem<0||(KNOWN(i)&&!KNOWN(spotItem))))spotItem=i;return spotSaid=oldDegrees(to);
}
static int argOf(const char *from,const char *s,uint32_t *n){             // 填进话里的这个词是什么。from：它原来在哪儿；s：抄出来的一份，比名字的时候原来那格会被写掉
    if(from==spotSaid&&spotItem>=0&&!strncmp(s+2,"\xce\xb3",2)){      // 第二个字是“纬”：那块地方轮着用，别认成后来的字
        *n=spotItem;return HA_SPOT;}
    for(int i=0;i<HEARD_ITEMS;i++)if(!strcmp(s,itemName(i))){*n=i;return HA_ITEM;}for(int i=0;i<7;i++)if(!strcmp(s,areaName(i))){*n=i;return HA_AREA;}
    for(int i=0;i<0x61;i++)if(!strcmp(s,townName(i))){*n=i;return HA_TOWN;}for(int i=0;i<0xec;i++)if(!strcmp(s,manName(i))){*n=i;return HA_MAN;}
    const int64_t at=(const uint8_t*)from-lbBase;if(at>=HEARD_TEXT0&&at<HEARD_TEXT1){*n=(uint32_t)at;return HA_TEXT;}return HA_NONE;
}
static char argKind(const char **f){                     // 往后找下一个要填的，回它的类别：s 是词，d 是数，0 没有了
    for(const char *c=*f;*c;c+=(uint8_t)*c>0x80&&c[1]?2:1)if(*c=='%'){if(c[1]=='%'){c++;continue;}for(c++;*c&&strchr("-+ #0123456789.lhz",*c);c++);if(!*c)break;*f=c+1;return *c=='s'?'s':'d';}
    return 0;
}
enum{HEARD_HOME=0x484f4d45};                               // 在自己的大本营里听来的：末一个空着的数字格写上它。城号不能写成认不得的，旧版本读到会把整本丢掉
static int townNow(void){const int t=CALL(int,0xf26f0,void*)(POSTS)&255;return t<0x61?t:-1;}
static void heardHere(Heard *h){typeof(h->arg[0]) *a=&h->arg[HEARD_ARGS-1];if(hp.on&&a->kind==HA_NONE)a->kind=HA_NUM,a->n=HEARD_HOME;}
static const char *heardTown(const Heard *h){const char *home=h->arg[HEARD_ARGS-1].kind==HA_NUM&&h->arg[HEARD_ARGS-1].n==HEARD_HOME?home_name():NULL;return home?home:h->town<0?"":townName(h->town);}
static Heard hearLine(const uint8_t *who,const char *fmt,const void *args){      // 把这句话记成号。line 是 0xffff：记不成。只许看：这时候话还没拼，原程序备好的词一个字也不许动
    slotsKeep(0);Heard h;memset(&h,0,sizeof h);const int l=lineOf(fmt);h.line=l<0?0xffff:l;h.who=-1;for(int i=0;i<0xec&&h.who<0;i++)if(person(i)==who)h.who=i;h.town=townNow();h.when=*(uint32_t*)W(0x10);
    const struct{uint64_t *stack;uint8_t *gr,*vr;int32_t g,v;} *va=args;const uint64_t *st=va->stack;int g=va->g,n=0;const char *f=fmt;static char word[HEARD_ARGS][256];uint64_t x[HEARD_ARGS];char kind[HEARD_ARGS];
    for(char c;(c=argKind(&f));n++){if(n==HEARD_ARGS){h.line=0xffff;break;}if(g<0){memcpy(x+n,va->gr+g,8);g+=8;}else x[n]=*st++;kind[n]=c;if(c=='s')cp(word[n],256,x[n]?(const char*)x[n]:"");}      // 先全抄下来，再去比
    for(int k=0;k<n;k++){if(kind[k]=='s')h.arg[k].kind=x[k]?argOf((const char*)x[k],word[k],&h.arg[k].n):HA_NONE;else h.arg[k].kind=HA_NUM,h.arg[k].n=(uint32_t)x[k];if(!h.arg[k].kind)h.line=0xffff;}
    heardHere(&h);slotsKeep(1);return h;
}
static void dayOf(uint32_t when,Said *s){int64_t d[8]={0};CALL(void,0x1781c0,void*,uint64_t)(d,when);s->year=((int*)d)[2]+1;s->month=((int*)d)[3]+1;s->day=((int*)d)[4]+1;}
// 剧情里的话：剧本第几段、段里第几个字节。原程序一段一段地取（3e3d0），这儿照样取，手边只留一段，用完还掉
static struct{uint64_t pad;int block;uint8_t *data;}taleBook={0,0xfff,NULL};
static void taleShut(void){if(taleBook.data)CALL(void,0x6f120,void*)(taleBook.data);taleBook.data=NULL;taleBook.block=0xfff;}
static const char *taleWords(int block,int at){            // 取一段要去翻文件，取过的原句留着：日志里每按一下，这一页都重写一遍。里头的名字没填，填名字在 sayAgain
    static struct{int hero,block,at;char raw[256];}kept[128];static int next;const int me=*(int*)(*AT(uint8_t**,0x549698)+0x7c);for(int i=0;i<128;i++)if(kept[i].at==at&&kept[i].block==block&&kept[i].hero==me)return kept[i].raw;
    if(!(CALL(int,0x3e3d0,void*,int)(&taleBook,block)&255)||!taleBook.data)return NULL;const int k=next++%128;kept[k].hero=me;kept[k].block=block;kept[k].at=at;strlcpy(kept[k].raw,(const char*)taleBook.data+at+6,sizeof kept[k].raw);return kept[k].raw;
}
static void sayAgain(const Heard *h,Said *s){            // 照号把那句话重新拼出来，走的是说话时的同一对函数
    memset(s,0,sizeof *s);cp(s->who,48,h->who<0?"":manName(h->who));cp(s->town,48,heardTown(h));dayOf(h->when,s);wordsKeep(0);
    if(h->line==HEARD_TALE){const char *t=taleWords(h->arg[0].n,h->arg[1].n);if(t){CALL(void,0x90d30,char*,const char*,void*)(AT(char*,0x376f881),t,h->who<0?NULL:person(h->who));cp(s->say,300,AT(const char*,0x376f881));}wordsKeep(1);return;}
    char w[HEARD_ARGS][64];uint64_t r[HEARD_ARGS]={0};
    for(int k=0;k<HEARD_ARGS;k++){const uint32_t n=h->arg[k].n,q=h->arg[k].kind;if(q==HA_NUM){r[k]=n;continue;}cp(w[k],64,q==HA_ITEM?itemName(n):q==HA_AREA?areaName(n):q==HA_TOWN?townName(n):q==HA_MAN?manName(n):q==HA_TEXT?AT(const char*,n):q==HA_SPOT?degrees((const int64_t*)(ITEM(n)+0x38)):"");r[k]=(uint64_t)w[k];}
    struct{void *stack,*gr,*vr;int32_t g,v;}va={r+4,r+4,r+4,-32,0};CALL(int,0x2b6cb0,char*,const char*,void*)(AT(char*,0x376f9a2),CALL(const char*,0x8e9c0,int)(h->line),&va);      // 头四个词从寄存器那块取，第五个从栈那块取
    CALL(void,0x90d30,char*,const char*,void*)(AT(char*,0x376f881),AT(const char*,0x376f9a2),h->who<0?NULL:person(h->who));cp(s->say,300,AT(const char*,0x376f881));wordsKeep(1);
}
static int millOff;                                      // 验证步：1 不记传闻，拿来和记的比
static int millOn,millBad,millSaid;                    // 验证步：每记下一句，当场照号拼回来，和刚说的逐字比
static int worth(const Heard *h){for(int k=0;k<HEARD_ARGS;k++)if(h->arg[k].kind==HA_SPOT)return 2;return h->line==HEARD_TALE;}      // 2 报了经纬度的；1 剧情里的，只演一次；0 闲话，再问还会说
static void note(const Heard *q){                         // 记下一句。一件最多留三句，说过的不重记。满了先顶最早的闲话，没有闲话才顶剧情里的；经纬度不许顶，只由新说的经纬度替下，说的是同一处（从前一律顶第二句，坐标就这么没了，内测 某位玩家）
    const int i=q->item;Heard *h=heard[i];for(int k=0;k<nHeard[i];k++)if(h[k].line==q->line&&!memcmp(h[k].arg,q->arg,sizeof h->arg)){heardAt[i]=++heardN;return;}
    int out=-1;if(worth(q)==2)for(int k=0;k<nHeard[i];k++)if(worth(h+k)==2)out=k;if(out<0&&nHeard[i]==HEARD_EACH){out=0;for(int k=1;k<HEARD_EACH;k++)if(worth(h+k)<worth(h+out))out=k;}
    if(out>=0)memmove(h+out,h+out+1,(--nHeard[i]-out)*sizeof *h);h[nHeard[i]++]=*q;heardAt[i]=++heardN;LOG("[传闻] %d 号，第 %d 句",i,nHeard[i]);
    if(millOn){Said s;sayAgain(&h[nHeard[i]-1],&s);char a[1200],b[1200];utf8(a,sizeof a,s.say);utf8(b,sizeof b,said.say);const int same=q->line==HEARD_TALE?*s.say!=0:!strcmp(s.say,said.say);millSaid++;millBad+=!same;LOG("[验] %s %d 号 句 %x 谁 %d 城 %d｜%s%s%s",same?"记着":"RED 拼错",i,q->line,q->who,q->town,a,same?"":"｜原话 ",same?"":b);}
}
static void hearOut(const Heard *q){                      // 一句话说完，看提没提到还没到手的宝物：照填进去的词认，不照字面找，有的名字套着另一件的名字。原程序要等话全说完才记「听说过」（known），提到的那句先搁着
    int hit=0;if(q->line!=0xffff)for(int pass=HA_ITEM;pass<=HA_SPOT&&!hit;pass+=HA_SPOT-HA_ITEM)for(int k=0;k<HEARD_ARGS;k++)if((int)q->arg[k].kind==pass){      // “详细的位置是……”那句不提名字，报的是谁的位置就归到谁
        Heard h=*q;h.item=h.arg[k].n;hit=1;if(TAKEN(h.item))continue;if(KNOWN(h.item))note(&h);else heardLast=h;}
    if(q->line==0xffff)for(int i=0;i<HEARD_ITEMS;i++)if(!TAKEN(i)&&naming(said.say,itemName(i)))LOG("RED [传闻] 说起 %d 号的话认不出是第几句，没记",i);
}
static int hearing;                                      // 1：只要这句话的原文，画面自己写
static int wTalk;   // 值班时有没有人说过话
static int64_t *cubWin;                                  // 幼鲨剧情里的那张图：原程序贴在画面正中，会悬在海上；改成说话时搁在对话框羊皮纸右边的空处
static int cubPicture(int64_t *w,uint8_t *pic){          // 原函数 bfa90。图在 ui/romfs/Item56.dk4 第 4 号，透明底带影子
    int64_t x=1668,y=856,a=*(int64_t*)(pic+0x68)/2,b=*(int64_t*)(pic+0x70)/2;w[10]=(int64_t)pic;w[6]=x-a;w[7]=y-b;w[8]=x+a;w[9]=y+b;cubWin=w;return 1;
}
static void cubShow(int on){                             // 盖在对话框（0x2bd 层）上面，跟着这句话来去
    if(!cubWin)return;if(!cubWin[10]){cubWin=NULL;return;}   // 原函数把图撤了
    if(on)CALL(int,0xe970,void*,int64_t)(cubWin,0x2f0);else CALL(int,0xea30,void*)(cubWin);((void(*)(void*))(*(void***)cubWin)[7])(cubWin);
}
// 自动航行时，只是告诉一声的几句：月底地方舰队的收支（先问要不要听，没答就当不听）、月初的上缴金和过河税、风暴来了。三秒没人点就自己收，点了照旧当场收（作者 要自动航行别老停下来等人，作者 2026-12-29 定的这几样）。
// 得病、疲劳、粮水见底、撞暗礁不在里头，那是要人拿主意的。认的是原文，每句有九种口气，一种口气一个号
static int wGlide,wToll;                                 // 这一班是自动航行；正说过河税
static char wBrief[72][160];static int wBriefs;
static void briefLearn(void){                            // 先抄好再比：8e9c0 每回都写进同一块地方，说话时去取，正说的那句当场被盖掉，跟谁比都一样
    if(wBriefs)return;static const uint32_t say[]={0x549d68,0x549d70,0x549d88,0x549e90,0x549e98,0x549ea0,0x549ea8};      // 暴风雨、暴风雪、突然来的暴风雨；赚了、亏了、不够付的转下月；麾下商会的上缴
    cp(wBrief[0],160,CALL(const char*,0x8e9c0,int)(99));cp(wBrief[1],160,CALL(const char*,0x8e9c0,int)(90));int n=2;      // 收支报告要不要听；独占的城市上缴
    for(int k=0;k<7;k++){const int *t=*AT(const int**,say[k]);for(int i=0;t&&i<9&&n<72;i++)if(t[i]>0)cp(wBrief[n++],160,CALL(const char*,0x8e9c0,int)(t[i]));}wBriefs=n;
}
static int brief(int64_t ask,const char *fmt){
    if(!wGlide||atomic_load(&lbGlass)!=2)return 0;if(wToll)return 1;if(ask)return !strcmp(fmt,wBrief[0]);for(int i=1;i<wBriefs;i++)if(*wBrief[i]&&!strcmp(fmt,wBrief[i]))return 1;return 0;
}
static int said1(int64_t a,int side,uint8_t *who,const char *fmt,void *args){   // 照原函数把话拼好，由我们画
    uint64_t va[4];memcpy(va,args,32);CALL(int,0x2b6cb0,char*,const char*,void*)(AT(char*,0x376f9a2),fmt,va);CALL(void,0x90d30,char*,const char*,void*)(AT(char*,0x376f881),AT(const char*,0x376f9a2),who);
    const int own=brief(a,fmt);char u[300]="";if(own){utf8(u,sizeof u,AT(const char*,0x376f881));for(char *c=u;*c;c++)if(*c=='\n')*c=' ';}
    atomic_store(&lbBrief,own?3000:0);const int r=utter((void**)a,side,who,AT(const char*,0x376f881));if(own)LOG("[告诉一声] %s｜%s",u,atomic_exchange(&lbBrief,0)<0?"三秒没点，自己收了":"玩家点的");return r;
}
static int aye;                                            // 玩家刚在海面上点了要办这件事：原版接着问的头一句就是同一件，替他答是，不再问一遍
static void enlistHeard(const uint8_t*,const char*);
static int speak(int64_t a,int side,uint8_t *who,const char *fmt,void *args){   // 原函数 8f900：有人说一句话
    if(hearing||millOn){Heard now;if(millOn&&who&&!millOff)now=hearLine(who,fmt,args);uint64_t va[4];memcpy(va,args,32);CALL(int,0x2b6cb0,char*,const char*,void*)(AT(char*,0x376f9a2),fmt,va);CALL(void,0x90d30,char*,const char*,void*)(AT(char*,0x376f881),AT(const char*,0x376f9a2),who);cp(said.who,48,who?CALL(const char*,0xe3ed0,void*)(who):"");cp(said.say,300,AT(const char*,0x376f881));if(millOn&&who&&!millOff)hearOut(&now);return 0;}
    if(a&&crewSure){crewSure=0;LOG("[水手] 分配页上已经盖过章，照着答是");return 0;}
    if(a&&settled()){LOG("[确认] 页上定过了，照着答是");return 0;}
    if(a&&aye){aye=0;LOG("[当值] 玩家已经点过，照着答是");return 0;}
    wTalk=1;const int tale=fmt==AT(const char*,0x54dfb8);Heard now;if(who&&!tale)now=hearLine(who,fmt,args);      // 剧情里的话不在这儿记，见 known
    int r=0;if(yardTalk(a,who,fmt,args,&r))return r;if(!tavernTalk(a,who,fmt,args,&r)&&!courtTalk(a,who,fmt,args,&r)&&!hallTalk(a,who,fmt,args,&r)){int on=(yOn||tOn||pOn||hOn)&&atomic_exchange(&lbOpen,0);askSide=who?side&1:-1;cubShow(1);unstay();r=said1(a,side,who,fmt,args);cubShow(0);if(on)atomic_store(&lbOpen,1);}if(!who)return r;
    cp(said.who,48,CALL(const char*,0xe3ed0,void*)(who));cp(said.town,48,hp.on?home_name():townName(CALL(int,0xf26f0,void*)(POSTS)));cp(said.say,300,AT(const char*,0x376f881));enlistHeard(who,said.say);
    if(!tale)hearOut(&now);return r;
}
// 船上能用的东西（原函数 823e0）：只有放在仓库里的四件药和祈祷、海域地图、藏宝图有「使用」。四件都不会用掉，海上正闹对应的事才灵
int lb_usable(int id){return ((id>=20&&id<24)||(id>=155&&id<162)||id==191)&&!ownerOf(id).kind;}
static int postMan(int post){int w=CALL(int,0xf31e0,void*,int)(POSTS,post);return w==noOne()?-1:w;}
static void cured(void){                                    // 病倒的人全好
    int id[256],n=CALL(int,0xf30f0,void*,unsigned,int*)(POSTS,0x1f,id);for(int i=0;i<n;i++)if(CALL(int,0xe5cc0,void*)(person(id[i]))==5)CALL(void,0xe5cb0,void*,int)(person(id[i]),0);
}
static void praise(int who,int exp,int line,const char *what){   // 管这件事的人长经验，由他开口；没有这个人就由水手说
    if(who<0){CALL(void,0x902e0,int,int64_t,const char*)(1,*AT(int64_t*,line),what);return;}
    CALL(void,0xe58c0,void*,int64_t,int)(person(who),exp,1);CALL(void,0x8fe30,void*,int64_t,const char*)(person(who),*AT(int64_t*,line),what);
}
int lb_remedy(int id){
    static const struct{int event,first,exp1,then,exp2,line;}R[4]={{1,0xf,50,0x11,100,0x54a100},{0,0xe,50,0xf,100,0x54a108},{2,0x12,100,-1,0,0x54a110},{0x17,0xe,100,-1,0,0x54a108}};   // 猫治鼠灾，莱姆治坏血病，祈祷止暴风雨，中药治传染病
    if(id<20||id>23)return 0;typeof(R[0]) *r=&R[id-20];const char *name=itemName(id);int who=postMan(r->first),exp=r->exp1;
    if(CALL(int,0xf27c0,void*)(POSTS)!=r->event){CALL(void,0x902e0,int,int64_t)(1,*AT(int64_t*,0x54a120));return 1;}      // 现在没有使用的必要
    if(who<0&&r->then<0){CALL(void,0x902e0,int,int64_t)(1,*AT(int64_t*,0x54a118));return 1;}                             // 没有人知道使用方法
    if(who<0)who=postMan(r->then),exp=r->exp2;
    if(id==22)CALL(void,0x8fe30,void*,int64_t,const char*)(person(who),*AT(int64_t*,r->line),name);
    CALL(void,0xf2810,void*)(POSTS);if(id==21||id==23)cured();
    if(id==22){CALL(void,0x178780,void*,int,int)(CALL(void*,0x177bf0,void)(),0,-1);CALL(void,0xe58c0,void*,int64_t,int)(person(who),exp,1);}else praise(who,exp,r->line,name);
    LOG("[道具] %d 用了，事 %x 了结，由 %d 管，经验 %d",id,r->event,who,exp);return 1;
}
// 懂行的人讲一件宝物（原函数 823e0 的第 0 种）：拉斐尔船上是汉斯·勒茨（87），别的六位都是米哈易尔（88）。一件一句，从 0xeac 数起。
// 他不是船员，不占岗位；各人都要先演到他上船的那一段，剧情记号 4 立起来才请得到。item 为 -1 只问请不请得到、他是谁
int lb_sage(int item,LBSay *q){
    uint8_t *scene=*AT(uint8_t**,0x5496f8);if(!scene||!(CALL(int,0x3ca20,void*,int)(scene+0x10,4)&255))return 0;
    uint8_t *p=person(hero()?0x58:0x57);memset(q,0,sizeof *q);q->bust=p[0x30];cp(q->who,sizeof q->who,CALL(const char*,0xe3ed0,void*)(p));
    if(item>=0&&item<0xe7){cp(q->text,sizeof q->text,CALL(const char*,0x8e9c0,int)(0xeac+item));LOG("[讲解] %d 号宝物，%d 号人",item,hero()?0x58:0x57);}return 1;
}
int lb_plate(int id,LBOldMap *m){                       // 原函数 823e0 的「使用」：海域地图取那片海的证，藏宝图取公会指的那件，地点画在图的正中
    uint8_t *h=CALL(uint8_t*,0x177c40,void)();int it=id>=155&&id<=161?id-155+CALL(int,0xf6880,void*)(h+0x3530):id==191?h[0x35b1]:-1;if(it<0||it>230)return 0;uint8_t *o=ITEM(it);int64_t x=*(int64_t*)(o+0x38),y=*(int64_t*)(o+0x40);if(x<0||y<0)return 0;
    if(m){static LBItem t;memset(m,0,sizeof *m);readItem(&t,id);m->id=m->fresh=-1;m->plate=id;m->item=it;m->x=x;m->y=y;m->found=(o[0x4c]&0x42)!=0;cp(m->name,48,t.name);cp(m->text,640,t.text);}return it;
}
void lb_plated(int item){ITEM(item)[0x4c]|=0x40;LOG("[寻宝] %d 号宝物的地图对上了海岸",item);}   // 原程序没用到的一位，会跟着存档走
static void taleTold(int item){                         // 剧情里“得知”了一件：正演着第几段，照 taletold.h 把要紧的那几句记下
    const uint8_t *s=*AT(uint8_t**,0x5496f8);if(!s)return;const int block=*(int*)(s+0xa8),me=*(int*)(*AT(uint8_t**,0x549698)+0x7c);const uint8_t *data=*(uint8_t**)(s+0xb0);int n=0;if(!data)return;
    for(size_t i=0;i<sizeof TALETOLD/sizeof *TALETOLD;i++)if(TALETOLD[i].hero==me&&TALETOLD[i].block==block&&TALETOLD[i].item==item)for(int k=0;k<3&&TALETOLD[i].at[k];k++){
        Heard h;memset(&h,0,sizeof h);h.item=item;h.line=HEARD_TALE;h.town=townNow();h.when=*(uint32_t*)W(0x10);h.arg[0].kind=h.arg[1].kind=HA_NUM;h.arg[0].n=block;h.arg[1].n=TALETOLD[i].at[k];
        const int w=*(uint16_t*)(data+TALETOLD[i].at[k]+4),kind=w>>6&3;h.who=kind==2?-1:kind==1?CALL(int,0xf33e0,void*,int)(POSTS,w>>8>15?17:w>>8)&255:w>>8;if(h.who>=0xec)h.who=-1;note(&h);n++;}
    if(!n&&ITEM(item)[0x2b]!=8)LOG("RED [传闻] 剧情 %d.%d 说起 %d 号，没有挑好的话",me,block,item);
}
static void known(uint8_t *o,int on){                   // 原函数 7faf0：话说完才记「听说过」。谁调的要头一句就问，后头再调原函数，别的平台上就问不准了
    const uint64_t at=(uint64_t)__builtin_return_address(0)-(uint64_t)lbBase;const int i=(int)((o-ITEM(0))/0x50);o[0x4c]=on?o[0x4c]|1:o[0x4c]&0xfe;if(!on)return;
    if(i==heardLast.item){note(&heardLast);heardLast.item=0xffff;}if(at>=0x4adc0&&at<0x4c1f0)taleTold(i);
}
void lb_rumors(void){
    slotsKeep(0);LBRumors *q=&lbRumors;memset(q,0,sizeof *q);q->map=-1;{uint8_t *b=questBook();int id=*(int*)(b+0x198);if(id>=0&&id<20&&!b[id*0x14+0xc]&&lb_original_ok(LB_OLDMAP)){int64_t *z=*AT(int64_t**,0x54a490)+id*4;uint8_t *r=b+id*0x14;q->map=id;for(int i=0;i<4;i++){q->piece[i]=r[0xd+i]!=0;q->got+=q->piece[i];}q->found=r[0x11]==0xa5;q->x=(z[0]+z[2])*8;q->y=(z[1]+z[3])*8;}}
    int all=0;static int who[LB_RUMORS];for(int i=0;i<LB_RUMORS;i++)if(KNOWN(i)&&!TAKEN(i)){int j=all++;for(;j&&heardAt[i]>heardAt[who[j-1]];j--)who[j]=who[j-1];who[j]=i;}      // 最近听到的在前。从前只装 64 件，照编号从小往大，满了就停：编号大的、手里有地图的先从页上没了（内测 某位玩家）
    for(int c=0;c<all;c++){const int i=who[c];uint8_t *o=ITEM(i);LBRumor *t=&q->list[q->n++];t->item=i;t->when=heardAt[i];cp(t->name,48,itemName(i));cp(t->kindName,32,CALL(const char*,0x7f2c0,unsigned)(o[0x2b]));t->area=o[0x48];
        const uint8_t *r=t->area<7?CALL(const uint8_t*,0x111180,unsigned)(t->area):NULL;if(r){cp(t->areaName,32,*(const char**)r);for(int k=0;k<4;k++)t->rect[k]=((const int64_t*)(r+8))[k];}
        t->n=nHeard[i];for(int k=0;k<t->n;k++){Said s,*h=&s;sayAgain(&heard[i][k],h);cp(t->said[k].who,48,h->who);cp(t->said[k].town,48,h->town);cp(t->said[k].say,300,h->say);t->said[k].year=h->year;t->said[k].month=h->month;t->said[k].day=h->day;}
    }
    taleShut();
    for(int id=155;id<192;id=id==161?191:id+1){int k=ownerOf(id).kind,it=k==0||k==2||k==3?lb_plate(id,NULL):0;for(int i=0;it&&i<q->n;i++)if(q->list[i].item==it){LBRumor *t=&q->list[i];uint8_t *o=ITEM(it);t->plate=id;t->found=(o[0x4c]&0x40)!=0;t->x=*(int64_t*)(o+0x38);t->y=*(int64_t*)(o+0x40);}}   // 手里有图的
    slotsKeep(1);
}
// ---- 登岸：海面只认「听说过、没得到、有坐标」的宝物和残片齐了的古老地图；到手后的记账照原函数 ----
enum{MAPS=1000};                                          // 交接时古老地图的编号从这里起
static int hush;static void (*oldTell)(int,int64_t,int64_t,int64_t,int64_t,int64_t,int64_t,int64_t);
// 原版宝物资料页的「解除」和「装备」（823e0 的第 3、2 种），船首像拆下来都走 75490：别的像收回仓库；恶魔的像先问一句拆不拆，拆了就毁掉，归属写成“没人的”，那条船的船首像空出来。
// 页上已经写明后果，那一问替玩家答是；它说的旁白不弹，由页上自己说
static int offShip(int ship){uint8_t gone=0;hush=1;offSure=1;const int ok=CALL(int,0x75490,unsigned,uint8_t*)(ship,&gone)&255;hush=offSure=0;return !ok?0:gone?2:1;}
int lb_unship(int item){
    const Owner w=ownerOf(item);if(w.kind!=3||w.who<0||w.who>=100)return 0;const int r=offShip(w.who);
    LOG("[船首像] %d 号从第 %d 条船拆下来：%s",item,w.who,!r?"没拆成":r==2?"毁了":"收回仓库");return r;
}
int lb_can_mount(int item){return item<LB_ITEMS&&ITEM(item)[0x2b]==5&&CALL(int,0x7f790,unsigned)(item)!=13&&!ownerOf(item).kind;}
int lb_mount(int item,int ship){                           // 船上原有的先照上面那样拆下来，再把这一件记到船上
    if(!lb_can_mount(item)||ship<0||ship>=100)return 0;const int was=CALL(int,0x1234d0,void*)(SHIP(ship));if(was!=NOITEM&&!offShip(ship))return 0;own(item,3,ship);
    LOG("[船首像] %d 号装上第 %d 条船，换下 %d",item,ship,was);return 1;
}
int lb_hull(int ship){void *o=SHIP(ship);const int k=shellNo(o);return k?34+k:VT(int,o,4,void*)(o);}
#include "../../play/landmark/ruins.h"
// 这张图用过没有（内测 某位玩家）：去遗迹的看那处遗迹去过没有，海域地图看它指的那枚证挖到没有。都是原程序自己记的，老存档直接认得。
// 191 号藏宝图用完行会就收回去，不会留在手里，不用标
static int mapUsed(int id,const char **at){
    if(id>=162&&id<174){const int r=MAP_RUIN[id-162];if(!(CALL(uint8_t*,0x177c80,void)()[r*0x10+0x10]&1))return 0;*at=RUIN_NAME[r];return 1;}
    if(id>=155&&id<=161){const int it=id-155+CALL(int,0xf6880,void*)(CALL(uint8_t*,0x177c40,void)()+0x3530);return it>=0&&it<231&&TAKEN(it)?2:0;}return 0;
}
static int ruinSea(void){const int p=portNow();return p>=0&&p<0x61?CALL(int,0x147490,void*)(TOWN(p))&255:7;}      // 不在城里：七片海之外
static int fame(int area);static int ruinWas;                // 揭画以前这片海的势力值
static int ruinPage(const char *more){                      // 原函数 b4240 揭完画、加完势力值，要说“势力值上升了多少”的时候：换成那一整屏。more 是它写好的数。它分两回加，话里只报后一回，这里写真加了多少
    const int at=portNow();if(at<0||at>=0x61)return 0;uint8_t *b=CALL(uint8_t*,0x177c80,void)()+8;const int i=CALL(int,0x143310,void*)(TOWN(at))&255;if(i>=RUINS||!*RUIN_SAYS[i])return 0;int n=0;for(int k=0;k<RUINS;k++)n+=k!=1&&(b[k*0x10+8]&1);
    static SVSight p;memset(&p,0,sizeof p);snprintf(p.art,sizeof p.art,"ruin%02d",i);utf8(p.name,sizeof p.name,VT(const char*,b+i*0x10,2,void*)(b+i*0x10));snprintf(p.tag,sizeof p.tag,"发现遗迹　第 %d 处，共 %d 处",n,RUIN_PLACES);snprintf(p.say,sizeof p.say,"%s",RUIN_SAYS[i]);char m[32];utf8(m,sizeof m,more);const int up=fame(ruinSea())-ruinWas;if(up>0)snprintf(m,sizeof m,"%d",up);snprintf(p.gain[0],sizeof p.gain[0],"势力值上升 %s",m);
    LOG("[遗迹] %d %s，%s，%s",i,p.name,p.gain[0],p.tag);return logbook_ruin(&p);
}
#include "enlistrules.h"
static void tell(int id,int64_t a,int64_t b,int64_t c,int64_t d,int64_t e,int64_t f,int64_t g){if(id==0x108&&under(0x9d890,0x9dc30))return;wTalk=1;{const uint64_t at=(uint64_t)__builtin_return_address(0)-(uint64_t)lbBase;if(at>=0xb4240&&at<0xb44c0){static int64_t found;if(id==0x129){found=a;ruinWas=fame(ruinSea());return;}if(id==0x12a){if(ruinPage((const char*)a))return;oldTell(0x129,found,0,0,0,0,0,0);}}}if((id==0x16e||id==0x157)&&!TOLD((uint64_t)__builtin_return_address(0)))gotNew=-1;if(id==0x16e&&gained(NULL))return;if(id==0x16e&&gotNew>=0){const int i=gotNew;gotNew=-1;giftTold(i,^{oldTell(id,a,b,c,d,e,f,g);});return;}if(id==0x157&&gotNew>=0){char how[200];snprintf(how,sizeof how,CALL(const char*,0x8e9c0,int)(id),(const char*)a,(const char*)b);if(gained(how))return;}if(id==0x150&&!saveHeld()){saveLost();return;}if(fOn&&id==0x150){cp(fn.note,128,CALL(const char*,0x8e9c0,int)(id));return;}if(id==0x16f&&enlisting>=0&&!hush&&enlistShow(enlisting))return;if(!hush&&!(pOn&&!yPass&&id==0x15c))oldTell(id,a,b,c,d,e,f,g);}   // 原函数 8f6a0：弹一句旁白。登岸画面自己写结果，不再弹一次；王宫里借出最后一件后那句「未持有宝物」也不弹
static int guard(int id){return CALL(int,0xb92b0,void*,int)(questBook(),id);}   // 0xd0 没有守卫
int lb_reach(void){                                      // 原函数 dac30：三十二加瞭望手观察力的十分之一，船首像对了再加十六；有牵星板再加倍
    int s[100],n=CALL(int,0x4d7a0,void*,int*,int,int)(FLEET(meFleet()),s,0,1),r=32+CALL(int,0xca760,int,int)(7,9)/10;for(int i=0;i<n&&i<5;i++)if(VT(int,SHIP(s[i]),10,void*)(SHIP(s[i]))==5){r+=16;break;}return r+r*lamp_pct(GD_STARS,lampFlag())/100;
}
static uint32_t *trophies(void){return (uint32_t*)(CALL(uint8_t*,0x177c40,void)()+0x35ac);}   // 原存档里这一格状态只用了低四位；24 到 27 位记四种海怪打赢过没有，跟着存档走
static int slain=-1;                                     // 守卫已经打死、还没登岸的那张古老地图
// 守着宝的是哪种海怪（那条记录的第二个数），开局就抽好了，后两块残片上写的话跟着它走。所以只在后两块都没露面时换，见 lamp_guard
static void guardPick(int id){
    uint8_t *r=questBook()+id*0x14;const int g=guard(id);if(!pieceBook||pieceWas[id*0x14+0xf]||pieceWas[id*0x14+0x10]||r[0xc]||id==slain)return;
    const int want=lamp_guard(g-0xcau<4?g-0xca:-1,*trophies()>>24&15,id*5+lampDay());if(want<0)return;for(int k=0;k<6;k++){*(int*)(r+4)=k;if(guard(id)==0xca+want)break;}LOG("[古地图] %d 号的守卫 %x→%x",id,g,guard(id));
}
const char *lb_figure(void){                             // 旗舰装的船首像，鲨鱼会吃；国标码
    int s[100];static LBShip q;if(CALL(int,0x4d7a0,void*,int*,int,int)(FLEET(meFleet()),s,0,1)<1)return "";readShip(&q,s[0],0);return q.figure==NOITEM||q.figure==0x79?"":itemName(q.figure);
}
int lb_targets(char *to,int size){                       // 出海时交给海面的清单，坐标是原版单位
    int at=snprintf(to,size,"reach %d\n",lb_reach()),n=0,kept=*trophies()>>24&15;
    for(int i=0;i<20;i++)if((questBook()[i*0x14+0xc]==1||i==slain)&&guard(i)-0xcau<4)kept|=1<<(guard(i)-0xca);   // 战利品墙：得过宝的古老地图，守着的那种就是打赢过的
    at+=snprintf(to+at,size-at,"kept %d %d\n",kept,ownerOf(0x75).kind-5u<2);
    for(int i=0;i<231;i++){uint8_t *o=ITEM(i);int64_t x=*(int64_t*)(o+0x38),y=*(int64_t*)(o+0x40);if(KNOWN(i)&&!TAKEN(i)&&x>=0&&y>=0&&at<size-80){at+=snprintf(to+at,size-at,"item %d %lld %lld\n",i,x,y);n++;}}
    uint8_t *b=questBook();int id=*(int*)(b+0x198);if(id>=0&&id<20&&CALL(int,0xb9230,void*,int)(b,id)&255){int64_t *z=*AT(int64_t**,0x54a490)+id*4;snprintf(to+at,size-at,"map %d %lld %lld %lld %lld %d\n",MAPS+id,z[0]*16,z[1]*16,z[2]*16,z[3]*16,id==slain?0xd0:guard(id));n++;}
    return n;
}
typedef struct{void *vt;int kind,who;}Belong;
static void belong(int i,int kind){Belong w={*AT(uint8_t**,0x54a0d0)+0x10,kind,0};CALL(int,0x7fc70,void*,void*,int,int)(ITEM(i),&w,6,0);}
static int slew;                                           // 刚打赢的是哪一种，下一班翻认怪物的战后剧情，见 watch.h 的 beastStory
static int cub;                                            // 打赢了大鲨鱼，下一班值班时演幼鲨那段剧情
static void cubStory(void){if(cub){cub=0;CALL(void,0xe1210,void)();cubWin=NULL;}}   // 原函数自己看条件：两位船员都在船上、还没得过幼鲨；养还是杀由提督选
// 打完海上的怪物，不论输赢，照 de790 收尾：这件事了结，第 62 支从附近名单里划掉、记成空的。旗舰那一格原版也留着不改，所以光看它分不出死活。
// 以前漏了这一步，打赢的怪鱼还挂在名单上，下一班就被当成路过的船，喊“有一条奇怪的船”（内测 某位玩家）
static int beastOut;                                       // 刚把一只怪物交给海面去打，下一班开头收尾
static void beastGone(void){
    beastOut=0;const int e=CALL(int,0xf27c0,void*)(POSTS);if(e==9||e==10||e==0xb||e==0x19)CALL(void,0xf2810,void*)(POSTS);
    uint8_t *q=FLEET(62);const int in=CALL(int,0x56bb0,void*,unsigned)(FORCE,62)&255,was=q[0x98];q[0x98]|=1;if(in||!(was&1))LOG("[当值] 第 62 支除名，旗舰格 %x",q[0x20]);
}
static void beastStale(void){                              // 旧存档里留着的：这三种一冒头就打，白鲸只在它那件事里活着，此外都是打过没除名的。幽灵船（ce）不动
    const uint8_t *q=FLEET(62);const int k=q[0x20];if(!(q[0x98]&1)&&(k-0xcau<3||(k==0xcd&&CALL(int,0xf27c0,void*)(POSTS)!=0xb)))beastGone();
}
void lb_beast(int map,int won,int ate,int gift){         // 海上打完海怪：经验照 de790，船首像照 93b00，都用原函数；白鲸像没主才归自己
    if(ate){int s[100],n=CALL(int,0x4d7a0,void*,int*,int,int)(FLEET(meFleet()),s,0,1);if(n)CALL(void*,0x93b00,void*)(SHIP(s[0]));}
    if(won&&(map>=MAPS||map<0)){int g=map<0?-map:guard(slain=map-MAPS);slew=g;cub=g==0xcc;if(g-0xcau<4)*trophies()|=1u<<(24+g-0xca);hush=1;CALL(void,0xe0f50,long)(g==0xca?90:g==0xcb?80:g==0xcc?70:100);hush=0;}
    if((map<0?-map:guard(map-MAPS))==0xcd&&!ate){hush=1;CALL(void,0xd8a60,int64_t,int64_t)(won?100:0,won?0:100);hush=0;}   // 白鲸另算：打赢照 e1570，它自己走掉照 cffa0，全队都长经验
    if(gift&&ownerOf(0x75).kind-5u<2){belong(0x75,0);hush=1;CALL(void,0x7fb20,void*)(ITEM(0x75));hush=0;gainLater(0x75);}                  // 记成已发现，它就不再来
    if(map<0)beastGone();
    LOG("[寻宝] 海怪 %d：%s%s%s",map,won?"打赢":"没打赢",ate?"，船首像被吃":"",gift?"，得白鲸像":"");LOG("[寻宝] 白鲸像 归属 %d 状态 %x",ownerOf(0x75).kind,ITEM(0x75)[0x4c]);
}
static void huntTry(int maps,int keep){      // keep：只把一张凑齐，守卫还在，留着去打
    if(keep){uint8_t *b=questBook();*(int*)(b+0x190)=0;CALL(void,0xb7370,void*)(b);const int id=*(int*)(b+0x198);if(id<0||id>19)return;memset(b+id*0x14+0xd,1,4);LOG("[验] 凑齐 %d 号古老地图，守卫 %x",id,guard(id));return;}
                               // 测试用（HP_TEST 的 oldmap 一步）：头一块残片照原函数 b7370 到手，另三块直接补上，守卫照打赢记账，再照挖到宝收尾
    for(int j=0;j<maps&&running();j++){uint8_t *b=questBook();*(int*)(b+0x190)=0;CALL(void,0xb7370,void*)(b);const int id=*(int*)(b+0x198);if(id<0||id>19)break;memset(b+id*0x14+0xd,1,4);const int g=guard(id);char t[2][256];for(int i=0;i<2;i++)utf8(t[i],256,CALL(const char*,0xb7030,void*,int)(b+id*0x14,2+i));
        const int was=*trophies()>>24&15;if(g-0xcau<4)lb_beast(MAPS+id,1,0,0);b[id*0x14+0xc]=1;*(uint64_t*)(b+0x194)=0xffffffff00000000ull;slain=-1;LOG("[验] 第 %d 张是 %d 号，守卫 %x，打赢过 %x→%x，残片上写：%s／%s",j+1,id,g,was,*trophies()>>24&15,t[0],t[1]);}
}
void lb_fanfare(int on){                                 // 照 36320：海上的曲子停下，换那段号角；看完再接上
    void *b=*AT(void**,0x549900);if(on){CALL(void,0x1306a0,void*)(b);CALL(void,0x1316d0,void*)(b);CALL(void,0x130430,float,void*,int,int,int)(0,b,0x33,2,1);}
    else{CALL(void,0x130f40,void*,int,int)(b,0x33,0);CALL(void,0x1306f0,void*)(b);CALL(void,0x131700,void*)(b);}
}
static int fame(int area){return area<7?CALL(int,0x665f0,void*,int)(W(0x12aa8)+CALL(int,0x659c0,void)()*0x60,area):0;}
static int biome(int area,double x,double y){double e=(x-20000)*.009;return area==0?1:area==1?0:area==2?2:area==3?e<65?3:e<100?4:5:area==4?5:area==5?6:7;}
static int spot3(int area,double x,double y){              // 登岸看见哪一处：同一片地方有三处，跟着“这一带已经起出几件、古老地图走完几张”轮着来，接连两回不会是同一处
    const int b=biome(area,x,y);uint8_t *q=questBook();int n=0;for(int i=0;i<231;i++){uint8_t *o=ITEM(i);if(TAKEN(i)&&o[0x48]<7&&biome(o[0x48],*(int64_t*)(o+0x38),*(int64_t*)(o+0x40))==b)n++;}for(int i=0;i<20;i++)n+=q[i*0x14+0xc]==1;return b*3+n%3;
}
static int proofs(int *item,int *sea,int but){              // 到手的霸者之证，照七片海的次序；but 这件不算
    const int from=CALL(int,0xf6880,void*)(CALL(uint8_t*,0x177c40,void)()+0x3530);int n=0;for(int k=0;k<7;k++){const int i=from+k,o=ownerOf(i).kind;if(i!=but&&(o==0||o==2||o==3)){item[n]=i;sea[n++]=k;}}return n;
}
#define GATHERED ITEM(CALL(int,0xf6880,void*)(CALL(uint8_t*,0x177c40,void)()+0x3530))[0x4c]      // 七件齐聚演过没有：北海那件状态字节的最高位，原程序没用到，跟着存档走。丢了又找回来的不再演
static void gathered(int i){                               // 第七件不是挖来的：只演海图桌那一幕
    int s[7],a[7];int n=proofs(s,a,i);if(n!=6||GATHERED&0x80)return;const int area=ITEM(i)[0x48];s[n]=i;a[n++]=area;GATHERED|=0x80;const uint8_t *c=CALL(const uint8_t*,0x1110d0,unsigned)(area);LOG("[寻宝] 七件霸者之证齐了，末一件 %d 是剧情里给的",i);if(taleRush==1)taleStop();logbook_relics(s,a,n,*(const char**)c,itemName(i));
}
int lb_land(int what){                             // 返回 0：程序要退出
    if(what==LAND_GIFT)return running();                    // 不登岸，只为把画面要过来演刚得的那件（gainOwed 已经演完）
    static LBFind f;memset(&f,0,sizeof f);f.map=what>=MAPS?what-MAPS:-1;int s[100],n=CALL(int,0x4d7a0,void*,int*,int,int)(FLEET(meFleet()),s,0,1),area=0;static LBShip q;if(n)readShip(&q,s[0],0);f.hull=q.face;
    if(f.map>=0){
        uint8_t *b=questBook(),*r=b+f.map*0x14;if(f.map>=20||!(CALL(int,0xb9230,void*,int)(b,f.map)&255))return 1;
        int64_t *z=*AT(int64_t**,0x54a490)+f.map*4;double x=(z[0]+z[2])*8,y=(z[1]+z[3])*8,best=1e18;for(int a=0;a<7;a++){const int64_t *c=(const int64_t*)(CALL(const uint8_t*,0x111180,unsigned)(a)+8);double u=(c[0]+c[2])/2.,v=(c[1]+c[3])/2.,k=hypot((x-u)/(c[2]-c[0]),(y-v)/(c[3]-c[1]));if(k<best)best=k,area=a;}f.place=spot3(area,x,y);
        cp(f.who,48,"");cp(f.clue,300,CALL(const char*,0xb7030,void*,int)(r,0));const uint32_t *g=*AT(uint32_t**,0x54a488)+*(int*)(r+8)*3;   // 原函数 b8ff0：一组最多三件，没主的归自己
        for(int i=0;i<3&&g[i]!=0xe8;i++){unsigned k=ownerOf(g[i]).kind;if(k-5u<2)belong(g[i],0);readItem(&f.item[f.n++],g[i]);}
        r[0xc]=1;*(uint64_t*)(b+0x194)=0xffffffff00000000ull;slain=-1;
    }else{
        if(what<0||what>230||!KNOWN(what)||TAKEN(what))return 1;uint8_t *o=ITEM(what);area=o[0x48];f.place=spot3(area,*(int64_t*)(o+0x38),*(int64_t*)(o+0x40));if(nHeard[what]){Said s,*h=&s;sayAgain(&heard[what][nHeard[what]-1],h);cp(f.who,48,h->who);cp(f.clue,300,h->say);}
        if(o[0x2b]==8){                                      // 霸者之证：那位船员的话照原函数 902e0 挑，仪式在画面第四幕
            const uint8_t *c=CALL(const uint8_t*,0x1110d0,unsigned)(area);Said was=said;f.proof=1;hearing=1;CALL(void,0x902e0,int,void*,const char*,const char*)(7,*AT(void**,0x54a810),*(const char**)c,itemName(what));hearing=0;
            cp(f.sayer,48,said.who);cp(f.say,300,said.say);said=was;cp(f.areaName,32,*(const char**)c);f.seats=proofs(f.seat,f.sea,what);f.seat[f.seats]=what;f.sea[f.seats++]=area;if(f.seats==7)GATHERED|=0x80;}
        int was=fame(area),ids[64];hush=1;CALL(void,0xd8a60,int64_t,int64_t)(f.proof?200:10,f.proof?200:5);   // 全队都长经验
        n=f.proof?0:CALL(int,0xf2840,void*,int,int*)(POSTS,1,ids);for(int i=0;i<n&&i<64;i++)CALL(void,0xe56f0,void*,int64_t,int64_t,int)(person(ids[i]),0x5a,0x5f,1);   // 甲板上的人都长见识
        CALL(void,0x7fb20,void*)(o);CALL(void,0x7fed0,void*,int)(o,0);hush=0;f.fame=fame(area)-was;readItem(&f.item[f.n++],what);
        uint8_t *h=CALL(uint8_t*,0x177c40,void)();if(h[0x35b1]==what){h[0x35b1]=0xe8;belong(191,6);}
    }
    LOG("[寻宝] 登岸 %d：%d 件，第一件 %d，势力值 +%d",what,f.n,f.n?f.item[0].id:-1,f.fame);
    int go=f.n?logbook_landing(&f):1;atomic_store(&lbOpen,0);lb_rumors();
    if(go&&f.map<0){typedef struct{int64_t v[8];}Desc;Desc d={{0}};*(int*)&d=0;((int*)&d)[1]=what;CALL(Desc,0x3c570,void*,void*)(*AT(void**,0x5496f8),&d);}   // 有的宝物牵着剧情；返回值走 x8，场次描述同 3adf0：类别 0、宝物号
    return go;
}
// 原函数 fe360：把遗迹画贴上去。原来是中间一个小框，现在整屏一景；三处都调它（两处剧情、一处自己走进去）
static void ruinReveal(void *fx,void *how){(void)fx,(void)how;}      // 原来画从水波里浮出来，是照中间那块 1920×1080 写的，手机两边会空着；如今由那一整屏自己亮出来（ruinPage）
static void ruinView(void *o,int i){CALL(int,0xf840,void*,void*,int,void*,void*,int,int)(o,lbBase+0x3ef350,i,lbBase+0x3e5bc0,NULL,0,0);}
// 听来的话的验证步（play/homeport/swaptest.h 的 whisper）：第 what 件，由 who 号人说。how 0 走酒馆里打听那个原函数，1、2 照原程序另两处说法填词；说完照原程序记「听说过」
static void whisperTry(int what,int who,int how){
    uint8_t *o=ITEM(what);const char *n=itemName(what),*a=o[0x48]<7?areaName(o[0x48]):townName(o[0x48]%0x61);
    if(how==4){for(int q=0;q<HEARD_ITEMS;q++)ITEM(q)[0x4c]&=~1;o[0x4c]|=1;uint8_t *p=person(who),tier=p[0x2a];p[0x2a]=2;uint64_t s[32]={0};((int*)s)[5]=1;CALL(int,0x98a80,void*,void*)(s,p);p[0x2a]=tier;}      // 请姑娘喝一杯，只有这一件可说，照常弹对话
    else if(how==3){char u[300];CALL(void,0x8fb60,void*,int,const char*)(person(who),0x3ed,CALL(const char*,0x8bc10,const void*)(o+0x38));utf8(u,sizeof u,said.say);LOG("[验] 报经纬度 %d：%s",what,u);}
    else if(!how)for(int i=0;i<60&&!KNOWN(what);i++)CALL(void,0x98710,int,int,void*,void*)(0,0x3b,person(who),o);else{if(how==1)CALL(void,0x8fb60,void*,int,const char*,const char*)(person(who),0x406,a,n);else CALL(void,0x8fb60,void*,int,const char*,const char*,const char*)(person(who),0x410,AT(const char*,0x3e6286),n,a),CALL(void,0x8fb60,void*,int,const char*)(person(who),0x413,AT(const char*,0x3e6286));CALL(void,0x7faf0,void*,int)(o,1);}
    LOG("[验] 传闻 %d：听说过 %d，记着 %d 句",what,KNOWN(what),nHeard[what]);
}
// asks 哪一件：挨座请那片海的姑娘喝酒，听说过的只留这一件，数几座城还报它埋在哪。传闻不记，状态原样放回
static void asksTry(int i){
    uint8_t *g=FLEET(meFleet());const int port=g[0x78],flag=g[0x98],post=((uint8_t*)POSTS)[0x29];static uint8_t was[HEARD_ITEMS];for(int q=0;q<HEARD_ITEMS;q++)was[q]=ITEM(q)[0x4c],ITEM(q)[0x4c]&=~1;ITEM(i)[0x4c]=was[i]|1;int all=0,told=0;hearing=1;
    for(int t=0;t<0x61;t++){if((CALL(int,0x147490,void*)(TOWN(t))&255)!=ITEM(i)[0x48])continue;g[0x78]=t;g[0x98]&=~8;((uint8_t*)POSTS)[0x29]=t;uint64_t s[32]={0};((int*)s)[5]=1;*said.say=0;CALL(int,0x98a80,void*,void*)(s,person(40+t%40));all++;told+=naming(said.say,itemName(i));}
    hearing=0;for(int q=0;q<HEARD_ITEMS;q++)ITEM(q)[0x4c]=was[q];g[0x78]=port;g[0x98]=flag;((uint8_t*)POSTS)[0x29]=post;LOG("[验] 请酒 %d 号：归属 %d，状态 %x，问了 %d 座城，%d 座还报它",i,ownerOf(i).kind,was[i],all,told);
}
// mill 哪一类 几回：真调说起宝物的那几个原函数，每句记下的当场拼回来逐字比，不弹对话。0 掌柜 97ee0；1 陪酒的姑娘 98a80，挨座城问，远近方向四种说法、熟客才给的经纬度都要碰上；2 闲人 99de0；3 女招待 98710；4 旅馆里的水手、行会，照原函数填的词说；5 剧情，七位主角的每一处；6 听满了再听，见底下
static void millTry(int kind){
    uint8_t *g=FLEET(meFleet());const int port=g[0x78],flag=g[0x98],post=((uint8_t*)POSTS)[0x29];static uint8_t was[HEARD_ITEMS];for(int i=0;i<HEARD_ITEMS;i++)was[i]=ITEM(i)[0x4c];millOn=1;millBad=millSaid=0;int lines[16]={0},silent=0,asked=0,dumb=0;static Heard keep[HEARD_ITEMS][HEARD_EACH];static int nKeep[HEARD_ITEMS];memcpy(keep,heard,sizeof keep);memcpy(nKeep,nHeard,sizeof nKeep);
    #define DOCK(t) (g[0x78]=(t),g[0x98]&=~8,((uint8_t*)POSTS)[0x29]=(t))
    #define TALLY(i) do{for(int q=0;q<nHeard[i];q++)for(int l=0x3ed;l<=0x3f1;l++)lines[l-0x3ed]+=heard[i][q].line==l;}while(0)
    if(kind==0||kind==2){static uint8_t all[HEARD_ITEMS][0x50];for(int i=0;i<HEARD_ITEMS;i++)memcpy(all[i],ITEM(i),0x50);uint8_t *mine=W(0x12aa8)+CALL(int,0x659c0,void)()*0x60;for(int a=0;a<7;a++)if(fame(a)<9)CALL(void,0x66600,void*,int,int)(mine,a,9);
        for(int i=0;i<HEARD_ITEMS&&running();i++){uint8_t *o=ITEM(i);if(o[0x48]>6||(kind==2&&(uint8_t)(o[0x2b]-2)>2))continue;for(int q=0;q<HEARD_ITEMS;q++)ITEM(q)[0x4c]=q==i?0:8;*(int64_t*)(o+0x30)=0;o[0x4a]=0;nHeard[i]=0;      // 只留这一件说得出口：别的当成不许说，价钱压到底
            int t=0;while(t<0x61&&(CALL(int,0x147490,void*)(TOWN(t))&255)!=o[0x48])t++;if(t>0x60)continue;DOCK(t);uint64_t s[32]={0};s[1]=(uint64_t)TOWN(t);((int*)s)[5]=1;((uint8_t*)s)[16]=1;if(kind)CALL(int,0x99de0,uint64_t,uint64_t)(t,t);else CALL(void,0x97ee0,void*)(s);asked++;silent+=!nHeard[i]&&KNOWN(i);dumb+=!KNOWN(i);}
        for(int i=0;i<HEARD_ITEMS;i++)memcpy(ITEM(i),all[i],0x50);}
    if(kind==1)for(int i=0;i<HEARD_ITEMS;i++){const int64_t *at=(const int64_t*)(ITEM(i)+0x38);if(at[0]<0||ITEM(i)[0x2b]==8||(was[i]&2))continue;for(int q=0;q<HEARD_ITEMS;q++)ITEM(q)[0x4c]=was[q]&~1;ITEM(i)[0x4c]|=1;
        for(int t=0;t<0x61;t++){if((CALL(int,0x147490,void*)(TOWN(t))&255)!=ITEM(i)[0x48])continue;DOCK(t);uint8_t *p=person(40+t%40),tier=p[0x2a];p[0x2a]=2;uint64_t s[32]={0};((int*)s)[5]=1;const int had=millSaid;nHeard[i]=0;CALL(int,0x98a80,void*,void*)(s,p);p[0x2a]=tier;TALLY(i);if(millSaid<had+2)silent++;}}
    if(kind==3)for(int i=0;i<HEARD_ITEMS;i++){ITEM(i)[0x4c]&=~3;for(int k=0;k<60&&!KNOWN(i);k++)CALL(void,0x98710,int,int,void*,void*)(0,0x3b,person(30+i%60),ITEM(i));silent+=!nHeard[i]||heard[i][nHeard[i]-1].line!=0x3d9;}
    if(kind==4)for(int i=0;i<HEARD_ITEMS;i++){const int64_t *at=(const int64_t*)(ITEM(i)+0x38);nHeard[i]=0;ITEM(i)[0x4c]&=~3;const int had=millSaid;
        CALL(void,0x8fb60,void*,int,const char*)(person(i%60),0xb3c,itemName(i));CALL(void,0x7faf0,void*,int)(ITEM(i),1);if(at[0]>=0)CALL(void,0x8fb60,void*,int,const char*,const char*)(person(i%60),0x58e,itemName(i),CALL(const char*,0x8bc10,const void*)(at));silent+=millSaid-had!=1+(at[0]>=0);}
    if(kind==5){uint8_t *s=*AT(uint8_t**,0x5496f8);int *hero=(int*)(*AT(uint8_t**,0x549698)+0x7c);const int mine=*hero,page=*(int*)(s+0xa8);      // 七位主角的剧本挨个取，最后换回来
        #define SHUT() do{if(*(void**)(s+0xb0))CALL(void,0x6f120,void*)(*(void**)(s+0xb0));*(void**)(s+0xb0)=NULL;*(int*)(s+0xa8)=0xfff;taleShut();}while(0)
        for(*hero=0;*hero<7;++*hero){SHUT();for(size_t r=0;r<sizeof TALETOLD/sizeof *TALETOLD;r++)if(TALETOLD[r].hero==*hero){const int i=TALETOLD[r].item;asked++;CALL(int,0x3e3d0,void*,int)(s+0xa0,TALETOLD[r].block);nHeard[i]=0;ITEM(i)[0x4c]&=~2;ITEM(i)[0x4c]|=1;LOG("[验] 剧本 %d.%d",*hero,TALETOLD[r].block);taleTold(i);silent+=!nHeard[i];}}
        SHUT();*hero=mine;if(page!=0xfff)CALL(int,0x3e3d0,void*,int)(s+0xa0,page);}
    // 6：听满了再听，看顶掉的是谁。每件先请熟客姑娘报坐标，再挨座城听别处的姑娘说方向；有剧情的，先演剧情再听。坐标、剧情末一句、刚听来的，三样都得在
    if(kind==6){uint8_t *s=*AT(uint8_t**,0x5496f8);const int mine=*(int*)(*AT(uint8_t**,0x549698)+0x7c),page=*(int*)(s+0xa8);
        #define KEPT(i,is) ({int has=0;for(int q=0;q<nHeard[i];q++){const Heard *e=&heard[i][q];has|=(is);}has;})
        int lostSpot=0,lostTale=0,lostNew=0,tales=0;
        for(int i=0;i<HEARD_ITEMS;i++){const int64_t *at=(const int64_t*)(ITEM(i)+0x38);if(at[0]<0||ITEM(i)[0x2b]==8||(was[i]&2))continue;asked++;for(int q=0;q<HEARD_ITEMS;q++)ITEM(q)[0x4c]=was[q]&~1;ITEM(i)[0x4c]|=1;nHeard[i]=0;int told=0;uint32_t last=0;
            for(size_t r=0;r<sizeof TALETOLD/sizeof *TALETOLD&&!told;r++)if(TALETOLD[r].hero==mine&&TALETOLD[r].item==i){CALL(int,0x3e3d0,void*,int)(s+0xa0,TALETOLD[r].block);taleTold(i);told=nHeard[i];if(told)last=heard[i][told-1].arg[1].n,tales++;}
            int n=0,bad=0,missed=0;for(int t=0;t<0x61&&n<8;t++){if((CALL(int,0x147490,void*)(TOWN(t))&255)!=ITEM(i)[0x48])continue;DOCK(t);uint8_t *p=person(40+t%40),tier=p[0x2a];p[0x2a]=n==1?2:1;uint64_t w[32]={0};((int*)w)[5]=1;const int had=millSaid;CALL(int,0x98a80,void*,void*)(w,p);p[0x2a]=tier;
                if(n>=1&&!KEPT(i,worth(e)==2))bad=1;if(millSaid>had&&!KEPT(i,e->who==40+t%40&&e->town==t))missed=1;n++;}
            lostSpot+=bad;lostNew+=missed;if(told&&!KEPT(i,e->line==HEARD_TALE&&e->arg[1].n==last))lostTale++;}
        if(page!=0xfff)CALL(int,0x3e3d0,void*,int)(s+0xa0,page);LOG("[验] 听满再听：%d 件，坐标丢了 %d 件，刚听来的没留 %d 件；有剧情的 %d 件，末一句丢了 %d 件",asked,lostSpot,lostNew,tales,lostTale);}
    for(int i=0;i<HEARD_ITEMS;i++)ITEM(i)[0x4c]=was[i];memcpy(heard,keep,sizeof keep);memcpy(nHeard,nKeep,sizeof nKeep);heardLast.item=0xffff;g[0x78]=port;g[0x98]=flag;((uint8_t*)POSTS)[0x29]=post;millOn=0;taleShut();
    LOG("[验] 说法 %d：问了 %d 件，没开口 %d；记下 %d 句，拼错 %d，说了没记 %d｜3ed %d 3ee %d 3ef %d 3f0 %d 3f1 %d",kind,asked,dumb,millSaid,millBad,silent,lines[0],lines[1],lines[2],lines[3],lines[4]);
}
// 带空的话，每句填六种词各说一遍：数、人名、经纬度、城名、宝物名、海域名轮着填。记传闻和不记各说一回，说出来的要一字不差
static void wordsTry(void){
    static char f[1024],off[300];int all=0,said_=0,bad=0;millOn=1;
    for(int id=0;id<HEARD_LINES;id++){const char *t=CALL(const char*,0x8e9c0,int)(id);if(!t||!strchr(t,'%'))continue;cp(f,sizeof f,t);if(!strchr(f,'%'))continue;all++;
        for(int fill=0;fill<6;fill++){int wrong=0;for(int turn=0;turn<2;turn++){
            uint64_t a[6]={0};const char *q=f;int k=0;for(char c;k<6&&(c=argKind(&q));k++){const int v=id*7+k*31+fill;a[k]=c!='s'?(uint64_t)(v%90+1):(uint64_t)(((fill+k)%6)==0?CALL(const char*,0x133340,int64_t)(v*13+5):((fill+k)%6)==1?manName(v%0x60):((fill+k)%6)==2?CALL(const char*,0x8bc10,const void*)(ITEM(v%40)+0x38):((fill+k)%6)==3?townName(v%0x61):((fill+k)%6)==4?itemName(v%HEARD_ITEMS):areaName(v%7));}
            millOff=!turn;CALL(void,0x8fb60,void*,int,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t)(person(id%60),id,a[0],a[1],a[2],a[3],a[4],a[5]);if(!turn)cp(off,300,said.say);else wrong=strcmp(off,said.say)!=0;}
            said_++;bad+=wrong;if(wrong&&bad<9){char u[1200],w[1200];utf8(u,sizeof u,off);utf8(w,sizeof w,said.say);LOG("[验] RED 第 %x 句 不记 %s｜记 %s",id,u,w);}}}
    millOn=millOff=0;heard_slot_none();LOG("[验] 带空的话 %d 句，说了 %d 遍，记和不记不一样的 %d",all,said_,bad);
}
// whisper -2：每件都听说过，有剧情的先演剧情，再听掌柜和水手各说一回。看页上装不装得下、翻一回多久
static void whisperFull(void){
    uint8_t *s=*AT(uint8_t**,0x5496f8);const int mine=*(int*)(*AT(uint8_t**,0x549698)+0x7c),page=*(int*)(s+0xa8);millOn=1;
    for(int i=0;i<HEARD_ITEMS;i++){if(TAKEN(i))continue;uint8_t *o=ITEM(i);const int64_t *at=(const int64_t*)(o+0x38);o[0x4c]|=1;heardAt[i]=++heardN;
        for(size_t r=0;r<sizeof TALETOLD/sizeof *TALETOLD;r++)if(TALETOLD[r].hero==mine&&TALETOLD[r].item==i){CALL(int,0x3e3d0,void*,int)(s+0xa0,TALETOLD[r].block);taleTold(i);break;}
        if(o[0x48]<7)CALL(void,0x8fb60,void*,int,const char*,const char*)(person(i%60),0x406,areaName(o[0x48]),itemName(i));if(at[0]>=0)CALL(void,0x8fb60,void*,int,const char*,const char*)(person(i%60),0x58e,itemName(i),CALL(const char*,0x8bc10,const void*)(at));}
    if(page!=0xfff)CALL(int,0x3e3d0,void*,int)(s+0xa0,page);millOn=0;taleShut();
}
static void rumorsShow(void){lb_rumors();char u[1200],w[200],c[200];uint64_t t=mach_absolute_time();for(int i=0;i<100;i++)lb_rumors();int all=0;for(int i=0;i<HEARD_ITEMS;i++)all+=KNOWN(i)&&!TAKEN(i);LOG("[验] 传闻页 %d 件，听说过没到手的 %d 件，翻一百遍 %.1f 微秒一遍",lbRumors.n,all,(double)(mach_absolute_time()-t)/24/100);
    for(int i=0;i<lbRumors.n;i++)for(int k=0;k<lbRumors.list[i].n;k++){typeof(lbRumors.list[i].said[0]) *s=&lbRumors.list[i].said[k];utf8(u,sizeof u,s->say);utf8(w,sizeof w,s->who);utf8(c,sizeof c,*s->town?s->town:"\xba\xa3\xc9\xcf");for(char *q=u;*q;q++)if(*q=='\n')*q=' ';LOG("[验] 原话 %d.%d 排%d｜%s｜%s｜%d-%d｜%s",lbRumors.list[i].item,k,lbRumors.list[i].when,w,c,s->month,s->day,u);}}
static void whisperAll(void){                             // 每件宝物各照三种说法拼一回：原程序拼出来的，和只留号再拼回来的，逐字比。不弹对话
    int n=0,bad=0;uint64_t t0=mach_absolute_time();for(int i=0;i<HEARD_ITEMS;i++)for(int k=0;k<3;k++){
        const char *a=ITEM(i)[0x48]<7?areaName(ITEM(i)[0x48]):townName(i%0x61);char want[300];Said s;uint8_t *who=person(i%0xeb);const uint64_t r[4]={(uint64_t)(k==2?AT(const char*,0x3e6286):k?a:itemName(i)),(uint64_t)(k?itemName(i):0),(uint64_t)a,0};
        struct{const void *stack,*gr,*vr;int32_t g,v;}va={r,r+4,r+4,-32,0},vb=va;const char *f=CALL(const char*,0x8e9c0,int)(k==0?0x3d9:k==1?0x406:0x410);const Heard h=hearLine(who,f,&va);
        CALL(int,0x2b6cb0,char*,const char*,void*)(AT(char*,0x376f9a2),f,&vb);CALL(void,0x90d30,char*,const char*,void*)(AT(char*,0x376f881),AT(const char*,0x376f9a2),who);cp(want,300,AT(const char*,0x376f881));
        if(h.line!=0xffff)sayAgain(&h,&s);n++;if(h.line==0xffff||strcmp(s.say,want)||!*want||strcmp(s.who,manName(i%0xeb))){if(bad++<9)LOG("[验] 拼不回来：%d 号第 %d 种，第 %x 句",i,k,h.line);}}
    LOG("[验] 传闻逐字比 %d 句，不一样 %d，一句 %.0f 微秒",n,bad,(double)(mach_absolute_time()-t0)/24/n);
}
