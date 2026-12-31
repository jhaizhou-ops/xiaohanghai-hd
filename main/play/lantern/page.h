// 黑市商人的几页，由 pages.m 引入，跟在爱情线那页后面：铺画、换画、纸条、点一下往下走都用它的（tavern/page.h 的 lv*）。收藏册在 shelf.h。
// 画在 art/lamp/：quay_城号.avif 是那座城的夜码头，一城一张；s海号_near 是七位商人；whole 是七样买齐那一夜。宝贝在 art/good/次序号.webp，透明底。空的那张是灯灭了，一片黑。
#include "lamp.h"
#import <AVFoundation/AVFoundation.h>
static int lpTown;static AVAudioPlayer *lpRain;
// 雨和灯影在合成那一步画（rain.h、rain.inc），这里只交代：远景、近景各化到几成；纸条占的地方，那儿不淋雨
float lbWet[6];
static void lpMove(double t,CGRect slip){
    const float W=CGBitmapContextGetWidth(cx),H=CGBitmapContextGetHeight(cx);float far_=0,near_=0;
    for(int i=0;i<2;i++){NSString *n=i?lvPic:lvWas;const float k=i?t:1-t;if([n containsString:@"/quay_"])far_+=k;else if([n containsString:@"_near."])near_+=k;}
    lbWet[0]=far_;lbWet[1]=near_;lbWet[2]=slip.origin.x/W;lbWet[3]=1-CGRectGetMaxY(slip)/H;lbWet[4]=CGRectGetMaxX(slip)/W;lbWet[5]=1-slip.origin.y/H;if(CGRectIsEmpty(slip))lbWet[2]=lbWet[4]=0;
}
static NSString *lpFind(int k){
    const int t=lpTown<0||lpTown>96?11:lpTown;return k==PIC_QUAY?F(@"lamp/quay_%02d.avif",t):k==PIC_NEAR?F(@"lamp/s%d_near.avif",lamp_scene()):k==PIC_WHOLE?@"lamp/whole.avif":k>PIC_WHOLE?F(@"lamp/z_%@.avif",(@[@"ghost",@"close",@"letter",@"ice",@"cabin",@"fork",@"forks",@"fleet",@"every",@"reef",@"bear",@"throne",@"draw"])[k-PIC_GHOST]):nil;
}
static float lpLoud(void){static int hush=-1;if(hush<0)hush=getenv("SILENT")!=NULL;return hush?0:coreAir.loud/1000.f;}      // 自动检查时不出声
static void lpHear(int on){                                 // 雨声：上岸起，灯灭时收
    if(on&&!lpRain){NSError *e=nil;lpRain=[[AVAudioPlayer alloc]initWithContentsOfURL:[NSURL fileURLWithPath:near(@"../play/lantern/art/rain.m4a")] error:&e];if(!lpRain)NSLog(@"[黑市] 缺雨声 %@",e);lpRain.numberOfLoops=-1;lpRain.volume=0;[lpRain play];[lpRain setVolume:lpLoud() fadeDuration:1.5];}
    if(!on&&lpRain){AVAudioPlayer *was=lpRain;lpRain=nil;[was setVolume:0 fadeDuration:1.2];dispatch_after(dispatch_time(DISPATCH_TIME_NOW,1300*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[was stop];});}
}
static void lpPlay(NSString *n,float loud){                  // 这里不用界面那几声铃，和这场雨不搭
    static NSMutableDictionary *kept;if(!kept)kept=[NSMutableDictionary new];AVAudioPlayer *a=kept[n];
    if(!a){NSError *e=nil;a=[[AVAudioPlayer alloc]initWithContentsOfURL:[NSURL fileURLWithPath:near(F(@"../play/lantern/art/%@.wav",n))] error:&e];if(!a){NSLog(@"[黑市] 缺声音 %@ %@",n,e);return;}kept[n]=a;}
    a.volume=loud*lpLoud();a.currentTime=0;[a play];
}
static void lpRustle(void){static int k;lpPlay(F(@"cloak%d",k++%3),.55);}      // 换一句：斗篷动了一下，三段轮着
void logbook_lamp_close(void){lpHear(0);lvAlive=NULL;memset(lbWet,0,sizeof lbWet);lvPic=lvWas=nil;lvPix[0]=lvPix[1]=nil;atomic_store(&lbOpen,0);}      // 收页，城或海接着来
void logbook_lamp(int town,int hero,const LampSay *say,int n,int how){
    static const char *const WHO[7]={"拉斐尔","赫德拉姆","丽璐","华梅","佐伯","伍丁","蒂雅"};lpTown=town;lvId=hero<0||hero>6?0:hero;lvFind=lpFind;lvAlive=lpMove;lvNext=lpRustle;lvMate=@"提灯的人";lvLead=U(WHO[lvId]);lvTitle=nil;lvScene=0;
    lvN=lvAt=0;if(how&LH_FIRST)lvPic=lvWas=nil,lvPix[0]=lvPix[1]=nil;if(how&LH_RAIN)lpHear(1);
    while(lvN<n&&lvN<48){lvSay[lvN]=(LoveSay){say[lvN].who,say[lvN].say,say[lvN].pic};lvN++;}if(!lvN)return;
    lvTurn();lvRun();if(how&LH_LAST)logbook_lamp_close();
}
// ---- 摆出来的那件东西 ----
static NSString *goodArt(int i){return F(@"good/%d.webp",i);}
// 一件宝贝的墨影：只看得出轮廓。a 0 全黑，1 看清了
static void goodInk(int i,CGRect in,CGFloat a,CGFloat turn){
    CGImageRef m=art(goodArt(i));if(!m)return;in=YS(in);const CGFloat w=CGImageGetWidth(m),h=CGImageGetHeight(m),k=MIN(in.size.width/w,in.size.height/h);CGContextSaveGState(cx);CGContextTranslateCTM(cx,CGRectGetMidX(in),CGRectGetMidY(in));CGContextRotateCTM(cx,turn);CGContextScaleCTM(cx,1,-1);
    const CGRect z=CGRectMake(-w*k/2,-h*k/2,w*k,h*k);if(a>0)CGContextDrawImage(cx,z,m);if(a<1){CGContextSetAlpha(cx,1-a);CGContextClipToMask(cx,z,m);fill(HEX(0x17100a,1));CGContextFillRect(cx,z);}CGContextRestoreGState(cx);
}
static void goodDisc(CGPoint c,CGFloat r,Ink in,Ink rim_,CGFloat w){box(CGRectMake(c.x-r,c.y-r,2*r,2*r),r,in);rim(CGRectMake(c.x-r,c.y-r,2*r,2*r),r,rim_,w);}
// 七格：到手的看得清，没到手的是影子
static void goodRow(CGFloat x,CGFloat y,CGFloat each,int fresh,CGFloat glow){
    for(int i=0;i<GD_ALL;i++){const int own=lamp_book()->bought>>i&1;const CGPoint c=CGPointMake(x+each*(i+.5),y+each*.5);if(i==fresh)bloom(c.x,c.y,each*.9,glow);goodDisc(c,each*.42,own?HEX(0x4a3018,.95):HEX(0x0d0805,.78),own?GILT:HEX(0x8a6a3a,.45),own?2:1.2);
        goodInk(i,CGRectMake(c.x-each*.32,c.y-each*.32,each*.64,each*.64),own?1:.10,0);}
}
static int lpGood,lpOwn;static long long lpGold;
static void lpWare(void){
    lvPlate(1,lvPic,lvSide);lvBlend(256);const CGFloat up=phone?150:0;const CGRect r=CGRectMake(64,300+up,900,708-up);const CGFloat x=r.origin.x+44,x2=CGRectGetMaxX(r)-44,m=CGRectGetMidX(r);const int can=lpGold>=GOOD[lpGood].cost;
    pin(EDGE_BOTTOM|EDGE_LEFT,r);slip(r,1);lpMove(1,CGRectApplyAffineTransform(YR(r),CGContextGetCTM(cx)));CGContextSaveGState(cx);CGContextClipToRect(cx,YR(CGRectInset(r,8,8)));hrGlow(CGPointMake(m,YY(486+up/2)),20,330,HEX(0xfff6d6,.85),HEX(0xfff6d6,0));CGContextRestoreGState(cx);CGContextSaveGState(cx);lift(6,18,.5);goodInk(lpGood,CGRectMake(m-300,322+up,600,320-up),1,0);CGContextRestoreGState(cx);
    text(U(GOOD[lpGood].name),x,730,BRUSH,66,INK,L_);const CGFloat w=text(num(GOOD[lpGood].cost),x2,726,NUM,44,can?INK:WINE,R_);coin(x2-w-26,711,15);text(U(GOOD[lpGood].say[0]),x,792,KAI,36,INK,L_);
    text(can?@"不还价":F(@"手上有 %@，还差 %@",num(lpGold),num(GOOD[lpGood].cost-lpGold)),x,844,KAI,28,can?SEPIA:WINE,L_);
    const CGRect yes=CGRectMake(x-6,884,(x2-x)*.56,88),no=CGRectMake(x+(x2-x)*.60,884,(x2-x)*.40+6,88);if(can){payHere(A_);hrGroove(yes,1);text(@"买下",CGRectGetMidX(yes),942,BRUSH,46,fade(WINE,ghostInk(yes,A_<<1|1,0)),C_);spot(CGRectInset(yes,-4,-6),HIT_KEY,A_);}else text(@"买不起",CGRectGetMidX(yes),942,BRUSH,46,fade(SEPIA,.55),C_);
    slip(no,0);text(@"今晚不要",CGRectGetMidX(no),940,BRUSH,38,INK,C_);spot(CGRectInset(no,-4,-6),HIT_KEY,B_);unpin();
}
int logbook_lamp_ware(int good,long long gold,int own){
    if(![lvPic isEqual:lpFind(PIC_NEAR)])lvPic=lpFind(PIC_NEAR),lvPix[1]=nil;lpGood=good;lpGold=gold;lpOwn=own;int go=-1,k=0;nHit=0;dirty=1;lb_pad();
    do{
        float x,y;unsigned b=lb_pad();if(k&&!b&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){b=hit[i].arg;break;}
        if(k&&b&A_&&gold>=GOOD[good].cost){lpPlay(@"sack",.9);go=1;}else if(k&&b&B_){lpRustle();go=0;}
        k=1;if(dirty){dirty=0;dispatch_sync(easel(),^{@autoreleasepool{surface();nHit=0;CGContextSaveGState(cx);lpWare();CGContextRestoreGState(cx);hand();}});}
    }while(go<0&&turnOver());
    return go>0;
}
// ---- 到手那一屏：四下全黑，东西从影子里亮出来，底下七格亮起一格 ----
static void lpGot(double t){
    CGContextSetRGBFillColor(cx,.035,.022,.014,1);CGContextFillRect(cx,CGRectMake(-4000,-4000,9000,9000));const double show=ease_((t-.25)/1.1),word=ease_((t-1.2)/.6),dot=ease_((t-1.7)/.5);
    pinTo(0,CGRectMake(0,0,1920,1080),canvas.h/1080.,0,0);CGContextSaveGState(cx);CGContextSetAlpha(cx,show);bloom(960,400,560,.62);CGContextRestoreGState(cx);const CGFloat big=1+.10*(1-ease_(t/2.4));goodInk(lpGood,CGRectMake(960-440*big,400-290*big,880*big,580*big),show,0);
    CGContextSaveGState(cx);CGContextSetAlpha(cx,word);CGContextBeginTransparencyLayer(cx,NULL);text(U(GOOD[lpGood].name),960,772,BRUSH,92,GILT,C_);text(U(GOOD[lpGood].say[0]),960,836,KAI,phone?42:36,CREAM,C_);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
    if(dot>0){CGContextSaveGState(cx);CGContextSetAlpha(cx,dot);CGContextBeginTransparencyLayer(cx,NULL);goodRow(960-7*52,876,104,lpGood,.8*dot);text(F(@"七宝　%d / 7",lpOwn),960,1022,KAI,28,HEX(0xdcc79a,1),C_);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);}unpin();
}
void logbook_lamp_got(int good,int own){
    lpGood=good;lpOwn=own;lbWet[0]=lbWet[1]=0;const double at=now_();int over=0,rang=0;lb_pad();lb_tap(&(float){0},&(float){0});double drawn=-1;
    do{
        float x,y;const double t=now_()-at;const unsigned b=lb_pad_as(0);if(lb_tap(&x,&y)||b&(A_|B_)){if(t>2.2)over=1;}if(!rang&&t>.3)rang=1,lpPlay(@"open",.7);
        if(t<2.6||dirty||drawn<2.6){dirty=0;drawn=t;dispatch_sync(easel(),^{@autoreleasepool{surface();nHit=0;CGContextSaveGState(cx);lpGot(t);CGContextRestoreGState(cx);hand();}});}
    }while(!over&&turnOver());
    lvPix[1]=nil;dirty=1;
}
