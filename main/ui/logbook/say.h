// 对话：说话的人半身站在画面里，面前摊一张横贯的羊皮纸海图，名字和话写在纸上。旁白没有人，只有纸。问话的答话写在同一张纸的最底下一行（pages.m 的 mAnswers）。
// 话和次序全由原程序给（bridge.c 的 utter），这里只画、只等一下按键。底子透明，城里、海上、剧情插图都露在后面。
_Atomic float lbSayTop;                                     // 纸的上边在屏幕的几分之几：街上的路人照着让开（ports/live.inc 的 clearPaper）
static const LBSay *sy_;                                    // 正在说的这一句；菜单要画在它上面
static __thread const LBSay *sayAs;                         // 后台备图那条线替谁画着：不碰游戏线程手里的那一句
static const LBSay *saying(void){return sayAs?sayAs:sy_;}
static CGFloat sayTall;                                    // 问话有两行、要和答话挤在一起时，纸往上长出一行
static CGRect sayHome(void){const CGFloat w=phone?MIN(1728,(canvas.w-canvas.left-canvas.right-48)/Z):1728,h=(phone?226:248)+sayTall;return CGRectMake(960-w/2,1050-h,w,h);}   // 手机上字放大，纸跟着变窄
#define SAYFACE 262                                         // 底下是剧情插图：人多半已经画在图里，不再站出来一个，只把脸淡淡印在纸的一头，字让开这么宽
static CGFloat sayFace(void){return saying()->art&&saying()->bust>=0?SAYFACE:0;}
static CGRect sayBox(void){CGRect p=sayHome();const CGFloat head=*saying()->who?82:34,f=sayFace();return CGRectMake(p.origin.x+66+(saying()->side==1?0:f),p.origin.y+head,p.size.width-132-f,p.size.height-head-18);}   // 能写话的地方
static void sayRoom(CGFloat answers){                      // answers：底下一行答话有多宽。照 para 的断行看末一行压不压得到它
    sayTall=0;const CGRect r=sayBox();const CGFloat size=legible(40),lead=MAX(58,size*1.22/tightK);CGFloat at=r.origin.y+size-lead,last=0;
    for(NSString *p in [zh(saying()->text) componentsSeparatedByString:@"\n"])for(NSUInteger i=0,n=1;n;i+=n){
        CTTypesetterRef t=CTTypesetterCreateWithAttributedString((__bridge CFAttributedStringRef)[[NSAttributedString alloc]initWithString:p attributes:@{(id)kCTFontAttributeName:(__bridge id)face(KAI,size)}]);
        n=i<p.length?CTTypesetterSuggestLineBreak(t,i,r.size.width):0;CFRelease(t);if(n)at+=lead,last=widthOf([p substringWithRange:NSMakeRange(i,n)],KAI,size);
    }
    if(at+size*.3>CGRectGetMaxY(r)-46&&last+24>r.size.width-answers)sayTall=at+size*.3-(CGRectGetMaxY(r)-46)+10;
}
static CGImageRef figure(NSString *n){                      // 一张解开 5 MB，只留正在对话的两位，不进 art() 那 90 张里攒着
    static NSString *who[2];static id kept[2];static int last;for(int i=0;i<2;i++)if([who[i] isEqual:n]){last=i;return (__bridge CGImageRef)kept[i];}
    last^=1;who[last]=n;kept[last]=opened(n);return (__bridge CGImageRef)kept[last];
}
static void sayWho(int who,CGRect r){                       // r：立绘原图那一块摆在哪。真半身在 art/say（界面/场景/半身.py），四周比原图多出一圈
    NSString *n=[@"say/" stringByAppendingString:bust(who).lastPathComponent];
    if([NSFileManager.defaultManager fileExistsAtPath:near([@"../ui/logbook/art/" stringByAppendingString:n])]){const CGFloat u=r.size.width/768;const CGRect q=CGRectMake(r.origin.x-390*u,r.origin.y-190*u,(768+780)*u,(998+280)*u);kept([@"影 " stringByAppendingString:n],CGRectInset(q,-44,-44),^{CGContextSaveGState(cx);lift(3,20,.5);image(figure(n),q);CGContextRestoreGState(cx);});return;}
    CGContextSaveGState(cx);lift(3,24,.6);CGContextBeginTransparencyLayerWithRect(cx,CGRectInset(r,-40,-40),NULL);image(art(bust(who)),r);
    CGContextSetShadowWithColor(cx,CGSizeZero,0,NULL);CGContextSetBlendMode(cx,kCGBlendModeDestinationIn);CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGFloat v[]={0,0,0,0,0,0,0,.55,0,0,0,1,0,0,0,1,0,0,0,.55,0,0,0,0},at[]={0,.07,.17,.83,.93,1};
    CGGradientRef g=CGGradientCreateWithColorComponents(s,v,at,6);CGContextDrawLinearGradient(cx,g,CGPointMake(r.origin.x,0),CGPointMake(CGRectGetMaxX(r),0),kCGGradientDrawsBeforeStartLocation|kCGGradientDrawsAfterEndLocation);CGGradientRelease(g);CGColorSpaceRelease(s);
    CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
}
static void sayPrint(CGRect p){                            // 印在纸上的脸
    const CGFloat w=320,x=saying()->side==1?CGRectGetMaxX(p)-w-22:p.origin.x+22;const CGRect r=YR(CGRectMake(x,p.origin.y+12,w,p.size.height-28));NSString *n=[@"say/" stringByAppendingString:bust(saying()->bust).lastPathComponent];CGImageRef m=figure(n);if(!m)return;
    const CGFloat was=tightK;tightK=1;const CGFloat u=r.size.height/655;      // 头饰最高的人下巴也在 640 以上
    kept(F(@"印 %@ %.1f",n,w),r,^{CGContextSaveGState(cx);CGContextClipToRect(cx,r);CGContextBeginTransparencyLayerWithRect(cx,r,NULL);image(m,CGRectMake(x+w/2-(384+390)*u,p.origin.y+4-190*u,(768+780)*u,(998+280)*u));
    CGContextSetBlendMode(cx,kCGBlendModeDestinationIn);CGColorSpaceRef c=CGColorSpaceCreateDeviceRGB();CGFloat v[16]={0,0,0,0,0,0,0,.96,0,0,0,.96,0,0,0,0},at[4]={0,.16,.84,1},e[8]={0,0,0,1,0,0,0,0};
    CGGradientRef g=CGGradientCreateWithColorComponents(c,v,at,4);CGContextDrawLinearGradient(cx,g,CGPointMake(r.origin.x,0),CGPointMake(CGRectGetMaxX(r),0),3);CGGradientRelease(g);
    g=CGGradientCreateWithColorComponents(c,e,NULL,2);CGContextDrawLinearGradient(cx,g,CGPointMake(0,r.origin.y+r.size.height*.82),CGPointMake(0,CGRectGetMaxY(r)),kCGGradientDrawsBeforeStartLocation);CGGradientRelease(g);
    CGColorSpaceRelease(c);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);});tightK=was;
}
static void sayOpen(void){                                  // 画完人和纸，板还按着，接着可以在纸上写答话；写完 unpin
    const CGRect p=sayHome(),box_=sayBox();const CGFloat top=p.origin.y,x=box_.origin.x,x2=CGRectGetMaxX(box_);{const CGRect r=whole();const CGFloat y=CGRectGetMaxY(r)-560;toEdge(y,HEX(0x0f0703,0),HEX(0x0f0703,.62));}
    pin(EDGE_BOTTOM,p);
    if(saying()->bust>=0&&!saying()->art){const CGFloat h=phone?430:640,w=h*768/998,a=saying()->side==1?x2-w-84:x+84;sayWho(saying()->bust,CGRectMake(a,top+24-h,w,h));}
    if(!sayAs)atomic_store(&lbSayTop,(onCanvas(p).origin.y+MY)/canvas.h);vellum9(p);const CGRect r=sayBox();
    CGContextSaveGState(cx);path(CGRectInset(p,16,15),6);CGContextClip(cx);CGContextSetAlpha(cx,.62);                                  // 纸上印着整幅世界海图（作者 选定的那张，只取墨线），左头淡掉让给字
    {const CGFloat h=p.size.height+14,w=h*2544/530;image(art(@"say.webp"),CGRectMake(CGRectGetMaxX(p)-w-14,p.origin.y-7,w,h));}CGContextRestoreGState(cx);
    if(sayFace())sayPrint(p);
    if(*saying()->who){fit(zh(saying()->who),saying()->side==1?x2:x,top+58,BRUSH,46,WINE,saying()->side==1?R_:L_,900);rule(x,top+76,x2,top+76,HEX(0x8a6030,.42),1);}
    para(zh(saying()->text),r.origin.x,r.origin.y,r.size.width,r.size.height,40,58,INK);
}
// 出海时看过的页都放掉了，下一句话要当场解两张纸、换一张脸又要解一回半身像，Windows 上一页七八十毫秒（内测 某位玩家，月报一句一张脸）。这里在后台照样画一遍，画完的就在柜子里，真说的时候直接贴。
// bust：-1 只备纸。画在自己的一张画布上，不交出去
static void sayWarm(int bust){
    static int off=-1;if(off<0)off=getenv("NO_WARM")!=NULL;if(off)return;      // 走查用：照从前那样当场画
    if(!cx)measure();else if(resized())return;CGContextRef keep=cx;const int n=nHit,H=pxOf(canvas.h);const CGFloat tall=sayTall;static LBSay q;q=(LBSay){.bust=bust};strcpy(q.who," ");
    cx=freshPad(pxOf(canvas.w),H);if(cx){CGContextTranslateCTM(cx,MX*dens,H-MY*dens);CGContextScaleCTM(cx,dens,-dens);CGContextSetShouldSmoothFonts(cx,false);sayAs=&q;warming=1;sayTall=0;@autoreleasepool{sayOpen();unpin();}warming=0;sayAs=NULL;CGContextRelease(cx);}cx=keep;nHit=n;sayTall=tall;
}
void lb_sayWarm(void){dispatch_async(easel(),^{sayWarm(-1);});}
static int sayNext[8],saySoon;void lb_sayNext(const int *bust,int n){saySoon=MIN(n,8);for(int i=0;i<saySoon;i++)sayNext[i]=bust[saySoon-1-i];}      // 等会儿要一个接一个说话的人。每画好一页，趁玩家在看，备下一位
static void sayAhead(void){if(saySoon<=0)return;const int b=sayNext[--saySoon];dispatch_async(easel(),^{sayWarm(b);});}
// 剧情里右上角的签（tale.h）：看过的这一句写“按住跳过”，按满半秒，一路跳到没看过的、要选的、要动手的地方；没看过的写“按住快进”，按着就一句接一句过，一句四分之一秒，松手停在眼前这句。
// 平时淡着，不抢戏；头一回见到亮一下。一回按下只当一样用，跳到站住了，松开再按才算
enum{SKIP_MS=500,RUSH_MS=250};
static struct{int kind,hot,lit;float p;}tag;static struct{int mode,turn;uint64_t since;}hold;static CGRect tagSpot;
static uint64_t msNow(void){return clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1000000;}
static void tagDraw(void){
    if(!tag.kind)return;const char *key=hand_word(ACT_MAIN);NSString *w=tag.kind==1?@"跳过":@"快进",*s=*key?F(@"按住 ⟦%s⟧ %@",key,w):F(@"按住%@",w);
    const CGFloat h=66,l=widthOf(s,BRUSH,30)+64;const CGRect r=CGRectMake(1920-28-l,28,l,h);pin(EDGE_TOP|EDGE_RIGHT,r);CGContextSetAlpha(cx,tag.hot||tag.lit?1:.5);CGContextBeginTransparencyLayer(cx,NULL);slip(r,0);
    if(tag.p>0){CGContextSaveGState(cx);CGContextSetRGBFillColor(cx,.60,.16,.13,.20);CGContextFillRect(cx,CGRectMake(r.origin.x+7,r.origin.y+7,(l-14)*tag.p,h-14));CGContextRestoreGState(cx);rule(r.origin.x+14,CGRectGetMaxY(r)-11,r.origin.x+14+(l-28)*tag.p,CGRectGetMaxY(r)-11,WINE,3);}
    text(s,CGRectGetMidX(r),r.origin.y+44,BRUSH,30,INK,C_);CGContextEndTransparencyLayer(cx);spot(CGRectInset(r,-16,-16),HIT_KEY,X_);tagSpot=hit[nHit-1].r;unpin();
}
static int inTag(float x,float y){return tag.kind&&CGRectContainsPoint(tagSpot,CGPointMake(x,y));}
// 这一帧手按着没有，按出了什么。还 1：这一句到此为止。at：这一句摊开多久了
static int tagHold(int at){
    const int turn=atomic_load(&lbTaleTurn);if(turn!=hold.turn)hold.turn=turn,hold.mode=0;const uint64_t v=atomic_load(&lbPen),now=msNow();const int pen=v>>63,on=pen&&inTag((v>>16&0xffff)/65535.f*canvas.w-MX,(v&0xffff)/65535.f*canvas.h-MY),down=on||(pen&&hold.mode)||atomic_load(&lbDown)&X_;
    if(!down){if(hold.mode==2)lb_taleSet(0);hold.mode=0;tag.hot=0;tag.p=0;return 0;}
    if(atomic_load(&lbTaleLift))return 0;if(!hold.mode){if(!tag.kind)return 0;hold.mode=tag.kind;hold.since=now;}const int t=(int)(now-hold.since);tag.hot=1;
    if(hold.mode==1){tag.p=MIN(1,floorf(t*6.f/SKIP_MS)/6);if(t<(getenv("TALE_MS")?40:SKIP_MS))return 0;lb_taleSet(1);hold.mode=0;tag.p=0;tag.hot=0;return 1;}
    lb_taleSet(2);tag.p=1;static int beat=-1;if(beat<0)beat=getenv("TALE_MS")?atoi(getenv("TALE_MS")):RUSH_MS;return at>=beat&&t>=beat;      // TALE_MS：对账时快一点
}
static void (^sayOn)(void);                                // 说话时垫在底下的整页；空着就露出游戏画面
static void sayNow(void){sayTall=0;
    surface();nHit=0;CGContextSaveGState(cx);CGContextClearRect(cx,whole());if(saying()->dark)wash(HEX(0,1));if(sayOn){sayOn();CGContextRestoreGState(cx);CGContextSaveGState(cx);nHit=0;}sayOpen();const CGRect p=sayHome();
    if(byTouch())seal(CGRectGetMaxX(p)-44,CGRectGetMaxY(p)-38,30);else knob(@"A",CGRectGetMaxX(p)-46,CGRectGetMaxY(p)-40);unpin();tagDraw();CGContextRestoreGState(cx);hand();
}
void logbook_say(const LBSay *s,int (*ask)(void*),void *with,int *got){   // ask 不空：话说完停在纸上，由它把答话问出来
    const LBSay *outer=sy_;sy_=s;if(ask){*got=ask(with);sy_=outer;atomic_store(&lbSayTop,0);return;}
    if(lb_taleRush()==1){sy_=outer;return;}      // 跳着：得了什么、谁上船了，也不停下来说
    int k=0,done=0,draw=1;lb_pad();seal_.spot=-1;uint64_t from=0;tag.kind=lb_tale();tag.lit=tag.kind&&lb_taleGlow();          // 底下那页的印章这会儿点不着
    do{float x,y;const unsigned b=lb_pad_as(atomic_load(&lbStroll)?B_:0);if(k&&(b&(A_|B_)||(tapOn(&x,&y)&&!inTag(x,y))))done=1;else if(overdue(!k))done=1;if(resized())draw=1;
        const float p=tag.p;const int hot=tag.hot,lit=tag.lit;if(k&&tagHold((int)(msNow()-from)))done=1;if(lit&&msNow()-from>2500)tag.lit=0;if(tag.kind&&(p!=tag.p||hot!=tag.hot||lit!=tag.lit))draw=1;
        if(draw&&!done){draw=0;painted(!k,^{sayNow();});}if(!k++)atomic_store(&lbOpen,1),from=msNow();
    }while(!done&&turnOver());
    atomic_store(&lbStay,3);atomic_store(&lbOpen,0);atomic_store(&lbSayTop,0);sy_=outer;dirty=1;
}
// ---- 看宝物时请懂行的人说一句（hunt.h 的 lb_sage）：Y，或者点那件宝物的图 ----
static NSString *sageName(void){LBSay q;return lb_sage(-1,&q)?[zh(q.who) componentsSeparatedByString:@"·"].firstObject:nil;}
static void sageSay(int item,void (^page)(void)){LBSay q;if(!lb_sage(item,&q))return;const int on=atomic_load(&lbOpen);lb_sound(SE_OK);sayOn=page;logbook_say(&q,NULL,NULL,NULL);sayOn=nil;atomic_store(&lbOpen,on);}
