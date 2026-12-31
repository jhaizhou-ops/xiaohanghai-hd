// 高清海面上的操作界面。构件、罗盘、图记全部取自 main/ui/logbook，和城里是同一套；这里只管海上怎么摆。
// 画图只在 hud.inc 的一条后台线上进行，一次一张。
#define SV_LOGBOOK 1
#import "app/view.h"
#include "app/input.h"
#include "app/display.h"
#include "bridge.h"
#include "canvas.h"
#include "instruments.h"
#include "app/date.h"
#include "sites.h"
pthread_mutex_t lbLock = PTHREAD_MUTEX_INITIALIZER;
dispatch_queue_t sv_desk(void){static dispatch_queue_t q;static dispatch_once_t once;dispatch_once(&once,^{q=core_brush("instruments");});return q;}
void sv_tidy(void){dispatch_async(sv_desk(),^{lb_tidy();});}      // canvas.h 在这里另有一份，城里那份 lb_tidy 清不到
static dispatch_queue_t easel(void){static dispatch_queue_t q;static dispatch_once_t o;dispatch_once(&o,^{q=core_brush("logbook");});return q;}
#include "marks.h"
#include "../../../model/stocktab.h"
#include "../../../play/landmark/sign.h"
#include "../../../play/shells/keel.h"
#include "../../../play/lantern/goods.h"
#include "titlebar.h"
static const CGFloat DX=1626,DY=724,DR=150;                 // 圆心与半径
static void poly(const CGPoint *p,int n,Ink c){fill(c);CGContextBeginPath(cx);CGContextAddLines(cx,p,n);CGContextClosePath(cx);CGContextFillPath(cx);}
static void radial(CGFloat x,CGFloat y,CGFloat r0,CGFloat r1,Ink a,Ink b){CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGFloat v[8]={a.r,a.g,a.b,a.a,b.r,b.g,b.b,b.a},l[2]={0,1};CGGradientRef g=CGGradientCreateWithColorComponents(s,v,l,2);CGContextDrawRadialGradient(cx,g,CGPointMake(x,y),r0,CGPointMake(x,y),r1,0);CGGradientRelease(g);CGColorSpaceRelease(s);}
static void canvasSail(CGFloat a,CGFloat b){                 // 横帆俯视：帆桁在后，帆腹朝船头方向鼓出；b 帆腹深浅：全帆、半帆、停泊时收成一卷
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,DX,DY);CGContextRotateCTM(cx,a);CGFloat w=58;
    lift(3,6,.55);CGContextBeginPath(cx);CGContextMoveToPoint(cx,-w,0);CGContextAddCurveToPoint(cx,-w*.62,-b*1.25,w*.62,-b*1.25,w,0);CGContextAddCurveToPoint(cx,w*.5,-b*.28,-w*.5,-b*.28,-w,0);CGContextClosePath(cx);fill(HEX(0xefe3c8,1));CGContextFillPath(cx);CGContextSetShadowWithColor(cx,CGSizeZero,0,NULL);
    CGContextBeginPath(cx);CGContextMoveToPoint(cx,-w,0);CGContextAddCurveToPoint(cx,-w*.62,-b*1.25,w*.62,-b*1.25,w,0);CGContextAddCurveToPoint(cx,w*.5,-b*.28,-w*.5,-b*.28,-w,0);CGContextClosePath(cx);CGContextSaveGState(cx);CGContextClip(cx);ramp(CGRectMake(-w,-b,w*2,b),HEX(0xfffdf4,1),HEX(0xb59a6c,1),0);
    for(int k=-3;k<4;k++)rule(k*w/4,-b,k*w/4.6,2,HEX(0x8f7448,.45),1);CGContextRestoreGState(cx);
    box(CGRectMake(-w-5,-2.4,w*2+10,4.8),2.4,HEX(0x5a3517,1));rule(-w-4,-1.4,w+4,-1.4,HEX(0xc08d4e,.9),1);box(CGRectMake(-4.5,-4.5,9,9),4.5,HEX(0x7a4c22,1));rim(CGRectMake(-4.5,-4.5,9,9),4.5,HEX(0xd9a762,1),1.2);CGContextRestoreGState(cx);
}
enum{CX=1746,CY=904,CR=132};const float sv_dialAt[3]={CX,CY,CR};       // 罗经
static NSString *const HULLS[34]={@"小型汉萨式帆船",@"小型三角帆船",@"小型方形帆船",@"中型双桅三角帆船",@"大型三桅方帆宽身船",@"中型西班牙方形帆船",@"大型西班牙方形帆船",@"中型北海三桅方帆船",@"大型北海三桅方帆船",@"小型英国方形帆船",@"英国双桅三角帆船",@"中型大桅横方形帆船",@"中型大桅方形帆船",@"小型护航艇",@"护航舰",@"战列舰",@"北海多桅三角帆大船",@"北海三桅横方帆大船",@"北海三桅三角帆大船",@"北海多桅横方帆大船",@"小型桨帆并用船",@"中型桨帆并用船",@"大型桨帆并用船",@"巨型桨帆并用船",@"小型阿拉伯船",@"中型阿拉伯轻快船",@"巨型阿拉伯船",@"小型中国帆船",@"中国帆船",@"大型中国帆船",@"小型日本桨船",@"中型日本桨船",@"大型日本桨帆并用船",@"铁甲船"};   // 与原游戏的船型号一致
static NSString *hullSaid(int h){if(h<34)return HULLS[MAX(0,h)];const int k=MIN(h-100,KEEL_ALL-1);return k<1?HULLS[0]:@(k<=KEEL_KING?LEGEND[k].name:KEEL[k].name);}      // 船号叫什么：旧船和新船写船型，终极船写自己的名字
static NSString *hullPic(int h){return h<100?F(@"ship/%02d.png",h):F(@"legend/%s.webp",SHELL[MIN(h-100,KEEL_ALL-1)].mesh);}
static CGImageRef hullFloat(int h){const int k=MIN(h-100,KEEL_ALL-1);return art(k>KEEL_KING?F(@"legend/%s_float.webp",SHELL[k].mesh):F(@"float/%02d.webp",k>0?SHELL[k].type:h));}      // 浮在水上的侧影；终极船还没有自己的，用底船的
static SVPort port[SV_SPOTS];static int nPort;
// 此刻按多大的画布摆。航行和海战的界面各有各的画布，又会同时活着，所以按线程各记各的，谁要用谁先说一声
static _Thread_local double ox,oy;             // 画布比中间那块多出来的宽和高，海战和战报那几页还按它摆
static _Thread_local Screen scr={1920,1080,0,0,0,0,1,0,1920,1080};
void sv_ports(const SVPort *p,int n){nPort=MIN(n,SV_SPOTS);memcpy(port,p,nPort*sizeof *p);}
static int fingers(void){return scr.tap>0;}
static int byTouch(void){return hand_now()==HAND_TOUCH;}
static NSString *U(const char *s){return @(s);}
static NSString *nm(int act){return @(hand_word(act));}      // 键名都从输入层拿，触屏是空的
static int padded(void){return hand_now()==HAND_PAD;}
void sv_screen(const Screen *s){scr=*s;ox=MAX(0,s->w-1920);oy=MAX(0,s->h-1080);}
void sv_canvas(double w,double h){Screen s={w,h,0,0,0,0,1,0,w,h};sv_screen(&s);}
double sv_scale(void){return scr.ui;}
int sv_tight(void){return scr.ui>1.25;}
int sv_finger(void){return fingers();}
// 贴在同一个角上的几件是一组，按 1920×1080 设计，整组放大、整组挪到角上
enum{BL=EDGE_LEFT|EDGE_BOTTOM,TL=EDGE_LEFT|EDGE_TOP,BR=EDGE_RIGHT|EDGE_BOTTOM,TR_=EDGE_RIGHT|EDGE_TOP,BC=EDGE_BOTTOM,CC=0};
// 各件自己离边 44，够得上安全边距就不再另加
// 矮屏手机（横拿不到 420 点高，内测 某位玩家）：上头两块牌、罗盘各自再收一收，让出海面。能按的照旧不小于 44 点；大屏手机、平板、电脑都是 1。罗盘手按着转帆时放回原样
static _Atomic int dialGrip;void sv_dialHold(int on){atomic_store(&dialGrip,on);}
static int lowPhone(void){return scr.tap>0&&scr.w>1.7f*scr.h&&scr.h*44/scr.tap<420;}
static CGFloat uiOf(int e){return scr.ui*(!lowPhone()?1:e==BR?(atomic_load(&dialGrip)?1:.7):e==TL?.86:e==TR_?.9:1);}
static CGPoint corner(int e){
    Screen s=scr;s.ui=uiOf(e);if(e==BR&&screen_nook(&s,NULL)==BR){float r;screen_nook(&s,&r);s.right=s.left;s.bottom=MAX(s.bottom,r);}      // 孔在右下角（iPhone Duo 合着）：罗盘往上让，右沿和顶上那排齐
    float *m[4]={&s.left,&s.top,&s.right,&s.bottom};for(int i=0;i<4;i++)*m[i]=MAX(0,*m[i]-(i==1?36:44)*s.ui);
    ScreenBox b=screen_pin(&s,e,0,0,1920,1080);return CGPointMake(b.x,b.y);}
static CGRect seated(int e,CGRect r){CGPoint o=corner(e);CGFloat k=uiOf(e);return CGRectMake(o.x+r.origin.x*k,o.y+r.origin.y*k,r.size.width*k,r.size.height*k);}
static void pinned(int e,void(^draw)(void)){CGPoint o=corner(e);CGContextSaveGState(cx);CGContextTranslateCTM(cx,o.x,o.y);const CGFloat k=uiOf(e);CGContextScaleCTM(cx,k,k);draw();CGContextRestoreGState(cx);}
CGPoint sv_dial(double *r){CGPoint o=corner(BR);const CGFloat k=uiOf(BR);if(r)*r=CR*k;return CGPointMake(o.x+CX*k,o.y+CY*k);}
static NSString *at_(int p){return p>=0&&p<nPort?@(port[p].name):@"外海";}
static void signAt(int i,CGFloat x,CGFloat y,CGFloat k,int big,int mine){      // 海图上第 i 处的记号
    if(port[i].own)big=mine=1;
    if(port[i].kind==SPOT_CAMP)camp(x,y);else if(port[i].kind>SPOT_CAMP)sightSign(x,y,k*.95,port[i].kind);else{city(x,y,k,big,mine,0);if(*port[i].ruin)ruinSign(x+17*k+3,y-13*k,.55+.3*k);}
}

static int logLow;                                         // 电脑上开着船、没有事故小签：只有日志那么高一块，图不用开到港务页那么大
static int logUp;                                          // 开着船时，日志连着小海图在左上，用什么玩都一样；靠了港的港务页在左下
static CGFloat briefWide(void);
static CGFloat logRise(void){return scr.ui>1.25?882-36:764-36;}   // 两种日志都按左下角排的，整张往上提到和右上那排按钮顶端齐平
static const CGRect LOG={{44,764},{716,272}},MR={{66,786},{284,228}};    // 日志与它左边的海图
enum{TOOLX=1236};                                           // 右上角那排按钮占的地方从这儿起
// 船位是航海的人随时要看的，写大写深（内测 某位玩家）。压在小海图底边那条纸签上，各种屏一样
static NSString *tidy(NSString *s){return [s stringByReplacingOccurrencesOfString:@" " withString:@""];}
static CGRect mapAt(void){return sv_tight()?CGRectMake(60,898,briefWide()<470?168:lowPhone()?190:216,122):MR;}      // 手机上的小一号；偏方的小屏给按钮让地方，再窄一点
static CGFloat berthTall(const SVBerth *b){return (b->say[0]?440:392)-(b->home?76:0);}
static CGRect noteBox,noteTile;                             // 底下那张纸条：连落影占多大（贴底那一组的坐标）；画在多大一块上（画布坐标）。每画一回现量，见 sv_note
CGRect sv_frame(int k){
    switch(k){
    case SV_LOG:return logUp?seated(TL,scr.ui>1.25?CGRectMake(0,0,logLow?briefWide()+90:760,logLow?236:300):CGRectMake(0,0,820,logLow?352:420)):seated(BL,CGRectMake(0,440,820,640));
    case SV_MINI:return seated(TL,CGRectOffset(CGRectInset(mapAt(),-6,-6),0,-logRise()));
    case SV_SELF:{const CGRect a=mapAt();return seated(TL,CGRectMake(CGRectGetMidX(a)-34,CGRectGetMidY(a)-34-logRise(),68,68));}
    case SV_ROSE:return seated(BR,CGRectMake(CX-CR-40,CY-CR-40,(CR+40)*2,(CR+40)*2));
    case SV_WANT:case SV_SHIP:case SV_SAIL:case SV_BAND:return seated(BR,CGRectMake(CX-CR-20,CY-CR-20,(CR+20)*2,(CR+20)*2));
    case SV_WIND:return seated(BR,CGRectMake(CX-CR,CY-CR,CR*2,CR*2));
    case SV_NOTE:return noteTile;
    case SV_CUE:return CGRectMake(0,0,460*scr.ui,110*scr.ui);
    case SV_HAIL:case SV_BOAT:return CGRectMake(0,0,760*scr.ui,200*scr.ui);
    case SV_DOOR:case SV_DOOR+1:case SV_DOOR+2:case SV_DOOR+3:case SV_DOOR+4:case SV_DOOR+5:return CGRectMake(0,0,640*scr.ui,345*scr.ui);
    case SV_ROOM:case SV_DEED:case SV_RANK:case SV_VIEW:case SV_SAID:return CGRectMake(0,0,scr.w,scr.h);
    case SV_WORK:return seated(BC,CGRectMake(600,940,720,140));
    case SV_TOOLS:return seated(TR_,CGRectMake(TOOLX,0,1920-TOOLX,230));
    default:return CGRectMake(0,0,1920+ox,1080+oy);
    }
}
static CGFloat dusk;void sv_dusk(double v){dusk=v;}     // 天黑下来，纸面跟着暗一点、暖一点，像在灯下看。海面照黑；界面最多压一成五，字不压（内测 某位玩家：原来深夜压四成五，费眼）
static CGImageRef paint(CGRect r,double k,void(^draw)(void)) CF_RETURNS_RETAINED{
    int w=(int)ceil(r.size.width*k),h=(int)ceil(r.size.height*k);CGContextRef keep_=cx;CGColorSpaceRef s=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    cx=CGBitmapContextCreate(NULL,w,h,8,w*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);CGColorSpaceRelease(s);
    CGContextTranslateCTM(cx,0,h);CGContextScaleCTM(cx,k,-k);CGContextTranslateCTM(cx,-r.origin.x,-r.origin.y);CGContextSetShouldSmoothFonts(cx,false);
    @autoreleasepool{const CGFloat was=nightWash;const CGAffineTransform base=CGContextGetCTM(cx);const int from=nNight;nightWash=.18*dusk;draw();
        if(dusk>0){CGContextSetBlendMode(cx,kCGBlendModeSourceAtop);fill((Ink){NIGHT.r,NIGHT.g,NIGHT.b,nightWash});CGContextFillRect(cx,CGRectMake(-4000,-4000,9000,9000));CGContextSetBlendMode(cx,kCGBlendModeNormal);
            for(int i=from;i<nNight;i++){CGContextSaveGState(cx);CGContextConcatCTM(cx,CGAffineTransformConcat(nightInk[i].at,CGAffineTransformInvert(base)));CGContextSetTextMatrix(cx,CGAffineTransformMakeScale(1,-1));CGContextSetTextPosition(cx,nightInk[i].p.x,nightInk[i].p.y);CTLineDraw(nightInk[i].l,cx);CFRelease(nightInk[i].l);CGContextRestoreGState(cx);}}
        nNight=from;nightWash=was;}CGImageRef m=CGBitmapContextCreateImage(cx);CGContextRelease(cx);cx=keep_;return m;
}
static void shift(double x,double y,void(^draw)(void)){CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);draw();CGContextRestoreGState(cx);}


// ---------- 能点的地方 ----------
static SVHit roomHit[16],deedHit[4];static int nRoom,nDeed;
static SVHit logHit[12],noteHit[7],toolHit[9],menuHit[13],chartHit[340],reportHit;static int nLog,nNote,nTool,nMenu,nChart,nReport;
static SVHit press(CGRect r,unsigned short code,const char *key){SVHit h={r,code,"",-1};strlcpy(h.key,key,sizeof h.key);return h;}
static void moved(int e,SVHit *h,int n){for(int i=0;i<n;i++)h[i].r=seated(e,h[i].r);}
static _Atomic int chartTop;                               // 海图上能点的，前多少个是压在图上头的（标题、图边的字、右边那张纸）
static void publish(SVHit *to,int *count,const SVHit *h,int n){pthread_mutex_lock(&lbLock);memcpy(to,h,n*sizeof *h);*count=n;pthread_mutex_unlock(&lbLock);}
int sv_hits(int page,const SVHit **out){
    static SVHit show[340];int n=0;pthread_mutex_lock(&lbLock);
    if(page==1)memcpy(show,chartHit,(n=nChart)*sizeof *show);
    else if(page==5){if(nReport)show[n++]=reportHit;}
    else if(page==6)memcpy(show,roomHit,(n=nRoom)*sizeof *show);
    else if(page==7)memcpy(show,deedHit,(n=nDeed)*sizeof *show);
    else if(page==4)memcpy(show,menuHit,(n=nMenu)*sizeof *show);
    else if(page!=2){if(!page){memcpy(show,logHit,(n=nLog)*sizeof *show);memcpy(show+n,toolHit,nTool*sizeof *show);n+=nTool;}for(int i=0;i<nNote;i++)show[n++]=noteHit[i];}
    pthread_mutex_unlock(&lbLock);*out=show;return n;
}

// ---------- 纸与墨 ----------
#define RED HEX(0x9a2a1e,1)
#define UMBER HEX(0x5b3a1e,1)
static CGFloat wob(int k){return sin(k*2.17)*.5+sin(k*.83+1.3)*.35+sin(k*5.1+.4)*.35;}
static void deckle(CGRect r){                               // 手裁的毛边：四条边略有起伏，角上磨圆
    CGFloat x=r.origin.x,y=r.origin.y,w=r.size.width,h=r.size.height,e=11;int nx=MAX(2,w/e),ny=MAX(2,h/e),k=3;CGContextBeginPath(cx);CGContextMoveToPoint(cx,x+5,y+2);
    for(int i=1;i<nx;i++)CGContextAddLineToPoint(cx,x+w*i/nx,y+wob(k++));CGContextAddQuadCurveToPoint(cx,x+w,y,x+w-1,y+7);
    for(int i=1;i<ny;i++)CGContextAddLineToPoint(cx,x+w+wob(k++),y+h*i/ny);CGContextAddQuadCurveToPoint(cx,x+w,y+h,x+w-8,y+h-1);
    for(int i=nx-1;i>0;i--)CGContextAddLineToPoint(cx,x+w*i/nx,y+h+wob(k++));CGContextAddQuadCurveToPoint(cx,x,y+h,x+1,y+h-8);
    for(int i=ny-1;i>0;i--)CGContextAddLineToPoint(cx,x+wob(k++),y+h*i/ny);CGContextClosePath(cx);
}
static void folioRaw(CGRect r){                            // 一张纸：没有框，只有落影、旧色和一道细墨线
    CGContextSaveGState(cx);lift(10,26,.5);deckle(r);fill(HEX(0xe6d2a2,1));CGContextFillPath(cx);CGContextRestoreGState(cx);
    CGContextSaveGState(cx);deckle(r);CGContextClip(cx);CGFloat k=MAX(.94,MAX(r.size.width/1920,r.size.height/1080));image(paper(),CGRectMake(CGRectGetMaxX(r)-1920*k,r.origin.y,1920*k,1080*k));fill(HEX(0xeedcb0,.80));CGContextFillRect(cx,r);
    CGFloat e=MIN(60,r.size.height*.3);Ink a=HEX(0x9a6d3a,.30),b=HEX(0x9a6d3a,0);ramp(CGRectMake(r.origin.x,r.origin.y,e,r.size.height),a,b,1);ramp(CGRectMake(CGRectGetMaxX(r)-e,r.origin.y,e,r.size.height),b,a,1);ramp(CGRectMake(r.origin.x,r.origin.y,r.size.width,e*.6),a,b,0);ramp(CGRectMake(r.origin.x,CGRectGetMaxY(r)-e,r.size.width,e),b,a,0);CGContextRestoreGState(cx);
}
// 不变的东西只画一次留着，再要就原样贴：纸、提督的像、船影。按屏幕像素对齐着存，贴上去和现画的一样。tag 说清是什么，e 是四周最多糊出去几个像素
static void stay(NSString *tag,CGRect r,CGFloat e,void(^draw)(void)){
    const CGAffineTransform t=CGContextGetCTM(cx);if(t.b||t.c){draw();return;}
    const CGRect d=CGRectApplyAffineTransform(r,t);const CGFloat x=floor(d.origin.x),y=floor(d.origin.y);
    static NSCache *kept;if(!kept){kept=larder();kept.totalCostLimit=24<<20;}
    NSString *k=F(@"%@ %.4f %.4f %.3f %.3f %.3f %.3f",tag,t.a,t.d,d.origin.x-x,d.origin.y-y,r.size.width,r.size.height);id m=[kept objectForKey:k];
    if(!m){
        const int W=ceil(d.size.width)+1+2*e,H=ceil(d.size.height)+1+2*e;CGContextRef on=cx;CGColorSpaceRef q=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        cx=CGBitmapContextCreate(NULL,W,H,8,W*4,q,(CGBitmapInfo)kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);CGColorSpaceRelease(q);if(!cx){cx=on;lb_tidy();draw();return;}
        CGContextTranslateCTM(cx,e-x,e-y);CGContextConcatCTM(cx,t);CGContextSetShouldSmoothFonts(cx,false);draw();m=CFBridgingRelease(CGBitmapContextCreateImage(cx));CGContextRelease(cx);cx=on;if(!m){lb_tidy();draw();return;}[kept setObject:m forKey:k cost:(NSUInteger)W*H*4];
    }
    CGImageRef i=(__bridge CGImageRef)m;CGContextSaveGState(cx);CGContextConcatCTM(cx,CGAffineTransformInvert(t));CGContextSetInterpolationQuality(cx,kCGInterpolationNone);CGContextDrawImage(cx,CGRectMake(x-e,y-e,CGImageGetWidth(i),CGImageGetHeight(i)),i);CGContextRestoreGState(cx);
}
static void folio(CGRect r){stay(@"纸",r,64,^{folioRaw(r);});}
static void neat(CGRect r,CGFloat step){                    // 海图边框：一黑一白的分度条
    rim(CGRectInset(r,-6,-6),0,HEX(0x3b2414,.85),1.2);rim(CGRectInset(r,-1,-1),0,HEX(0x3b2414,.9),1);Ink d=HEX(0x3b2414,.82);CGFloat x=r.origin.x,y=r.origin.y,w=r.size.width,h=r.size.height;int nx=round(w/step),ny=round(h/step);
    for(int i=0;i<nx;i+=2)for(int s=0;s<2;s++){fill(d);CGContextFillRect(cx,CGRectMake(x+w*i/nx,s?y+h+2.4:y-4.8,w/nx,2.4));}
    for(int i=0;i<ny;i+=2)for(int s=0;s<2;s++){fill(d);CGContextFillRect(cx,CGRectMake(s?x+w+2.4:x-4.8,y+h*i/ny,2.4,h/ny));}
}
static void flourish(CGFloat x,CGFloat y,CGFloat w,Ink c){  // 粗细两道的收笔线，当中一颗菱花
    for(int s=-1;s<2;s+=2){CGContextBeginPath(cx);CGContextMoveToPoint(cx,x+s*10,y);CGContextAddCurveToPoint(cx,x+s*w*.2,y-3.2,x+s*w*.35,y-.6,x+s*w/2,y);CGContextAddCurveToPoint(cx,x+s*w*.35,y+.6,x+s*w*.2,y+3.2,x+s*10,y);fill(c);CGContextFillPath(cx);}
    CGPoint t[4]={{x,y-5},{x+5,y},{x,y+5},{x-5,y}};poly(t,4,c);
}
static int hotAt;void sv_hot(int v){hotAt=v;}                 // 指着哪一处：按键号 +1，港口号 +1001
static int hot(int code){return hotAt==code+1;}
static void ringPath(CGRect r,CGFloat q,CGFloat in,CGFloat dx,CGFloat dy){CGRect i=CGRectOffset(CGRectInset(r,in,in),dx,dy);CGPathRef p=CGPathCreateWithRoundedRect(i,MAX(1,q-in),MAX(1,q-in),NULL);CGContextAddPath(cx,p);CGPathRelease(p);}
static void groove(CGRect r,int on){                        // 能点的地方：纸面齐平，四周压一圈凹槽；指着时槽里填朱
    CGFloat q=7,c=5.2;Ink lit=HEX(0xfff8e2,.5),dark=HEX(0x3a2110,1);
    CGContextSaveGState(cx);CGContextBeginPath(cx);CGContextAddRect(cx,CGRectInset(r,-6,-6));ringPath(r,q,0,0,0);CGContextEOClip(cx);CGContextBeginPath(cx);ringPath(r,q,0,.8,1.1);ink(lit,1.4);CGContextStrokePath(cx);CGContextRestoreGState(cx);   // 外沿下边受光
    CGContextSaveGState(cx);CGContextBeginPath(cx);ringPath(r,q,0,0,0);ringPath(r,q,c,0,0);CGContextEOClip(cx);fill(on?HEX(0x9a2a1e,.82):HEX(0x6e441d,.55));CGContextFillRect(cx,r);
    CGContextBeginPath(cx);ringPath(r,q,0,.6,.9);ink(fade(dark,.8),3);CGContextStrokePath(cx);CGContextBeginPath(cx);ringPath(r,q,c,.5,.7);ink(fade(dark,.2),1.2);CGContextStrokePath(cx);CGContextBeginPath(cx);ringPath(r,q,0,-.7,-1);ink(HEX(0xffedc4,.42),2);CGContextStrokePath(cx);CGContextRestoreGState(cx);   // 槽里靠上、靠左的壁背光
    CGContextSaveGState(cx);CGContextBeginPath(cx);ringPath(r,q,c,0,0);CGContextClip(cx);CGContextBeginPath(cx);ringPath(r,q,c,.7,1);ink(fade(lit,.6),1.3);CGContextStrokePath(cx);CGContextRestoreGState(cx);   // 里面那块的上沿受光
}
static void leader(CGFloat x,CGFloat x2,CGFloat y){CGFloat d[2]={0,8};CGContextSaveGState(cx);CGContextSetLineCap(cx,kCGLineCapRound);CGContextSetLineDash(cx,0,d,2);if(x2>x)rule(x,y,x2,y,HEX(0x5b3a1e,.55),2);CGContextRestoreGState(cx);}   // 账目的点线
static void haloed(NSString *s,CGFloat x,CGFloat y,int f,CGFloat z,Ink c,int al){    // 直接写在海天上的字：浅字、四周一层柔暗
    CGContextSaveGState(cx);lift(0,9,.85);text(s,x,y,f,z,c,al);lift(0,4,.8);text(s,x,y,f,z,c,al);CGContextRestoreGState(cx);
}

// ---------- 航海日志 ----------
static CGFloat store(CGFloat x,CGFloat y,NSString *k,NSString *v,NSString *u,int bad){   // 淡水 100 天
    CGFloat a=x;a+=text(k,a,y,KAI,20,bad>1?RED:SEPIA,L_)+6;a+=text(v,a,y+1,NUM,24,bad?RED:INK,L_)+3;if(u.length)a+=text(u,a,y,KAI,18,bad?RED:SEPIA,L_);return a;
}
// 只写要紧的四样，不够了才变红并说缺多少：水手 204　缺 103。每样之间至少空 15，“缺”挨着水手，空得小一点。排不下先让掉精神（很疲倦的先缩成两个字），再不行整行收小；缺人比精神要紧
static void stores(const SVSea *p,CGFloat x,CGFloat x2,CGFloat y){
    enum{AIR=15,NEAR_=11};const int lacks=p->need>p->crew,worn=p->tired>=50;struct{NSString *k,*v,*u;int bad;}T[4]={{@"水",F(@"%d",p->water),@"天",p->water<=5},{@"粮",F(@"%d",p->food),@"天",p->food<=5},{@"水手",F(@"%d",p->crew),@"",lacks},{@"缺",F(@"%d",p->need-p->crew),@"",2}};
    CGFloat w=lacks?NEAR_:0;for(int i=0;i<3+lacks;i++)w+=widthOf(T[i].k,KAI,20)+6+widthOf(T[i].v,NUM,24)+(T[i].u.length?3+widthOf(T[i].u,KAI,18):0);
    NSString *const say[3]={p->tired<20?@"精神好":worn?@"很疲倦":@"有些累",worn?@"疲倦":nil,nil},*mood=nil;CGFloat all=w+2*AIR;for(int k=0;k<2&&!mood;k++)if(say[k]&&w+3*AIR+widthOf(say[k],KAI,20)<=x2-x)mood=say[k],all=w+widthOf(mood,KAI,20);
    const CGFloat z=mood?1:MIN(1,(x2-x)/all),g=mood?(x2-x-all)/3:MAX(AIR,(x2-x-w)/2);
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGContextScaleCTM(cx,z,z);CGFloat a=0;for(int i=0;i<3+lacks;i++)a=store(a,0,T[i].k,T[i].v,T[i].u,T[i].bad)+(i==2?NEAR_-3:T[i].u.length?g:g-3);CGContextRestoreGState(cx);
    if(mood)text(mood,x2,y,KAI,20,worn?RED:SEPIA,R_);
}
static NSString *const WINDS[6]={@"顺风",@"侧顺风",@"横风",@"侧逆风",@"逆风",@"无风"};
// day 从开局那天数起，头一天是 1；原版一年 365 天，开局是 1 月 1 日
static NSString *dateSaid(int day){static const int M[12]={31,28,31,30,31,30,31,31,30,31,30,31};int d=MAX(0,day-1)%365,m=0;while(d>=M[m])d-=M[m++];return F(DATE_SAY,MAX(0,day-1)/365+1,m+1,d+1);}      // 写法见 app/date.h
// 时辰照天上的太阳说。日历和天色是两只钟：一天只有两三秒，天色转一圈两分钟，所以日子跳得快、钟点走得慢
static NSString *hourSaid(int h){return F(@"%@ %d 点",h<5?@"凌晨":h<8?@"清晨":h<12?@"上午":h<13?@"中午":h<18?@"下午":h<19?@"傍晚":@"晚上",h>12?h-12:h);}
static NSString *whenSaid(const SVSea *p){return [F(@"%@　%@",dateSaid(p->day),hourSaid(p->hour)) stringByReplacingOccurrencesOfString:@" " withString:@""];}
static NSString *lost_(int why){return why==2?@"测量术不到 200":@"没有测量员";}      // 写不出经纬度的缘故
static NSString *aim_(const SVSea *p){return p->to>=0?at_(p->to):!p->pin?nil:p->lost?@"图上一处":tidy(geo(p->px*16,p->py*16));}      // 往哪儿去：一座港，或者图上随手点的一处
static NSString *way(const SVSea *p){NSString *t=aim_(p);return !t?@"自由航行":p->to>=0?F(@"%@ → %@",at_(p->from),t):F(@"往 %@",t);}
static CGFloat speed(const SVSea *p,CGFloat x,CGFloat y,CGFloat s,int named){      // 航速 18 节；返回写到哪
    const CGFloat a=named?x+text(@"航速",x,y-1,KAI,s*.75,SEPIA,L_)+s*.26:x,b=a+text(F(@"%d",p->knots),a,y,NUM,s,INK,L_)+4*s/27;return b+text(@"节",b,y-1,KAI,s*.75,SEPIA,L_);
}
static CGFloat speedWide(CGFloat s,int named){return (named?widthOf(@"航速",KAI,s*.75)+s*.26:0)+widthOf(@"28",NUM,s)+4*s/27+widthOf(@"节",KAI,s*.75);}
static NSString *canvas(const SVSea *p){return p->set>=99?@"满帆":p->set<=0?@"帆已收起":F(@"帆 %d%%",p->set);}
// 左上的日志最宽 640；方一点的屏幕上让开右上那排按钮，窄了就只留水和粮
static CGFloat briefWide(void){return MIN(lowPhone()?590:640,(corner(TR_).x+TOOLX*uiOf(TR_)-corner(TL).x)/uiOf(TL)-44-4);}
static int drawBrief(const SVSea *p,SVHit *h){              // 小屏的日志：去哪、风和船速、水粮；船位在小海图上（drawMini）。点它摊开海图，其余的都在海图页上
    const CGRect r=CGRectMake(44,882,briefWide(),154),map=mapAt();CGFloat x=CGRectGetMaxX(map)+26,x2=CGRectGetMaxX(r)-22,y=882;folio(r);groove(CGRectInset(map,-10,-10),hot(46));
    const int slim=x2-x<330;CGFloat d=slim?-14:MAX(text(dateSaid(p->day),x2,y+28,KAI,lowPhone()?20.4:18.5,UMBER,R_),text(hourSaid(p->hour),x2,y+52,KAI,lowPhone()?20.4:18.5,UMBER,R_));fit(p->to<0&&p->pin?@"往方位标":slim&&aim_(p)?F(@"往 %@",aim_(p)):way(p),x-2,y+47,BRUSH,slim?31:36,INK,L_,x2-x-d-14);rule(x,y+62,x2,y+62,HEX(0x5b3a1e,.45),1.1);
    // 这一行按最长的字留地方，免得风一转、船一快就有字忽隐忽现。最窄的屏整行收小，不伸出纸外
    // 船速写明是“航速”、排在头里，和风隔开：原来“侧逆风 18 节”，看着像风速（作者 2026-12-27）
    const CGFloat sail=sv_finger()?0:widthOf(@"帆 100%",KAI,21)+16;
    const CGFloat big=slim?25:29,gap=slim?9:18,wind=gap+widthOf(@"侧逆风",BRUSH,big);const int named=(x2+8-x)/(speedWide(big-2,1)+wind)>.8;      // 最窄的屏挤不下“航速”两个字，船速仍排在头里
    const CGFloat most=speedWide(big-2,named)+wind,z=MIN(1,(x2+8-x)/most);
    text(WINDS[p->wind],speed(p,x,y+98,(big-2)*z,named)+gap*z,y+98,BRUSH,big*z,p->wind==4?RED:INK,L_);if(!sv_finger())text(canvas(p),x2,y+97,KAI,21,UMBER,R_);
    if(!slim&&p->to<0&&p->pin&&!p->lost){const CGFloat f=20,room=x2-x-sail-most-14,all=widthOf(@"南纬88°　西经188°",KAI,f);text(aim_(p),x2-sail,y+97,KAI,f*MIN(1,room/all),RED,R_);}      // 随手点的那处在哪；最窄的屏写不下，点开海图看
    if(!slim)stores(p,x,x2,y+134);else{int low=MIN(p->water,p->food);store(x,y+134,@"水粮",F(@"%d",low),@"天",low<=5);NSString *d=dateSaid(p->day);const CGFloat from=x+widthOf(@"水粮",KAI,21)+widthOf(F(@"%d",low),NUM,27)+widthOf(@"天",KAI,21)+26;if(widthOf(d,KAI,13)>x2+8-from)d=[d substringFromIndex:[d rangeOfString:@"年"].location+1];if(widthOf(d,KAI,13)<=x2+8-from)fit(d,x2+8,y+133,KAI,18,UMBER,R_,x2+8-from);}h[0]=press(r,46,"m");return 1;
}
static int drawOmen(const SVSea *p,SVHit *h){              // 正闹着什么：一张小签贴着日志，一直在；点它问该怎么办
    if(!*p->omen)return 0;NSString *s=@(p->omen),*k=nm(ACT_OMEN),*t=@"怎么办";const CGFloat w=widthOf(s,BRUSH,31),v=widthOf(t,KAI,21),e=k.length?widthOf(k,NUM,19)+10:0;CGRect r=CGRectMake(44,1046,w+v+e+72,56);
    folio(r);text(s,r.origin.x+22,r.origin.y+39,BRUSH,31,RED,L_);const CGRect g=CGRectMake(r.origin.x+w+36,r.origin.y+8,v+e+24,40);groove(g,hot(34));if(e)text(k,g.origin.x+12,g.origin.y+27,NUM,19,HEX(0x8a6030,1),L_);text(t,g.origin.x+12+e,g.origin.y+28,KAI,21,hot(34)?RED:UMBER,L_);
    *h=press(CGRectInset(r,-8,sv_finger()?-13:0),34,"i");return 1;
}
static int drawLog(const SVSea *p,SVHit *h){
    if(sv_tight()){const int k=drawOmen(p,h);return k+drawBrief(p,h+k);}
    int n=drawOmen(p,h);folio(LOG);groove(CGRectInset(MR,-14,-14),hot(46));h[n++]=press(CGRectInset(MR,-6,-6),46,"m");
    CGFloat x=378,x2=734,y=788;int bar_=p->automatic&&p->all>=0;
    fit(way(p),x-2,y+36,BRUSH,42,INK,L_,x2-x+4);
    fit(whenSaid(p),x,y+70,KAI,21,UMBER,L_,x2-x);
    rule(x,y+90,x2,y+90,HEX(0x5b3a1e,.55),1.1);if(bar_){CGFloat e=x+(x2-x)*p->sailed/MAX(.01,p->sailed+p->all);rule(x,y+90,e,y+90,INK,2.6);CGPoint t[4]={{e,y+83},{e+7,y+90},{e,y+97},{e-7,y+90}};poly(t,4,RED);}
    static NSString *const O[3]={@"近岸",@"沿岸",@"外海"};
    NSString *leg=p->automatic?p->legs>1?F(@"第 %d/%d 段　下一站 %@",p->leg,p->legs,at_(p->via)):F(@"直达　%@",O[p->off]):F(@"%@%@　%@",aim_(p)?@"方位标 ":@"上一港 ",aim_(p)?:at_(p->from),O[p->off]);
    CGFloat r=p->automatic?text(p->all>=0?F(@"还剩 %.1f 格",p->all):F(@"本段还剩 %.1f 格",p->left),x2,y+124,KAI,21,UMBER,R_):0;if(!p->automatic&&p->resume){NSString *key=byTouch()?@"":nm(ACT_RESUME);const CGFloat kw=key.length?widthOf(key,NUM,17)+8:0,w=widthOf(@"续航",BRUSH,24)+kw;CGRect g=CGRectMake(x2-w-24,y+100,w+24,36);if(kw)text(key,x2-w-12,y+124,NUM,17,HEX(0x8a6030,1),L_);text(@"续航",x2-w-12+kw,y+126,BRUSH,24,RED,L_);groove(g,hot(45));h[n++]=press(g,45,"n");r=w+24;}fit(leg,x,y+124,KAI,21,UMBER,L_,x2-x-r-14);
    text(WINDS[p->wind],speed(p,x,y+164,27,1)+24,y+164,BRUSH,29,p->wind==4?RED:INK,L_);if(!sv_finger())text(canvas(p),x2,y+163,KAI,21,UMBER,R_);      // 触屏上帆是自动的，不提
   
    rule(x,y+184,x2,y+184,HEX(0x5b3a1e,.28),1);stores(p,x,x2,y+215);h[n++]=press(LOG,0,"");return n;
}
// ---------- 港务页：一本账，点哪行办哪件事 ----------
static void entry(CGRect r,NSString *s,NSString *note,const char *key,int st){   // st：0 平常 1 指着 2 不能办
    CGFloat y=r.origin.y+38,x=r.origin.x,x2=CGRectGetMaxX(r);Ink c=st==2?HEX(0x7a5937,.55):st?RED:INK;CGFloat w=text(s,x+34,y,BRUSH,33,c,L_);
    if(st==1){CGPoint t[4]={{x+14,y-18},{x+21,y-11},{x+14,y-4},{x+7,y-11}};poly(t,4,RED);}else if(st==0&&key[0])text(@(key),x+14,y-3,NUM,17,HEX(0x7a5937,.8),C_);
    if(st!=2)groove(CGRectMake(x-9,r.origin.y+2,r.size.width+21,52),st);if(note.length)text(note,x2,y-1,KAI,21,st==1?RED:st==2?HEX(0x7a5937,.6):UMBER,R_);
}
static int drawBerth(const SVSea *p,const SVBerth *b,SVHit *h){
    static NSString *const STAGE[6]={@"",@"荒滩",@"渔村",@"集镇",@"港城",@"名城"};int n=0;CGFloat H=berthTall(b),x=78,x2=580;CGRect r=CGRectMake(44,1036-H,570,H);folio(r);rim(CGRectInset(r,13,13),0,HEX(0x5b3a1e,.42),1);CGFloat y=r.origin.y;
    fit(b->home&&*b->name?@(b->name):at_(b->port),x,y+82,BRUSH,66,INK,L_,300);fit(whenSaid(p),x2,y+58,KAI,21,UMBER,R_,x2-x-320);text(b->home?F(@"大本营　%@",STAGE[b->home]):b->supply?@"补给站":geo(p->x*16,p->y*16),x2,y+84,KAI,19,SEPIA,R_);flourish((x+x2)/2,y+110,x2-x,HEX(0x5b3a1e,.8));y+=122;
    if(*b->say){fit(@(b->say),x+2,y+34,KAI,24,UMBER,L_,x2-x);y+=48;}
    if(b->home){CGFloat a=x+2;a+=text(@"发展度 ",a,y+32,KAI,24,SEPIA,L_);a+=text(num(b->dev),a,y+33,NUM,27,INK,L_)+36;a+=text(@"武装度 ",a,y+32,KAI,24,SEPIA,L_);text(num(b->arms),a,y+33,NUM,27,INK,L_);y+=48;}      // 别的城进了广场牌子上就写着这两个数，自己家没有广场，写在这页
    CGRect e=CGRectMake(x-4,y,x2-x+4,56);
    #define ROW(S,N,K,C,CODE,OK) {entry(e,S,N,K,!(OK)?2:hot(CODE));if(OK)h[n++]=press(CGRectMake(e.origin.x-9,e.origin.y+2,e.size.width+21,52),CODE,C);e.origin.y+=62;}
    if(b->plot)ROW(@"看看这片岸",@"可以买下来做大本营",hand_word(ACT_TOWN),"p",35,1)else if(!b->home)ROW(b->lamp?@"上岸":@"进城",b->lamp?@"岸上亮着一盏灯":b->town?b->gold<0?@"试玩档，不留进度":F(@"身上 %@ 金币",num(b->gold)):b->supply?@"补给站没有城镇":@"没有这座城的档",hand_word(ACT_TOWN),"p",35,b->town)
    if(b->home){e.size.width=(e.size.width-68)/3;const CGFloat left=e.origin.x,line=e.origin.y,by=e.size.width+34;ROW(@"大本营",@"",hand_word(ACT_TOWN),"p",35,1)e.origin=CGPointMake(left+by,line);ROW(@"海图",@"",hand_word(ACT_CHART),"m",46,1)e.origin=CGPointMake(left+2*by,line);ROW(@"起锚",@"",hand_word(ACT_CAST),"\r",36,1)}      // 大本营这页矮一截，城露出来
    else{ROW(@"摊开海图",@"选下一个港",hand_word(ACT_CHART),"m",46,1)ROW(@"起锚出港",@"亲自掌舵",hand_word(ACT_CAST),"\r",36,1)}
    y=r.origin.y+H-62;rule(x,y,x2,y,HEX(0x5b3a1e,.35),1);stores(p,x+2,x2,y+32);h[n++]=press(r,0,"");return n;
}
CGImageRef sv_log(const SVSea *s,const SVBerth *b,double k){__block SVHit h[12];__block int n=0;SVHit *to=h;logUp=!b;logLow=!b&&!*s->omen;
    if(logUp){CGImageRef m=paint(sv_frame(SV_LOG),k,^{pinned(TL,^{shift(0,-logRise(),^{n=drawLog(s,to);});});});for(int i=0;i<n;i++)h[i].r.origin.y-=logRise();moved(TL,h,n);publish(logHit,&nLog,h,n);return m;}
    CGImageRef m=paint(sv_frame(SV_LOG),k,^{pinned(BL,^{n=drawBerth(s,b,to);});});moved(BL,h,n);publish(logHit,&nLog,h,n);return m;}

// ---------- 日志左边的海图 ----------
static void hull_(CGFloat bow,CGFloat wide,CGFloat stern,CGFloat end){      // 船头朝上：头尖尾平，船尾还收一点，一眼分得出哪头是头
    CGContextBeginPath(cx);CGContextMoveToPoint(cx,0,-bow);CGContextAddCurveToPoint(cx,wide*.36,-bow*.70,wide,-bow*.36,wide,end*.16);CGContextAddQuadCurveToPoint(cx,wide,end*.62,stern,end);CGContextAddLineToPoint(cx,-stern,end);
    CGContextAddQuadCurveToPoint(cx,-wide,end*.62,-wide,end*.12);CGContextAddCurveToPoint(cx,-wide,-bow*.36,-wide*.36,-bow*.70,0,-bow);CGContextClosePath(cx);
}
static void drawSelf(CGFloat x0,CGFloat y0,CGFloat a){       // 海图当中自己的船：和“自家船队”一个颜色（TIE_INK[1]），个头最大，船头伸着一根斜桅
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,x0,y0);CGContextRotateCTM(cx,a);CGContextSetLineJoin(cx,kCGLineJoinRound);CGContextSetLineCap(cx,kCGLineCapRound);
    for(int k=0;k<2;k++){const CGFloat w=6.5+3*k,b=20+4.8*k;CGContextBeginPath(cx);CGContextMoveToPoint(cx,-w,b+2.6);CGContextAddQuadCurveToPoint(cx,0,b-3,w,b+2.6);ink(HEX(0xffefc4,.95-.3*k),2.1);CGContextStrokePath(cx);}      // 船尾拖着几道浪，看得出是在水上
    for(int k=0;k<2;k++)rule(0,-28,0,-17,HEX(k?0x24150b:0xffefc4,1),k?2.2:5.4);
    hull_(21.5,9.2,5.6,14);CGPathRef p=CGContextCopyPath(cx);ink(HEX(0x24150b,.75),7);CGContextStrokePath(cx);CGContextAddPath(cx,p);ink(HEX(0xffefc4,1),4.8);CGContextStrokePath(cx);CGContextAddPath(cx,p);CGPathRelease(p);fill(HEX(TIE_INK[1],1));CGContextFillPath(cx);
    CGContextBeginPath(cx);CGContextMoveToPoint(cx,-4.6,-1.6);CGContextAddLineToPoint(cx,0,-9.4);CGContextAddLineToPoint(cx,4.6,-1.6);ink(HEX(0xffefc4,1),2.6);CGContextStrokePath(cx);CGContextRestoreGState(cx);      // 甲板上一个指着船头的尖角
}
// 附近的船队：颜色是和我们的关系，同势力图（TIE_INK）；船头朝她走的那边。会打过来的两样（交战、海盗）是后头带豁口的箭头，看不出颜色也认得。出了这一小块的，贴着边画个尖角指过去
static void drawNear(CGFloat x,CGFloat y,CGFloat a,int tie,int off){
    const CGFloat z=sv_tight()?1.12:1;const int foe=tie==0||tie==7;const Ink rim=HEX(tie==7?0xfff1cc:0x24150b,1);CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGContextRotateCTM(cx,a);CGContextScaleCTM(cx,z,z);
    if(foe||off){const CGFloat w=off?7.4:11,b=off?8.5:12.5;CGContextBeginPath(cx);CGContextMoveToPoint(cx,0,off?-15:-18);CGContextAddLineToPoint(cx,w,b);if(foe)CGContextAddLineToPoint(cx,0,off?1.5:5.5);CGContextAddLineToPoint(cx,-w,b);CGContextClosePath(cx);}else hull_(19,7.8,4.6,11.5);
    CGPathRef p=CGContextCopyPath(cx);CGContextSetLineJoin(cx,kCGLineJoinRound);ink(rim,4.4);CGContextStrokePath(cx);CGContextAddPath(cx,p);CGPathRelease(p);fill(HEX(TIE_INK[tie&7],1));CGContextFillPath(cx);CGContextRestoreGState(cx);
}
static void line_(CGFloat x,CGFloat y,const CGFloat (*p)[2],int n,CGFloat z){CGContextBeginPath(cx);CGContextMoveToPoint(cx,x+p[0][0]*z,y+p[0][1]*z);for(int i=1;i<n;i++)CGContextAddLineToPoint(cx,x+p[i][0]*z,y+p[i][1]*z);}
static void drawMark(const SVMark *m){                        // 和大海图同一路笔法，小了，笔画也少：缩到手机上还认得出
    const CGFloat x=m->x,y=m->y,z=m->size;const Ink dark=HEX(0x46290f,.78);
    if(m->kind==SM_PEAK||m->kind==SM_HILL){
        const CGFloat s=m->kind==SM_PEAK?z*13:z*9.5,p[5][2]={{-1,.5},{-.4,-.3},{-.05,-.85},{.4,-.2},{1,.5}},q[4][2]={{-.05,-.85},{.4,-.2},{1,.5},{.2,.5}},low[5][2]={{-1,.4},{-.5,-.12},{0,-.34},{.5,-.12},{1,.4}},side[4][2]={{0,-.34},{.5,-.12},{1,.4},{.25,.4}};const int hill=m->kind==SM_HILL;
        line_(x,y,hill?low:p,5,s);fill(HEX(0xe6d2a2,1));CGContextFillPath(cx);line_(x,y,hill?side:q,4,s);fill(HEX(0x96703e,.6));CGContextFillPath(cx);
        line_(x,y,hill?low:p,5,s);CGContextSetLineJoin(cx,kCGLineJoinRound);ink(dark,1.7);CGContextStrokePath(cx);
    }else if(m->kind==SM_TREE)for(int k=0;k<2;k++){
        const CGFloat a=x+(k?6.5:-4)*z,b=y+(k?2.5:-1)*z,r=4.6*z;rule(a,b,a,b+7*z,dark,1.5);const CGRect o=CGRectMake(a-r,b-r*1.25,r*2,r*2.2);fill(HEX(0xb49a62,1));CGContextFillEllipseInRect(cx,o);ink(dark,1.4);CGContextStrokeEllipseInRect(cx,o);
    }else if(m->kind==SM_SAND)for(int k=0;k<5;k++){const CGFloat t=(k-2)/2.,a=x+t*9*z,b=y-(1-t*t)*3.4*z;fill(HEX(0x7c5429,.7));CGContextFillEllipseInRect(cx,CGRectMake(a-1.1,b-1.1,2.2,2.2));}
    else{                                                     // 外海：两道短浪
        ink(HEX(0x5a3a1c,.42),1.5);for(int k=0;k<2;k++){const CGFloat a=x+(k?5:-3)*z,b=y+(k?6:0)*z,r=5.5*z;CGContextBeginPath(cx);CGContextMoveToPoint(cx,a-2*r,b);CGContextAddQuadCurveToPoint(cx,a-r,b-r*.85,a,b);CGContextAddQuadCurveToPoint(cx,a+r,b-r*.85,a+2*r,b);CGContextStrokePath(cx);}
    }
}
CGImageRef sv_terrain(CGImageRef coast,const SVMark *m,int n){const CGRect r=CGRectMake(0,0,CGImageGetWidth(coast),CGImageGetHeight(coast));const CGFloat was=dusk;dusk=0;CGImageRef o=paint(r,1,^{image(coast,r);for(int i=0;i<n;i++)drawMark(m+i);});dusk=was;return o;}      // 天色由小海图那一遍去压，这里不压
static void drawMini(const SVMini *m,CGImageRef coast,CGRect at){
    CGRect in=mapAt();CGFloat x0=CGRectGetMidX(in),y0=CGRectGetMidY(in);CGContextSaveGState(cx);CGContextClipToRect(cx,in);fill(HEX(0xac8b63,1));CGContextFillRect(cx,in);if(coast)image(coast,CGRectOffset(at,x0,y0));
    double deg=2/.009/16*m->step;                          // 每两度一条经纬线，外海上也看得出在走
    for(int k=-3;k<4;k++){double u=(k-(m->x*16-20000)*.009/2+floor((m->x*16-20000)*.009/2))*deg,v=(k-(m->y*16-10000)*.009/2+floor((m->y*16-10000)*.009/2))*deg;rule(x0+u,in.origin.y,x0+u,CGRectGetMaxY(in),HEX(0x4a2e14,.22),1);rule(in.origin.x,y0+v,CGRectGetMaxX(in),y0+v,HEX(0x4a2e14,.22),1);}
    CGPoint q[SV_PATH+1];q[0]=CGPointMake(x0,y0);int n=1;for(int i=0;i<m->track;i++){CGFloat dx=remainder(m->px[i]-m->x,2500)*m->step,dy=(m->py[i]-m->y)*m->step;q[n++]=CGPointMake(x0+dx,y0+dy);if(hypot(dx,dy)>900)break;}
    if(n>1)for(int s=0;s<2;s++){CGContextBeginPath(cx);CGContextAddLines(cx,q,n);CGContextSetLineJoin(cx,kCGLineJoinRound);CGFloat d[2]={9,6};if(s)CGContextSetLineDash(cx,0,d,2);ink(s?RED:HEX(0xffefc4,.6),s?2.2:4.5);CGContextStrokePath(cx);CGContextSetLineDash(cx,0,NULL,0);}
    if(m->pin&&n>1){const CGPoint e=q[n-1],t[4]={{e.x,e.y-8},{e.x+8,e.y},{e.x,e.y+8},{e.x-8,e.y}};poly(t,4,RED);}
    CGRect ship=CGRectMake(x0-19,y0-23,38,46);
    const CGFloat th=sv_tight()?31:36;const CGRect tell=CGRectMake(in.origin.x,CGRectGetMaxY(in)-th,in.size.width,th);const int telling=!m->lost||!sv_tight();      // 底边那条船位。手机上测不出船位就不占这块
    CGRect said[48];int nSaid=0;                            // 写过名字的地方，后来的让开；要去的那处先写
    CGPoint sail[3];CGFloat point[3];int gone[3];if(telling)said[nSaid++]=tell;           // 船队先占好地方，港名让着它们；两支贴在一起就各让半步，也不压着自己的船
    for(int j=0;j<m->near;j++){
        CGFloat dx=remainder(m->nx[j]-m->x,2500)*m->step,dy=(m->ny[j]-m->y)*m->step;CGRect r=CGRectInset(in,15,15);gone[j]=!CGRectContainsPoint(r,CGPointMake(x0+dx,y0+dy));if(telling)r.size.height-=th;      // 图里头、叫经纬度那条挡住的，往上让一让，不算出了图
        if(gone[j]){const CGFloat k=MIN(fabs(dx)>1?r.size.width/2/fabs(dx):1e9,fabs(dy)>1?r.size.height/2/fabs(dy):1e9);dx*=k;dy*=k;}
        point[j]=gone[j]?atan2(dx,-dy):m->na[j]>8?0:m->na[j];CGPoint q={x0+dx,y0+dy};
        for(int g=-1;g<j;g++){const CGPoint o=g<0?CGPointMake(x0,y0):sail[g];const CGFloat near=g<0?38:29,d=hypot(q.x-o.x,q.y-o.y);if(d<near){const CGFloat ux=d>.5?(q.x-o.x)/d:1,uy=d>.5?(q.y-o.y)/d:0;q.x=o.x+ux*near;q.y=o.y+uy*near;}}
        q.x=MAX(CGRectGetMinX(r),MIN(CGRectGetMaxX(r),q.x));q.y=MAX(CGRectGetMinY(r),MIN(CGRectGetMaxY(r),q.y));sail[j]=q;said[nSaid++]=CGRectMake(q.x-13,q.y-15,26,30);
    }
    for(int pass=0;pass<3;pass++)for(int j=0;j<nPort;j++)if(port[j].kind>=0&&(!pass||(j==m->via)==(pass==1))){
        CGFloat x=x0+remainder(port[j].x-m->x,2500)*m->step,y=y0+(port[j].y-m->y)*m->step;if(!CGRectContainsPoint(CGRectInset(in,6,8),CGPointMake(x,y)))continue;
        if(!pass){signAt(j,x,y,.75,0,j==m->via);continue;}if(port[j].kind>SPOT_CAMP&&j!=m->via)continue;      // 小图上名胜只画记号，正往那儿去才写名字
        // 港名写在港和船都压不着的地方：右边、左边、下面、上面，挑头一个放得下的
        NSString *s=at_(j);const CGFloat w=widthOf(s,KAI,19);CGFloat a=x+19;const CGRect icon=CGRectMake(x-17,y-15,34,30);const int by_=fabs(y-y0)<34&&fabs(x-x0)<w+40;
        const CGPoint to[6]={{x+19,y},{by_?MAX(x+19,x0+25):x+19,y},{x-19-w,y},{by_?MIN(x-19,x0-25)-w:x-19-w,y},{x-w/2,(by_?MAX(y,y0):y)+31},{x-w/2,(by_?MIN(y,y0):y)-31}};
        int fits=0;for(int i=0;i<6;i++){const CGRect q=CGRectMake(to[i].x,to[i].y-12,w,22);if(!CGRectContainsRect(CGRectInset(in,4,2),q)||CGRectIntersectsRect(ship,q)||CGRectIntersectsRect(icon,q))continue;int over=0;for(int g=CHART_SITES;g<nPort&&!over;g++)over=g!=j&&port[g].kind>SPOT_CAMP&&CGRectIntersectsRect(CGRectMake(x0+remainder(port[g].x-m->x,2500)*m->step-14,y0+(port[g].y-m->y)*m->step-16,28,24),q);for(int g=0;g<nSaid&&!over;g++)over=CGRectIntersectsRect(said[g],q);if(over)continue;if(nSaid<48)said[nSaid++]=q;a=to[i].x;y=to[i].y;fits=1;break;}
        if(!fits){const CGRect q=CGRectMake(a,y-12,w,22);int hit=0;for(int g=0;g<nSaid;g++)hit|=CGRectIntersectsRect(said[g],q);if(hit)continue;if(nSaid<48)said[nSaid++]=q;}      // 都放不下：压着别的名字就不写
        CGContextSaveGState(cx);CGContextSetShadowWithColor(cx,CGSizeZero,4,(__bridge CGColorRef)(id)CFBridgingRelease(CGColorCreateSRGB(1,.95,.8,1)));for(int t=0;t<3;t++)text(s,a,y+6,KAI,19,j==m->via?RED:INK,L_);CGContextRestoreGState(cx);}
    for(int j=0;j<m->omens;j++){CGRect o=CGRectMake(x0+remainder(m->ox[j]-m->x,2500)*m->step-5,y0+(m->oy[j]-m->y)*m->step-5,10,10);ink(RED,2.2);CGContextStrokeEllipseInRect(cx,o);fill(RED);CGContextFillEllipseInRect(cx,CGRectInset(o,3.6,3.6));}   // 漩涡、暗礁这些要绕开的：画圈
    for(int j=0;j<m->foes;j++){CGFloat x=x0+remainder(m->fx[j]-m->x,2500)*m->step,y=y0+(m->fy[j]-m->y)*m->step;for(int s=-1;s<2;s+=2)rule(x-6,y-6*s,x+6,y+6*s,RED,2.6);
        if(!j){NSString *s=m->fled==1?@"撤走的敌船":m->fled==2?@"白鲸":@"敌船";{const CGFloat w=widthOf(s,KAI,19),left=x+14+w>CGRectGetMaxX(in)-6?x-14-w:x+14;CGContextSaveGState(cx);CGContextSetShadowWithColor(cx,CGSizeZero,4,(__bridge CGColorRef)(id)CFBridgingRelease(CGColorCreateSRGB(1,.95,.8,1)));for(int t=0;t<3;t++)text(s,left,y+30,KAI,19,RED,L_);CGContextRestoreGState(cx);}}}   // 没登记在附近的敌船、残船、白鲸：打叉，写明是什么
    if(m->near>1&&m->lead){const CGPoint o=sail[m->lead-1];const CGRect r=CGRectMake(o.x-20,o.y-20,40,40);ink(HEX(0x24150b,.8),3.4);CGContextStrokeEllipseInRect(cx,r);ink(HEX(0xffefc4,1),1.8);CGContextStrokeEllipseInRect(cx,r);}      // 纸条上说的是这一支
    for(int j=0;j<m->near;j++)drawNear(sail[j].x,sail[j].y,point[j],m->tie[j],gone[j]);
    if(m->head<9)drawSelf(x0,y0,m->head);                  // 窗口里船是单独一层，由图层去转（SV_SELF），这里传 9 就不画
    if(telling){fill(HEX(0xf0dcae,.93));CGContextFillRect(cx,tell);rule(tell.origin.x,tell.origin.y,CGRectGetMaxX(tell),tell.origin.y,HEX(0x4a2e14,.5),1.2);const CGFloat full=widthOf(@"南纬88°　西经188°",KAI,26),f=m->lost?20:26*MIN(1,(tell.size.width-14)/full);text(m->lost?F(@"%@，船位不明",lost_(m->lost)):tidy(geo(m->x*16,m->y*16)),CGRectGetMidX(tell),CGRectGetMidY(tell)+f*.35,KAI,f,m->lost?SEPIA:INK,C_);}
    CGContextRestoreGState(cx);neat(in,14.2);
}
CGImageRef sv_self(double k){return paint(sv_frame(SV_SELF),k,^{const CGRect a=mapAt();pinned(TL,^{shift(0,-logRise(),^{drawSelf(CGRectGetMidX(a),CGRectGetMidY(a),0);});});});}
CGImageRef sv_mini(const SVMini *m,CGImageRef coast,CGRect at,double k){return paint(sv_frame(SV_MINI),k,^{pinned(TL,^{shift(0,-logRise(),^{drawMini(m,coast,at);});});});}

// ---------- 罗经 ----------
static CGPoint pole(CGFloat a,CGFloat r){return CGPointMake(CX+sin(a)*r,CY-cos(a)*r);}
static void ring(CGFloat r,Ink c,CGFloat w){ink(c,w);CGContextStrokeEllipseInRect(cx,CGRectMake(CX-r,CY-r,r*2,r*2));}
static void lily(CGFloat x,CGFloat y,CGFloat z,Ink c){      // 北方的百合花
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGContextScaleCTM(cx,z/20,z/20);fill(c);CGContextBeginPath(cx);CGContextMoveToPoint(cx,0,-20);CGContextAddCurveToPoint(cx,7,-10,5,-2,1.6,5);CGContextAddLineToPoint(cx,-1.6,5);CGContextAddCurveToPoint(cx,-5,-2,-7,-10,0,-20);CGContextFillPath(cx);
    for(int s=-1;s<2;s+=2){CGContextBeginPath(cx);CGContextMoveToPoint(cx,s*2.2,5);CGContextAddCurveToPoint(cx,s*4,-3,s*8,-11,s*13,-8);CGContextAddCurveToPoint(cx,s*17,-5,s*14,2,s*10,1);CGContextAddCurveToPoint(cx,s*13,-2,s*10,-6,s*8,-3);CGContextAddCurveToPoint(cx,s*6,0,s*5,3,s*4,5);CGContextFillPath(cx);}
    CGContextFillRect(cx,CGRectMake(-8,5,16,2.6));CGContextBeginPath(cx);CGContextMoveToPoint(cx,-2,8);CGContextAddLineToPoint(cx,2,8);CGContextAddLineToPoint(cx,0,16);CGContextFillPath(cx);CGContextRestoreGState(cx);
}
static void drawRose(float wind){
    CGRect o=CGRectMake(CX-CR,CY-CR,CR*2,CR*2);CGContextSaveGState(cx);lift(10,28,.55);box(o,CR,HEX(0x3b2414,1));CGContextRestoreGState(cx);
    CGContextSaveGState(cx);path(o,CR);CGContextClip(cx);ramp(o,HEX(0xe7c98b,1),HEX(0x80592a,1),0);CGContextRestoreGState(cx);ring(CR-.7,HEX(0x3b2414,.9),1.4);ring(CR-4.4,HEX(0xfff0c8,.45),1);   // 一圈细铜
    CGFloat R=CR-9;CGRect f=CGRectMake(CX-R,CY-R,R*2,R*2);CGContextSaveGState(cx);path(f,R);CGContextClip(cx);image(paper(),CGRectInset(f,-420,-110));fill(HEX(0xf0dfb6,.90));CGContextFillRect(cx,f);CGContextSetBlendMode(cx,kCGBlendModeMultiply);radial(CX,CY,R*.55,R*1.02,HEX(0xc79a5c,0),HEX(0xa8763c,.62));CGContextRestoreGState(cx);ring(R,HEX(0x2e1c10,.9),1.6);
    ring(R-5,HEX(0x3b2414,.8),.9);ring(R-11,HEX(0x3b2414,.8),.9);for(int k=0;k<72;k+=2){ink(HEX(0x3b2414,.8),3);CGContextBeginPath(cx);CGContextAddArc(cx,CX,CY,R-8,k*M_PI/36,(k+1)*M_PI/36,0);CGContextStrokePath(cx);}   // 每五度一格
    for(int k=0;k<32;k++)if(k%4)rule(pole(k*M_PI/16,R-11).x,pole(k*M_PI/16,R-11).y,pole(k*M_PI/16,R-(k%2?15:19)).x,pole(k*M_PI/16,R-(k%2?15:19)).y,HEX(0x3b2414,.8),1);
    ring(46,HEX(0x3b2414,.5),.8);ring(50,HEX(0x3b2414,.5),.8);
    for(int g=2;g>=0;g--)for(int k=0;k<16;k++){int m=k%4==0?0:k%2==0?1:2;if(m!=g)continue;CGFloat a=k*M_PI/8,l=m==0?R-36:m==1?R-32:R-46,b=m==0?20:m==1?17:13;Ink dark=m==0?HEX(0x23463f,.92):m==1?HEX(0x9a2a1e,.86):HEX(0x5b3a1e,.7);
        for(int s=-1;s<2;s+=2){CGPoint t[3]={pole(a,l),pole(a+s*M_PI/(m==0?4:m==1?8:16),b),{CX,CY}};poly(t,3,s>0?dark:HEX(0xf4e6c2,1));ink(HEX(0x2e1c10,.75),.8);CGContextBeginPath(cx);CGContextAddLines(cx,t,3);CGContextClosePath(cx);CGContextStrokePath(cx);}}
    CGPoint n=pole(0,R-24);lily(n.x,n.y+4,17,HEX(0x9a2a1e,1));NSString *N[3]={@"东",@"南",@"西"};for(int k=1;k<4;k++){CGPoint p=pole(k*M_PI_2,R-24);text(N[k-1],p.x,p.y+7,KAI,19,INK,C_);}
    CGPoint c=pole(wind+M_PI,CR-3);CGFloat q=15;CGRect w=CGRectMake(c.x-q,c.y-q,q*2,q*2);CGPoint t[3]={pole(wind+M_PI,CR-32),pole(wind+M_PI-.11,CR-14),pole(wind+M_PI+.11,CR-14)};poly(t,3,HEX(0x2e1c10,.95));CGContextSaveGState(cx);path(w,q);CGContextClip(cx);ramp(w,HEX(0xecd093,1),HEX(0xa9803f,1),0);CGContextRestoreGState(cx);rim(w,q,HEX(0x3b2414,1),1.3);   // 来风：刻在铜圈上
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,c.x,c.y);CGContextScaleCTM(cx,.86,.86);ink(HEX(0x2e1c10,1),2);CGContextSetLineCap(cx,kCGLineCapRound);CGContextBeginPath(cx);CGContextMoveToPoint(cx,-10,-2.6);CGContextAddLineToPoint(cx,1.5,-2.6);CGContextAddArc(cx,1.5,-5.8,3.2,M_PI_2,-M_PI*.95,1);CGContextMoveToPoint(cx,-8,1.4);CGContextAddLineToPoint(cx,6.8,1.4);CGContextAddArc(cx,6.8,-1.6,3,M_PI_2,-M_PI*.8,1);CGContextMoveToPoint(cx,-10,5.4);CGContextAddLineToPoint(cx,1.6,5.4);CGContextAddArc(cx,1.6,8,2.6,-M_PI_2,M_PI*.85,0);CGContextStrokePath(cx);CGContextRestoreGState(cx);
}
static void drawHold(void){haloed(nm(ACT_HAUL),CX,CY+CR+31,KAI,20,HEX(0xfff4d8,1),C_);}      // 自己调帆、手里是手柄：怎么转写在那一圈底下。航行、海战同一句
CGImageRef sv_rose(float wind,int hold,double k){return paint(sv_frame(SV_ROSE),k,^{pinned(BR,^{drawRose(wind);if(hold&&padded())drawHold();});});}
static void drawWant(void){CGPoint t[4]={{CX,CY-CR+13},{CX-9,CY-CR-9},{CX,CY-CR-4},{CX+9,CY-CR-9}};CGContextSaveGState(cx);lift(2,5,.6);poly(t,4,HEX(0xb52d20,1));CGContextRestoreGState(cx);ink(HEX(0xffe9c4,.9),1.2);CGContextBeginPath(cx);CGContextAddLines(cx,t,4);CGContextClosePath(cx);CGContextStrokePath(cx);}
CGImageRef sv_want(double k){return paint(sv_frame(SV_WANT),k,^{pinned(BR,^{drawWant();});});}
static void drawShip(int hull){CGRect r=CGRectMake(CX-88,CY-88,176,176);CGContextSaveGState(cx);lift(2,7,.55);CGContextBeginTransparencyLayer(cx,NULL);CGContextSetShadowWithColor(cx,CGSizeZero,0,NULL);image(art(F(@"top/%02d.png",hull)),r);CGContextSetBlendMode(cx,kCGBlendModeSourceAtop);fill(HEX(0xffd9a0,.24));CGContextFillRect(cx,r);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);}
CGImageRef sv_ship(int hull,double k){return paint(sv_frame(SV_SHIP),k,^{pinned(BR,^{drawShip(hull);});});}
enum{TRIMR=72};                                             // 自己调帆时帆桁两头压在这一圈上
static void drawSail(float set,const SVTrim *t){
    const CGFloat z=t->hand?(TRIMR-1)/63.:.86;CGContextSaveGState(cx);CGContextTranslateCTM(cx,CX,CY);CGContextScaleCTM(cx,z,z);CGContextTranslateCTM(cx,-DX,-DY);
    canvasSail(0,5+22*MAX(0,MIN(1,set))*(t->hand?MAX(.1,t->share/20.*1.15-.15):1));CGContextRestoreGState(cx);if(!t->hand)return;
    const int full=t->share>=19;                            // 两头的铜把手，手拨的就是它；吃满风时镶绿
    for(int s=-1;s<2;s+=2){const CGRect r=CGRectMake(CX+s*TRIMR-10,CY-10,20,20);CGContextSaveGState(cx);lift(2,5,.6);box(r,10,HEX(0x3b2414,1));CGContextRestoreGState(cx);
        CGContextSaveGState(cx);path(CGRectInset(r,1.5,1.5),8.5);CGContextClip(cx);ramp(r,HEX(0xffe2a0,1),HEX(0x9a6a2c,1),0);CGContextRestoreGState(cx);box(CGRectInset(r,5.5,5.5),4.5,full?HEX(0x2f7a5a,1):HEX(0x7a2f1c,1));}
}
CGImageRef sv_sail(float set,const SVTrim *t,double k){return paint(sv_frame(SV_SAIL),k,^{pinned(BR,^{drawSail(set,t);});});}
static void drawBand(const SVTrim *t){                      // 帆桁横着是正，所以两段绿各在左右
    if(!t->hand)return;const CGFloat u=M_PI/128;ink(HEX(0x2e1c10,.62),15);CGContextStrokeEllipseInRect(cx,CGRectMake(CX-TRIMR,CY-TRIMR,TRIMR*2,TRIMR*2));ring(TRIMR,HEX(0xe9d3a0,.9),11);
    for(int s=0;s<2;s++)for(int w=0;w<2;w++){CGContextBeginPath(cx);CGContextAddArc(cx,CX,CY,TRIMR,s*M_PI-t->high*u,s*M_PI+t->low*u,0);ink(w?HEX(0x3f9a72,1):HEX(0x1d4a37,1),w?8:11);CGContextStrokePath(cx);}
    if(t->low+t->high<120)for(int s=-1;s<2;s+=2)rule(CX+s*(TRIMR-6),CY,CX+s*(TRIMR+6),CY,HEX(0xfff6d8,1),2.6);      // 正中最好的那一处
}
CGImageRef sv_band(const SVTrim *t,double k){return paint(sv_frame(SV_BAND),k,^{pinned(BR,^{drawBand(t);});});}
static double gust(int gain,CGFloat *len,int *n){int f=gain*7/100;*n=f<3?5:f<6?7:f<9?9:11;*len=70+MIN(f,14)*5;return *len+46;}
static void gale(CGFloat x,CGFloat y,CGFloat len,CGFloat w,Ink c){   // 一笔风：前头圆、尾巴收尖，微微带弧；浅边让它压在船上也看得清
    CGContextBeginPath(cx);CGContextMoveToPoint(cx,x,y-len);CGContextAddCurveToPoint(cx,x+w*.9,y-len+w,x+4+w*.6,y-len*.45,x,y);CGContextAddCurveToPoint(cx,x+4-w*.6,y-len*.45,x-w*.9,y-len+w,x,y-len);fill(c);CGContextFillPath(cx);
}
static void drawGusts(int gain){                            // 圆心在 (0,0)，风往上吹；上下各多画一段，移一个循环正好接上
    CGFloat R=DR-13,len;int n;double per=gust(gain,&len,&n);CGFloat gap=2*(R-12)/(n-1);
    for(int k=0;k<n;k++){CGFloat o=-(R-12)+gap*k,ph=fmod(k*.618,1)*per,w=k%2?1.9:2.7,al=k%2?.72:.95;for(CGFloat y=DR+per+len-ph;y>-DR-per;y-=per){gale(o,y+1.5,len+3,w+2.4,HEX(0xfff6dd,.95*al));gale(o,y,len,w,HEX(0x1f5560,al));}}
}
CGImageRef sv_wind(int gain,double k){CGFloat len;int n;double per=gust(gain,&len,&n);return paint(CGRectMake(-DR,-DR,DR*2,DR*2+per),k*uiOf(BR)*CR/DR,^{drawGusts(gain);});}

// ---------- 提示：一张小纸条，朱字是能做的事 ----------
typedef struct{NSString *s;unsigned short c;const char *key;}NoteDo;      // 纸条上的一颗钮
static int noteLand;                                        // 确定键归登岸，追击写十字键左
static NSString *key_(int c,int first){                     // 写在钮上的键：键盘 J 追击、K 探索、R 细看；手柄上排头那颗是确定键，别的走十字键
    if(byTouch())return @"";const int keys=hand_now()==HAND_KEYS;return c==16?keys?@"Y":nm(ACT_SWAP):c==40?keys?@"K":@"→":c==15?keys?@"R":@"↑":c==38?keys?@"J":first&&!noteLand?nm(ACT_OK):@"←":nm(ACT_OK);}
static CGFloat doWide(const NoteDo *d,int first){NSString *k=key_(d->c,first);return 28+(k.length?widthOf(k,NUM,20)+12:0)+widthOf(d->s,BRUSH,33);}
#if defined(__ANDROID__)||TARGET_OS_IPHONE
#define HERE_ "这台手机"
#else
#define HERE_ "这台电脑"
#endif
NSString *sv_unsaved(int why){return why==4?@"这台手机画岸上会停住，房子和树先不画　港口照样进":why==3?@HERE_"的显卡画不动捏的船　先照原来的样子画，图纸都还在":why==2?@"没存上：空间满了　腾出一点，会自己再存":@"没存上　过一会儿自己再存";}
static void drawNote(const SVSea *p,int only){               // only：只排不画，量出 noteBox
    NSString *s=nil;int bad=0,n=0;NoteDo d[6];noteLand=p->land;
    #define DO(...) d[n++]=(NoteDo)__VA_ARGS__
    const int foes=p->foes&&!p->fled,look=p->spy&&(p->fled||p->foes>0),raid=p->dock>=0&&p->raid==p->dock+1;
    if(p->blocked&&p->dock<0)s=p->blocked==1?@"前方近岸，请转舵":@"前方有船，请转舵",bad=1;
    else if(p->unsaved)s=sv_unsaved(p->unsaved);
    else if(p->dock>=0)s=p->docking==2?F(@"正驶入%@　打舵就取消",at_(p->dock)):p->lamp?F(@"%@岸上亮着一盏灯",at_(p->dock)):p->docking&&*p->note?@(p->note):F(@"%@锚地",at_(p->dock));
    else if(p->fled)s=F(@"%@的残船 %d 艘　正在撤离",@(p->foe),p->fled);
    else if(foes&&p->hunting==2)s=F(@"%@追来　相距 %d 米",*p->foe?@(p->foe):@"敌船",p->sight);
    else if(foes&&(p->hunting||!*p->note))s=p->foes<0?F(p->hunting?@"正在追击白鲸　相距 %d 米":@"白鲸　相距 %d 米",p->sight):*p->foe?F(@"%@ %d 艘　相距 %d 米",@(p->foe),p->foes,p->sight):F(p->hunting?@"正在追击船队 %d 艘　相距 %d 米":@"船队 %d 艘　相距 %d 米",p->foes,p->sight);
    else if(p->raid)s=F(@"%@炮台",at_(p->raid-1));
    else if(p->slow&&!p->probe)s=@"这台电脑可以试试“老电脑”画质",DO({@"换上",31,"o"});
    else if(*p->note||p->probe)s=*p->note?@(p->note):@"船靠着岸";
    // 能做的事一颗颗并排，互相不顶：入港、追击或进攻、探索、细看。够得着岸，探索就一直在（内测 某位玩家：旁边有别家船队时被挤掉，只能干等）
    if(p->dock>=0){if(p->docking!=2)DO({p->lamp?@"上岸":@"入港",36,"\r"});if(raid)DO({@"进攻",38,"j"});else if(p->docking!=2&&foes)DO({p->hunting==2?@"迎敌布阵":@"追击",38,"j"});}
    else if(!bad&&foes&&(p->hunting||!*p->note))DO({p->hunting==2?@"迎敌布阵":p->hunting?@"停追":@"追击",38,"j"});
    else if(!bad&&p->raid)DO({@"进攻",38,"j"});
    if(p->probe)DO({@"探索",40,"k"});                        // 不用回车和确定键，手一带就派人上岸了。原版海上的「探索」键：只在够得着岸时给，海中间按了只会白涨疲劳（作者 2026-12-25 定）
    if(look&&!bad&&(p->dock>=0||p->fled||p->hunting||!*p->note))DO({@"细看",15,"r"});
    if(p->leap){if(!s)s=@"船正开过去";DO({@"瞬间移动",16,"y"});if(n>1&&fingers())s=[s componentsSeparatedByString:@"　"][0];}      // 手机上夹在舵轮和罗盘当中，几项并排就只留头一截话
    noteBox=CGRectMake(960,1022,1,1);if(!s||p->berthed){publish(noteHit,&nNote,noteHit,0);return;}
    NSString *const all=s;NSString *two;CGFloat z,a,b,c,room,hi;int pile;
    for(;;){                                                // 排不下先收「细看」，再收「瞬间移动」（海图上也办得了）；入港、追击、探索不收
        s=all;two=nil;z=25;a=widthOf(s,KAI,z);b=n?12+12*n:0;for(int i=0;i<n;i++)b+=doWide(d+i,!i);c=960+(a+b>300?70:0);room=n>2?860:640;hi=1e9;double R;const CGPoint dial=sv_dial(&R),o=corner(BC);
        if(fingers()){hi=(dial.x-R-o.x)/scr.ui-18;room=MIN(room,hi-(scr.w*.345-o.x)/scr.ui-72);}      // 触屏：夹在左手舵轮和罗盘当中，窄屏上折成两行
        else{if(n>2)hi=(dial.x-R-o.x)/scr.ui-18;c=MAX(c,790+(MIN(a,640)+b)/2+44);}
        if(a+b>room&&(!n||a>room-b)){                       // 话长，从当中的空格断成两行；右边有钮的，钮不动
            NSUInteger m=s.length/2,at=NSNotFound;for(NSUInteger i=0;i<s.length;i++)if([s characterAtIndex:i]==0x3000&&(at==NSNotFound||labs((long)i-(long)m)<labs((long)at-(long)m)))at=i;
            if(at!=NSNotFound){two=[s substringFromIndex:at+1];s=[s substringToIndex:at];}a=MAX(widthOf(s,KAI,z),two?widthOf(two,KAI,z):0);}
        int off=-1;if(a+b>room&&(room-b)/a<.8)for(int i=0;i<n;i++)if(d[i].c==15||(d[i].c==16&&n>1&&off<0))off=i;
        pile=off<0&&n&&a+b>room&&(room-b)/a<.8;if(off<0)break;n--;for(int i=off;i<n;i++)d[i]=d[i+1];
    }
    if(pile){s=all;two=nil;z=25;a=widthOf(s,KAI,z);b-=24;if(a>room)z*=room/a,a=room;}      // 都收完了还是挤：话写在上头，钮在底下一排
    else if(a+b>room){z*=(room-b)/a;a=room-b;}
    const CGFloat w=pile?MAX(a,b):a+b;c=MIN(c,hi-w/2-36);
    CGFloat W=w+72,h=pile?104:two?92:58;CGRect r=CGRectMake(c-W/2,1022-h,W,h);noteBox=CGRectInset(r,-36,-36);if(only)return;folio(r);const CGRect near=seated(BC,CGRectInset(r,-24,-20));      // 只有凹槽是钮。点在纸的空白上、紧挨着纸边，算没点着：不办事，也不把船开到纸条底下去
    CGFloat x=c-w/2,y=r.origin.y+38;Ink q=bad?RED:INK;
    if(pile){text(s,c,y-3,KAI,z,q,C_);y+=48;x=c-b/2;}else if(two){text(s,x+a/2,y,KAI,z,q,C_);text(two,x+a/2,y+35,KAI,z,q,C_);y+=17;}else text(s,x,y,KAI,z,q,L_);
    SVHit t[7];int m=0;if(!pile)x+=a+24;for(int i=0;i<n;i++){
        NSString *k=key_(d[i].c,!i);const CGFloat kw=k.length?widthOf(k,NUM,20)+12:0;const CGRect g=CGRectMake(x,r.origin.y+(pile?52:two?25:8),doWide(d+i,!i),42);
        if(kw)text(k,x+14,y-1,NUM,20,HEX(0x8a6030,1),L_);text(d[i].s,x+14+kw,y+1,BRUSH,33,RED,L_);groove(g,hot(d[i].c));t[m++]=press(seated(BC,CGRectInset(g,-5,-10)),d[i].c,d[i].key);x+=g.size.width+12;}
    static int tell=-1;if(tell<0)tell=getenv("STREAM_LOG")!=NULL;if(tell){fprintf(stderr,"NOTE");for(int i=0;i<m;i++)fprintf(stderr," %d:%.4f:%.4f",t[i].code,CGRectGetMidX(t[i].r)/scr.w,CGRectGetMidY(t[i].r)/scr.h);fprintf(stderr,"\n");}      // 走查：纸条上有哪几颗钮、在屏幕几分之几
    t[m++]=press(near,0,"");publish(noteHit,&nNote,t,m);
    #undef DO
}
CGImageRef sv_note(const SVSea *s,double k){                // 先排一遍，画布照纸条真占的开：钮有几颗、话多长、纸条偏到哪都装得下。四边落在整像素上，少的那一点点免得进位多出一列
    drawNote(s,1);const CGRect r=seated(BC,noteBox);const double x=floor(r.origin.x*k),y=floor(r.origin.y*k);noteTile=CGRectMake(x/k,y/k,(ceil(CGRectGetMaxX(r)*k)-x-.01)/k,(ceil(CGRectGetMaxY(r)*k)-y-.01)/k);
    return paint(noteTile,k,^{pinned(BC,^{drawNote(s,0);});});}
CGImageRef sv_wheel(void){return CGImageRetain(art(@"sea/wheel.png"));}
// 停船钮：左边一面铜盘，和舵轮中心那面一套。平时写「停船」，停着时镶一圈金、写「开船」。航行、海战同一只，同一个位置
static CGFloat moorUi(const Screen *s){if(hand_now()==HAND_KEYS)return s->ui*1.2;return s->ui*(s->tap>0&&s->w>1.7f*s->h&&s->h*44/s->tap<420?.84:1);}
int sv_moorHand(const Screen *s){return padded()||(byTouch()&&s->tap>0);}      // 航行里：手里是触屏或手柄才露。海战三种手都露，见 frayhud.inc 的 moorShown
// 键鼠：和触屏同一个位置，大两成，底下多一格写键
static int byKeys(void){return !padded()&&!byTouch();}
static CGFloat moorLift;                                   // 推着舵轮的时候铁锚往上让了多少，只在主线程上动
CGRect sv_moorBox(const Screen *s){const CGFloat u=moorUi(s);return CGRectMake(s->left+22*u,s->h*.52-62*u-moorLift,124*u,(byTouch()?158:190)*u);}
// 舵轮跟着拇指走，铁锚钉在它左上，拇指落得高一点就压上去、字盖住一半（内测 某位玩家）。舵轮一露，铁锚先往上让，让到 roof 为止；还差的，舵轮往下、再往右让。
// c 舵轮想摆在哪、r 半径、low 最低摆到哪；还回来的是真摆哪儿。拇指推多少照旧从落指那点算
CGPoint sv_moorPart(const Screen *s,CGPoint c,CGFloat r,CGFloat roof,CGFloat low){
    moorLift=0;const CGRect b=sv_moorBox(s);r+=8*s->ui;const CGFloat x1=CGRectGetMaxX(b),y1=CGRectGetMaxY(b),dx=MAX(0,MAX(CGRectGetMinX(b)-c.x,c.x-x1));if(dx>=r)return c;
    const CGFloat need=y1-(c.y-sqrt(r*r-dx*dx));if(need<=0)return c;moorLift=MIN(need,MAX(0,CGRectGetMinY(b)-roof));const CGFloat y=c.y+need-moorLift;if(y<=low){c.y=y;return c;}
    c.y=low;const CGFloat dy=c.y-(y1-moorLift);if(dy<r)c.x=MAX(c.x,x1+sqrt(r*r-dy*MAX(0,dy)));return c;
}
void sv_moorDown(void){moorLift=0;}
double sv_logFoot(int omen){return corner(TL).y+(sv_tight()?198:316)*uiOf(TL)+(omen?80:10)*scr.ui;}      // 左上那张日志（底下挂着小签时连它）到哪儿为止
CGImageRef sv_moor(const Screen *s,int on,double k){
    const CGFloat u=moorUi(s);const CGSize z=sv_moorBox(s).size;return paint(CGRectMake(0,0,z.width,z.height),k,^{
        const CGRect r=CGRectMake(12*u,12*u,100*u,100*u);CGContextSaveGState(cx);if(!on)CGContextSetAlpha(cx,.88);      // on：1 停着，2 还走着、快冲出战场了，镶上金圈让人看见它
        CGColorRef glow=on?CGColorCreateSRGB(1,.80,.36,.95):CGColorCreateSRGB(.05,.03,.01,.7);CGContextSetShadowWithColor(cx,CGSizeZero,(on?11:6)*u*k,glow);CGColorRelease(glow);image(art(@"sea/anchor.webp"),r);CGContextRestoreGState(cx);
        if(on)rim(CGRectInset(r,-3*u,-3*u),53*u,HEX(0xffd98a,1),3*u);
        haloed(on==1?@"开船":@"停船",62*u,144*u,BRUSH,32*u,HEX(on?0xffdc92:0xfff4d8,1),C_);if(byKeys())haloed(F(@"⟦%@⟧",nm(ACT_MOOR)),62*u,176*u,KAI,22*u,HEX(0xfff4d8,1),C_);if(padded())haloed(nm(ACT_MOOR),62*u,175*u,KAI,22*u,HEX(0xfff4d8,1),C_);      // 点一下 B 是“不去了”，停船要按住：写在钮上，别处不再提
    });
}

// ---------- 手势旁的小字 ----------
static void drawCue(const SVCue *c){
    CGFloat z=38;while(z>24&&widthOf(@(c->text),BRUSH,z)>440)z-=1;haloed(@(c->text),230,50,BRUSH,z,HEX(0xfff4d8,1),C_);if(c->marks<=0)return;CGFloat x=110,w=240,y=78;CGContextSaveGState(cx);lift(0,5,.9);
    rule(x,y,x+w,y,HEX(0xfff4d8,.9),1.4);for(int i=0;i<=c->marks;i++){CGFloat u=x+w*i/c->marks;rule(u,y-(i%3?4:7),u,y+(i%3?4:7),HEX(0xfff4d8,.85),1.2);}
    CGFloat u=x+w*MAX(0,MIN(1,c->at));CGPoint t[4]={{u,y-10},{u+7,y},{u,y+10},{u-7,y}};poly(t,4,HEX(0xffd27a,1));CGContextRestoreGState(cx);
}
static void grown(void(^draw)(void)){CGContextSaveGState(cx);CGContextScaleCTM(cx,scr.ui,scr.ui);draw();CGContextRestoreGState(cx);}
CGImageRef sv_cue(const SVCue *c,double k){return paint(sv_frame(SV_CUE),k,^{grown(^{drawCue(c);});});}

// ---------- 标题 ----------
static SVHit titleHit[3][12];static int nTitle[3];int sv_titleHits(int nook,const SVHit **out){*out=titleHit[nook];return nTitle[nook];}
static CGFloat nookTall(void){return MAX(18,scr.top)+MAX(72*scr.ui,scr.tap)*(fingers()?3:1)+(fingers()?260:60)*scr.ui;}
// “有新版了”那张纸能占的地方：左半边，logo 以下、选单以上，船的左边。纸按字的多少在里头收，见 drawFresh。长条的手机上下只剩窄窄一道，往右也只到船舷，别盖住船
static CGRect freshRoom(void){
    const Screen on=screen_clear(&scr,EDGE_LEFT);const int slim=scr.w>1.7f*scr.h&&fingers();const CGFloat s=MAX(scr.w/1920,scr.h/1080),x=MAX(30,on.left+14),y=scr.h/2-(slim?32:0)*s,low=MIN(scr.h/2+402*s,scr.h-MAX(scr.bottom,8)-MAX(96,scr.tap)/2-30)-(slim?46:62)*scr.ui;return CGRectMake(x,y,scr.w*(scr.ui>1.3?.458:.445)-x,low-y);
}
CGRect sv_titleFrame(int nook){return nook==2?CGRectInset(freshRoom(),-24,-24):nook?CGRectMake(scr.w/3,0,scr.w*2/3,nookTall()):CGRectMake(0,scr.h/2,scr.w,scr.h/2);}
static NSArray<NSString*> *freshWrap(NSString *s,CGFloat z,CGFloat w){      // 一条折成几行
    NSAttributedString *a=[[NSAttributedString alloc]initWithString:s attributes:@{(id)kCTFontAttributeName:(__bridge id)face(KAI,z)}];CTTypesetterRef k=CTTypesetterCreateWithAttributedString((__bridge CFAttributedStringRef)a);NSMutableArray *o=[NSMutableArray new];
    for(CFIndex i=0,m;i<(CFIndex)s.length;i+=m){m=MAX(1,CTTypesetterSuggestLineBreak(k,i,w));[o addObject:[[s substringWithRange:NSMakeRange(i,m)] stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet]];}CFRelease(k);return o;
}
// 题目和三个去处排一行，三个钮一样大；底下是这一版修了什么，“收起来”小小地写在右下角。先照最舒服的字号排，排不下再一档档收小。air：长条手机上下窄，行距和边收紧些，字才不至于小过 10 点
static void drawFresh(const SVTitle *t,CGRect *to){
    const CGRect room=freshRoom();const CGFloat u=scr.ui,pad=(room.size.width<600*u?20:26)*u,head=MAX(60*u,scr.tap),gap=8*u,air=scr.w>1.7f*scr.h&&fingers()?.4:1,wf=widthOf(@"收起来",KAI,20*u);int at[4]={-1,-1,-1,-1},n=0;for(int i=0;i<t->n;i++)if(titleCard(t->item[i].id))at[t->item[i].id-TITLE_SITE]=i;for(int i=0;i<4;i++)if(at[i]<0)return;while(n<3&&t->fresh[n][0])n++;
    const int tight=room.size.width<740*u;const CGFloat tz=(tight?32:46)*u,tw=widthOf(@"有新版了",BRUSH,tz)+(tight?12:28)*u;CGFloat bz=28*u,bw=widthOf(@"百度网盘",KAI,bz)+36*u;const CGFloat fit=(room.size.width-2*pad-tw-2*gap)/3;if(bw>fit)bz*=(fit-14*u)/(bw-36*u),bw=fit;
    const CGFloat top=tw+3*bw+2*gap;NSMutableArray *L[3];CGFloat z=28*u,lead=0,w=0,h=0,body=0;
    for(;;z-=1){
        lead=z*(1.22+.2*air);w=top;int rows=0;for(int i=0;i<n;i++){L[i]=[freshWrap(@(t->fresh[i]),z,room.size.width-2*pad-z-(i==n-1?wf+12*u:0)) mutableCopy];rows+=(int)L[i].count;for(NSString *l in L[i])w=MAX(w,widthOf(l,KAI,z)+z+(i==n-1?wf+12*u:0));}
        body=MAX(34*u,n?rows*lead+(n-1)*6*u*air:0);h=pad*(.8+.7*air)+head+(6+8*air)*u+body;if(h<=room.size.height||z<=15*u)break;
    }
    w=MIN(room.size.width,w+2*pad);const CGRect r=CGRectMake(room.origin.x,CGRectGetMaxY(room)-h,w,h);folio(r);rim(CGRectInset(r,7*u,7*u),0,HEX(0x5b3a1e,.45),1.2);
    const CGFloat mid=r.origin.y+pad*(.2+.5*air)+head/2,x=r.origin.x+pad,x2=CGRectGetMaxX(r)-pad,bh=MAX(54*u,scr.tap*.8);text(@"有新版了",x,mid+tz*.35,BRUSH,tz,RED,L_);
    for(int i=0;i<3;i++){const int on=t->at==at[i];const CGRect a=CGRectMake(x2-(3-i)*bw-(2-i)*gap,mid-bh/2,bw,bh);box(a,6*u,on?RED:HEX(0x9a2f1e,.92));rim(a,6*u,HEX(on?0xffdf8e:0x5b1a10,.9),on?2.4*u:1.2*u);text(@(t->item[at[i]].name),CGRectGetMidX(a),mid+bz*.35,KAI,bz,HEX(0xfff1d0,1),C_);to[at[i]]=CGRectMake(a.origin.x-gap/2,mid-head/2,bw+gap,head);}
    CGFloat y=mid+head/2+(6+8*air)*u;rule(x,y-6*u,x2,y-6*u,HEX(0x5b3a1e,.35),1.2*u);
    const int on=t->at==at[3];const CGFloat low=y+body-11*u,fw=MAX(wf+24*u,scr.tap),fh=MAX(44*u,scr.tap);text(@"收起来",x2,low+20*u*.35,KAI,20*u,on?RED:HEX(0x5b3a1e,.85),R_);rule(x2-wf,low+14*u,x2,low+14*u,on?RED:HEX(0x5b3a1e,.4),(on?2:1)*u);to[at[3]]=CGRectMake(x2+12*u-fw,MAX(mid+head/2,low+22*u-fh),fw,fh);
    for(int i=0;i<n;i++){box(CGRectMake(x+z*.18,y+lead*.5-z*.1,z*.24,z*.24),z*.12,RED);for(NSString *l in L[i]){text(l,x+z*.8,y+lead*.5+z*.35,KAI,z,INK,L_);y+=lead;}y+=6*u*air;}
}
CGImageRef sv_title(const SVTitle *t,int nook,double k){
    return paint(sv_titleFrame(nook),k,^{
        const Screen on=screen_clear(&scr,nook?TR_:CC);TitleItem it[12];CGRect box[12]={0};SVHit h[12];int m=0;for(int i=0;i<t->n;i++)it[i]=(TitleItem){t->item[i].name,t->item[i].id,t->item[i].on};
        if(nook==2)drawFresh(t,box);
        else if(nook)titleNook(it,t->n,t->at,t->note,fingers(),scr.w*(fingers()?.5:.65)-MAX(30,on.right)-(fingers()?530*MAX(scr.w/1920,scr.h/1080)+24:0),scr.w-MAX(30,on.right),MAX(18,scr.top),scr.ui,scr.tap,box);
        else{const CGFloat s=MAX(scr.w/1920,scr.h/1080),tall=MAX(96,scr.tap),low=scr.h-MAX(scr.bottom,8)-tall/2-30;titleBar(it,t->n,t->at,scr.w,MIN(scr.h/2+402*s,low),fingers()?scr.ui*.82:1,fingers()?96:120,tall,on.left,on.right,!fingers(),box);}
        for(int i=0;i<t->n;i++)if(it[i].on&&!CGRectIsEmpty(box[i])){h[m]=press(box[i],0,"");h[m++].pick=i;}publish(titleHit[nook],&nTitle[nook],h,m);if(nook)return;
        CGContextSaveGState(cx);lift(0,4,.7);text(@"©1999-2021 KOEI TECMO GAMES CO., LTD. All rights reserved.",scr.w/2,scr.h-MAX(12,scr.bottom*.5),KAI,22,HEX(0xffffff,.8),C_);
        text(@(t->version),scr.w-MAX(30,on.right),scr.h-MAX(12,scr.bottom*.5),KAI,MAX(22,scr.tap*.26),HEX(0xffffff,.62),R_);CGContextRestoreGState(cx);      // 版号：和版权那行坐在一条线上，靠右下角，玩家报毛病时照着念
    });
}

// ---------- 图解：像百科全书的铜版插图，引线指着实物说用法 ----------
// 牵着线的一句话：线头指着实物，字坐在线上（喊话）或线下（提示）
CGPoint sv_callAt(const SVCall *c){if((c->big&15)==2)return CGPointMake(320*scr.ui,255*scr.ui);return CGPointMake(((c->big?c->flip:!c->flip)?40:720)*scr.ui,(c->big?170:20)*scr.ui);}
static void drawSign(const SVCall *c){                       // 房子上的牌子：一小条羊皮纸，底下一根细线垂到屋顶
    NSString *t=@(c->text);const CGFloat w=widthOf(t,BRUSH,34)+44;CGFloat y=170-(c->big>>4),x=320+c->side;CGRect r=CGRectMake(x-w/2,y,w,52);      // 牌子让位时往上、往旁边挪，线斜着指回自己那栋
    CGContextSaveGState(cx);lift(0,5,.9);rule(x,y+52,320,255,HEX(0xfff4d8,.95),1.8);box(CGRectMake(316,251,8,8),4,HEX(0xfff4d8,.95));CGContextRestoreGState(cx);
    folio(r);rim(CGRectInset(r,5,5),0,c->flip?RED:HEX(0x5b3a1e,.5),c->flip?1.6:1);text(t,x,y+37,BRUSH,34,c->flip?RED:INK,C_);
}
static void drawCall(const SVCall *c){
    if((c->big&15)==2){drawSign(c);return;}
    int right=c->big?c->flip:!c->flip;CGPoint a={right?40:720,c->big?170:20};CGFloat s=right?1:-1;NSString *t=@(c->text);Ink k=HEX(0xfff4d8,.95);
    const int slim=c->big&&sv_tight();CGPoint b={a.x+s*(c->big?slim?60:150:58),a.y+(c->big?-82:74)};const CGFloat room=slim?550:right?760-b.x-10:b.x-10;      // 线头到图块边还有多宽，话长就把字收小
    CGFloat z=c->big?46:34;while(z>20&&widthOf(t,c->big?BRUSH:KAI,z)+12>room)z-=1;const CGFloat w=widthOf(t,c->big?BRUSH:KAI,z)+12;
    CGContextSaveGState(cx);lift(0,5,.9);rule(a.x,a.y,b.x,b.y,k,1.6);rule(MIN(b.x,b.x+s*w),b.y,MAX(b.x,b.x+s*w),b.y,k,1.6);CGContextRestoreGState(cx);
    if(!c->big){CGContextSaveGState(cx);lift(0,5,.9);CGContextSetRGBStrokeColor(cx,1,.957,.847,.95);CGContextSetLineWidth(cx,2);CGContextStrokeEllipseInRect(cx,CGRectMake(a.x-7,a.y-7,14,14));CGContextRestoreGState(cx);}
    haloed(t,b.x+s*6,b.y+(c->big?-14:42),c->big?BRUSH:KAI,z,HEX(0xfff4d8,1),right?L_:R_);
}
CGImageRef sv_call(const SVCall *c,int part,double k){return paint(sv_frame(part),k,^{grown(^{drawCall(c);});});}
static void callout(CGPoint a,CGPoint b,NSString *s,NSString *t,int al){   // a 实物上的点，b 文字一侧的线头
    Ink c=HEX(0xfff4d8,.95);CGContextSaveGState(cx);lift(0,5,.9);if(hypot(a.x-b.x,a.y-b.y)>4){rule(a.x,a.y,b.x,b.y,c,1.3);box(CGRectMake(a.x-3.5,a.y-3.5,7,7),3.5,c);}CGContextRestoreGState(cx);
    CGFloat u=scr.ui,x=al==C_?b.x:al==R_?b.x-12*u:b.x+12*u;haloed(s,x,b.y+(al==C_?34:4)*u,BRUSH,33*u,HEX(0xfff4d8,1),al);haloed(t,x,b.y+(al==C_?64:34)*u,KAI,20*u,HEX(0xf0dfb6,1),al);
}
static const int TOOL[7]={ACT_SPEED,ACT_PAUSE,ACT_LOCK,ACT_TRIM,ACT_VIEW,ACT_LOG,ACT_SET};      // 右上角七件，从左到右
// 只有这一份，触屏、手柄、键鼠共用：话写在手该放的地方，键名照手上用的写，线头只指画面上真有的东西
static void drawPlate(const SVGuide *g){
    const CGRect all=sv_frame(SV_PLATE);const CGFloat W=all.size.width,H=all.size.height,u=scr.ui;const CGPoint d=sv_dial(NULL),m=corner(TL);const CGFloat top=scr.top;
    const int keys=hand_now()==HAND_KEYS,pad=padded(),sea=!g->berthed,wheel=fingers()&&byTouch()&&sea;
    const CGFloat z=250*u,x=m.x+CGRectGetMidX(mapAt())*uiOf(TL)-z/2,y=d.y-z/2;      // 舵轮的中心竖着对海图的中线，横着对罗盘的中线；先画它再盖暗影，和压在底下的罗盘一样暗
    if(wheel){CGContextSaveGState(cx);CGContextSetAlpha(cx,.8);image(art(@"sea/wheel.png"),CGRectMake(x,y,z,z));CGContextRestoreGState(cx);}
    fill(HEX(0x120a05,.42));CGContextFillRect(cx,all);
    const CGFloat left=m.x+(sv_tight()?briefWide()+60:780)*uiOf(TL),right=corner(TR_).x+TOOLX*uiOf(TR_),mid=(left+right)/2;     // 左上的日志和右上的按钮当中那片天
    const CGFloat small=(sv_tight()?26:32)*u;
    const int near=right-left<330*u;                       // 偏方的小屏：当中没有空，话往下排
    if(!near){haloed(@"按住天空停一停",mid,top+66*u,BRUSH,small,HEX(0xfff4d8,1),C_);haloed(@"左划换天气　右划换时辰",mid,top+108*u,BRUSH,small,HEX(0xfff4d8,1),C_);if(keys)haloed(@"触控板两指轻扫，不用停",mid,top+142*u,KAI,20*u,HEX(0xf0dfb6,1),C_);}
    const CGFloat foot=m.y+(sv_tight()?198:316)*uiOf(TL),drop=g->omen?80*u:0;      // 出事的小签正挂在日志底下，话写到它下面
    if(sea)callout(CGPointMake(m.x+240*u,foot-14*u),CGPointMake(m.x+240*u,foot+58*u+drop),@"点海图　选下一个港",keys||pad?F(@"⟦%@⟧",nm(ACT_CHART)):@"",L_);
    pinned(TR_,^{if(keys)for(int i=0;i<7;i++)haloed(nm(TOOL[i]),1332+i*82,172,KAI,20,HEX(0xf0dfb6,1),C_);const CGFloat low=keys?216:pad?212:196;haloed(@"有凹槽的都能点",1578,low,BRUSH,33,HEX(0xfff4d8,1),C_);haloed(keys||pad?F(pad?@"点自动帆，自己转罗盘上的帆，或%@":@"点自动帆，自己转罗盘上的帆，或用 %@",nm(ACT_HAUL)):@"点自动帆，改成自己转罗盘上的帆",1578,low+34,KAI,20,HEX(0xf0dfb6,1),C_);});
    if(sea){
        callout(CGPointMake(W*(near?.675:.70),H*(near?.62:.63)),CGPointMake(W*(near?.675:.72),H*(near?.45:.55)),@"点海面　船开到那里去",near?@"":@"点港口就停靠　　靠着岸点「探索」",L_);      // 船横过来占到 .64，线头让到它外头
        if(wheel){haloed(@"左手按住推　掌舵",near?x+z/2:x+z+26*u,near?y-14*u:y+z*.5,BRUSH,33*u,HEX(0xfff4d8,1),near?C_:L_);if(!near)haloed(@"推得越多转得越快，松手就不转了",x+z+26*u,y+z*.5+32*u,KAI,20*u,HEX(0xf0dfb6,1),L_);if(!near)haloed(@"点铁锚停船，停着也能原地转",x+z+26*u,y+z*.5+60*u,KAI,20*u,HEX(0xf0dfb6,1),L_);}
        else callout(CGPointMake(g->x,g->y),CGPointMake(g->x-(near?190:300)*u,g->y+(near?110:160)*u),F(@"⟦%@⟧　掌舵",nm(ACT_STEER)),F(pad?@"推得越多转得越快，松手就不转了　　%@ 停船、开船":@"往左、往右转　　⟦↑ ↓⟧ 加帆、减帆　　⟦%@⟧ 停船、开船",nm(ACT_MOOR)),R_);
    }
    NSString *const turn=pad?F(@"⟦%@⟧　转头看四周",nm(ACT_LOOK)):keys?@"按住左键或右键左右拖　转头看四周":@"左右拖　转头看四周",*const zoom=pad?@"上下推　拉近推远":fingers()?@"上下拖、两指开合　拉近推远":@"上下拖、滚轮　拉近推远",*const shut=byTouch()?@"点别处合上":[F(@"按 ⟦%@⟧ 随时翻看，点别处合上",nm(ACT_HELP)) stringByAppendingString:keys?@"　　⟦W A S D⟧ 和方向键一样　　点一下右键　返回上一层":@""];
    NSString *const wide[]={F(@"%@　　%@",turn,zoom),shut},*const slim[]={turn,zoom,@"按住天空停一停，左划换天气，右划换时辰",shut};const int n=near?4:2;
    for(int i=0;i<n;i++)haloed(near?slim[i]:wide[i],W*(near?.53:.56),H-scr.bottom-(36+(near?32:38)*(n-1-i))*u,KAI,22*u,HEX(0xf0dfb6,1),C_);
}
CGImageRef sv_plate(const SVGuide *g,double k){return paint(sv_frame(SV_PLATE),k,^{drawPlate(g);});}

// ---------- 右上角七件：图由 界面/海上图标.py 出，都是 1700 年已有的东西 ----------
// “还没办完的事”那张签上的话。海上挂在日志底下，城里挂在情报上头；有去了就能办的，先说它
static NSString *dueSaid(int n,int ready){return ready?F(@"%d 件能办了",ready):F(@"手上 %d 件事",n);}
static int drawTools(const SVTools *p,SVHit *h){
    int n=0;const int slim=lowPhone();CGRect r=CGRectMake(1280,36,596,slim?96:108);
    if(p->dues){                                            // 从日志那一格底下露出来的一张签，点了翻开那一页。手柄的钮名写在这儿的，让到它下面
        NSString *s=dueSaid(p->dues,p->ready);const CGFloat w=widthOf(s,KAI,24)+40,x=r.origin.x+15+5*82+37-w/2,top=CGRectGetMaxY(r)+(padded()?34:-8);const CGRect g=CGRectMake(x,top,w,padded()?46:56);folio(g);text(s,x+w/2,CGRectGetMaxY(g)-15,KAI,24,hot(11)||p->ready?RED:INK,C_);h[n++]=press(CGRectMake(x,top,w,g.size.height+6),11,"b");}
    folio(r);struct{NSString *s;unsigned short c;const char *key;int ok,on;}T[7]={{F(@"%.0f倍速",p->rate),9,"v",1,p->automatic&&!p->held},{p->held?@"继续":@"暂停",49," ",1,p->held},{p->fixed?@"自由":@"跟随",8,"c",1,p->fixed},{p->hand?@"手动帆":@"自动帆",17,"t",1,p->hand},{@"赏景",3,"f",1,0},{@"日志",37,"l",p->log,0},{@"设置",53,"\033",1,0}};
    for(int i=0;i<7;i++){
        CGRect g=CGRectMake(r.origin.x+15+i*82-(slim?2:0),r.origin.y+(slim?6:12),slim?78:74,84);int at=T[i].ok&&hot(T[i].c);if(T[i].ok){groove(g,at);h[n++]=press(g,T[i].c,T[i].key);}
        static NSString *const A[7]={@"speed",@"pause",@"view",@"trim",@"scene",@"log",@"set"};CGContextSaveGState(cx);if(!T[i].ok)CGContextSetAlpha(cx,.4);CGContextTranslateCTM(cx,CGRectGetMidX(g),g.origin.y+33);if(i==1&&p->held)CGContextRotateCTM(cx,M_PI_2);   // 沙漏放倒就是停住
        CGFloat z=i==1?50:i==2||i==5?61:i==3?54:58;inside(art(F(@"sea/%@.png",A[i])),CGRectMake(-z/2,-z/2,z,z));CGContextRestoreGState(cx);
        text(T[i].s,CGRectGetMidX(g),g.origin.y+76,KAI,slim?19.4:T[i].s.length>3?16.5:18,!T[i].ok?HEX(0x7a5937,.6):at||T[i].on?RED:UMBER,C_);
        if(padded()&&T[i].ok)haloed(nm(TOOL[i]),CGRectGetMidX(g),r.origin.y+r.size.height+26,KAI,18,HEX(0xf0dfb6,1),C_);      // 手柄上是哪个钮，写在底下
    }
    h[n++]=press(r,0,"");return n;
}
CGImageRef sv_dueSlip(int n,int ready,double k,CGSize *size){NSString *s=dueSaid(n,ready);const CGFloat w=widthOf(s,KAI,23)+44,h=46,m=20;*size=CGSizeMake(w+2*m,h+2*m);return paint(CGRectMake(-m,-m,w+2*m,h+2*m),k,^{slip(CGRectMake(0,0,w,h),1);text(s,w/2,31,KAI,23,ready?RED:INK,C_);});}
CGImageRef sv_tools(const SVTools *t,double k){__block SVHit h[9];__block int n;SVHit *to=h;CGImageRef m=paint(sv_frame(SV_TOOLS),k,^{pinned(TR_,^{n=drawTools(t,to);});});moved(TR_,h,n);publish(toolHit,&nTool,h,n);return m;}

// ---------- 设置页 ----------
static int drawPage(const SVMenu *p,SVHit *h){              // 纸在中间那块的正中
    const int first=display_here()?0:3,rows=first?10:11;      // 全屏、画质、拖动转头和末尾的退出游戏只有电脑上有
    int n=0;CGFloat W=570,step=MIN(66,(scr.h/uiOf(CC)-20-186)/(rows-first)),tall=MIN(56,step-6),H=186+step*(rows-first),X=960,x=X-251,x2=X+251;CGRect r=CGRectMake(X-W/2,540-H/2-(first?0:20),W,H);folio(r);rim(CGRectInset(r,13,13),0,HEX(0x5b3a1e,.42),1);
    CGFloat y=r.origin.y;text(@"设置",X,y+76,BRUSH,54,INK,C_);flourish(X,y+104,x2-x,HEX(0x5b3a1e,.8));y+=120;
    struct{NSString *s,*t;const char *key;unsigned short c;}T[11]={{@"全屏显示",p->full?@"现在是全屏":@"现在是窗口","1",18},{@"画质",@(p->look),"2",19},{@"拖动转头",p->drag<0?@"往哪边拖看哪边":@"画面跟着手走","-",27},{@"昼夜流转",p->cycle?@"时辰自己走":@"停在此刻","3",20},{@"少晃",p->steady?@"镜头放稳了":@"关着，头晕就打开","0",29},{@"翻开图解",@"怎么操作","4",21},{@"常有人问",p->book?@"怎么玩":@"进城后再翻","9",25},{@"操作方式",p->hand<0?@"看你在用什么":p->hand==HAND_TOUCH?@"一直按触屏":p->hand==HAND_PAD?@"一直按手柄":@"一直按键盘鼠标","5",23},{@"功能",p->book?@"音量、储存、载入":@"进城后再翻","6",22},{@"回到主菜单",@"先问你要不要存档","7",26},{@"退出游戏",@"先问你要不要存档","8",28}};
    for(int i=first;i<rows;i++){const int ok=(T[i].c!=25&&T[i].c!=22)||p->book;entry(CGRectMake(x,y,x2-x,tall),T[i].s,T[i].t,hand_now()==HAND_KEYS?T[i].key:"",!ok?2:hot(T[i].c));if(ok)h[n++]=press(CGRectMake(x-9,y+2,x2-x+21,tall-4),T[i].c,T[i].key);y+=step;}
    if(getenv("ROW_LOG")){int at=-1,k=0;for(int i=first;i<rows;i++)if((T[i].c!=25&&T[i].c!=22)||p->book){if(hot(T[i].c))at=k;k++;}fprintf(stderr,"ROWS 设置\t%d",at);for(int i=first;i<rows;i++)if((T[i].c!=25&&T[i].c!=22)||p->book){fprintf(stderr,"\t2:%d:0:0:%s/%s/%s",T[i].c,T[i].s.UTF8String,T[i].t.UTF8String,T[i].key);}fputc('\n',stderr);}      // 走查照名字找行，见 ui/logbook/rows.h；第二个数是键码，末一段是键上的字
    text(hand_now()==HAND_TOUCH?@"点别处合上":F(@"点别处或按 ⟦%@⟧ 合上",nm(padded()?ACT_BACK:ACT_SET)),X,CGRectGetMaxY(r)-34,KAI,20,SEPIA,C_);h[n++]=press(r,0,"");return n;
}
static int drawMenu(const SVMenu *p,SVHit *h){
    __block int n=0;fill(HEX(0x120a05,.42));CGContextFillRect(cx,sv_frame(SV_MENU));pinned(CC,^{n=drawPage(p,h);});moved(CC,h,n);return n;
}
CGImageRef sv_menu(const SVMenu *m,double k){__block SVHit h[13];__block int n;SVHit *to=h;CGImageRef i=paint(sv_frame(SV_MENU),k,^{n=drawMenu(m,to);});publish(menuHit,&nMenu,h,n);return i;}

// ---------- 航线图 ----------
static const double AREA[SV_SEAS][4]={STOCK_AREAS,{6200,2000,36600,15000},{33300,2100,49300,14900}};   // 与 界面/海图/制图.py 一致。末一片是太平洋，跨过日期变更线，横的一头过了 40000
static NSString *const AREAS[SV_SEAS]={@"北海",@"地中海",@"非洲",@"印度洋",@"东南亚",@"东亚",@"新大陆",@"全世界",@"太平洋"};
static const int SEAS[SV_SEAS]={0,1,2,3,4,5,6,8,7};         // 顶上那一排的次序：全世界总在末了
int sv_seaNext(int a,int by){int k=0;while(k<SV_SEAS-1&&SEAS[k]!=a)k++;return SEAS[(k+by+SV_SEAS)%SV_SEAS];}
// 这里的 x、y、turn 以格计，一格是 16 个世界坐标；算式在 canvas.h
static CGPoint chartOf(int a,double turn,double mid,double x,double y){return mapPoint(AREA[a],a==7?turn*16:0,mid,x*16,y*16);}
#define MIDMAP 693.                                        // 没放大时眼前正中
static int chQuay;static double chTurn,chMid=MIDMAP;                         // 正画着的这一张；chartSet 记
static CGPoint chartAt(int a,double x,double y){return chartOf(a,chTurn,chMid,x,y);}
int sv_areaAt(double x,double y){static const int T[7]={0,1,3,2,4,5,6};x*=16;y*=16;for(int k=0;k<7;k++){const double *r=AREA[T[k]];if(x>=r[0]&&x<r[2]&&y>=r[1]&&y<r[3])return T[k];}return 7;}
int sv_seaHere(double x,double y,const double (*port)[2],const signed char *home){      // 七片海都不在，看在不在太平洋
    const int a=sea_here(x*16,y*16,AREA,port,home);const double *r=AREA[8],w=x*16+(x*16<r[2]-40000?40000:0);return a==7&&w>=r[0]&&w<r[2]&&y*16>=r[1]&&y*16<r[3]?8:a;
}
int sv_inArea(double x,double y,int a){return a==7||CGRectContainsPoint(CGRectInset(MAP,6,6),chartOf(a,0,MIDMAP,x,y));}
// 城里那张势力图的同一份数：各港的份额、航线、没探明的地方。SEAS_KEEP=文件：抄来的留一份，离屏出图没有内核，就读它
static LBSeas seas;static int seasIn;static double sailing[LB_FLEETS][3];static int nSailing;      // 后两个主线程用
int sv_seas(bool (*ask)(struct LBSeas *)){
    if(!ask){nSailing=0;dispatch_async(sv_desk(),^{seasIn=0;});return 0;}LBSeas *q=calloc(1,sizeof *q);const char *file=getenv("SEAS_KEEP");int ok=ask(q);FILE *f=file?fopen(file,ok?"wb":"rb"):NULL;if(f){if(ok)fwrite(q,sizeof *q,1,f);else ok=fread(q,sizeof *q,1,f)==1;fclose(f);}
    if(!ok){free(q);return 0;}nSailing=q->ch.nSails;for(int i=0;i<nSailing;i++){const LBSail *l=&q->ch.sail[i];sailing[i][0]=l->id;sailing[i][1]=l->x/16;sailing[i][2]=l->y/16;}if(getenv("CHART_LOG")){fprintf(stderr,"CHARTSAIL");for(int i=0;i<nSailing;i++){const LBSail *l=&q->ch.sail[i];fprintf(stderr," %d:%d:%d:%d",l->id,l->kind,l->me||l->info||l->order,l->seen);}fprintf(stderr,"\n");}dispatch_async(sv_desk(),^{seas=*q;seasIn=1;free(q);});return 1;
}
int sv_sails(int area,double (*to)[3]){int n=0;for(int i=0;i<nSailing;i++)if(sv_inArea(sailing[i][1],sailing[i][2],area))memcpy(to[n++],sailing[i],sizeof *to);return n;}
static const LBSail *sailOf(const SVChart *c){if(c->sail&&seasIn)for(int i=0;i<seas.ch.nSails;i++)if(seas.ch.sail[i].id==c->sail-1)return &seas.ch.sail[i];return NULL;}
static unsigned holders(int i){if(seasIn)for(int k=0;k<seas.ch.nPorts;k++)if(seas.ch.port[k].id==i)return seas.ch.port[k].who;return 0;}
static CGPoint seaPoint(float x,float y);
// 三样各摆各的：海图铺满整块屏幕；题字贴左上；右边那张纸贴右边的安全边距，手机上放大，名册少排几行
enum{SHEETX=1384,SHEETW=492,SHARES=104,SHEETEND=78,ENDLEAST=46};      // SHARES：占有率那一块多高。纸底下留多高：用手指的露半行名册，挤的时候少露一点
static CGFloat rowH(const Screen *s){return s->ui>1.25?74:52;}
static CGFloat waresH(const Screen *s){return s->ui>1.25?86:104;}      // 交易所卖的货那一块多高
static CGFloat listY(const Screen *s){return 366+SHARES+waresH(s);}    // 名册从纸面往下多少起
static CGFloat sheetTall(const Screen *s){float r;return screen_nook(s,&r)==BR?s->h-r:s->h;}      // 那张纸摆在多高的一块里：右下角有开孔的（iPhone Duo 合着），整张收在孔上面，照旧贴着右边
static CGFloat sheetK(const Screen *s){return s->ui>1.25?MIN(s->ui*.87,(sheetTall(s)-20)/(listY(s)+rowH(s)+ENDLEAST)):1;}      // 矮到连一行名册都摆不下的，整张收小一点
int sv_rows(const Screen *s){return s->ui>1.25?MAX(1,MIN(10,(int)(((sheetTall(s)-20)/sheetK(s)-listY(s)-ENDLEAST)/rowH(s)+.001))):6;}      // 名册一页几行
static CGFloat sheetEnd(const Screen *s){return s->ui>1.25?MAX(ENDLEAST,MIN(SHEETEND,(sheetTall(s)-20)/sheetK(s)-listY(s)-rowH(s)*sv_rows(s))):SHEETEND+36;}
static void laid(CGAffineTransform t,SVHit *h,int *n,void(^draw)(void)){   // 画一组，能点的地方跟着搬到画布上
    const int from=*n;CGContextSaveGState(cx);CGContextConcatCTM(cx,t);draw();CGContextRestoreGState(cx);for(int i=from;i<*n;i++)h[i].r=CGRectApplyAffineTransform(h[i].r,t);
}
// 名胜、奇观的名字：只写在自己记号的正右、正左、正下、正上，而且旁边没有别家的记号挨得更近；写不下就不写，免得认错
static void sightTag(int i,const CGPoint *s,const int *in){
    const CGFloat z=legible(21*tagK),w=widthOf(at_(i),KAI,z),h=z+4,x=s[i].x,y=s[i].y,g=tagK;const CGRect c[4]={CGRectMake(x+23*g,y-h/2,w,h),CGRectMake(x-23*g-w,y-h/2,w,h),CGRectMake(x-w/2,y+15*g,w,h),CGRectMake(x-w/2,y-24*g-h,w,h)};
    for(int k=0;k<4;k++){if(clash(c[k]))continue;int near=0;for(int j=0;j<nPort&&!near;j++)near=j!=i&&in[j]&&CGRectContainsPoint(CGRectInset(c[k],-24,-20),s[j]);if(near)continue;if(nTaken<260)taken[nTaken++]=c[k];tagInk(at_(i),c[k],z);return;}
}
// 城名：六个位置里挑一个空的，而且离自己的记号比离别家的近，免得认错。手机上字大，挤着的小港挑不出来就不写，放大了再出；大港退一步，空着就写
static void townTag(int i,const CGPoint *s,const int *in){
    const CGFloat z=legible(21*tagK),w=widthOf(at_(i),KAI,z),h=z+4,x=s[i].x,y=s[i].y,g=25*tagK;const CGRect c[6]={CGRectMake(x+g,y-h/2,w,h),CGRectMake(x-g-w,y-h/2,w,h),CGRectMake(x-w/2,y-g-h,w,h),CGRectMake(x-w/2,y+g,w,h),CGRectMake(x+g*.7,y-g*.7-h,w,h),CGRectMake(x+g*.7,y+g*.7,w,h)};
    for(int pass=0;pass<2;pass++){if(pass&&tagK>1&&!port[i].big)return;
        for(int k=0;k<6;k++){if(clash(c[k]))continue;int near=0;if(!pass)for(int j=0;j<nPort&&!near;j++)if(j!=i&&in[j]){const CGFloat dx=MAX(0,MAX(c[k].origin.x-s[j].x,s[j].x-CGRectGetMaxX(c[k]))),dy=MAX(0,MAX(c[k].origin.y-s[j].y,s[j].y-CGRectGetMaxY(c[k])));near=hypot(dx,dy)<g*1.25;}
            if(near)continue;if(nTaken<260)taken[nTaken++]=c[k];tagInk(at_(i),c[k],z);return;}}
}
// 三层：底图（显卡直接推大、挪动，跟手）、图上的线和记号（跟着重画，字不变大）、压在上头的标题和右边那张纸
typedef struct{CGFloat z,tall,left,top,edge;CGAffineTransform way;}ChartSeat;      // edge：图露到哪里为止，纸收着就只让开一条边
static _Atomic int chartSlim;void sv_chartSlim(int on){atomic_store(&chartSlim,on);if(!on)edgeShy(0,0,0,0);}      // 右边那张纸收着没有
static ChartSeat chartSeat(const Screen *s){      // z 右边那张纸放大几倍，left 它从哪儿起，way 海图 → 画布
    ChartSeat q;q.z=sheetK(s);q.tall=listY(s)+rowH(s)*sv_rows(s)+sheetEnd(s);q.left=s->w-MAX((q.z>1?14:44)*q.z,screen_clear(s,TR_).right)-SHEETW*q.z;q.top=(sheetTall(s)-q.tall*q.z)/2;q.way=chartOn(s->w,s->h,q.left-6);q.edge=atomic_load(&chartSlim)?s->w-slimOf(q.z,s->tap,s->right):q.left;return q;
}
static CGFloat midOf(const Screen *s,const ChartSeat *q){return atomic_load(&chartSlim)?((MAX(s->left,0)+q->edge)/2-q->way.tx)/q->way.a:MIDMAP;}      // 看得见的那一块当中，海图上的单位
static CGFloat markK(const Screen *s){const ChartSeat q=chartSeat(s);return MAX(1,MIN(1.6,q.z/q.way.a));}      // 手机上记号和地名大几倍：和右边名册的字差不多大
static CGAffineTransform chartWay;static int chartArea=-1;static double chartFree;static CGAffineTransform chartZoom={1,0,0,1,0,0};      // 眼前这张图是哪一片、怎么摆的、放大了多少
static CGPoint zoomed(CGPoint p){return CGPointApplyAffineTransform(p,chartZoom);}
static CGPoint chartNear(int a,double x,double y){return zoomed(chartAt(a,x,y));}
// 推拉的算式在 canvas.h，和城里那张同一份
void sv_chartHold(const Screen *s,float *zoom,float *tx,float *ty){chartHold(chartSeat(s).way,s->w,s->h,zoom,tx,ty);}
void sv_chartGrow(const Screen *s,double x,double y,double by,float *zoom,float *tx,float *ty){chartGrow(chartSeat(s).way,s->w,s->h,x,y,by,zoom,tx,ty);}
void sv_chartDrag(const Screen *s,double dx,double dy,float *zoom,float *tx,float *ty){chartDrag(chartSeat(s).way,s->w,s->h,dx,dy,zoom,tx,ty);}
// 选中的那处出了看得见的一块，就挪到当中
void sv_chartShow(const Screen *s,int area,double turn,double x,double y,float *zoom,float *tx,float *ty){
    if(*zoom<=1)return;const ChartSeat q=chartSeat(s);const CGPoint b=chartOf(area,turn,(midOf(s,&q)-*tx)/ *zoom,x,y),p=CGPointApplyAffineTransform(CGPointMake(b.x**zoom+*tx,b.y**zoom+*ty),q.way);const CGRect in=CGRectMake(MAX(60,s->left+40)*1.,190*MIN(q.z,1.4),q.edge-140,s->h-330*MIN(q.z,1.4));
    if(CGRectContainsPoint(in,p))return;*tx+=(CGRectGetMidX(in)-p.x)/q.way.a;*ty+=(CGRectGetMidY(in)-p.y)/q.way.a;sv_chartHold(s,zoom,tx,ty);
}
// 世界图：手拖了画布上 dx 宽，等于转几格；照 from 转的画，眼下转到了 to，差画布上多宽
double sv_chartTurns(const Screen *s,double dx,float zoom){return dx/chartSeat(s).way.a/zoom*WORLD_U/16;}
double sv_chartFace(double now,double at,double lo,double hi){return worldTurn(now*16,at*16,lo*16,hi*16)/16;}
double sv_chartSlide(const Screen *s,double from,double to,float zoom){return remainder(from-to,2500)*16/WORLD_U*zoom*chartSeat(s).way.a;}
CGRect sv_worldRect(const Screen *s,float zoom,float tx,float ty){const ChartSeat q=chartSeat(s);return CGRectMake((ROUND.origin.x*zoom+tx)*q.way.a+q.way.tx,(ROUND.origin.y*zoom+ty)*q.way.a+q.way.ty,ROUND.size.width*zoom*q.way.a,ROUND.size.height*zoom*q.way.a);}
CGPoint sv_chartSpot(const Screen *s,int area,double turn,double x,double y,float zoom,float tx,float ty){const ChartSeat q=chartSeat(s);const CGPoint b=chartOf(area,turn,(midOf(s,&q)-tx)/zoom,x,y);return CGPointApplyAffineTransform(CGPointMake(b.x*zoom+tx,b.y*zoom+ty),q.way);}      // 海图上的一格落在画布哪儿
void sv_chartShy(const Screen *s){const ChartSeat q=chartSeat(s);if(atomic_load(&chartSlim))edgeShy(q.edge/s->w,(q.top-8*q.z)/s->h,1,(q.top+(q.tall+8)*q.z)/s->h);}      // 收着的那一条，见 marks.h 的 edgeShy
int sv_chartOver(const Screen *s,double x){return x<chartSeat(s).edge-6;}      // 指着的是图，不是右边那张纸
CGRect sv_chartRect(const Screen *s,float zoom,float tx,float ty){      // 整张底图摆在画布哪儿
    const ChartSeat q=chartSeat(s);return CGRectMake((CHART.origin.x*zoom+tx)*q.way.a+q.way.tx,(CHART.origin.y*zoom+ty)*q.way.a+q.way.ty,CHART.size.width*zoom*q.way.a,CHART.size.height*zoom*q.way.a);
}
static CGFloat headY(int book);                            // 顶上那一排放大几倍；它连同外面能点的一圈，到 104 为止
static void chartSet(const SVChart *c,int marks){
    const ChartSeat q=chartSeat(&scr);const CGFloat z=c->zoom>1?c->zoom:1;tagK=c->area==7?1:markK(&scr);chartWay=q.way;chartFree=q.edge-6;chQuay=c->quay;if(!marks)return;      // 放大多少只由记号那一层说了算：点海面时照它换算
    chTurn=c->turn;chMid=(midOf(&scr,&q)-(z>1?c->tx:0))/z;chartArea=c->area;chartZoom=CGAffineTransformMake(z,0,0,z,z>1?c->tx:0,z>1?c->ty:0);mapRoom=MAP;if(c->slim)mapRoom.size.width=(q.edge-24-q.way.tx)/q.way.a-mapRoom.origin.x;if(z>1.001){const CGFloat t=112*headY(c->book);mapRoom=CGRectApplyAffineTransform(CGRectMake(MAX(scr.left,0)+10,t,q.edge-24-MAX(scr.left,0),scr.h-t-10),CGAffineTransformInvert(q.way));}
}
int sv_chartAt(double x,double y,double *cx,double *cy){
    if(chartArea<0||x>=chartFree)return 0;CGPoint p=CGPointApplyAffineTransform(CGPointMake(x,y),CGAffineTransformInvert(chartWay));if(!CGRectContainsPoint(mapRoom,p))return 0;p=CGPointApplyAffineTransform(p,CGAffineTransformInvert(chartZoom));
    const double *r=AREA[chartArea],u=mapUnit(r);*cx=((p.x-700)*u+(r[0]+r[2])/2)/16+(chartArea==7?chTurn:0);*cx-=floor(*cx/2500)*2500;*cy=((p.y-548)*u+(r[1]+r[3])/2)/16;return 1;      // chartAt 反过来
}
#define GROUP(g) ((g)!=7?AREAS[g]:@"七海之外")
static void groupHead(int g,CGFloat x,CGFloat x2,CGFloat b,int on){      // 名册上一片海的题头
    const CGFloat w=text(GROUP(g),x,b,BRUSH,30,on?RED:UMBER,L_);rule(x+w+14,b-9,x2,b-9,HEX(0x5b3a1e,.35),1);
}
static CGPoint seaPoint(float x,float y){return chartNear(chartArea,x/16,y/16);}
static void unknownSign(CGFloat x,CGFloat y,CGFloat k){       // 没到过的小港（瞬间移动开着才画）：虚线小圈里一个问号
    y=YY(y);CGContextSaveGState(cx);const CGFloat r=12*k,d[2]={4*k,3*k};fill(HEX(0xf6e6be,.75));CGContextFillEllipseInRect(cx,CGRectMake(x-r,y-r,2*r,2*r));CGContextSetLineDash(cx,0,d,2);ink(HEX(0x5b3a1e,.9),1.5);CGContextStrokeEllipseInRect(cx,CGRectMake(x-r,y-r,2*r,2*r));CGContextRestoreGState(cx);
    const CGFloat was=leastText;leastText=0;text(@"？",x,y+6*k,KAI,17*k,UMBER,C_);leastText=was;
}
static int chartLog(void){static int on=-1;if(on<0)on=getenv("CHART_LOG")!=NULL;return on;}
// 图边上“去某某海”：画法在 marks.h，和城里的物价情报同一份。ask：只问占哪几块
static void chartGates(int a,CGRect v,CGFloat z,SVHit *h,int *n,int ask){
    if(!seasIn||a>6)return;const CGAffineTransform back=CGAffineTransformInvert(chartWay);SeaGate g[8];int next[8];memcpy(next,seas.ch.next[a],sizeof next);
    const int m=seaGates(next,^NSString*(int to){return AREAS[to];},v,z,^int(CGRect q){const CGRect r=CGRectApplyAffineTransform(q,back);for(int i=0;i<nPort;i++)if(port[i].kind>=0){const CGPoint p=chartAt(a,port[i].x,port[i].y);if(CGRectContainsPoint(CGRectInset(r,-22*tagK,-20*tagK),CGPointMake(p.x,p.y-8*tagK)))return 1;}return 0;},hotAt-1001-SEA_HEAD,RED,!ask,g);
    for(int i=0;i<m;i++){SVHit k=press(g[i].tap,1,"");k.pick=SEA_HEAD+g[i].to;h[(*n)++]=k;const CGRect q=g[i].word;if(!ask&&chartLog())fprintf(stderr,"CHARTGATE %d %d %d %.0f %.0f %.0f %.0f %.0f %.0f\n",a,g[i].side,g[i].to,q.origin.x,q.origin.y,q.size.width,q.size.height,scr.w,scr.h);}      // 走查用：哪片海、哪个方向、去哪儿、字占着哪一块、画布多大
}
// 顶上那一排（页名、八片海、各家势力）怎么摆：放不下就不写页名、不画键帽，八片海直接点；还放不下，整排收小（y）
typedef struct{int tip,caps,lean;CGFloat head,o,mw,tw,names,cw,gap,y;}HeadRow;
static NSString *powersKey(void){return hand_now()==HAND_KEYS?@"⟦T⟧　各家势力":padded()?F(@"⟦%@⟧　各家势力",nm(ACT_SET)):@"各家势力";}
static HeadRow headRow(int book){
    const ChartSeat q=chartSeat(&scr);HeadRow r={.tip=byTouch(),.head=MAX(0,scr.left-44*q.z),.mw=book?widthOf(powersKey(),KAI,20)+30:0,.tw=widthOf(@"航线图",BRUSH,54)};r.caps=!r.tip;for(int i=0;i<SV_SEAS;i++)r.names+=widthOf(AREAS[i],KAI,24);r.cw=r.caps?96:0;
    const CGFloat o=r.o=r.tip?80+(chQuay?widthOf(@"回港",BRUSH,36)+10:0):0,full=60+o+r.tw+24+r.names+SV_SEAS*26+r.cw+20+18+r.mw,slim=48+o+r.names+SV_SEAS*16+20+12+r.mw,room=q.left-r.head-10;r.lean=room/full<q.z*.86;r.gap=r.lean?16:26;r.y=MIN(q.z,room/(r.lean?slim:full));return r;
}
static CGFloat headY(int book){return headRow(book).y;}
static CGRect gateRoom(const ChartSeat *q,CGFloat y){const CGFloat t=108*y,l=MAX(scr.left,10);return CGRectMake(l,t,q->edge-20-l,scr.h-MAX(scr.bottom,14)-t);}
static double chartClock(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec*1e-6;}
static SVHit markHit[220],pageHit[120];static int nMark,nPage;
static void chartHits(void){                               // 压在上头的先认。走查用：记号从第几个起
    static SVHit all[340];int k=0;for(int i=0;i<nPage&&k<340;i++)all[k++]=pageHit[i];const int top=k;for(int i=0;i<nMark&&k<340;i++)all[k++]=markHit[i];publish(chartHit,&nChart,all,k);atomic_store(&chartTop,top);
    if(chartLog()){fprintf(stderr,"CHARTHIT");for(int i=0;i<k;i++)if(all[i].pick>=0)fprintf(stderr," %d:%d:%.2f:%.2f",all[i].pick,all[i].code?1:all[i].r.size.width>300?2:0,100*CGRectGetMidX(all[i].r)/scr.w,100*CGRectGetMidY(all[i].r)/scr.h);fprintf(stderr,"\n");for(int i=0;i<k;i++)if(all[i].code==11)fprintf(stderr,"CHARTPIN %.2f %.2f\n",100*CGRectGetMidX(all[i].r)/scr.w,100*CGRectGetMidY(all[i].r)/scr.h);for(int i=0;i<top;i++)if(all[i].code==3)fprintf(stderr,"CHARTEAR %.2f %.2f\n",100*CGRectGetMidX(all[i].r)/scr.w,100*MIN(CGRectGetMidY(all[i].r),all[i].r.origin.y+60)/scr.h);}      // 末了是“设为方位标”那颗钮
}
static void bigger(CGFloat x,CGFloat y,CGFloat k,void(^draw)(void)){if(k==1){draw();return;}CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGContextScaleCTM(cx,k,k);CGContextTranslateCTM(cx,-x,-y);draw();CGContextRestoreGState(cx);}
// 标题栏、右边那张纸都压不着的一块
static CGRect openRoom(int book){const ChartSeat q=chartSeat(&scr);return CGRectIntersection(mapRoom,CGRectApplyAffineTransform(gateRoom(&q,headRow(book).y),CGAffineTransformInvert(chartWay)));}
// 图上的舰队：看得见哪些、什么颜色、几支算一处，都照城里那张势力图。停在港里的靠在城边空着的一侧，在海上的画在原处，压着别的记号才挪开一点
static CGPoint drawSails(const SVChart *c,const CGPoint *s,const int *in,CGPoint me_,SVHit *h,int *np){
    typedef struct{CGPoint at;int port,n,id[24];}Herd;static Herd q[LB_FLEETS];int m=0;const CGRect room=openRoom(c->book);
    const CGFloat B=tagK,z=42*MIN(B,1.35),near=24*B;const LBSail *const now=sailOf(c);CGPoint aim=now&&now->me?me_:CGPointMake(-1e5,-1e5);if(!seasIn)return aim;
    for(int i=0;i<seas.ch.nSails;i++){const LBSail *l=&seas.ch.sail[i];if(l->me)continue;const CGPoint p=seaPoint(l->x,l->y);if(!CGRectContainsPoint(CGRectInset(mapRoom,6,6),p))continue;
        int town=-1;CGFloat best=near;if(c->area<7)for(int j=0;j<97&&j<nPort;j++)if(in[j]){const CGPoint o=chartNear(c->area,port[j].x,port[j].y);const CGFloat d=hypot(o.x-p.x,o.y-p.y);if(d<best){best=d;town=j;}}
        int k=0;while(k<m&&(town>=0?q[k].port!=town:q[k].port>=0||hypot(q[k].at.x-p.x,q[k].at.y-p.y)>=near))k++;if(k==m){q[m++]=(Herd){.at=town>=0?s[town]:p,.port=town};}if(q[k].n<24)q[k].id[q[k].n++]=i;}
    for(int k=0;k<m;k++){Herd *g=&q[k];const CGFloat x=g->at.x,y=g->at.y,e=15*B;CGRect r[17];int nr=0,pick=0,at=-1;
        if(g->port>=0){const CGRect b[8]={{{x+e,y-z*.5},{z,z}},{{x-e-z,y-z*.5},{z,z}},{{x-z/2,y-28*B-z},{z,z}},{{x-z/2,y+10*B},{z,z}},{{x+e*.8,y-16*B-z},{z,z}},{{x-e*.8-z,y-16*B-z},{z,z}},{{x+e*.8,y+8*B},{z,z}},{{x-e*.8-z,y+8*B},{z,z}}};memcpy(r,b,sizeof b);nr=8;}
        else{r[nr++]=CGRectMake(x-z/2,y-z*.62,z,z);for(int t=0;t<16;t++){const CGFloat a=t*M_PI_4,d=(t<8?.55:.95)*z;r[nr++]=CGRectOffset(r[0],cos(a)*d,sin(a)*d);}}
        CGFloat least=1e9;for(int t=0;t<nr&&least>0;t++){CGFloat over=CGRectContainsRect(room,r[t])?0:1e4;for(int j=0;j<nTaken;j++){const CGRect o=CGRectIntersection(CGRectInset(r[t],4,4),taken[j]);if(!CGRectIsNull(o))over+=o.size.width*o.size.height;}if(over<least){least=over;pick=t;}}if(least>=1e4)continue;      // 整个压在标题栏或纸底下的不画：看不见，也点不中
        for(int t=0;t<g->n;t++)if(&seas.ch.sail[g->id[t]]==now)at=t;const LBSail *l=&seas.ch.sail[g->id[MAX(0,at)]];const CGRect b=r[pick];if(at>=0){aim=CGPointMake(CGRectGetMidX(b),CGRectGetMidY(b));halo(aim.x,aim.y,z*.76);}
        CGContextSaveGState(cx);lift(3,8,.8);inside(art(shipArt(l->type[0])),b);CGContextRestoreGState(cx);const CGFloat u=z/42;swatch(CGRectMake(CGRectGetMidX(b)-15*u,CGRectGetMaxY(b)-3*u,30*u,8*u),2.5*u,l->kind);if(nTaken<260)taken[nTaken++]=CGRectMake(b.origin.x,b.origin.y,z,z+6*u);
        if(g->n>1){const CGRect n=CGRectMake(CGRectGetMaxX(b)-9*u,b.origin.y-4*u,24*u,24*u);box(n,12*u,HULL);rim(n,12*u,HEX(0xe3bd7c,1),1.3);text(F(@"%d",g->n),CGRectGetMidX(n),n.origin.y+18*u,NUM,17*u,CREAM,C_);}
        SVHit t=press(CGRectInset(b,-2,-4),0,"");t.pick=SAIL_HEAD+seas.ch.sail[g->id[at<0?0:(at+1)%g->n]].id;h[(*np)++]=t;}      // 再点一下，换这一处的下一支
    return aim;
}
// 运河：没通是两头往中间伸的干沟，通了是一道水。海图上才十来格长，画粗一点才看得见
static void canalLine(int a){
    for(int i=CHART_SITES;i<nPort;i++)if(port[i].dug>0&&port[i].kind>=0){
        const double x0=port[i].x,y0=port[i].y,x1=port[i].ex,y1=port[i].ey,g=.5*(port[i].dug>1?1:MIN(1,MAX(0,(port[i].dug-.1)/.6)));const CGPoint p0=chartNear(a,x0,y0),p1=chartNear(a,x1,y1);if(!CGRectContainsPoint(mapRoom,p0)&&!CGRectContainsPoint(mapRoom,p1))continue;
        const CGFloat w=MAX(3.2,MIN(9,hypot(p1.x-p0.x,p1.y-p0.y)*.16));CGContextSaveGState(cx);CGContextSetLineCap(cx,kCGLineCapButt);
        for(int e=0;e<2;e++){const CGPoint f=e?p1:p0,t=chartNear(a,e?x1-(x1-x0)*g:x0+(x1-x0)*g,e?y1-(y1-y0)*g:y0+(y1-y0)*g);for(int k=0;k<2;k++){CGContextSetLineWidth(cx,k?w:w+2.6);const Ink q=k?port[i].dug>1?HEX(0x6fa3a8,1):HEX(0xb98a55,1):HEX(0x5a3a1e,.85);CGContextSetRGBStrokeColor(cx,q.r,q.g,q.b,q.a);CGContextMoveToPoint(cx,f.x,f.y);CGContextAddLineToPoint(cx,t.x,t.y);CGContextStrokePath(cx);}}
        CGContextRestoreGState(cx);}
}
static void drawMarks(const SVChart *c){
    int a=c->area;__block SVHit H_[220];__block int N_=0;SVHit *const h=H_;int *const np=&N_;
    #define n (*np)
    chartSet(c,1);const double began=chartClock();const CGFloat B=tagK;
    laid(chartWay,h,np,^{const unsigned me=seasIn?1u<<seas.ch.me:0;const double span_=chartZoom.a/mapUnit(AREA[a]);canalLine(a);if(seasIn&&a<7)seaLanes(&seas.ch,a,me,T_OURS,span_,seaPoint);if(seasIn)seaTold(&seas.ch,span_,seaPoint);
    const LBSail *const look=sailOf(c);const int off=c->sea||look;      // off：选中的不是一座港
    // 航线从去处倒着往回接，一点挨一点地量，过了图边（日期变更线）也不断
    static CGPoint q[SV_PATH];const int m=c->path;for(int i=0;i<m;i++)q[i]=chartNear(a,c->px[i],c->py[i]);mapJoin(q,m,m-1,span_,^double(int i){return c->px[i]*16;});
    // 一片海里邻海的港淡淡画出，点了就翻过去。全世界那张照原版只画七片海的框，不画港，点框进那片海；选中的那处总画，补给站和名胜照画
    // 大本营在塔希提的，整张世界图上落在左边框外头：记号靠在点得着的那一块边上，放大了照真位置
    const CGRect open=openRoom(c->book);
    static CGPoint s[SV_SPOTS];static int in[SV_SPOTS],pale[SV_SPOTS];nTaken=0;for(int i=0;i<nPort;i++){s[i]=chartNear(a,port[i].x,port[i].y);if(a==7&&port[i].own&&chartZoom.a<1.001)s[i].x=MAX(CGRectGetMinX(open)+30,MIN(CGRectGetMaxX(open)-30,s[i].x));const int town=i<97,mine=i==c->to&&!off;in[i]=port[i].kind>=0&&(a!=7||!town||mine)&&CGRectContainsPoint(CGRectInset(mapRoom,6,6),s[i]);pale[i]=town&&a!=7&&port[i].area!=a&&!mine;}
    CGRect sea[SV_SEAS];if(a==7)for(int i=0;i<SV_SEAS;i++)if(i!=7){const double *r=AREA[i],w=(r[2]-r[0])/WORLD_U*chartZoom.a;const CGPoint p=chartNear(7,(r[0]+r[2])/32,r[1]/16),e=chartNear(7,(r[0]+r[2])/32,r[3]/16);sea[i]=CGRectMake(p.x-w/2,p.y,w,e.y-p.y);if(i<7)seaFrame(sea[i],hotAt==1001+SEA_HEAD+i);}
    if(a==7)for(int i=0;i<SV_SEAS;i++)if(i!=7){CGPoint q=CGPointMake(CGRectGetMidX(sea[i]),CGRectGetMidY(sea[i]));const CGPoint g=look?seaPoint(look->x,look->y):c->sea?chartNear(a,c->sx,c->sy):s[c->to];if(fabs(q.x-g.x)<75&&fabs(q.y-g.y)<60)q.y=g.y+(q.y<g.y?-70:60);if(!CGRectContainsPoint(CGRectInset(mapRoom,40,0),q))continue;      // 海名在框当中，让开选中的那处；转到外头的不写
        SVHit k=press(seaName(AREAS[i],q,hotAt==1001+SEA_HEAD+i),1,"");k.pick=SEA_HEAD+i;h[n++]=k;}      // 能点的先登记的先认：海名、图上的记号、整个框
    if(c->ok&&m>1&&!look)trackRound(q,m,0,40000*span_);
    if(a<7){SVHit g[8];int m=0;const ChartSeat q=chartSeat(&scr);chartGates(a,gateRoom(&q,headRow(c->book).y),MAX(1,q.z*.9),g,&m,1);for(int i=0;i<m&&nTaken<260;i++)taken[nTaken++]=CGRectApplyAffineTransform(CGRectInset(g[i].r,16,2),CGAffineTransformInvert(chartWay));}      // 图边“去某某海”占着的地方，城名让开
    static CGPoint own[SV_SPOTS];memcpy(own,s,sizeof own);      // 挤在一起的互相让开，让得再多也不离开自己的地方太远
    for(int t=0;t<8;t++)for(int i=0;i<nPort;i++)if(in[i])for(int j=0;j<i;j++)if(in[j]){double x=s[i].x-s[j].x,y=s[i].y-s[j].y,d=hypot(x,y),k=((a==7?16:36*B)-d)/4;if(k<=0||d<.1)continue;x*=k/d;y*=k/d;s[i].x+=x;s[i].y+=y;s[j].x-=x;s[j].y-=y;}
    for(int i=0;i<nPort;i++)if(in[i]){const double x=s[i].x-own[i].x,y=s[i].y-own[i].y,d=hypot(x,y),k=26*B/MAX(d,26*B);s[i]=CGPointMake(own[i].x+x*k,own[i].y+y*k);}
    for(int i=0;i<nPort;i++)if(in[i]&&nTaken<260)taken[nTaken++]=CGRectMake(s[i].x-17*B,s[i].y-26*B,34*B,36*B);
    for(int pass=0;pass<2;pass++)for(int i=0;i<nPort;i++)if(in[i]&&(i==c->to&&!off)==pass){
        const int town=i<97&&!port[i].kind;bigger(s[i].x,s[i].y,B,^{if(pass)halo(s[i].x,s[i].y-5,32);
        if(town&&!port[i].seen&&!port[i].big)unknownSign(s[i].x,s[i].y-2,pale[i]?.8:1);else if(pale[i])city(s[i].x,s[i].y,.8,port[i].big,0,1);else signAt(i,s[i].x,s[i].y,a==7&&!pass?.62:.98,(seasIn?port[i].big:pass||i==c->from),seasIn?(holders(i)&me)!=0:i==c->from);});
        CGFloat half=20*B;for(int j=0;j<nPort;j++)if(j!=i&&in[j])half=MIN(half,MAX(9,MAX(fabs(s[j].x-s[i].x),fabs(s[j].y-s[i].y))/2));      // 挨着的两座各占一半，谁也不盖住谁
        SVHit k=press(CGRectMake(s[i].x-half,s[i].y-7*B-half,2*half,2*half),0,"");k.pick=i;if((i!=c->from||!c->moored)&&CGRectContainsPoint(open,CGPointMake(s[i].x,s[i].y-7*B)))h[n++]=k;}      // 整个压在标题栏底下的，看不见也点不中
    CGPoint me_=chartNear(a,c->x,c->y);if(in[c->from]&&hypot(me_.x-s[c->from].x,me_.y-s[c->from].y)<26*B)me_=CGPointMake(s[c->from].x-44*B,s[c->from].y-4);
    if(chartLog()&&m>1){const CGPoint o=chartNear(a,c->x,c->y),e=c->sea?chartNear(a,c->sx,c->sy):s[c->to];fprintf(stderr,"CHARTWAY %d 头离船 %.1f 尾离去处 %.1f 船 %.1f 去处 %.1f,%.1f 露 %d\n",m,hypot(q[0].x-o.x,q[0].y-o.y),hypot(q[m-1].x-e.x,q[m-1].y-e.y),c->x,(e.x*chartWay.a+chartWay.tx)*100/scr.w,(e.y*chartWay.a+chartWay.ty)*100/scr.h,CGRectContainsPoint(mapRoom,o)*2+CGRectContainsPoint(mapRoom,e));}
    if(chartLog()){const CGPoint v=CGPointApplyAffineTransform(me_,chartWay);fprintf(stderr,"CHARTSHIP %.2f %.2f %.1f\n",v.x*100/scr.w,v.y*100/scr.h,c->turn);}
    if(CGRectContainsPoint(mapRoom,me_)){CGRect r=CGRectMake(me_.x-29*B,me_.y-36*B,58*B,58*B);CGContextSaveGState(cx);lift(3,8,.8);inside(art(hullPic(c->hull)),r);CGContextRestoreGState(cx);swatch(CGRectMake(me_.x-17*B,me_.y+15*B,34*B,8*B),2.5*B,1);if(nTaken<260)taken[nTaken++]=r;if(look&&look->me)halo(me_.x,me_.y-7*B,32*B);if(seasIn)for(int i=0;i<seas.ch.nSails;i++)if(seas.ch.sail[i].me){SVHit t=press(CGRectInset(r,6*B,6*B),0,"");t.pick=SAIL_HEAD+seas.ch.sail[i].id;h[n++]=t;}}
    const CGPoint *const at_s=s;const int *const in_s=in;CGPoint (^const ships)(void)=^{return drawSails(c,at_s,in_s,me_,h,np);};      // 先写选中的那座和大港的名字，再放船，末了写小港：挤的时候大港不丢名字
    static int written;written=0;void (^const names)(int)=^(int big){for(int i=0;i<nPort;i++)if(in_s[i]&&!pale[i]&&(i!=c->to||off)&&(port[i].big||i==c->from)==big){const int was=nTaken;if(port[i].kind>SPOT_CAMP)sightTag(i,at_s,in_s);else townTag(i,at_s,in_s);written+=nTaken>was;}};
    if(look)names(1);const CGPoint fleet=look?ships():CGPointZero;const CGPoint aim=look?fleet:c->sea?chartNear(a,c->sx,c->sy):s[c->to];const int here=CGRectContainsPoint(mapRoom,aim);if(c->sea&&!look&&here){halo(aim.x,aim.y,28);const CGPoint t[4]={{aim.x,aim.y-9},{aim.x+9,aim.y},{aim.x,aim.y+9},{aim.x-9,aim.y}};poly(t,4,RED);}      // 图上点的一处海面
    if(off?here:in[c->to]){                              // 选中的名字：右、左、下、上，挑一处不压着别的
        const int spot=c->sea&&!look,face_=spot&&!c->lost?KAI:BRUSH;NSString *t=look?zh(look->name):spot?c->lost?@(c->name):tidy(geo(c->sx*16,c->sy*16)):at_(c->to);const CGFloat tz=face_==KAI?32:36,w=widthOf(t,face_,tz);const CGFloat edge=(chartFree-chartWay.tx)/chartWay.a-14;CGPoint at[12]={{aim.x+46*B,aim.y+10},{aim.x-46*B-w,aim.y+10}};int na=2,k=0;for(int d=0;d<5;d++)for(int up=0;up<2;up++){static const CGFloat D[5]={0,.25,-.25,.45,-.45};at[na++]=CGPointMake(aim.x-w/2+D[d]*w,up?aim.y-50*B:aim.y+36+38*B);}
        while(k<na){const CGRect r=CGRectMake(at[k].x-4,at[k].y-32,w+8,42);int bad=CGRectGetMaxX(r)>edge||r.origin.x<CGRectGetMinX(mapRoom)||r.origin.y<CGRectGetMinY(mapRoom)||CGRectGetMaxY(r)>CGRectGetMaxY(mapRoom);for(int t=0;t<nTaken&&!bad;t++)bad=CGRectIntersectsRect(r,taken[t]);if(!bad)break;k++;}if(k==na)k=aim.x+46*B+w>edge;
        const CGFloat x=at[k].x,y=at[k].y;CGContextSaveGState(cx);CGContextSetShadowWithColor(cx,CGSizeZero,7,(__bridge CGColorRef)(id)CFBridgingRelease(CGColorCreateSRGB(.98,.92,.76,1)));for(int k=0;k<5;k++)text(t,x,y,face_,tz,RED,L_);CGContextRestoreGState(cx);if(nTaken<260)taken[nTaken++]=CGRectMake(x-4,y-32,w+8,42);}
    if(!look){names(1);ships();}names(0);
    if(a==7&&!c->leap)for(int i=0;i<7;i++){      // 太平洋太大，和东亚、新大陆叠着，框不画，点海名或顶上那排进去
        const CGRect r=CGRectIntersection(sea[i],mapRoom);if(CGRectIsEmpty(r))continue;SVHit k=press(r,1,"");k.pick=SEA_HEAD+i;h[n++]=k;}
    if(chartLog())fprintf(stderr,"CHARTNAMES %d %d\n",a,written);});
    memcpy(markHit,h,n*sizeof *h);nMark=n;chartHits();if(chartLog())fprintf(stderr,"CHARTDRAW %d %.1f ms\n",a,chartClock()-began);
    #undef n
}
static void foldMark(CGFloat x2,CGFloat y,SVHit *h,int *np){if(byTouch())return;const CGFloat w=text(chQuay?@"回港":@"收起",x2-5,y-5,BRUSH,28,RED,R_);const CGRect r=CGRectMake(x2-w-20,y-38,w+30,44);groove(r,hot(46));h[(*np)++]=press(r,46,"m");}
// 右边那张纸写一支舰队：牌子和势力图同一张。手机上纸矮，写不下就整张收小一点
static void sailSheet(const LBSail *l,CGRect sh,CGFloat x,CGFloat x2,CGFloat y,SVHit *h,int *np){
    const CGFloat need=112+(*l->purpose||*l->to?52:0)+48+(l->n?MIN(l->n,5)*62:44)+(l->cash?170:0),u=MIN(1,(sh.size.height-48-84)/need);
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGContextScaleCTM(cx,u,u);cardSail(l,0,(x2-x)/u,0);CGContextRestoreGState(cx);
    const CGFloat b=CGRectGetMaxY(sh)-32;const CGRect g=CGRectMake(x-10,b-32,150,46);text(@"港口名册",CGRectGetMidX(g),b,KAI,24,RED,C_);groove(g,hotAt==1001+SAIL_OFF);SVHit t=press(g,0,"");t.pick=SAIL_OFF;h[(*np)++]=t;foldMark(x2,CGRectGetMaxY(sh)-30,h,np);
}
static void drawTop(const SVChart *c){
    const LBSail *const fleet=sailOf(c);
    int a=c->area;__block SVHit H_[220];__block int N_=0;SVHit *const h=H_;int *const np=&N_;
    #define n (*np)
    chartSet(c,0);const ChartSeat seat=chartSeat(&scr);const CGFloat z=seat.z,tall=seat.tall,left=seat.left,top=seat.top;chartCorners();
    #define INKED(S,X,Y,FN,Z,C,A) {CGContextSaveGState(cx);CGContextSetShadowWithColor(cx,CGSizeZero,6,(__bridge CGColorRef)(id)CFBridgingRelease(CGColorCreateSRGB(.96,.89,.72,1)));for(int t_=0;t_<4;t_++)text(S,X,Y,FN,Z,C,A);CGContextRestoreGState(cx);}
    const HeadRow row=headRow(c->book);NSString *const mine=powersKey();const int tip=row.tip,lean=row.lean;const CGFloat head=row.head,o=row.o,mw=row.mw,tw=row.tw,names=row.names,cw=row.cw,gap=row.gap,y=row.y;
    laid(CGAffineTransformMake(y,0,0,y,head,0),h,np,^{if(tip){const CGRect b=CGRectMake(44,36,66,62);folio(CGRectMake(44,36,o-14,62));chevron(b,RED);if(chQuay)text(@"回港",104,80,BRUSH,36,RED,L_);h[n++]=press(CGRectMake(30,6,o+14,96),46,"m");}      // 多认的一圈往上让，别盖住底下的记号
        CGFloat x=60+o;if(lean)x=48+o;else{INKED(@"航线图",x,84,BRUSH,54,INK,L_)x+=tw+24;}
        const CGFloat in=lean?0:cw/2;const CGRect bar=CGRectMake(x,42,names+SV_SEAS*gap+2*in+20,54);folio(bar);x+=10;NSString *const L=padded()?nm(ACT_PREV):@"Q",*const R=padded()?nm(ACT_NEXT):@"E";
        if(in){text(F(@"⟦%@⟧",L),x+in/2+2,78,KAI,22,UMBER,C_);SVHit k=press(CGRectMake(x-8,38,in+8,62),12,"q");h[n++]=k;text(F(@"⟦%@⟧",R),CGRectGetMaxX(bar)-10-in/2-2,78,KAI,22,UMBER,C_);h[n++]=press(CGRectMake(CGRectGetMaxX(bar)-10-in,38,in+8,62),14,"e");}
        x+=in;for(int k_=0;k_<SV_SEAS;k_++){const int i=SEAS[k_];const CGFloat w=widthOf(AREAS[i],KAI,24)+gap;const int on=i==a,pt=hotAt==1001+SEA_HEAD+i;text(AREAS[i],x+w/2,77,KAI,24,on||pt?RED:INK,C_);if(on)rule(x+gap/2,86,x+w-gap/2,86,RED,2.4);SVHit k=press(CGRectMake(x,34,w,70),1,"");k.pick=SEA_HEAD+i;h[n++]=k;x+=w;}
        if(c->book){const CGRect g=CGRectMake(CGRectGetMaxX(bar)+(lean?12:18),47,mw,44);folio(g);groove(g,hot(17));INKED(mine,CGRectGetMidX(g),76,KAI,20,hot(17)?RED:UMBER,C_)h[n++]=press(g,17,"t");}});
    {SVHit *g=h+*np;int m=0;chartGates(a,gateRoom(&seat,y),MAX(1,z*.9),g,&m,0);*np+=m;}
    // 右边一张纸：上半写要去的港，下半是港口名册
    laid(CGAffineTransformMake(z,0,0,z,(c->slim?seat.edge:left)-SHEETX*z,top-40*z),h,np,^{const CGFloat row=rowH(&scr);const int rows=sv_rows(&scr);CGRect sh=CGRectMake(SHEETX,40,SHEETW,tall);earCut(sh);folio(sh);rim(CGRectInset(sh,13,13),0,HEX(0x5b3a1e,.42),1);earFold(sh,c->slim);
    {const CGFloat t=MAX(EAR+16,scr.tap/z);h[n++]=press(c->slim?CGRectMake(SHEETX-8,32,slimOf(z,scr.tap,scr.right)/z+8,tall+16):CGRectMake(SHEETX-(t-EAR)*.5,40-(t-EAR)*.5,t,t),3,"f");}if(!byTouch()){NSString *const k=nm(ACT_VIEW);const CGFloat w=capWide(k,k.length>1?13:16,26);cap(k,c->slim?SHEETX+slimOf(z,scr.tap,scr.right)/z/2:SHEETX+EAR+8+w/2,c->slim?40+EAR+24:58,k.length>1?13:16,26);}if(c->slim)return;      // 折角：点它收到只剩一条边，再点放出来
    CGFloat x=1418,x2=1842,y=62;
    if(fleet){sailSheet(fleet,sh,x,x2,y+26,h,np);return;}      // 头像让开折角
    const SVPort *to=&port[c->to];CGFloat gw=c->sea?0:text(geo(to->x*16,to->y*16),x2,y+62,KAI,19,SEPIA,R_);fit(c->sea?@(c->name):at_(c->to),x,y+64,BRUSH,58,INK,L_,x2-x-gw-16);flourish((x+x2)/2,y+92,x2-x,HEX(0x5b3a1e,.8));
    if(c->sea){                                            // 图上点的一处：写经纬度，规矩同航程纸
        if(c->lost)text(F(@"%@，写不出经纬度",lost_(c->lost)),x,y+136,KAI,24,SEPIA,L_);else text(geo(c->sx*16,c->sy*16),x,y+140,KAI,34,INK,L_);
        para(c->sea==2?@"船开不到陆地上。设成方位标，照着它的方向开到近岸，再上岸去找。":c->leap&&!c->ok?@(c->why):@"设成方位标，照着它的方向自己开过去。",x,y+160,x2-x,100,23,33,UMBER);
    }else{text(c->ok?c->legs==1?@"直达":F(@"分 %d 段走",c->legs):c->wait?@"航线正在算，稍等。":@"只能手动去",x,y+130,KAI,23,c->ok||c->wait?INK:RED,L_);if(c->ok&&c->length>0)text(F(@"全程约 %.1f 格",c->length),x2,y+130,KAI,21,UMBER,R_);}
    if(c->sea);else if(!c->ok)para(@(c->why),x,y+142,x2-x,66,21,31,UMBER);
    else{NSMutableString *v=[NSMutableString stringWithString:c->legs==1?port[c->to].kind>SPOT_CAMP?@"到跟前停船，慢慢看。":@"一路不经别的城市。":@"途经 "];if(c->legs>1){int all=MIN(c->legs-1,28);for(int i=0;i<all;i++){NSString *s=at_(c->via[i]);if(i&&i<all-1&&v.length+s.length>30){[v appendFormat:@" 等 %d 处",all];break;}[v appendFormat:@"%@%@",i?@"、":@"",s];}}if(port[c->to].own)[v setString:@"自家的大本营。直着开回去，到了自己靠上。"];if(*port[c->to].ruin)[v insertString:F(@"城里有%@。",@(port[c->to].ruin)) atIndex:0];para(v,x,y+142,x2-x,66,21,31,UMBER);}
    if(c->to<97&&!c->sea&&seasIn){                          // 占有率：最多三家，照原版的城市牌（14c5fc）；没发现的港不知道
        const LBTown *t=&seas.town[c->to];CGFloat w=y+232;int any=0;if(!to->seen){fit(zh(t->typeName),x,w,KAI,21,INK,L_,x2-x-130);text(F(@"疲劳 %d",seas.ch.tired),x2,w,KAI,21,INK,R_);text(@"还没去过，不清楚。",x,w+34,KAI,21,SEPIA,L_);}
        else{text(@"占有率",x,w,KAI,20,SEPIA,L_);const CGFloat x1=x+84;for(int k=0;k<3;k++)if(t->share[k]){NSString *s=zh(t->who[k]);if([s isEqual:@"?"]||[s isEqual:@"？"])s=@"不认识的商会";const CGFloat b=w+any++*30;fit(s,x1,b,KAI,21,whose(t->tone[k],INK),L_,x2-x1-150);
                const CGRect g=CGRectMake(x2-138,b-12,80,8);box(g,4,HEX(0x5b3a1e,.2));box(CGRectMake(g.origin.x,g.origin.y,g.size.width*t->share[k]/100.,8),4,whose(t->tone[k],OCHRE));text(F(@"%d%%",t->share[k]),x2,b,NUM,20,whose(t->tone[k],INK),R_);}
            if(!any)text(@"还没有商会占有份额",x1,w,KAI,21,UMBER,L_);
            const CGFloat g=y+SHARES+200,z=waresH(&scr)-30;text(@"特",x,g+z*.5,KAI,20,SEPIA,L_);text(@"产",x,g+z*.5+24,KAI,20,SEPIA,L_);if(!wares(t,x+30,x2+4,g,z,c->good))text(@"交易所眼下没有特产可买",x1,g+z*.5+12,KAI,21,UMBER,L_);for(int k=0;k<5;k++)if(!CGRectIsEmpty(wareBox[k])){SVHit b=press(wareBox[k],1,"");b.pick=GOOD_HEAD+k;h[n++]=b;}}}
    y+=SHARES+waresH(&scr);const CGRect all=CGRectMake(x-10,y+208,x2-x+20,74);      // 一到三颗并排：起航；能自动去的港，旁边多一颗只立方位标、自己开的；瞬间移动开着再加一颗
    struct{NSString *say,*key;unsigned short code;const char *hit;int off;}B[3];int m=0;const int sail_=c->sea?c->sea==1&&c->leap:c->ok||c->wait,mark=c->sea||((c->ok||c->wait)&&(c->to<97||port[c->to].own)&&(c->to!=c->from||!c->moored));NSString *const yes=padded()?nm(ACT_OK):@"↵";
    if(sail_)B[m++]=(__typeof__(B[0])){@"自动起航",yes,36,"\r",!c->ok};if(!sail_||mark)B[m++]=sail_?(__typeof__(B[0])){@"设为方位标",padded()?@"−":@"B",11,"b",0}:(__typeof__(B[0])){@"设为方位标",yes,36,"\r",0};if(c->leap&&c->sea!=2)B[m++]=(__typeof__(B[0])){@"瞬间移动",key_(16,0),16,"y",0};
    for(int k=0;k<m;k++){const CGFloat w=(all.size.width-12*(m-1))/m;const CGRect g=CGRectMake(all.origin.x+k*(w+12),all.origin.y,w,all.size.height);NSString *t=m>1&&!byTouch()?F(@"⟦%@⟧ %@",B[k].key,B[k].say):B[k].say;
        if(m>1)fit(t,CGRectGetMidX(g),y+256,BRUSH,m>2?34:38,B[k].off?fade(SEPIA,.5):RED,C_,w-20);else text(t,CGRectGetMidX(g),y+258,BRUSH,44,RED,C_);groove(g,!B[k].off&&hot(B[k].code));if(!B[k].off)h[n++]=press(g,B[k].code,B[k].hit);}
    y+=326;text(c->row[0]>=SEA_HEAD||c->row[0]<0?@"港口名册":GROUP(port[c->row[0]].area),x,y+2,BRUSH,30,UMBER,L_);text(F(@"%d / %d",c->nth,c->all),x2,y,NUM,20,SEPIA,R_);rule(x,y+12,x2,y+12,HEX(0x5b3a1e,.5),1);y+=18;
    for(int k=0;k<rows&&c->row[k]>=0;k++){int id=c->row[k],on=id==c->to&&!c->sea;CGRect r=CGRectMake(x-10,y+k*row,x2-x+20,row-2);CGFloat b=r.origin.y+row/2+8;if(id>=SEA_HEAD){groupHead(id-SEA_HEAD,x,x2,b,hotAt==1001+id);SVHit t=press(r,0,"");t.pick=id;h[n++]=t;continue;}const int lost=id<97&&!port[id].seen;
        if(on||hotAt==1001+id)groove(CGRectInset(r,0,.5),hotAt==1001+id);
        if(on){CGPoint t[4]={{x+14,b-16},{x+21,b-9},{x+14,b-2},{x+7,b-9}};poly(t,4,RED);}else if(lost&&!port[id].big)unknownSign(x+13,b-8,.8);else signAt(id,x+15,b-6,.62,port[id].big,0);
        CGFloat w=on?text(at_(id),x+40,b+1,BRUSH,31,RED,L_):text(at_(id),x+40,b,KAI,24,INK,L_);NSString *f=c->far_[k]<0?@"…":!c->far_[k]?lost?@"没去过":@"手动":c->far_[k]==1?@"直达":F(@"%d 段",c->far_[k]);CGFloat q=widthOf(f,KAI,20);if(!on&&hotAt!=1001+id)leader(x+52+w,x2-q-10,b-6);text(f,x2,b,KAI,20,on?RED:UMBER,R_);SVHit t=press(r,0,"");t.pick=id;h[n++]=t;}
    const int more=hand_now()==HAND_TOUCH&&rows<10&&c->row[rows]>=0;if(more){       // 名册还没完：底下露出下一行的上半截，往下淡进纸里，手指一拖就上来
        const int id=c->row[rows];const CGFloat t=y+rows*row,b=t+MIN(row/2+8,CGRectGetMaxY(sh)-24-t);CGContextSaveGState(cx);CGContextBeginTransparencyLayer(cx,NULL);if(id>=SEA_HEAD)groupHead(id-SEA_HEAD,x,x2,b,0);else{if(id<97&&!port[id].seen&&!port[id].big)unknownSign(x+13,b-8,.8);else signAt(id,x+15,b-6,.62,port[id].big,0);text(at_(id),x+40,b,KAI,24,INK,L_);}
        CGContextSetBlendMode(cx,kCGBlendModeDestinationIn);ramp(CGRectMake(x-20,t,x2-x+40,MIN(62,CGRectGetMaxY(sh)-16-t)),HEX(0,.85),HEX(0,0),0);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);}
    y=CGRectGetMaxY(sh)-30;if(!more)fit(hand_now()==HAND_TOUCH?@"点记号或名册选港，两指分开就放大":padded()?F(@"十字键选港　⟦%@ %@⟧ 换海域　⟦%@⟧ 看舰队　右摇杆 放大",nm(ACT_PREV),nm(ACT_NEXT),nm(ACT_TRIM)):@"⟦↑ ↓⟧ 选港　⟦Q E⟧ 换海域　⟦C⟧ 看舰队　滚轮 放大",x,y,KAI,19,SEPIA,L_,x2-x-(byTouch()?0:84));foldMark(x2,y,h,np);});
    memcpy(pageHit,h,n*sizeof *h);nPage=n;chartHits();
    #undef n
}
static int fogArea=7;static CGPoint fogPoint(float x,float y){const double *r=fogArea==7?WHOLE:AREA[fogArea];return CGPointMake(700+(x-(r[0]+r[2])/2)/mapUnit(r),chartOf(fogArea,0,700,0,y/16).y);}      // 不找最近的那份：留白是一整圈一整圈铺的
static void chartFloor(const SVChart *c){const double t=chartClock();if(c->area==7)worldSheet(0);else image(art([NSString stringWithFormat:@"chart/%d.jpg",c->area]),CHART);if(c->area<7)return;fogArea=c->area;if(seasIn)seaFog(&seas.ch,fogPoint,c->area==7?ROUND:CHART,WORLD_U/mapUnit(AREA[c->area]));if(chartLog())fprintf(stderr,"CHARTFLOOR %d %.1f ms\n",c->area,chartClock()-t);}      // 照不转的铺一张，两边各多半圈，转就是整张挪
CGImageRef sv_chart(const SVChart *c,double k){return paint(sv_frame(SV_CHART),k,^{chartSet(c,1);CGContextSaveGState(cx);CGContextConcatCTM(cx,chartWay);CGContextConcatCTM(cx,chartZoom);if(c->area==7)CGContextTranslateCTM(cx,-remainder(c->turn*16,40000)/WORLD_U,0);chartFloor(c);CGContextRestoreGState(cx);drawMarks(c);drawTop(c);});}      // 三层叠成一张：离屏出图
CGImageRef sv_chart_floor(const SVChart *c){return paint(c->area==7?ROUND:CHART,1,^{chartFloor(c);});}      // 底图照原来的像素，摆多大由图层管
CGImageRef sv_chart_marks(const SVChart *c,double k){return paint(sv_frame(SV_CHART),k,^{drawMarks(c);});}
CGImageRef sv_chart_top(const SVChart *c,double k){return paint(sv_frame(SV_CHART),k,^{drawTop(c);});}
int sv_chartTop(void){return atomic_load(&chartTop);}
NSString *sv_geo(double x,double y){return geo(x*16,y*16);}
#include "../../../play/cheat/arrive.h"

#include "../../../play/homeport/room.h"
#include "../../../play/homeport/page.h"
#include "../../../play/landmark/plate.h"
#include "report.inc"
#include "trophy.inc"
#include "fray.inc"

// ---------- 叠成一张 ----------
static void spun(CGFloat a,void(^draw)(void)){pinned(BR,^{CGContextTranslateCTM(cx,CX,CY);CGContextRotateCTM(cx,a);CGContextTranslateCTM(cx,-CX,-CY);draw();});}
CGImageRef sv_still(const SVSea *s,const SVHelm *h,const SVMini *m,CGImageRef coast,CGRect at,const SVBerth *b,const SVChart *c,const SVCue *cue,const SVMenu *menu,const SVGuide *plate,int bare,const Screen *on,double k){
    sv_screen(on);if(c)return sv_chart(c,k);SVHit spare[14];SVHit *sp=spare;
    return paint(CGRectMake(0,0,scr.w,scr.h),k,^{
        SVTools t={s->rate,s->automatic,s->held,s->fixed,0,h->trim.on};if(!bare){
        pinned(TR_,^{drawTools(&t,sp);});
        if(!b)pinned(TL,^{shift(0,-logRise(),^{drawLog(s,sp);drawMini(m,coast,at);});});else pinned(BL,^{drawBerth(s,b,sp);});pinned(BR,^{drawRose(h->wind);});if(!h->still)spun(h->want,^{drawWant();});spun(h->head,^{drawShip(h->hull);});if(h->trim.hand)spun(h->head+h->best,^{drawBand(&h->trim);});spun(h->head+h->yard,^{drawSail(h->set,&h->trim);});
        pinned(BR,^{CGContextBeginPath(cx);CGContextAddArc(cx,CX,CY,CR-21,0,2*M_PI,0);CGContextClip(cx);CGContextTranslateCTM(cx,CX,CY);CGContextRotateCTM(cx,h->wind);CGContextScaleCTM(cx,(CGFloat)CR/DR,(CGFloat)CR/DR);CGContextSetAlpha(cx,.9);drawGusts(h->gain);});}
        if(!plate&&(!bare||s->blocked||s->foes))pinned(BC,^{drawNote(s,0);});if(cue&&*cue->text)shift(scr.w/2-230*scr.ui,120*scr.ui,^{grown(^{drawCue(cue);});});if(plate)drawPlate(plate);if(menu)drawMenu(menu,sp);
    });
}
