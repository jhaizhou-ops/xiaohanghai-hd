// 存档和日志：还是那本日记。左页就三件事，右页说清这件事、按火漆去办。从“功能”进来；标题右上角的两个小钮直接办，载入页底下那一行只翻开恢复。
// 选项要少，一眼看得懂（作者 2026-12-26 嫌导入页四个选项太复杂）：平时自动备份，玩家不用管；“打开夹子”只有电脑有，写在底下按键那一排
// 真去办的在外壳（app/carry_do.h）：选文件、分享、弹系统的框。它们都在主线程叫，马上就回，办完回一句话，写在右页。
#include "../../app/carry_do.h"
static struct{__typeof__(carry_do) *go;__typeof__(carry_bags) *bags;__typeof__(carry_restore) *restore;__typeof__(carry_can) *can;char version[96];}door;
void core_door(void *go,void *bags,void *restore,void *can,const char *version){door.go=go;door.bags=bags;door.restore=restore;door.can=can;strlcpy(door.version,version?:"",sizeof door.version);}
static void doorNumber(char to[16]){int n=0;for(char c;n<15&&((c=door.version[n])=='.'||(c>='0'&&c<='9'));)to[n++]=c;to[n]=0;}      // 只要 0.1.4306 这一截，各平台都从自己包里读（core_door）；自己编的包没有，是空的
static int keepHere(void){return door.go!=NULL;}int logbook_can_restore(void){return keepHere();}
enum{KP_ROWS=3,KP_LIST=3};static const int KP_WHAT[KP_ROWS]={CARRY_LOGS,CARRY_BACKUP,CARRY_RESTORE};      // 从上到下。恢复那里只列最近三份，再早的走“选一个存档文件”
static int kpOnly;                                         // 从载入页翻过来的：只有恢复一件事，备份列在左页
static int kpAt,kpPick,kpRow[KP_ROWS],kpN;static NSArray<NSDictionary*> *kpBags;static NSString *kpSaid;static _Atomic int kpBusy,kpNews;static id kpLock;
static void kpTell(NSString *s,NSArray *bags){@synchronized(kpLock){if(bags)kpBags=[bags copy];else kpSaid=[s copy];}atomic_store(&kpNews,1);}      // 外壳回话了，下一圈重画
static void kpAsk(void){dispatch_async(dispatch_get_main_queue(),^{door.bags(^(NSArray *b){kpTell(nil,b?:@[]);});});}
static CGRect kpRowAt(int i){const CGFloat h=phone?99:76;return CGRectMake(214,180+i*(h+6),700,h);}
static CGRect kpBagAt(int i){const CGFloat h=phone?99:76;if(kpOnly)return CGRectMake(214,180+i*(h+6),700,h);return CGRectMake(1008,phone?172+i*(h+3):214+i*(h+6),704,h);}
static int kpMany(void){return MIN((int)kpBags.count,KP_LIST);}
static NSString *kpWhen(NSDate *d){struct tm m;time_t t=d.timeIntervalSince1970;localtime_r(&t,&m);return F(@"%d 月 %d 日　%02d:%02d",m.tm_mon+1,m.tm_mday,m.tm_hour,m.tm_min);}
static void kpPage(void){
    static NSString *const T[]={[CARRY_BACKUP]=@"备份存档",[CARRY_RESTORE]=@"恢复存档",[CARRY_LOGS]=@"发日志"},*const S[]={[CARRY_BACKUP]=@"备份",[CARRY_RESTORE]=@"恢复",[CARRY_LOGS]=@"发送"};
#ifdef __ANDROID__                                         // 自动备份放在“下载”里，卸载以后还在，所以没有 iPhone 末尾那句
    static NSString *const W[]={[CARRY_BACKUP]=@"游戏平时会自动备份，不用管。\n要换手机，先按“备份”，把存档文件发给自己。到新手机上按“恢复存档”，选这个文件，就能接着玩。",[CARRY_RESTORE]=@"",[CARRY_LOGS]=@"游戏出了毛病，把日志发给我们，好查原因。"};
#elif TARGET_OS_IPHONE
    static NSString *const W[]={[CARRY_BACKUP]=@"游戏平时会自动备份，不用管。\n要换手机，先按“备份”，把存档文件发给自己。到新手机上按“恢复存档”，选这个文件，就能接着玩。\n删掉游戏，存档也会没，删之前也先发一份。",[CARRY_RESTORE]=@"",[CARRY_LOGS]=@"游戏出了毛病，把日志发给我们，好查原因。"};
#else
    static NSString *const W[]={[CARRY_BACKUP]=@"游戏平时会自动备份，不用管。\n要换电脑，先按“备份”，把存档文件拷走。到新电脑上按“恢复存档”，选这个文件，就能接着玩。",[CARRY_RESTORE]=@"",[CARRY_LOGS]=@"游戏出了毛病，把日志发给我们，好查原因。"};
#endif
    NSArray<NSDictionary*> *bags;NSString *said;@synchronized(kpLock){bags=kpBags;said=kpSaid;}
    onBook();scene(@"journal");text(kpOnly?@"从备份恢复":@"存档和日志",phone?560:222,146,BRUSH,46,INK,phone?C_:L_);rule(222,166,906,166,HEX(0x6f5a34,.55),1.4);
    for(int i=0;i<kpN&&!kpOnly;i++){
        const int k=kpRow[i],on=i==kpAt;const CGRect r=kpRowAt(i);const CGFloat y=CGRectGetMidY(r)+10;spot(r,HIT_ROW,i);if(on)hrGroove(CGRectInset(r,4,4),1);else rule(228,CGRectGetMaxY(r)+3,900,CGRectGetMaxY(r)+3,HEX(0x8a6030,.25),1);
        text(T[k],242,y,KAI,31,on?WINE:INK,L_);
    }
    if(bags)text(bags.count?[@"最近一次备份　" stringByAppendingString:kpWhen(bags[0][@"when"])]:@"还没有备份过",phone?560:228,864,KAI,24,HEX(0x5b3a1e,1),phone?C_:L_);
    {char n[16];doorNumber(n);NSString *no=[@"版本 " stringByAppendingString:@(n)],*rest=@(door.version+strlen(n));const CGFloat w=widthOf(no,KAI,legible(29)),w2=widthOf(rest,KAI,legible(21)),x=phone?560-(w+w2)/2:228;text(no,x,908,KAI,29,INK,L_);text(rest,x+w,908,KAI,21,SEPIA,L_);}      // 玩家报毛病时照着念，版号写大；提交号、资源包是给我们看的，写小
    const int k=kpRow[kpAt],pick=k==CARRY_RESTORE;const CGFloat x=1008,x2=1712;int ready=!atomic_load(&kpBusy);
    if(kpOnly){                                            // 左页列备份，右页说指着的这一份
        const int n=kpMany();NSDictionary *b=kpPick<n?bags[kpPick]:nil;text(b?@"这份备份":@"别处的存档文件",x,232,BRUSH,50,INK,L_);rule(x,256,x2,256,HEX(0x8a6030,.35),1);
        if(b){NSString *who=b[@"hero"];const int d=[b[@"day"] intValue];CGFloat y=316;pair(@"备份于",kpWhen(b[@"when"]),x,x2,y,INK);y+=58;if(who.length)pair(@"最近玩的是",who,x,x2,y,INK),y+=58;if(d>0)pair(@"玩到",F(@"第 %d 日",d),x,x2,y,INK),y+=58;pair(@"里头有",F(@"%d 格存档",[b[@"slots"] intValue]),x,x2,y,INK);}
        else para(@"换了手机或者电脑，先把以前备份的存档文件拷过来，再按“去选”，选中它就能接着玩。",x,282,x2-x,330,phone?31:27,phone?48:42,INK);
    }else if(!pick){text(T[k],x,232,BRUSH,50,INK,L_);rule(x,256,x2,256,HEX(0x8a6030,.35),1);para(W[k],x,282,x2-x,330,phone?31:27,phone?48:42,INK);}
    if(pick){
        const int n=kpMany();if(!phone&&!kpOnly)text(T[k],x,176,BRUSH,46,INK,L_);
        for(int i=0;i<=n;i++){
            CGRect r=kpBagAt(i);if(phone&&i==n&&!kpOnly)r.size.width=500;const int on=i==kpPick;const CGFloat y=CGRectGetMidY(r);spot(r,HIT_TAB,i);if(on)hrGroove(CGRectInset(r,4,4),1);else rule(r.origin.x+14,CGRectGetMaxY(r)+1,CGRectGetMaxX(r)-14,CGRectGetMaxY(r)+1,HEX(0x8a6030,.25),1);
            if(i==n){text(@"选一个存档文件",r.origin.x+26,y+10,KAI,29,on?WINE:INK,L_);if(!phone)text(@"从别的手机、电脑上拿来的",CGRectGetMaxX(r)-22,y+9,KAI,21,SEPIA,R_);break;}
            NSDictionary *b=bags[i];text(kpWhen(b[@"when"]),r.origin.x+26,y+10,KAI,29,on?WINE:INK,L_);const CGFloat e=CGRectGetMaxX(r)-22;NSString *who=b[@"hero"],*day=[b[@"day"] intValue]>0?F(@"第 %d 日",[b[@"day"] intValue]):@"";const BOOL old=[b[@"before"] boolValue];
            fit(who.length?who:F(@"%d 格存档",[b[@"slots"] intValue]),e,y-3,KAI,23,HEX(0x5b3a1e,1),R_,330);text(old?[day stringByAppendingString:day.length?@"　上次恢复以前留的":@"上次恢复以前留的"]:day,e,y+25,KAI,19,SEPIA,R_);      // 谁的、玩到第几日，一眼认得出是哪份
        }
    }
    const CGRect seal=CGRectMake(1560,phone?776:744,134,170);
    if(!ready)para(@"正在办，稍等。",x,phone?800:770,500,120,25,38,SEPIA);else if(said.length)para(said,x,phone?784:752,520,150,25,36,WINE);else if(pick)para(@"恢复以前，会先把现在的存档备份好。",x,phone?800:770,500,120,24,36,SEPIA);
    sealBy(seal,pick&&kpPick>=kpMany()?@"去选":S[k],ready,@"A",A_);
    offStage();rail(1000);{CGFloat x=1868;KEY(@"B",@"返回",B_)if(!byTouch()&&door.can(CARRY_FOLDER))KEY(@"X",@"打开备份夹子",X_)}
}
static void kpNow(void){surface();nHit=0;CGContextSaveGState(cx);kpPage();CGContextRestoreGState(cx);hand();}
static void kpDo(int k){
    if(atomic_exchange(&kpBusy,1))return;NSString *path=nil;@synchronized(kpLock){kpSaid=nil;if(k==CARRY_RESTORE&&kpPick<kpMany())path=kpBags[kpPick][@"path"];}
    void(^then)(NSString*)=^(NSString *w){atomic_store(&kpBusy,0);kpTell(w,nil);kpAsk();};dispatch_async(dispatch_get_main_queue(),^{if(path)door.restore(path,then);else door.go(k,then);});
}
static int kpPress(unsigned b){                            // 1 是合上
    if(!b)return 0;dirty=1;if(b&(B_|PLUS)){lb_sound(SE_BACK);return 1;}
    const int d=b&UP?-1:b&DOWN?1:0,pick=kpRow[kpAt]==CARRY_RESTORE,h=b&LEFT?-1:b&RIGHT?1:0;if(d&&kpOnly){kpPick=MAX(0,MIN(kpMany(),kpPick+d));kpSaid=nil;lb_sound(SE_MOVE);}else if(d){kpAt=(kpAt+d+kpN)%kpN;kpSaid=nil;lb_sound(SE_MOVE);}
    if(h&&pick){kpPick=MAX(0,MIN(kpMany(),kpPick+h));lb_sound(SE_MOVE);}if(b&A_&&!atomic_load(&kpBusy)){lb_sound(SE_OK);kpDo(kpRow[kpAt]);}if(b&X_&&!atomic_load(&kpBusy)&&door.can(CARRY_FOLDER)){lb_sound(SE_OK);kpDo(CARRY_FOLDER);}return 0;
}
void logbook_keep(int restore){                            // restore：只要恢复那一件
    if(!keepHere())return;if(!kpLock)kpLock=[NSObject new];kpOnly=restore;kpN=0;for(int i=0;i<KP_ROWS;i++)if(door.can(KP_WHAT[i])&&(!restore||KP_WHAT[i]==CARRY_RESTORE))kpRow[kpN++]=KP_WHAT[i];if(!kpN)return;
    under=NULL;kpAt=kpPick=0;kpSaid=nil;kpBags=nil;toast=nil;nHit=0;kpAsk();lb_pad();dirty=1;int go=0,k=0;
    do{
        float x,y;const unsigned b=lb_pad();
        @autoreleasepool{
            if(k&&b)go=kpPress(b);
            if(k&&!go&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){const int w=hit[i].what,a=hit[i].arg;dirty=1;if(w==HIT_KEY)go=kpPress(a);else if(w==HIT_ROW&&a!=kpAt){kpAt=a;kpSaid=nil;lb_sound(SE_MOVE);}else if(w==HIT_TAB&&a!=kpPick){kpPick=a;kpSaid=nil;lb_sound(SE_MOVE);}break;}
            if(atomic_exchange(&kpNews,0)){kpPick=MIN(kpPick,kpMany());dirty=1;}
            if(dirty&&!go){dirty=0;painted(!k,^{kpNow();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    toast=nil;dirty=1;
}
