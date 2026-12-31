// 标题和开始选单是同一屏，没有“按任意键”那一下。游戏里标题是活的：海面那边放着大洋上的船，logo 和选单由它画（coasts/sailing/source/title.inc），这边只等人选。
// 下面自己画的这一屏只有单独在城里试玩（没有海面）才用。
// 底下那张画由原程序铺（747f0，wholePic 把羊皮纸换成标题画），四周按 EDGE_COVER 放大盖满；字跟着画走，所以各种屏幕都压在同一片水上。
#include "titlebar.h"
static LBMenu *tt;
static void titleNow(void){
    surface();nHit=0;CGContextSaveGState(cx);CGContextClearRect(cx,whole());
    const CGFloat s=MAX(canvas.w/1920,canvas.h/1080),tall=MAX(96,canvas.tap),low=canvas.h-MY-MAX(canvas.bottom,8)-tall/2-(phone?10:0);
    TitleItem t[8];static char name[8][64];const int n=MIN(tt->n,8);for(int i=0;i<n;i++){strlcpy(name[i],zh(tt->item[i].text).UTF8String?:"",64);t[i]=(TitleItem){name[i],tt->item[i].id,tt->item[i].on};}
    CGRect box[8];titleBar(t,n,tt->at,canvas.w,MIN(540+402*s,low),phone?canvas.ui*.82:1,phone?64:84,tall,canvas.left,canvas.right,!phone,box);for(int i=0;i<n;i++)if(t[i].on)spot(box[i],HIT_PICK,i);
    CGContextRestoreGState(cx);hand();
}
// 主菜单只有两项：开始新游戏、载入存档；右上角三个小钮：画质设置（只有电脑有，点开是全屏、画质两样）、导出日志、导出存档（作者 2026-12-26 定）。小钮不还给原程序
static char ttNote[160];static _Atomic int ttBusy;static void ttSay(NSString *s){@synchronized([NSProcessInfo processInfo]){strlcpy(ttNote,s.UTF8String?:"",sizeof ttNote);}}
static void ttGo(int what){if(atomic_exchange(&ttBusy,1))return;ttSay(what==CARRY_LOGS?@"正在准备日志，稍等。":@"正在准备存档，稍等。");dispatch_async(dispatch_get_main_queue(),^{door.go(what,^(NSString *w){ttSay(w);atomic_store(&ttBusy,0);});});}
// ---- 有新版 ----
// 标题页出来以后，后台查一次，一趟游戏只查这一次。取不到、读不懂、不比我新，都只在日志里写一行。规矩在 app/fresh.h
// 头一回看见某一版，把纸摊开；收起来、或者下回再开游戏，右上角只留一个“有新版”，点了再摊开
#include "../../app/fresh.h"
#include "../../app/fresh_do.h"
#include "../../app/options.h"
static struct{__typeof__(fresh_get) *get;__typeof__(fresh_open) *open;char who[16];}freshDoor;
void core_fresh(void *get,void *open,const char *who){freshDoor.get=get;freshDoor.open=open;strlcpy(freshDoor.who,who?:"",sizeof freshDoor.who);}
static Fresh freshGot;static _Atomic int freshCome;static int freshShow;      // freshCome：后台查到了，freshGot 写好了；freshShow 1 只留小钮 2 纸摊开着
static void freshCame(const void *body,size_t n,const char *why,int mine){
    if(!body){fprintf(stderr,"[新版] 没查到：%s\n",why?:"");return;}static Fresh f;const int ok=fresh_read(body,n,freshDoor.who,&f);
    if(ok<0){fprintf(stderr,"[新版] 查到的东西读不懂，%zu 字节\n",n);return;}if(!ok){fprintf(stderr,"[新版] 官网没有在放 %s 的\n",freshDoor.who);return;}fprintf(stderr,"[新版] 官网 %d，我 %d\n",f.n,mine);if(f.n>mine){freshGot=f;atomic_store(&freshCome,1);}
}
static void freshAsk(void){
    static int once;if(once++||!freshDoor.get)return;const char *from=getenv("FRESH_FROM"),*as=getenv("FRESH_MINE");const int mine=as?atoi(as):fresh_mine(door.version);if(!mine)return;      // 自己编的包不查。走查：FRESH_FROM 换成本机的假文件（/ 开头）或者本机的网址，FRESH_MINE 当作第几版
    if(from&&*from=='/'){NSString *p=@(from);dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{NSData *d=[NSData dataWithContentsOfFile:p];freshCame(d.bytes,d.length,"没有这个文件",mine);});return;}
    freshDoor.get(from?:FRESH_FROM,^(const void *b,size_t n,const char *why){freshCame(b,n,why,mine);});
}
static int freshNew(void){if(freshShow||!atomic_load(&freshCome))return 0;freshShow=option_fresh()>=freshGot.n?1:2;if(freshShow==2)option_setFresh(freshGot.n);return 1;}      // 刚查到：选单要重排
static void freshSite(int id){char u[96];snprintf(u,sizeof u,"%s%s",id==TITLE_BAIDU?FRESH_BAIDU:id==TITLE_QUARK?FRESH_QUARK:FRESH_SITE,id==TITLE_SITE?freshDoor.who:"");NSString *s=@(u);fprintf(stderr,"[新版] 去 %s\n",u);dispatch_async(dispatch_get_main_queue(),^{freshDoor.open(s.UTF8String);});}
static int seaRound(LBMenu *m,int watch){                           // 把几项交给海面，按键在这边走，点选从那边来
    CoreTitle t={.up=1,.n=MIN(m->n,12)};doorNumber(t.version);for(int i=0;i<t.n;i++){t.item[i].id=m->item[i].id;t.item[i].on=m->item[i].on;strlcpy(t.item[i].name,zh(m->item[i].text).UTF8String?:"",sizeof t.item[i].name);}
    if(!watch&&freshShow==2)for(int i=0;i<MIN(freshGot.says,FRESH_SAY);i++)strlcpy(t.fresh[i],freshGot.say[i],sizeof t.fresh[i]);
    const unsigned was=display_turns();int got=-1;do{
        @synchronized([NSProcessInfo processInfo]){strlcpy(t.note,watch?"":ttNote,sizeof t.note);}
        if(!watch&&freshNew())return TITLE_AGAIN;
        if(watch&&display_turns()!=was)return TITLE_AGAIN;      // 全屏、画质在别处换了（快捷键、窗口上的钮），或者窗口拉了大小：字要重写
        const unsigned b=lb_pad_as(m->cancel>0?B_:0);const int o=m->at,d=b&(LEFT|UP)?-1:b&(RIGHT|DOWN)?1:0,in=titleCard(m->item[o].id);if(in&&b&(UP|DOWN))m->at=0;else if(d)do m->at=(m->at+d+m->n)%m->n;while(!m->item[m->at].on||(in&&!titleCard(m->item[m->at].id)));      // 光标在纸上：左右只在纸上走，上下回到选单
        if(m->at!=o)lb_sound(SE_MOVE);t.at=m->at;const int hit=logbook_title_put(&t);
        if(hit>=0&&hit<t.n&&m->item[hit].on)m->at=hit,got=m->item[hit].id;else if(b&A_&&m->item[m->at].on)got=m->item[m->at].id;else if(b&B_&&m->cancel>0)got=m->cancel;
    }while(got==-1&&turnOver());
    if(got!=-1)lb_sound(SE_OK);return got;
}
static void lookItem(LBMenu *m,int id,NSString *s){const int i=m->n++;m->item[i].id=id;m->item[i].on=1;strlcpy(m->item[i].text,[s cStringUsingEncoding:CFStringConvertEncodingToNSStringEncoding(kCFStringEncodingGB_18030_2000)]?:"",sizeof m->item[i].text);}
static int titleAtSea(LBMenu *m){
    static LBMenu q,l;q=*m;int got,at0=m->at>=0&&m->at<m->n?m->item[m->at].id:-1;atomic_store(&lbOpen,1);lb_pad();freshAsk();              // 翻开着页，按键才归这边
    for(;;){
        q=*m;q.cancel=freshShow==2?TITLE_FOLD:0;const int last=screenNow()->tap>0;      // 标题上还没画过页，fingers() 不作数。“有新版”那颗后来才冒出来，不许把别的钮挤走：横着排放最左，竖着排放最底下
        if(freshShow==1&&!last)lookItem(&q,TITLE_FRESH,@"有新版");if(display_here())lookItem(&q,TITLE_LOOK,@"画质设置");lookItem(&q,TITLE_ASKED,@"常有人问");if(keepHere())lookItem(&q,TITLE_LOGS,@"导出日志"),lookItem(&q,TITLE_PACK,@"导出存档");if(freshShow==1&&last)lookItem(&q,TITLE_FRESH,@"有新版");
        if(freshShow==2)lookItem(&q,TITLE_SITE,@"去官网"),lookItem(&q,TITLE_BAIDU,@"百度网盘"),lookItem(&q,TITLE_QUARK,@"夸克网盘"),lookItem(&q,TITLE_FOLD,@"收起来");
        for(int i=0;i<q.n;i++)if(q.item[i].id==at0)q.at=i;      // 选单重排了，光标还在原来那一项上
        got=seaRound(&q,0);at0=q.item[q.at].id;
        if(got==TITLE_AGAIN)continue;if(titleCard(got)&&got!=TITLE_FOLD){freshSite(got);continue;}if(got==TITLE_FOLD){freshShow=1;at0=titleCard(at0)?TITLE_FRESH:at0;continue;}if(got==TITLE_FRESH){freshShow=2;at0=TITLE_SITE;continue;}
        // 常有人问：收了标题才露得出书页，合上书再把标题请回来，和“载入”里返回一样
        if(!titleSide(got))break;if(got==TITLE_ASKED){CoreTitle none={0};atomic_store(&lbOpen,0);logbook_title_put(&none);logbook_asked();atomic_store(&lbOpen,0);logbook_title_here();atomic_store(&lbOpen,1);lb_pad();continue;}if(got!=TITLE_LOOK){ttGo(got==TITLE_LOGS?CARRY_LOGS:CARRY_BACKUP);continue;}for(int at=0,r;;){
        memset(&l,0,sizeof l);l.at=at;l.cancel=TITLE_BACK;lookItem(&l,TITLE_FULL,display_full()?@"换成窗口":@"换成全屏");char now[48];display_fine_say(now,sizeof now);lookItem(&l,TITLE_FINE,[@"画质　" stringByAppendingString:@(now)]);lookItem(&l,TITLE_BACK,@"返回");
        const unsigned was=display_turns();r=seaRound(&l,1);at=l.at;if(r==TITLE_AGAIN)continue;if(r!=TITLE_FULL&&r!=TITLE_FINE){if(r==-1)goto out;break;}
        r==TITLE_FULL?display_full_set(-1):display_fine_set(-1);for(int i=0;i<180&&display_turns()==was&&turnOver();i++)lb_pad();      // 等它切完，字再跟着换
    }}
out:ttSay(nil);if(freshShow==2)freshShow=1;got=titleSide(got)||titleCard(got)?-1:got;m->at=MIN(q.at,m->n-1);CoreTitle t={0};atomic_store(&lbOpen,0);logbook_title_put(&t);return got;
}
int logbook_title(LBMenu *m){                              // 还回选了哪一项；-1 是程序要退出
    if(logbook_afloat())return 0;                           // 走查直接从海上开：没人看见，直接去读档
    if(logbook_atsea())return titleAtSea(m);
    tt=m;int got=-1,n=0,redraw=1;lb_pad();
    do{
        float x,y;const unsigned b=lb_pad_as(0);const int o=m->at;
        if(n){
            const int d=b&(LEFT|UP)?-1:b&(RIGHT|DOWN)?1:0;if(d)do m->at=(m->at+d+m->n)%m->n;while(!m->item[m->at].on);
            if(m->at!=o)lb_sound(SE_MOVE);int go=b&A_&&m->item[m->at].on;
            if(tapOn(&x,&y)){for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){m->at=hit[i].arg;go=1;break;}}
            if(go){got=m->item[m->at].id;lb_sound(SE_OK);}
        }
        if(m->at!=o||resized())redraw=1;if(redraw){redraw=0;dispatch_sync(easel(),^{@autoreleasepool{titleNow();}});}if(!n++)atomic_store(&lbOpen,1);
        if(got>=0)break;
    }while(turnOver());
    atomic_store(&lbOpen,0);dirty=1;return got;
}
