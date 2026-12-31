// 捏船：盖在船厂上面的一页。船和把手由 forge/bench 画在底下，这里只管纸：左上返回和八步，右上撤销，底下一条能横着划的东西。
// 坐标一律用画布上的点（左上角 0,0），K 是一个界面单位几个点；界面单位和小船厂一样，高 402
#import "../../forge/bench.h"
_Atomic int pcOn;static int pcLeft;                       // pcOn：船和纸都画好了，可以换上去；pcLeft：捏完了，等船厂那一页画好再收摊
extern char *lb_craft(int id);extern void lb_craft_put(int id,const char *plan);extern const char *lb_craft_start(int id);
static struct{int id,ask,more;float at,room,all,from,gx;int grip,dye;unsigned seq;NSString *said,*word;double age,wordAt;SlipAsk look;}pc;
enum{PC_ITEM=HIT_ROW,PC_PAGE=HIT_TAB,PC_DO=HIT_PICK};enum{PCD_UNDO,PCD_REDO,PCD_START,PCD_YES,PCD_NO,PCD_SHOW,PCD_AGAIN};
static _Atomic int pcBusy,pcNews;static id pcLock;static NSString *pcWord,*pcGot;      // pcGot：认出来的图纸
static void pcTell(NSString *word,NSString *plan){@synchronized(pcLock){pcWord=[word copy];pcGot=[plan copy];}atomic_store(&pcNews,1);atomic_store(&pcBusy,0);}
static CGFloat pcK(void){return phone?canvas.h/402:MIN(canvas.h/402*.74,2.2);}
static void pcSpot(CGRect r,int what,int arg){if(nHit<160){hit[nHit].r=CGRectOffset(r,-MX,-MY);hit[nHit].what=what;hit[nHit++].arg=arg;}}
enum{PC_FENCES=48};static float pcFence[PC_FENCES][4];static int pcN;      // 纸和钮各占一格：手指起手落在里头，船不理。眼下上头一排最多 13 格，加底下那条纸 14 格，画帆那页 4 格
static void pcGuard(CGRect r){if(pcN>=PC_FENCES){static int said;if(!said++)fprintf(stderr,"[RED] 捏船台挡手指的格子不够，多出来的纸会漏给船\n");return;}{pcFence[pcN][0]=r.origin.x/canvas.w;pcFence[pcN][1]=r.origin.y/canvas.h;pcFence[pcN][2]=r.size.width/canvas.w;pcFence[pcN++][3]=r.size.height/canvas.h;}}
static CGFloat pcEdge(void){return MAX(14,canvas.left*402/canvas.h);}      // 布从哪儿起，和 bench 的 clothAt 一样
static CGRect pcStrip(CGFloat K){                          // 底下那张纸。画帆的时候布占了左边，纸收到右半
    const CGFloat l=MAX(12*K,canvas.left),r=MAX(12*K,canvas.right),h=78*K,y=canvas.h-MAX(8*K,canvas.bottom*.5)-h;CGFloat x=l;if(bench_easel())x=MAX(l,canvas.h*(pcEdge()+380+14)/402);return CGRectMake(x,y,canvas.w-r-x,h);}
static void pcIcon(const BenchItem *i,CGRect r,CGFloat K){
    CGContextSaveGState(cx);if(i->kind==BENCH_ICON){CGContextTranslateCTM(cx,CGRectGetMidX(r)-21*K,r.origin.y+8*K);CGContextScaleCTM(cx,K,K);bench_icon(cx,i,0,i->on);}else{CGContextTranslateCTM(cx,CGRectGetMidX(r)-19*K,r.origin.y+7*K);CGContextScaleCTM(cx,K,K);bench_icon(cx,i,38,i->on);}CGContextRestoreGState(cx);
}
static CGFloat pcWide(const BenchItem *i,CGFloat K,CGFloat room){
    if(i->kind==BENCH_BAR)return 13*K;if(i->kind==BENCH_DYE)return MIN(520*K,room-150*K);if(i->kind==BENCH_NOTE){CGFloat w=0;for(NSString *s in [@(i->word) componentsSeparatedByString:@"\n"])w=MAX(w,widthOf(s,KAI,15*K));return w+18*K;}return 58*K;}
static void pcItems(CGFloat K){
    const CGRect r=pcStrip(K);const BenchItem *a;const int n=bench_items(&a);CGFloat all=8*K;for(int i=0;i<n;i++)all+=pcWide(a+i,K,r.size.width);pc.room=r.size.width-16*K;pc.all=all+8*K;pc.at=MAX(MIN(pc.at,pc.all-pc.room),0);const CGFloat spare=MAX(0,(pc.room-pc.all)/2);
    vellum9(r);pcGuard(CGRectInset(r,-6*K,-6*K));CGContextSaveGState(cx);const CGRect in=CGRectInset(r,8*K,0);CGContextClipToRect(cx,YR(in));CGFloat x=in.origin.x+8*K-pc.at+spare;
    for(int i=0;i<n;i++){const CGFloat w=pcWide(a+i,K,r.size.width);const CGRect c=CGRectMake(x,r.origin.y,w,r.size.height);x+=w;if(CGRectGetMaxX(c)<in.origin.x||c.origin.x>CGRectGetMaxX(in))continue;
        if(a[i].kind==BENCH_BAR){rule(CGRectGetMidX(c),c.origin.y+14*K,CGRectGetMidX(c),CGRectGetMaxY(c)-14*K,HEX(0x8a6030,.4),1.2);continue;}
        if(a[i].kind==BENCH_NOTE){NSArray *L=[@(a[i].word) componentsSeparatedByString:@"\n"];const CGFloat lh=20*K;CGFloat y=CGRectGetMidY(c)-lh*L.count/2+15*K;for(NSString *s in L)text(s,c.origin.x+8*K,y,KAI,15*K,s==L[0]&&L.count>1?WINE:SEPIA,L_),y+=lh;continue;}
        if(a[i].kind==BENCH_DYE){CGFloat dx=0,dy=0;const CGRect d=CGRectInset(c,8*K,10*K);CGContextSaveGState(cx);CGContextTranslateCTM(cx,d.origin.x,d.origin.y);bench_ramp(cx,d.size.width,d.size.height,&dx,&dy);CGContextRestoreGState(cx);boss(d.origin.x+dx,d.origin.y+dy,17*K);pcSpot(d,PC_ITEM,1000);continue;}
        pcIcon(a+i,c,K);fit(@(a[i].word),CGRectGetMidX(c),c.origin.y+64*K,KAI,13.5*K,a[i].on?WINE:INK,C_,56*K);pcSpot(CGRectIntersection(c,in),PC_ITEM,i);}
    CGContextRestoreGState(cx);
    for(int e=0;e<2;e++)if(e?pc.at<pc.all-pc.room-2:pc.at>2){const CGFloat ex=e?CGRectGetMaxX(r)-7*K:r.origin.x+7*K;text(e?@"›":@"‹",ex,CGRectGetMidY(r)+8*K,NUM,24*K,WINE,C_);}      // 还有没露出来的
}
static CGFloat pcTag(NSString *s,CGFloat x,CGFloat y,CGFloat K,int on,int what,int arg){const CGFloat w=widthOf(s,BRUSH,19*K)+22*K;const CGRect r=CGRectMake(x,y,w,34*K);slip(r,on);text(s,CGRectGetMidX(r),y+24*K,BRUSH,19*K,on?WINE:INK,C_);pcSpot(CGRectInset(r,-3*K,-6*K),what,arg);pcGuard(CGRectInset(r,-3*K,-6*K));return w+6*K;}
static void pcRound(int redo,CGFloat x,CGFloat y,CGFloat K){  // 撤销、重做
    const BenchItem i={.word="",.ink=redo?"M22 4 L30 10 L22 16 M30 10 H16 C6 10 6 26 16 26 H24":"M20 4 L12 10 L20 16 M12 10 H26 C36 10 36 26 26 26 H18"};const CGRect r=CGRectMake(x,y,44*K,34*K);const int can=bench_can(redo);slip(r,0);CGContextSaveGState(cx);if(!can)CGContextSetAlpha(cx,.35);CGContextTranslateCTM(cx,x+7*K,y+4*K);CGContextScaleCTM(cx,.72*K,.72*K);bench_icon(cx,&i,0,0);CGContextRestoreGState(cx);
    if(can)pcSpot(CGRectInset(r,-2*K,-6*K),PC_DO,redo?PCD_REDO:PCD_UNDO);pcGuard(CGRectInset(r,-2*K,-6*K));}
static void pcTop(CGFloat K){
    const CGFloat l=MAX(12*K,canvas.left),rr=canvas.w-MAX(12*K,canvas.right),y=MAX(9*K,canvas.top);CGFloat x=l;
    {const CGRect r=CGRectMake(x,y,44*K,34*K);slip(r,0);chevron(r,WINE);pcSpot(CGRectInset(r,-8*K,-8*K),HIT_KEY,B_);pcGuard(CGRectInset(r,-8*K,-8*K));x+=52*K;}
    CGFloat e=rr-44*K;pcRound(1,e,y,K);e-=48*K;pcRound(0,e,y,K);{NSString *const other=@"换一条";e-=widthOf(other,BRUSH,19*K)+30*K;pcTag(other,e,y,K,0,PC_DO,PCD_START);}if(pcDoor.give){NSString *const show=@"晒船图";e-=widthOf(show,BRUSH,19*K)+30*K;pcTag(show,e,y,K,0,PC_DO,PCD_SHOW);}
    CGFloat all=0;for(int i=0;i<BENCH_PAGES;i++)all+=widthOf(@(bench_page_name(i)),BRUSH,19*K)+22*K;const CGFloat gap=MAX(0,MIN(6*K,(e-10*K-x-all)/BENCH_PAGES)),k=MIN(K,K*(e-10*K-x)/MAX(1,all));for(int i=0;i<BENCH_PAGES;i++)x+=pcTag(@(bench_page_name(i)),x,y+(K-k)*17,k,i==bench_page(),PC_PAGE,i)-6*k+gap;
}
static void pcAsk(CGFloat K){                               // 换回原样前问一句：捏的就没了。2：画着捏的船掉过线，海上照底船画着，问要不要再试
    if(pc.ask==2){
        const CGFloat w=430*K,h=172*K;const CGRect r=CGRectMake((canvas.w-w)/2,(canvas.h-h)/2,w,h);wash(HEX(0x0a0502,.45));nHit=0;pcN=0;pcGuard(CGRectMake(0,0,canvas.w,canvas.h));vellum9(r);
        fit(phone?@"这台手机的显卡画不动捏的船":@"这台电脑的显卡画不动捏的船",CGRectGetMidX(r),r.origin.y+42*K,BRUSH,26*K,INK,C_,w-36*K);text(@"海上先照原来的样子画，图纸都还在。",CGRectGetMidX(r),r.origin.y+72*K,KAI,17*K,SEPIA,C_);text(@"再试一回要是又停了，还照原来的画。",CGRectGetMidX(r),r.origin.y+96*K,KAI,17*K,SEPIA,C_);
        const CGFloat y=r.origin.y+116*K;pcTag(@"接着捏",r.origin.x+66*K,y,K*1.1,1,PC_DO,PCD_NO);NSString *s=@"再试一回";const CGFloat b=widthOf(s,BRUSH,19*K*1.1)+24*K;pcTag(s,CGRectGetMaxX(r)-66*K-b,y,K*1.1,0,PC_DO,PCD_AGAIN);return;
    }
    const CGFloat w=330*K,h=150*K;const CGRect r=CGRectMake((canvas.w-w)/2,(canvas.h-h)/2,w,h);wash(HEX(0x0a0502,.45));nHit=0;pcN=0;pcGuard(CGRectMake(0,0,canvas.w,canvas.h));vellum9(r);text(@"换回船厂原来的样子？",CGRectGetMidX(r),r.origin.y+44*K,BRUSH,26*K,INK,C_);text(@"捏好的这个样子会丢掉。",CGRectGetMidX(r),r.origin.y+72*K,KAI,17*K,SEPIA,C_);
    CGFloat x=r.origin.x+46*K;pcTag(@"接着捏",x,r.origin.y+96*K,K*1.1,0,PC_DO,PCD_NO);NSString *s=@"换回去";const CGFloat b=widthOf(s,BRUSH,19*K*1.1)+24*K;pcTag(s,CGRectGetMaxX(r)-46*K-b,r.origin.y+96*K,K*1.1,1,PC_DO,PCD_YES);
}
static void pcNow(void){
    surface();nHit=pcN=0;CGContextSaveGState(cx);CGContextClearRect(cx,whole());CGContextTranslateCTM(cx,-MX,-MY);const CGFloat K=pcK();
    CGRect c;CGContextSaveGState(cx);if(bench_easel()){const CGFloat q=canvas.h/402;CGContextScaleCTM(cx,q,q);CGRect at={{pcEdge(),11},{380,380}};CGContextSaveGState(cx);lift(3,9,.6);box(CGRectInset(at,-1,-1),2,HEX(0x3a2415,1));CGContextRestoreGState(cx);CGContextTranslateCTM(cx,at.origin.x,at.origin.y);bench_cloth(cx,&c);}CGContextRestoreGState(cx);
    if(!bench_easel())pcTop(K);else{const CGFloat e=canvas.w-MAX(12*K,canvas.right)-44*K,y=MAX(9*K,canvas.top);pcRound(1,e,y,K);pcRound(0,e-48*K,y,K);}pcItems(K);      // 画帆那页也撤得回来，两个钮和别的几步在同一个地方
    if(bench_easel()){const CGRect r=pcStrip(K),d=CGRectMake(r.origin.x,r.origin.y-58*K,r.size.width,48*K);vellum9(d);pcGuard(CGRectInset(d,-4*K,-4*K));CGFloat dx,dy;const CGRect in=CGRectInset(d,10*K,7*K);CGContextSaveGState(cx);CGContextTranslateCTM(cx,in.origin.x,in.origin.y);bench_ramp(cx,in.size.width,in.size.height,&dx,&dy);CGContextRestoreGState(cx);boss(in.origin.x+dx,in.origin.y+dy,16*K);pcSpot(in,PC_ITEM,1000);pc.dye=1;}
    if(pc.said&&pc.age<2.4){const CGRect r=pcStrip(K);const CGFloat w=widthOf(pc.said,KAI,17*K)+30*K,y=r.origin.y-(bench_easel()?104:44)*K;const CGRect t=CGRectMake(CGRectGetMidX(r)-w/2,y,w,32*K);slip(t,1);text(pc.said,CGRectGetMidX(t),y+22*K,KAI,17*K,WINE,C_);}
    if(pc.ask)pcAsk(K);CGContextRestoreGState(cx);bench_shield((const float(*)[4])pcFence,pcN);hand();
}
// 晒船图：上头船，中间名字和尺寸，底下几块码。和小船厂出的同一个排法、同一种码，两边都收得了
enum{PO_W=1440,PO_Q=340,PO_X=22,PO_GAP=12};               // 码的框 340：最密的那种（81 格加白边）一格正好画四个像素。300 的时候只够三个，图被聊天软件压到 1080 宽，一格剩两个多，十来块里坏一块就全收不回来（2026-12-30）
static int pcOver;                                          // 装不下时：帆上的画要擦掉百分之几
static NSString *pcPoster(void){
    CGImageRef ship=bench_portrait(),m[16];const int n=ship?bench_codes(m,16):0;pcOver=n<0?-n:0;if(n<1){if(ship)CGImageRelease(ship);return n<0?nil:@"";}char *plan=bench_plan();NSString *name=@"无名";for(NSString *l in [@(plan?:"") componentsSeparatedByString:@"\n"])if([l hasPrefix:@"name "]){name=[l substringFromIndex:5];break;}free(plan);
    float len,beam,draft,tons;int guns,masts;bench_specs(&len,&beam,&draft,&tons,&guns,&masts);const CGFloat w=CGImageGetWidth(ship),h0=PO_W*CGImageGetHeight(ship)/w,h=MIN(h0,PO_W*.60);const int rows=(n+3)/4,last=(n-1)%4+1;const CGFloat H=40+h+130+rows*(PO_Q+PO_GAP)+(last==4?96:24)+(n>9?42:0);
    CGContextRef was=cx;cx=freshPad(PO_W,(size_t)H);if(!cx){cx=was;CGImageRelease(ship);for(int i=0;i<n;i++)CGImageRelease(m[i]);return nil;}CGContextTranslateCTM(cx,0,H);CGContextScaleCTM(cx,1,-1);CGContextSetShouldSmoothFonts(cx,false);const CGFloat keep=leastText;leastText=0;
    fill(HEX(0xeed9ae,1));CGContextFillRect(cx,CGRectMake(0,0,PO_W,H));CGImageRef p=paper();if(p){const CGFloat e=MAX(PO_W/(CGFloat)CGImageGetWidth(p),H/CGImageGetHeight(p));CGContextDrawImage(cx,CGRectMake(0,0,CGImageGetWidth(p)*e,CGImageGetHeight(p)*e),p);}
    const CGRect f=CGRectMake(28,28,PO_W-56,h-26);CGContextSaveGState(cx);CGContextClipToRect(cx,f);const CGFloat hh=f.size.width*CGImageGetHeight(ship)/w;CGContextTranslateCTM(cx,0,CGRectGetMidY(f)*2);CGContextScaleCTM(cx,1,-1);CGContextSetInterpolationQuality(cx,kCGInterpolationHigh);CGContextDrawImage(cx,CGRectMake(f.origin.x,CGRectGetMidY(f)-hh/2,f.size.width,hh),ship);CGContextRestoreGState(cx);
    CGContextSetRGBStrokeColor(cx,.353,.235,.118,.8);CGContextSetLineWidth(cx,3);CGContextStrokeRect(cx,f);
    const CGFloat nw=fit(name,42,h+96,BRUSH,78,INK,L_,620);text(F(@"长 %.0f 米　　排水 %.0f 吨　　%d 根桅　　%d 门炮",len,tons,masts,guns),42+nw+44,h+90,KAI,34,SEPIA,L_);
    CGContextSetInterpolationQuality(cx,kCGInterpolationNone);for(int k=0;k<n;k++){const CGRect q=CGRectMake(PO_X+(k%4)*(PO_Q+PO_GAP),h+136+(k/4)*(PO_Q+PO_GAP),PO_Q,PO_Q);CGContextSetRGBFillColor(cx,1,1,1,1);CGContextFillRect(cx,q);const CGFloat e=CGImageGetWidth(m[k]),b=e*MAX(1,floor((PO_Q-6)/e)),x=q.origin.x+floor((PO_Q-b)/2),y=q.origin.y+floor((PO_Q-b)/2);CGContextSaveGState(cx);CGContextTranslateCTM(cx,0,2*y+b);CGContextScaleCTM(cx,1,-1);CGContextDrawImage(cx,CGRectMake(x,y,b,b),m[k]);CGContextRestoreGState(cx);CGImageRelease(m[k]);}
    NSArray *const say=@[@"把这张图存好，",@"在船厂的“捏船”里",@"点“换一条”、“收图纸”，",@"就能接着造这条船。"];NSString *const newer=@"0.1.5662 以前的版本收不下这张，先更新";      // 十块起，老版本数不过来，会说图里没有图纸
    if(last==4){text([say componentsJoinedByString:@""],44,H-34-(n>9?42:0),KAI,28,SEPIA,L_);}else for(int i=0;i<4;i++)text(say[i],PO_X+24+last*(PO_Q+PO_GAP),h+136+(rows-1)*(PO_Q+PO_GAP)+100+i*42,KAI,28,SEPIA,L_);if(n>9)text(newer,44,H-28,KAI,28,WINE,L_);
    leastText=keep;CGImageRef out=CGBitmapContextCreateImage(cx);CGContextRelease(cx);cx=was;CGImageRelease(ship);NSMutableCharacterSet *no=[NSMutableCharacterSet characterSetWithCharactersInString:@"/\\:*?\"<>|"];[no formUnionWithCharacterSet:NSCharacterSet.controlCharacterSet];NSString *file=[[name componentsSeparatedByCharactersInSet:no] componentsJoinedByString:@" "];
    NSString *to=[NSTemporaryDirectory() stringByAppendingPathComponent:[file.length?file:@"无名" stringByAppendingString:@".jpg"]];CGImageDestinationRef d=CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:to],CFSTR("public.jpeg"),1,NULL);int ok=0;if(d){CGImageDestinationAddImage(d,out,(__bridge CFDictionaryRef)@{(__bridge id)kCGImageDestinationLossyCompressionQuality:@.93});ok=CGImageDestinationFinalize(d);CFRelease(d);}CGImageRelease(out);return ok?to:@"";
}
static NSString *pcTooMuch(void){static NSString *const TENTH[]={@"一成",@"两成",@"三成",@"四成",@"五成",@"六成",@"七成",@"八成",@"九成"};return F(@"帆上这幅画笔画太多，擦掉%@再晒",TENTH[MIN(8,MAX(0,(pcOver+9)/10-1))]);}
static void pcShow(void){NSString *f=pcPoster();if(!f.length){pcTell(f?@"图存不下来，看看还有没有空地方":pcTooMuch(),nil);return;}atomic_store(&pcBusy,1);dispatch_async(dispatch_get_main_queue(),^{pcDoor.give(f,^(NSString *w){pcTell(w,nil);});});}
static void pcTake(void){if(!pcDoor.pick||atomic_exchange(&pcBusy,1))return;dispatch_async(dispatch_get_main_queue(),^{pcDoor.pick(^(NSString *f){if(!f){pcTell(nil,nil);return;}dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{char *p=bench_scan(f.fileSystemRepresentation);[NSFileManager.defaultManager removeItemAtPath:f error:nil];pcTell(p?@"收下了，接着捏":@"这张图里没找到图纸。要晒船图原图，别裁掉底下的方块",p?@(p):nil);free(p);});});});}
// 记进账：和上回记的不一样才记。离开、整条换掉、退后台，当场就存一份；捏着的时候停手五秒才存（ledger.h 的 restBeat）
extern _Atomic int pinchOn;extern void (*pinchKeep)(void);static char *pcMine,*pcFirst;static int pcPut;      // 上回记的；进台子时什么样；这回进来记过几次
static void pcKeep(void){
    char *now=pc.id>=0?bench_plan():NULL;const char *w=pcMine?:pcFirst;if(now&&w&&strcmp(now,w)){lb_craft_put(pc.id,now);free(pcMine);pcMine=now;now=NULL;pcPut++;if(!pc.more)pc.more=1,dirty=1;}free(now);}
static int pcTapped(int w,int a){                           // 还回 1 是收摊
    if(w==HIT_KEY){lb_sound(SE_BACK);return 1;}if(w==PC_PAGE){lb_sound(SE_PAGE);pc.at=0;bench_turn(a);}
    if(w==PC_ITEM&&a<1000){lb_sound(SE_MOVE);bench_hit(a);}
    if(w==PC_DO){if(a<=PCD_REDO){lb_sound(SE_MOVE);bench_back(a);}else if(a==PCD_START)pc.at=0,lb_sound(SE_MOVE),bench_pick();else if(a==PCD_SHOW){lb_sound(SE_MOVE);if(!atomic_load(&pcBusy))pcShow();}else if(a==PCD_NO)pc.ask=0,lb_sound(SE_BACK);else if(a==PCD_AGAIN)pc.ask=0,forge_again(),lb_sound(SE_OK);else if(a==PCD_YES){pc.ask=0;lb_sound(SE_OK);lb_craft_put(pc.id,NULL);pcPut++;pc.more=0;pc.id=-1;return 1;}}
    dirty=1;return 0;
}
// id：给哪条船捏。改一下记一下，离开就算数，没动过就还是原来的船
void logbook_pinch(int id){
    const int was=atomic_load(&lbOpen);pc.said=pc.word=nil;memset((void*)&pc,0,sizeof pc);pc.id=id;static int asked;pc.ask=forge_lost()==2&&!asked?2:0;asked=1;/* 一回起动只问一次，别进一回问一回 */pcMine=lb_craft(id);pcPut=0;pc.more=pcMine!=NULL;lb_sound(SE_OK);if(slipYard.clear)(void)0;pcLeft=0;if(!pcLock)pcLock=[NSObject new];atomic_store(&pcNews,0);bench_extras(pcDoor.pick!=NULL,pc.more);bench_edge(pcEdge());bench_home(lb_craft_start(id));bench_open(pcMine);pcFirst=bench_plan();pinchKeep=pcKeep;atomic_store(&pinchOn,1);int k=0,go=0,swaps=bench_swaps();nHit=0;dirty=1;lb_pad();float gx=0,gy=0;double heldAt=0;
    do{@autoreleasepool{
        if(forge_lost()==1)break;                           // 画不了：回船厂，那边说一句
        lb_gesture(bench_easel()?4:16,0);                   // 底下那条纸要横着划、船要拖着转：抬起来、没怎么动过才算点中。不说的话一按下就算，划纸会顺手把按住的料换上
        {static int cloth;const int e=bench_easel();if(e!=cloth)cloth=e,pc.at=0,dirty=1;}      // 进出画帆，底下那张纸从头排起，“画好了”在最左头
        const unsigned b=lb_pad(),h=lb_held();float x,y,px,py;const int down=pen(&px,&py);double age=99;if(atomic_exchange(&pcNews,0)){NSString *g;@synchronized(pcLock){g=pcGot;pc.word=pcWord;}pc.wordAt=mach_absolute_time()/24e6;if(g)bench_load(g.UTF8String),pc.at=0;dirty=1;}
        const char *s=bench_said(&age);pc.said=s?@(s):nil;if(pc.word){const double t=mach_absolute_time()/24e6-pc.wordAt;if(t<4)pc.said=pc.word,age=t*.6;else pc.word=nil,dirty=1;}      // 收图、晒图的话多留一会儿
       if(pc.said&&(age<2.4)!=(pc.age<2.4))dirty=1;pc.age=age;
        if(bench_seq()!=pc.seq)pc.seq=bench_seq(),dirty=1;
        if(k){
            if(b&A_&&pc.ask==2)pcTapped(PC_DO,PCD_NO);if(b&X_&&pc.ask==2)pcTapped(PC_DO,PCD_AGAIN);else if(b&B_){if(pc.ask)pc.ask=0,dirty=1;else if(bench_easel())bench_hit(0);else go=1,lb_sound(SE_BACK);}if(b&(TL|TR)&&!bench_easel()){pc.at=0;bench_turn((bench_page()+(b&TL?BENCH_PAGES-1:1))%BENCH_PAGES);lb_sound(SE_PAGE);}if(b&Y_)bench_back(0);if(b&X_)bench_back(1);
            if(h&(256|512|LEFT|RIGHT))bench_wheel((h&(512|RIGHT)?1:-1)*.03f,0,1);if(h&(UP|DOWN))bench_wheel(0,0,h&UP?1.02f:.98f);
            // 纸上横着划：东西多，一屏摆不下。划过的那一下不算点
            const CGPoint p=CGPointMake(px+MX,py+MY);const CGRect strip=pcStrip(pcK());
            if(down&&!pc.grip){pc.grip=1;gx=p.x;gy=p.y;pc.from=pc.at;for(int i=nHit-1;i>=0;i--)if(hit[i].what==PC_ITEM&&hit[i].arg==1000&&CGRectContainsPoint(hit[i].r,CGPointMake(px,py)))pc.grip=3;if(pc.grip==1&&!CGRectContainsPoint(strip,p))pc.grip=4;}
            if(down&&pc.grip==1&&fabs(p.x-gx)>10)pc.grip=2;if(down&&pc.grip==2){const float to=pc.from-(p.x-gx);if(fabs(to-pc.at)>.5)pc.at=to,dirty=1;}
            if(pc.grip==3){for(int i=0;i<nHit;i++)if(hit[i].what==PC_ITEM&&hit[i].arg==1000){const CGRect r=hit[i].r;bench_dye((px-r.origin.x)/r.size.width,(py-r.origin.y)/r.size.height,!down);break;}dirty=1;}
            const int slid=pc.grip;if(!down)pc.grip=0;
            if(tapOn(&x,&y)&&slid!=2&&slid!=3)for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){go|=pcTapped(hit[i].what,hit[i].arg);break;}
            const int asks=bench_asks();if(asks==2)pcTake();if(asks==3)pc.ask=1,dirty=1;bench_extras(pcDoor.pick!=NULL,pc.more);if(asks==1){LBName q={.title="帆上写什么",.n=1};q.f[0].max=16;q.f[0].must=1;bench_shield((const float[][4]){{-9,-9,19,19}},1);/* 写字那张纸开着，点画布是收键盘，别漏成一个墨点；回来重画时照旧摆 */if(logbook_name(&q))bench_word(zh(q.f[0].text).UTF8String);atomic_store(&lbOpen,1);dirty=1;}
        }
        if(bench_easel()&&down)dirty=1;
        // 改过就记：一秒看一回，离开再看一回
        const double t=mach_absolute_time()/24e6;const int whole=bench_swaps();if(go||whole!=swaps||t-heldAt>1){heldAt=t;pcKeep();if(whole!=swaps)swaps=whole,logbook_dirty_now();}
        if(!k&&!bench_ready())continue;                     // 台上的船还没长好：先留着船厂那一页
        if(dirty&&!go){dirty=0;painted(!k,^{pcNow();});if(!k)atomic_store(&pcOn,1);}if(!k++)atomic_store(&lbOpen,1);
    }}while(!go&&turnOver());
    lb_gesture(0,0);atomic_store(&pinchOn,0);if(pcPut)logbook_dirty_now(),lb_pump();      // 先存再回去画船厂
    free(pcMine);free(pcFirst);pcMine=pcFirst=NULL;pcLeft=1;slipSeen.m=NULL;float x,y;lb_tap(&x,&y);atomic_store(&lbOpen,was);dirty=1;
}
static void pcShut(void){if(pcLeft)pcLeft=0,atomic_store(&pcOn,0),bench_close();}      // 船厂那一页又画好了
