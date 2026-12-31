// 船台上的整条船，船厂页和改造页都用。// 现画的：海面那边照这条船眼下的装配画一张（app/link.h 的 SlipYard），改了什么当场就换上
enum{SLIP_N=72,GROUND=812,SLIP_X=606};                     // 转角的单位：一圈七十二份，可以带小数；龙骨墩落地处在场景里的哪里
#include "easel.h"
#define SLIP_FRONT 3.73                                    // 船头朝右前方
typedef struct{SlipAsk q;int w,h;const uint8_t *m;}SlipShot;static SlipShot slipSeen;static uint8_t *slipWas;static int slipKeep;   // 眼下这张；换船时上一艘的样子，退下去就放掉；slipKeep：船厂还开着，改造完要回去，船台留着
// 翻到另一条船：装船模、等显卡回话要几十毫秒，放在自己那条队里做，这一页照走、字当场换，上一艘先站着，画好了再换（slipLate）。
// 只有船厂翻船这样走，头一张、转着看、改造都等它画完。slipStage：0 没有 1 正画着 2 画好了还没人领。船台只有一座，别处要用先等手上这张画完，没人领的就作废
static SlipYard slipRaw,slipYard;static SlipShot slipNext;static _Atomic int slipStage;static int slipLate;
static dispatch_queue_t slipLane(void){static dispatch_queue_t q;static dispatch_once_t o;dispatch_once(&o,^{q=dispatch_queue_create("slipway",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INITIATED,0));});return q;}
static void slipCalm(void){if(atomic_load(&slipStage))dispatch_sync(slipLane(),^{});}
int forge_lost(void);int forge_shut(void);int forge_tell(void);void forge_again(void);void forge_warm(void);void lb_craft_look(const SlipAsk *q);      // play/shells/craft.h
static const void *slipPaintNow(const SlipAsk *q,int w,int h){slipCalm();lb_craft_look(q);atomic_store(&slipStage,0);return slipRaw.paint(q,w,h);}
static void slipClearNow(void){slipCalm();atomic_store(&slipStage,0);slipRaw.clear();}static void slipRestNow(void){slipCalm();slipRaw.rest();}static int slipBadgeNow(float at[4]){slipCalm();return slipRaw.badge(at);}
void core_slipway(SlipYard y){slipRaw=y;slipYard=(SlipYard){y.paint?slipPaintNow:NULL,y.clear?slipClearNow:NULL,y.rest?slipRestNow:NULL,y.badge?slipBadgeNow:NULL};}
static void slipForget(void){free(slipWas);slipWas=NULL;}
static int slipOpen;                                      // 船台正开着：船厂、改造页
static CGFloat slipHead;                                   // 桅顶最高画到画布上哪里（从上往下），0 不管。船厂页顶上有字
static void slipDone(void){slipOpen=0;slipHead=0;slipForget();slipSeen.m=NULL;onStill=NULL;if(slipYard.clear)slipYard.clear();}
// 直接合到画布的像素上。不包成 CGImage：系统会给每一张都偷偷留一份底，凑近那半秒就是一百多 MB
static void slipLay(const uint8_t *from,int dx,CGFloat a){
    CGContextFlush(cx);uint8_t *to=CGBitmapContextGetData(cx);const int W=(int)CGBitmapContextGetWidth(cx),H=(int)CGBitmapContextGetHeight(cx),row=(int)CGBitmapContextGetBytesPerRow(cx),k=(int)lround(MAX(0,MIN(1,a))*256),x0=MAX(0,dx),x1=MIN(W,W+dx);if(!k||slipSeen.w!=W||slipSeen.h!=H)return;
    enum{BANDS=16};dispatch_apply(BANDS,DISPATCH_APPLY_AUTO,^(size_t b){for(int y=(int)(H*b/BANDS),e=(int)(H*(b+1)/BANDS);y<e;y++){
        uint8_t *d=to+(size_t)y*row+4*x0;const uint8_t *s=from+4*((size_t)y*W+x0-dx);
        for(int x=x0;x<x1;x++,d+=4,s+=4){const uint32_t A=s[3]*k>>8;if(!A)continue;const uint32_t n=255-A;for(int c=0;c<4;c++)d[c]=(uint8_t)((s[c]*k>>8)+(d[c]*n+127)/255);}
    }});
}
// 画在场景里，铺满整屏（纸边上空着的地方也要接得住）。look、close 见 SlipAsk，big 是凑近到头放大几倍，low 是那一处落在场景多高的地方；close 为 0 就是整条船。
// 返回 1：这一型是现装的，花了几十毫秒，过渡要从现在重新数起；这段时间屏幕上还是原来那一屏。返回 2：还在后台画，画上去的是上一艘
static CGFloat slipLean;                                   // 船整个往右挪多少（负的往左），进场退场都从这儿算；窄屏造船厂给画架让地方
static int onSlip(const SlipAsk *ship,double turn,CGFloat dx,CGFloat a,int look,CGFloat close,CGFloat big,CGFloat low){
    if(!slipYard.paint)return 0;slipOpen=1;const CGAffineTransform t=CGContextGetCTM(cx);const int H=pxOf(canvas.h),w=pxOf(canvas.w);int fresh=0;
    CGPoint g=CGPointApplyAffineTransform(CGPointMake(SLIP_X,GROUND),t),eye=CGPointApplyAffineTransform(CGPointMake((MAX(stageL,0)+stageR)/2,low),t);
    SlipAsk q=*ship;q.turn=SLIP_FRONT+turn*2*M_PI/SLIP_N;q.unit=hypot(t.a,t.b);q.x=g.x;q.y=H-g.y;if(q.crest){CrestLook c;crest_look(&c);q.crest=c.seq;}q.look=look;q.close=close;q.room=slipHead>0?H-g.y-slipHead*dens:0;q.near=big;q.lookX=eye.x;q.lookY=H-eye.y;
    if(atomic_load(&slipStage)==2&&slipNext.w==w&&slipNext.h==H)slipSeen=slipNext,atomic_store(&slipStage,0),fresh=1;
    if(!slipSeen.m||slipSeen.w!=w||slipSeen.h!=H||memcmp(&q,&slipSeen.q,sizeof q)){
        const int other=slipSeen.q.type!=q.type||slipSeen.q.craft!=q.craft||shellOf(slipSeen.q.flags)!=shellOf(q.flags),same=slipSeen.w==w&&slipSeen.h==H;
        if(slipLate&&same&&(atomic_load(&slipStage)||(slipSeen.m&&other))){
            if(!atomic_load(&slipStage)){      // 画布上那些点马上要被改写，先抄下来
                if(!fresh||!slipWas){if(!slipWas)slipWas=malloc((size_t)w*H*4);if(slipWas)memcpy(slipWas,slipSeen.m,(size_t)w*H*4);}
                slipSeen.m=NULL;slipNext=(SlipShot){q,w,H,NULL};lb_craft_look(&q);onStill=slipYard.rest;atomic_store(&slipStage,1);dispatch_async(slipLane(),^{slipNext.m=slipRaw.paint(&slipNext.q,slipNext.w,slipNext.h);atomic_store(&slipStage,2);});}
            if(slipWas)slipLay(slipWas,(int)lround(slipLean*t.a),1);return 2;}
        fresh=fresh||!slipSeen.m||slipSeen.q.type!=q.type||slipSeen.q.craft!=q.craft||shellOf(slipSeen.q.flags)!=shellOf(q.flags);if(!slipSeen.m||slipSeen.w!=w||slipSeen.h!=H)slipForget();else if(fresh&&other){if(!slipWas)slipWas=malloc((size_t)w*H*4);if(slipWas)memcpy(slipWas,slipSeen.m,(size_t)w*H*4);}
        onStill=slipYard.rest;slipSeen.m=slipYard.paint(&q,w,H);if(!slipSeen.m)return 0;slipSeen.q=q;slipSeen.w=w;slipSeen.h=H;
    }
    if(slipWas&&a>=1)slipForget();if(slipWas)slipLay(slipWas,(int)lround((slipLean-(dx>0?1:-1)*(90-fabs(dx)))*t.a),1-a);
    slipLay(slipSeen.m,(int)lround((slipLean+dx)*t.a),a);return fresh;
}
