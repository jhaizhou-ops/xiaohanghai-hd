// 得到（gain.inc）、换上船头（rite.inc）两幕上面的字：叫什么、怎么来的、原程序里的说明。两幕同一套排法，左边一列。编进 ui/logbook/pages.m。
#include "gain.h"
#include "rite.h"
static int riteKind(int item){return item>=114&&item<=123?item-114:item==199?10:item==200?11:-1;}      // 物品号 → 像的号，照原程序 409574 那张表
static void riteWords(NSString *how,LBItem *it,NSString *more,double t,double from,CGFloat out){   // how：名字上面那行；more：名字下面那行，可以没有
    const CGFloat a=out*ease_((t-from)/.55),b=out*ease_((t-from-.45)/.7),c=out*ease_((t-from-1.0)/.7),x=132;if(a<=.01)return;
    void (^soft)(CGFloat,CGFloat,void(^)(void))=^(CGFloat v,CGFloat blur,void(^draw)(void)){if(v<=.01)return;CGContextSaveGState(cx);CGContextSetAlpha(cx,v);CGContextBeginTransparencyLayer(cx,NULL);lift(0,blur,.95);draw();CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);};
    pinOver(EDGE_LEFT,CGRectMake(110,330,620,520),20,0);
    soft(a,22,^{for(int i=0;i<2;i++)fit(zh(it->name),x-14*(1-a),500,BRUSH,132,HEX(0xffe3a2,1),L_,700);});
    soft(b,10,^{text(how,x+6,384,KAI,31,HEX(0xe9cf98,1),L_);rule(x+4,546,x+4+540*b,546,HEX(0xc89b56,1),2.2);});
    soft(c,10,^{CGFloat y=564;if(more.length){text(more,x+6,y+34,KAI,27,HEX(0xc8a876,1),L_);y+=54;}para(zh(it->text),x+6,y,540,240,31,48,CREAM);});
    unpinOver();
}
static void riteNow(LBItem *it,NSString *ship,double t){
    riteWords(F(@"装上「%@」的船头",ship),it,nil,t,RITE_NAME,1-ease_((t-RITE_END+.45)/.4));
    if(t>.8&&t<RITE_END-.45){CGFloat x=1868;KEY(@"A",t>RITE_NAME+1?@"好":@"跳过",A_)}
}
static void rite(int hull,int item,NSString *ship){                  // 演完或按任意键就回来。账在这之前已经记好
    const int kind=riteKind(item);if(kind<0||!rite_has(hull,kind))return;static LBItem it;lb_item(&it,item);rite_open(hull,kind,lb_room());
    int k=0,go=0;double drawn=-9;nHit=0;lb_pad();const uint64_t from=mach_absolute_time();static mach_timebase_info_data_t tb;if(!tb.denom)mach_timebase_info(&tb);
    do{
        float x,y;const unsigned b=lb_pad_as(0);const double t=rite_clock(),wait=(mach_absolute_time()-from)*1e-9*tb.numer/tb.denom;
        if(t<0&&wait>4)break;                                       // 四秒还没读好就算了
        const int tap=tapOn(&x,&y);if(t>=RITE_END)go=1;if(k&&t>.3&&(b&(A_|B_|X_|Y_|PLUS)||tap))go=1;      // 早点了的那一下当场作废，不攒着
        const int still=t<.8||(t>1&&t<RITE_NAME-.05)||(t>RITE_NAME+1.8&&t<RITE_END-.5);                                     // 字没在动就不重画
        if(!go&&(!k||resized()||t-drawn>(still?1:.031))){drawn=t;dispatch_sync(easel(),^{@autoreleasepool{surface();CGContextClearRect(cx,CGRectInfinite);nHit=0;CGContextSaveGState(cx);if(t>=0)riteNow(&it,ship,t);else wash(HEX(0x000000,1));CGContextRestoreGState(cx);hand();}});}
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    rite_close();dirty=1;
}
void logbook_rite(int hull,int item){rite(hull,item,@"试船");atomic_store(&lbOpen,0);}      // 只给验证台用（swaptest.h 的 rite 一步）
// 得到船首像、珍贵物品：揭开那一屏。how 是原程序那句话（谁装备上了什么），没有就写它是哪一类。按一下先看到揭开以后，再按才走。演不成返回 0
int logbook_gain(int item,const char *how){
    static LBItem it;lb_item(&it,item);gain_open(item,riteKind(item));NSString *line=how&&*how?zh(how):zh(it.kindName),*power=effect(&it),*more=F(@"%@%@估价 %@",power,power.length?@"　　":@"",num(it.value));
    int k=0,go=0,rung=0;double drawn=-9;nHit=0;lb_pad();const uint64_t from=mach_absolute_time();static mach_timebase_info_data_t tb;if(!tb.denom)mach_timebase_info(&tb);const int was=atomic_load(&lbOpen);int shown=1;
    do{
        float x,y;const unsigned b=lb_pad_as(0);const double t=gain_clock(),wait=(mach_absolute_time()-from)*1e-9*tb.numer/tb.denom;
        if(t<-1.5||(t<0&&wait>4)){shown=0;break;}                   // 四秒还没读好就算了
        const int tap=tapOn(&x,&y);if(k&&t>.3&&(b&(A_|B_|X_|Y_|PLUS)||tap)){if(t<GAIN_NAME+.9)gain_skip(),drawn=-9;else go=1,lb_sound(SE_OK);}
        if(t>=GAIN_OPEN&&!rung)rung=1,lb_sound(0x31);                // 原程序给宝物时响的那一声
        const int still=(t>1&&t<GAIN_NAME-.05)||t>GAIN_NAME+1.8;     // 字没在动就不重画
        if(!go&&(!k||resized()||t-drawn>(still?1:.031))){drawn=t;dispatch_sync(easel(),^{@autoreleasepool{surface();CGContextClearRect(cx,CGRectInfinite);nHit=0;CGContextSaveGState(cx);if(t<0)wash(HEX(0x000000,1));else{riteWords(line,&it,more,t,GAIN_NAME,1);if(t>.8){CGFloat x=1868;KEY(@"A",t>GAIN_NAME+.9?@"好":@"跳过",A_)}}CGContextRestoreGState(cx);hand();}});}
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    gain_close();atomic_store(&lbOpen,was);dirty=1;return shown;
}
