// 整页怎么摆满各种屏幕。画布和屏幕一样宽高比，包住中间 1920×1080（规则见 交接/满屏.md，算式在 app/screen.h）。
// 每页照旧按 1920×1080 写坐标，再分成几块“板”：场景铺满（onStage），纸靠右（onPaper），标签、按键条、名签贴边（pin）。
// 屏幕正好 16:9、又不是手机时，每块板都原地不动；手机上板放大 Z 倍，纸收紧行距，字不缩。点击位置跟着板走。
#include "../../app/screen.h"
#include "../../app/input.h"
#include "../../app/display.h"
extern const Screen *shell_screen(void);
static Screen canvas={1920,1080,0,0,0,0,1,0,1920,1080};       // 这一页照哪块屏幕画的
static Screen seen;static int seenHand;static CGFloat Z=1;static int phone;                       // 手机上板的倍数
#define MX ((canvas.w-1920)/2)                               // 中间那块在画布上的位置
#define MY ((canvas.h-1080)/2)
#define screenNow shell_screen                             // 城里、海上都是同一块屏幕
static CGFloat densNow(void){const Screen *s=screenNow();return display_here()&&display_fine()==LOOK_4K?MAX(1,MIN(2,s->pxW/s->w)):1;}
// 只是告诉一声的那句话摊了多久：照画过的帧累加，切到后台、机器卡住的那一段不算。first：刚摊开
static int overdue(int first){static uint64_t at;static double on;const int most=atomic_load(&lbBrief);if(most<=0)return 0;const uint64_t now=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
    if(first)on=0;else on+=MIN((now-at)/1e6,100);at=now;if(first||on<most)return 0;atomic_store(&lbBrief,-1);return 1;}
static int resized(void){return memcmp(screenNow(),&seen,sizeof seen)!=0||fabs(densNow()-dens)>.001;}
static int fingers(void){return canvas.tap>0;}             // 机器是用手指的：只管排多大
static int byTouch(void){return hand_now()==HAND_TOUCH;}   // 眼下在用手指：只管提示写不写、返回放哪儿。手机接上手柄就不是了
static int backAt,backWas;                                  // 触屏时左上角那只返回：这一页画了没有，上一页画了没有。画着就把左上角的东西都往右让
static CGFloat tagY=28,tagH=66;                             // 这一页页名那张纸的顶边和高：返回跟它上下齐平
#define BACKW (MAX(66,canvas.tap/Z)+12)
static int pxOf(CGFloat v){return (int)lround(v*dens);}      // 画布单位 → 这一页的像素
static void measure(void){canvas=seen=*screenNow();dens=densNow();canvas.w=roundf(canvas.w);canvas.h=roundf(canvas.h);phone=canvas.ui>1.25f;Z=phone?canvas.ui*.87f:1;leastText=phone?canvas.tap*10.4/44:0;}   // 字不小于 10.4 点
static CGRect whole(void){return CGContextGetClipBoundingBox(cx);}                                      // 此刻能画到的全部地方
static void wash(Ink c){fill(c);CGContextFillRect(cx,whole());}
static CGRect across(CGFloat y,CGFloat h){CGRect r=whole();return CGRectMake(r.origin.x,y,r.size.width,h);}   // 横贯整屏的一条
static void toEdge(CGFloat y,Ink a,Ink b){CGRect r=whole();ramp(CGRectMake(r.origin.x,y,r.size.width,CGRectGetMaxY(r)-y),a,b,0);}   // 从 y 一直到屏幕下沿
static CGFloat lineRoom(CGFloat to){return to-MAX(40*Z,canvas.left);}      // 页名底下那条纸从左上角写起，到画布上的 to 为止有多宽，返回键占的还没扣
static CGFloat backRoom(void){return backWas&&byTouch()?BACKW*Z:0;}      // 左上角让给返回的宽度，画布单位
// 板：home 是它在 1920×1080 里的位置。贴哪条边，离那条边就还是原来那么远（跟着放大），让开刘海；没贴的方向按中间那块居中
static void put(CGFloat k,CGFloat x,CGFloat y){CGContextSaveGState(cx);CGContextConcatCTM(cx,CGAffineTransformMake(k,0,0,k,x,y));}
static void pinTo(int edge,CGRect home,CGFloat k,CGFloat dx,CGFloat dy){   // dx、dy：离贴着的边多远
    const Screen on=screen_clear(&canvas,edge);CGFloat w=home.size.width*k,h=home.size.height*k,x,y;
    if(edge==(EDGE_TOP|EDGE_LEFT)&&backWas&&byTouch())dx+=BACKW*Z/k+MAX(0,canvas.left/k-dx);      // 返回按 Z 画，让出的宽度换成这块自己的倍数
    x=edge&EDGE_LEFT?MAX(dx*k,on.left):edge&EDGE_RIGHT?canvas.w-MAX(dx*k,on.right)-w:(canvas.w-w)/2;
    y=edge&EDGE_TOP?MAX(dy*k,canvas.top):edge&EDGE_BOTTOM?canvas.h-MAX(dy*k,canvas.bottom*.55)-h:(canvas.h-h)/2;   // 手势条可以压着底边的木头和水，字让开就行
    put(k,x-MX-home.origin.x*k,y-MY-home.origin.y*k);
}
static void pin(int edge,CGRect home){pinTo(edge,home,Z,edge&EDGE_LEFT?home.origin.x:1920-CGRectGetMaxX(home),edge&EDGE_TOP?home.origin.y:1080-CGRectGetMaxY(home));}
static CGFloat deskK(void){return canvas.tap>0?1:1.3;}      // 电脑上坐得远：左下角那张说话的小纸、右下角的按键提示，比纸面上的字再大三成（内测玩家提的）。平板、手机不动
static CGFloat pinLeft(CGFloat x){return MAX(x*Z,canvas.left);}      // 贴左边的板从画布哪里起
static void unpin(void){CGContextRestoreGState(cx);}
static int lowLine;                                        // 手机上日期和提示平时在页名底下（0）；那儿有要点的东西就挪到左下角（1）、右上角（2）、页名右边（3）
static void lineAt(CGRect r){if(lowLine==3)pinTo(EDGE_TOP|EDGE_LEFT,r,Z,340,30);else if(lowLine==2)pinTo(EDGE_TOP|EDGE_RIGHT,r,Z,24,24);else if(lowLine)pinTo(EDGE_BOTTOM|EDGE_LEFT,r,Z,40,16);else pinTo(EDGE_TOP|EDGE_LEFT,r,Z,40,98+MAX(0,canvas.top/Z-20));}      // 页名那一行从 20 写起，屏顶有状态栏（iPhone Duo）就整个往下让，这条跟着让，不然压住页名下半截
#define FOOTH 62                                           // 手机上按键条占的高度，设计单位
static CGFloat footRoom(void){float r;return screen_nook(&canvas,&r)&EDGE_BOTTOM?MAX(FOOTH*Z,r):FOOTH*Z;}      // 靠右的纸底下空多高：右下角有开孔的（iPhone Duo 合着），整张收在孔上面，照旧贴着右边
static CGFloat paperL=1172;                                // 纸的左边沿在画布上的哪里
static CGFloat roof;                                        // 手机上纸的上头还压着一道横梁时，横梁多高（设计单位）
static void onPaperBy(CGRect r,CGFloat k){                 // 靠右的那张纸。手机上占满高度：放大 k 倍，行距收紧到放得下
    CGFloat q=phone?MIN(1,((canvas.h-10-footRoom()-roof*Z)/k-HEADROOM)/r.size.height):1;CGRect home=r;home.size.height*=q;
    if(phone)pinTo(EDGE_RIGHT|EDGE_TOP,home,k,14,7+HEADROOM+roof);else pinTo(EDGE_RIGHT,home,1,1920-CGRectGetMaxX(r),0);
    if(!phone){CGFloat off=CGRectGetMidY(r)-540;CGContextTranslateCTM(cx,0,off);}tightK=q;tightY=r.origin.y;
    paperL=CGPointApplyAffineTransform(r.origin,unitOf()).x;
}
static void onPaper(CGRect r){onPaperBy(r,Z);}
static void offPaper(void){tightK=1;unpin();}
// 名单的行高。用手指的机器一行不小于一根手指：摆得下就撑高，摆不下就少摆几行、能滚，底下露半行。电脑上照原来的
static CGFloat fingerH(void){return canvas.tap/(unitOf().a*tightK);}      // 一根手指在此刻这块板上多高
static CGFloat rowOf(CGFloat was,int n,CGFloat room){return MAX(was,MIN(fingerH(),room/MAX(1,n)));}      // 不滚的：n 行最多占 room 高
static int rowsOf(CGFloat was,int rows,int n,CGFloat *h){                          // 能滚的：原来 rows 行、一行 was。还回一屏几行，h 是新行高；还有没露出来的，多画半行。差不到一成就全摆得下的，挤一挤，不滚
    const CGFloat all=was*rows,least=fingerH();*h=was;if(least<=was)return rows;if(n*least<=all*1.1){*h=MIN(least,all/MAX(1,n));return MAX(1,n);}
    const int r=MAX(4,(int)(all/least-.4));*h=all/(r+.45);return MIN(r,rows);
}
static CGFloat paperLeftBy(CGRect r,CGFloat k){return phone?canvas.w-MAX(14*k,screen_clear(&canvas,EDGE_RIGHT|EDGE_TOP).right)-r.size.width*k:canvas.w-MAX(1920-CGRectGetMaxX(r),screen_clear(&canvas,EDGE_RIGHT).right)-r.size.width;}   // 还没摆纸，先问它会占到哪
static CGFloat paperLeft(CGRect r){return paperLeftBy(r,Z);}
// 场景：高度铺满；mid 是场景里的重点，尽量落在 [0,free] 这一段的正中，但左右不露底
static CGFloat stageL,stageR,stageIn;                              // 场景坐标里看得见、又没被纸盖住的左右边；stageIn：让开刘海以后字从哪里写起
static CGAffineTransform stageFor(CGFloat mid,CGFloat free,CGFloat need,int top){   // need：至少要看见这么宽。高屏上为了看全会缩小一点，空出来的高度也照镜子接；top：贴着上沿，不居中
    CGFloat s=MIN(canvas.h/1080,free/need),y=top?0:(canvas.h-1080*s)/2,x=(canvas.left*.6+free)/2-mid*s,low=canvas.w-1920*s;x=low<0?MAX(low,MIN(0,x)):MIN(free<canvas.w-200?MIN(low,30):low,MAX(0,x));   // 右边有纸的页，左边最多接三十宽的镜像，不然会照出第二个人
    x=MAX(x,canvas.w-CGRectGetMaxX(CHART)*s);               // 多画过一圈的底图右边只多出 400
    stageL=(MAX(canvas.left*.4,0)-x)/s;stageR=(free-x)/s;stageIn=MAX(48,(canvas.left-x)/s);return CGAffineTransformMake(s,0,0,s,x,y);   // 场景 → 画布
}
static void onStageIn(CGFloat mid,CGFloat free,CGFloat need,int top){const CGAffineTransform t=stageFor(mid,free,need,top);put(t.a,t.tx-MX,t.ty-MY);}
static void onStage(CGFloat mid,CGFloat free){onStageIn(mid,free,1,1);}
static void onBook(void){                                  // 桌上摊开的日记：整本都看得见，四周只露桌面
    CGFloat s=MIN(canvas.h/1080,canvas.w/1640);if(canvas.strip)s=MIN(s,(canvas.w/2-canvas.right)/(1716-960));      // 折叠机展开，系统时间压着右上角：右页的字最靠右写到 1716，整本收小一点，收在它左边
    s=MAX(s,canvas.w/2120);const CGFloat spare=canvas.h-1080*s;stageL=0;stageR=1920;
    put(s,(canvas.w-1920*s)/2-MX,(spare>0?MIN(spare,36*s):spare*.4)-MY);
}
static void onHull(CGFloat l,CGFloat r,CGFloat free){        // 船体剖面：l、r 是头尾两间舱室；左边不多露，镜像过去就成了两条船
    if(!phone){const CGAffineTransform t=stageFor((l+r)/2,free,r-l+60,1);put(t.a,t.tx-MX,t.ty-MY);return;}
    const CGFloat a=canvas.left*.85,s=MIN(1,(free-a-8)/(r-l));put(s,MAX(a+(free-8-a-(r-l)*s)/2-l*s,canvas.w-3840*s)-MX,46-MY);   // 舱室全在刘海和纸之间
}
static void sideShade(Ink c){                              // 甲板页（船体剖面）：两头镜像接出去的地方压暗，像画的边框，不去看它
    const CGRect r=whole();const CGFloat R=CGRectGetMaxX(r);if(r.origin.x<-2)ramp(CGRectMake(r.origin.x,r.origin.y,40-r.origin.x,r.size.height),c,fade(c,0),1);if(R>1922)ramp(CGRectMake(1880,r.origin.y,R-1880,r.size.height),fade(c,0),c,1);
}
static void offStage(void){unpin();}
// 地面：码头、柜台上一字排开的东西。横着按看得见的宽度缩放，竖着仍踩在场景里原来的高度上
#define FLOORW 1530
static void onFloor(CGFloat w){
    CGAffineTransform t=unitOf();const CGFloat l=MAX(0,(canvas.left-t.tx)/t.a),k=MIN(1/t.a,(stageR-l)/w);
    CGContextSaveGState(cx);CGContextConcatCTM(cx,CGAffineTransformMake(k,0,0,k,l+(stageR-l-w*k)/2,0));tightK=1/k;tightY=0;
}
static void offFloor(void){tightK=1;unpin();}
typedef struct{CGAffineTransform t;CGFloat k,y;}Board;      // 记住一块板怎么摆的：东西从一块板搬到另一块板时用
static Board boardNow(void){return (Board){unitOf(),tightK,tightY};}
static CGPoint onBoard(Board b,CGPoint p){p.y=b.y+(p.y-b.y)*b.k;p=CGPointApplyAffineTransform(p,b.t);return CGPointMake(p.x-MX,canvas.h-p.y-MY);}
static void spread(CGImageRef m){                          // 底图。多画过一圈的（2720×1560，界面/场景/扩景.py）直接铺；还是 1920×1080 的（酒馆、王宫、会馆），盖不满的地方照镜子接过去，右边那头多半在纸底下
    if(CGImageGetWidth(m)==(size_t)CHART.size.width){image(m,CHART);return;}
    const CGRect all=CGRectMake(0,0,1920,1080),r=whole();
    for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){
        const CGRect q=CGRectInset(CGRectOffset(all,i*1920,j*1080),.5,.5);if(!CGRectIntersectsRect(q,r))continue;
        CGContextSaveGState(cx);if(i){CGContextTranslateCTM(cx,i<0?1:3839,0);CGContextScaleCTM(cx,-1,1);}if(j){CGContextTranslateCTM(cx,0,j<0?1:2159);CGContextScaleCTM(cx,1,-1);}image(m,all);CGContextRestoreGState(cx);
    }
}
static void grown(CGFloat x,CGFloat y,CGFloat k){CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGContextScaleCTM(cx,k,k);CGContextTranslateCTM(cx,-x,-y);}   // 场景里的名签：以 (x,y) 为中心放大，用完 unpin
static CGRect onCanvas(CGRect r){                          // 板上的一块 → 中间那块的坐标，点击用。矩阵里 y 朝上；ConvertRectToDeviceSpace 对位图画布给的是朝下的，别用
    r=CGRectApplyAffineTransform(YR(r),unitOf());return CGRectMake(r.origin.x-MX,canvas.h-CGRectGetMaxY(r)-MY,r.size.width,r.size.height);
}
static CGAffineTransform chartFor(CGFloat free){const CGAffineTransform t=chartOn(canvas.w,canvas.h,free);stageL=(canvas.left*.4-t.tx)/t.a;stageR=(free-t.tx)/t.a;return t;}
static void onChart(CGFloat free){const CGAffineTransform t=chartFor(free);put(t.a,t.tx-MX,t.ty-MY);}
static CGPoint within_(CGAffineTransform t,CGFloat x,CGFloat y){return CGPointMake((x+MX-t.tx)/t.a,(y+MY-t.ty)/t.d);}   // 手指点的地方落在场景的哪里
static CGPoint upon(CGAffineTransform t,CGPoint p){return CGPointApplyAffineTransform(p,t);}                               // 场景里的一点在画布哪里
static void pinOver(int edge,CGRect r,CGFloat dx,CGFloat dy){   // 正画着场景时，手机上把一块说明贴到屏幕边；别的屏幕原地画。用完 unpinOver
    CGContextSaveGState(cx);if(!phone){CGContextSaveGState(cx);return;}
    CGContextConcatCTM(cx,CGAffineTransformConcat(CGAffineTransformMake(1,0,0,-1,MX,canvas.h-MY),CGAffineTransformInvert(unitOf())));pinTo(edge,r,Z,dx,dy);
}
static void unpinOver(void){unpin();unpin();}
