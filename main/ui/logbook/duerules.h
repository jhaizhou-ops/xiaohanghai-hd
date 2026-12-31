// “还没办完的事”那一页的数据，由 bridge.c 引入，跟在 risen.h 后面。
// 每回翻开都从原程序和现成的小账现读，不另记账：老存档直接有，办完的下回翻开就没有了。只列有人亲口说过的。
#pragma once
enum{DUE_CROWN=0x89,DUE_MAP=162,DUE_OLD=191};              // 新罗的金冠；去遗迹的十二张图从几号起；古老地图借“藏宝图”那件的样子
#include "dues.inc"
static LBDues dueAll;
static LBDue *dueNew(int kind,int ready){                    // 办得了的排前头，其余照进来的次序
    if(dueAll.n>=DUES_MAX)return NULL;int at=dueAll.n++;if(ready)for(at=0;at<dueAll.n-1&&dueAll.d[at].ready;at++);
    memmove(dueAll.d+at+1,dueAll.d+at,(dueAll.n-1-at)*sizeof *dueAll.d);LBDue *d=dueAll.d+at;memset(d,0,sizeof *d);d->kind=kind;d->ready=ready;d->good=NOGOODS;d->item=NOITEM;d->to.id=-1;d->days=-1;return d;
}
#define DUE(f,...) snprintf(d->f,sizeof d->f,__VA_ARGS__)
static void dueStock(LBDue *d){if(d->have>=d->need)DUE(left,"船上有 %d 舱，够了",d->have);else if(d->have)DUE(left,"船上有 %d 舱，还差 %d 舱",d->have,d->need-d->have);else DUE(left,"船上还没有");}
static int dueHas(int item){return CALL(int,0x7fe90,void*)(ITEM(item))&255;}
static void dueGo(LBDue *d,int town,const char *place){char t[48];d->to=spotTown(town);utf8(t,sizeof t,townName(town));DUE(where,"%s",t);DUE(place,"%s",place);}
static int dueSea(double x,double y){for(int a=0;a<7;a++)if(x>=ch.rect[a][0]&&x<=ch.rect[a][2]&&y>=ch.rect[a][1]&&y<=ch.rect[a][3])return a;return 7;}
static uint8_t *dueGirl(int i){return AT(uint8_t*,0x49b328)+3*i;}      // 原函数 5660 那张表：酒馆姑娘二十一位，一行三个字节：谁、哪座城、想要哪件
static void dueRead(void){
    memset(&dueAll,0,sizeof dueAll);lb_read();lb_chart_read();lb_rumors();char t[512];
    if(lb_original_ok(LB_QUEST)){                             // 行会的委托，同时只有一件
        LBQuest *q=questOf(0,0x45);const int done=q->state==2||q->hand==2;LBDue *d=dueNew(DUE_QUEST,done);
        if(d){d->good=q->goods;d->item=q->item;utf8(t,sizeof t,q->name);DUE(what,"%s",t);const int home=q->home.id;const uint8_t *o=CALL(uint8_t*,0x177d80,void)()+0x45*0x18+8;const int kind=o[9];utf8(t,sizeof t,townName(home));DUE(who,"%s的行会托的",t);DUE(by,"%s行会",t);utf8(d->say,sizeof d->say,q->text);{char *e=strchr(d->say,'\n');if(e)*e=0;}
            DUE(left,q->state==2?"办妥了，回去领报酬":q->hand==2?"到手了，回去交差":q->hand==1?"还没到手":"正在办");if(!done&&(kind==1||kind==2)&&q->goods<NOGOODS){      // 买来、运去：要几舱、船上有几舱，照原程序数
                d->need=*(const uint16_t*)(o+0xc);d->have=CALL(int,0x4f900,void*,int)(FLEET(meFleet()),q->goods);d->ready=d->have>=d->need;utf8(t,sizeof t,VT(const char*,goodOf(q->goods),2,void*)(goodOf(q->goods)));DUE(what,"%s %d 舱",t,d->need);dueStock(d);}
            if(done||q->to.id<0)dueGo(d,home,"行会");else dueGo(d,q->to.id,kind==2?"行会":"");}
    }
    if(wonder_on())for(int k=0;k<WONDERS;k++)if(wonderBk.w[k].state==WS_TOLD){      // 城主开了口、料还没交
        const Wonder *w=WONDER+k;const int have=wonderHold(w->good,0);LBDue *d=dueNew(DUE_WONDER,have>=w->need);if(!d)break;d->good=w->good;d->have=have;d->need=w->need;DUE(what,"%s %d 舱",w->what,w->need);dueGo(d,w->port,"王宫");
        DUE(who,isCanal(k)?"城主要的，挖%s用":"城主要的，盖%s用",w->name);DUE(by,"城主");dueStock(d);DUE(say,"%s",w->tell[2]);
    }
    for(unsigned i=0;i<sizeof DUE_TALE/sizeof *DUE_TALE;i++){  // 剧情里有人开口要过：开口那段演过，办完那段没演
        const DueTale *q=DUE_TALE+i;if(q->hero!=hero()||!lovePlayed(q->told)||lovePlayed(q->done)||(q->over&&lovePlayed(q->over)))continue;
        const int crown=q->item==DUE_CROWN,seen=q->found&&lovePlayed(q->found),has=crown?seen:q->or_?dueHas(q->or_)||dueHas(0xc5):dueHas(q->item);LBDue *d=dueNew(DUE_TALE_,has);if(!d)break;d->item=q->item;utf8(t,sizeof t,itemName(q->item));DUE(what,"%s",q->or_?"布钱指的宝贝":t);DUE(say,"%s",q->say);
        if(q->town>=0)dueGo(d,q->town,q->place);else{const LBSite *s=ch.site+q->site;d->to=(LBSpot){.id=0x100+q->site,.area=dueSea(s->x,s->y),.x=s->x,.y=s->y};cp(d->to.name,48,s->name);utf8(t,sizeof t,s->name);DUE(where,"%s",t);DUE(place,"补给站");}
        DUE(who,"%s要的",q->who);DUE(by,"%s",q->who);DUE(left,has?"在手里了，带去就行":"还没到手");
        const int since=*(uint16_t*)(*AT(uint8_t**,0x5496f8)+0x38);if(q->within&&since!=0xffff){d->days=q->within-(int)(*(uint32_t*)W(0x10)/48-since);DUE(who,"%s托的",q->who);if(d->days>0)DUE(left,"%s，还剩 %d 天",has?"有着落了":"还没着落",d->days);else DUE(left,"说好的两年过了");}      // 原程序数到 800 天才算过期（剧情 65），嘴上说的是两年，照说的数
        if(crown&&!seen){if(lovePlayed(DUE_TOMB[hero()])){DUE(place,"城门");DUE(say,"汉城酒馆里的人说，“新罗的金冠”在附近的武宁王陵。从城门出去找。");}else DUE(place,"酒馆");}
        if(crown&&seen){dueGo(d,54,"酒馆");const int mine=dueHas(DUE_CROWN),gave=CALL(int,0x3ca20,void*,int)(*AT(uint8_t**,0x5496f8)+0x10,19)&255;d->ready=mine||gave;DUE(left,mine?"在手里了，带给美华":gave?"让给尤里安了，去看看":"不在手上了");DUE(say,"“新罗的金冠”找到了。美华还在杭州的酒馆等着，回去看看。");}
    }
    for(int i=0;i<12;i++){                                    // 城门口被水手拦下过、那处遗迹还没去成的：差一张地图。拦人的话在剧本里也是一段，演没演过原程序自己记着
        const int town=DUE_GATE[i].town,ruin=CALL(int,0x143310,void*)(TOWN(town))&255;if(!lovePlayed(DUE_GATE[i].at[hero()])||ruin>24||CALL(uint8_t*,0x177c80,void)()[ruin*0x10+0x10]&1)continue;const int has=dueHas(DUE_MAP+i);LBDue *d=dueNew(DUE_MAPS,has);if(!d)break;
        d->item=DUE_MAP+i;utf8(t,sizeof t,itemName(d->item));DUE(what,"%s",t);dueGo(d,town,"城门");DUE(who,"城门口的水手说的");DUE(by,"水手");DUE(left,has?"在手里了，带去就行":"还没到手");DUE(say,"没有地图会迷路，出不了这座城的城门。有了地图再来。");
    }
    for(int i=0;i<2&&love_on();i++){                          // 伴侣托的事，和“托付”那页同一份
        const LoveNow w=loveNowOf(0,i);LoveTodo to[3];char next[LOVE_NEXT];const int n=love_todo(&w,to,next);if(n<=0||love_book(i).step>=LOVE_ST_SWORN)continue;const LoveLine *l=love_line(love_id(w.hero,i));int k=0;while(k<n-1&&to[k].done)k++;
        LBDue *d=dueNew(DUE_LOVE,0);if(!d)break;d->bust=l->bust;DUE(what,strcmp(to[k].what,l->mate)?"%s":"去看%s",to[k].what);dueGo(d,to[k].town,to[k].place);DUE(who,strcmp(to[k].what,l->mate)?"%s托的":"和%s约好的",l->mate);DUE(by,"%s",l->mate);DUE(say,"%s",next);const int left=love_book(i).step==LOVE_ST_DATE?LOVE_REST-(w.day-love_book(i).since):0;if(left>0){d->days=left;DUE(left,"过 %d 天再去",left);}else DUE(left,"随时可以去");
    }
    for(int i=0;i<21;i++){                                    // 酒馆姑娘想要的礼物（内测 某位玩家）。她说过一回，原程序就把那件东西记成“得知”，往后不再说第二遍；收下了交情变成二。都是现成的，不另记
        const uint8_t *g=dueGirl(i),*p=person(g[0]);if(p[0x2a]!=1||!KNOWN(g[2])||g[2]==DUE_CROWN||(hero()<4&&(g[2]==0x83||g[2]==0x8b)))continue;      // 前四位主角一开局就“得知”徽宗的画、翡翠大珠，姑娘在他们面前不会说这句；金冠在剧情那类里
        int own=0;for(int k=0;k<2&&love_on()&&!own;k++){const LoveNow w=loveNowOf(0,k);const LoveLine *l=love_line(love_id(w.hero,k));own=l&&l->bust>=0&&l->town==g[1]&&love_wish(&w);}if(own)continue;      // 有爱情线的那位上头已经列了，还写着去哪儿拿
        const int has=dueHas(g[2]);LBDue *d=dueNew(DUE_GIFT,has);if(!d)break;d->item=g[2];d->bust=p[0x30];char who[64],fmt[256];utf8(who,sizeof who,VT(const char*,p,8,void*)(p));utf8(t,sizeof t,itemName(g[2]));utf8(fmt,sizeof fmt,CALL(const char*,0x8e9c0,int)(0x3d9));
        DUE(what,"%s",t);dueGo(d,g[1],"酒馆");DUE(who,"酒馆的%s喜欢的",who);DUE(by,"%s",who);const int put=TAKEN(g[2])?ownerOf(g[2]).kind==4?ownerOf(g[2]).who:98:99;DUE(left,has?"在手里了，请她喝一杯就能送":put<97?"卖在%s了，去那儿的行会买回来":put==98?"到过手，眼下不在手上":"还没到手",put<97?(utf8(who,sizeof who,townName(put)),who):"");char *at=strstr(fmt,"%s");      // 挖到过又卖掉的，姑娘照样会提，“传闻”页却不列（内测 某位玩家 的水壶）
        if(at)DUE(say,"%.*s%s%s",(int)(at-fmt),fmt,t,at+2);
    }
    if(lbRumors.map>=0){                                      // 正在凑的古老地图。送残片的人只说这是藏宝图，原程序再没人教下一步：还缺就接着跑港口，齐了去“传闻”页对海岸，对上了开过去
        const int got=lbRumors.got,all=got==4,found=lbRumors.found;LBDue *d=dueNew(DUE_OLDMAP,all&&!found);if(d){d->item=DUE_OLD;d->have=got;d->need=4;DUE(what,"古老地图");DUE(who,"进港时有人送的残片，四块拼成一张");DUE(by,"残片 %d / 4",got);
            if(found){d->to=(LBSpot){.id=0x300,.area=dueSea(lbRumors.x,lbRumors.y),.x=lbRumors.x,.y=lbRumors.y};const char *a=d->to.area<7?areaName(d->to.area):"";cp(d->to.name,48,a);utf8(t,sizeof t,a);DUE(where,"%s",t);DUE(left,"开过去，登岸");DUE(say,"海岸已经对上，地方在海图上标着。水里多半有怪物守着，先把船修好、水手补足。");}
            else if(all){DUE(where,"航海日志");DUE(place,"传闻");DUE(left,"齐了，去对海岸");DUE(say,"四块都到手了。去“传闻”那页拿它和海图比一比，海岸对上了，就知道宝物在哪。");}
            else{DUE(where,"各处港口");DUE(left,"还差 %d 块",4-got);DUE(say,"多走几个港口，剩下的残片会陆续到手。拼到哪儿了，在“传闻”那页看。");}}
    }
    for(int i=0;i<lbRumors.n;i++){                            // 宝物只列手里有图的；光听说过的有几十件，在“传闻”那页
        const LBRumor *r=lbRumors.list+i;if(!r->plate){dueAll.heard++;continue;}LBDue *d=dueNew(DUE_HUNT,0);if(!d)break;d->item=r->item;utf8(t,sizeof t,r->name);DUE(what,"%s",t);utf8(t,sizeof t,r->areaName);DUE(where,"%s",t);DUE(place,"");DUE(who,"听来的宝物，图在你手里");DUE(by,"地图在手");
        DUE(left,r->found?"开过去，登岸":"还没对上海岸");d->to=(LBSpot){.id=0x200+r->item,.area=r->area,.x=r->found?r->x:(r->rect[0]+r->rect[2])/2,.y=r->found?r->y:(r->rect[1]+r->rect[3])/2};cp(d->to.name,48,r->areaName);d->wide=!r->found;DUE(say,r->found?"海岸已经对上，地方在海图上标着。":"图上只有一段海岸和一个红叉。去“传闻”那页拿它和海图比一比，海岸对上了，就知道宝物在哪。");
    }
    if(!dueHush)for(int i=0;i<dueAll.n;i++){const LBDue *d=dueAll.d+i;LOG("[还没办完] %d 种类 %d：%s｜%s｜%s｜%s｜%s %s｜%s",i,d->kind,d->who,d->by,d->what,d->left,d->where,d->place,d->say);}if(!dueHush)LOG("[还没办完] 共 %d 件，另外光听说过的宝物 %d 件",dueAll.n,dueAll.heard);
}
static void dueBook(void){dueRead();logbook_dues(&dueAll);}
// 海上右上角、城里底条上挂的那张小签：手上几件、几件去了就能办。账动过才重数（bookOut、街上停稳了的 restBeat）
static _Atomic int dueN,dueR,dueWant;
static void dueTell(void){
    if(!running()||!*(void**)(*AT(uint8_t**,0x5496f8)+0x40))return;const uint64_t t0=mach_absolute_time();dueHush=1;dueRead();dueHush=0;int r=0;for(int i=0;i<dueAll.n;i++)r+=dueAll.d[i].ready;
    if(dueAll.n!=atomic_load(&dueN)||r!=atomic_load(&dueR)||getenv("STREAM_LOG"))LOG("[还没办完] 数一回：%d 件，能办 %d 件，%.1f 毫秒",dueAll.n,r,(mach_absolute_time()-t0)/24000.);atomic_store(&dueR,r);atomic_store(&dueN,dueAll.n);
}
static void dueOpen(void){dueBook();atomic_store(&lbOpen,0);dueTell();}
static void dueCome(void){if(atomic_exchange(&dueWant,0))dueOpen();}      // 街上点了那张签：玩家停着的那一拍里翻开
int core_due(int *ready){*ready=atomic_load(&dueR);return atomic_load(&dueN);}
void core_due_open(void){if(core_risen_street())atomic_store(&dueWant,1);}
static void dueDrill(int full){                              // 走查：在副本里摆出各种还没办完的事
    if(full==9){dueRead();return;}if(!full){dueBook();return;}      // 9：只读一遍，写日志，不翻页
    uint8_t *c=*AT(uint8_t**,0x5496f8);const int e[]={50,323,177,178,318};for(int i=0;i<5;i++){uint32_t *q=CALL(uint32_t*,0x3cfa0,void*,int)(c+8,e[i]);if(q)*q|=1u<<30;}
    
    *(uint32_t*)(CALL(uint8_t*,0x177d60,void)()+8)|=1u<<18;CALL(uint8_t*,0x177c40,void)()[0x35b1]=73;dueBook();      // 去过北海道；藏宝图指着 73 号
}
