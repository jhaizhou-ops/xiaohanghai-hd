// 大本营那一整页：头一回到讲清楚这是哪、买来干什么、每级多少钱换什么，起名和买下也在这页；买下以后同一页拿来动工、领税。
// 排法照 作者 2026-12-24 点过头的试玩小样（“引导页和功能页合并成的页面”，放左边）。价钱只从 ranks.h 来。画在 instruments.m 里，开关和点按在 deed.inc
#include "ranks.h"
static NSString *wan(long long v){return v&&v%10000==0?F(@"%lld 万",v/10000):v>=10000?F(@"%.1f 万",v/10000.):num(v);}
static void drawEstate(const SVDeed *p){
    enum{W=780,TALL=700};const CGFloat k=MIN(scr.ui,(scr.h-40)/TALL);const CGPoint o={corner(TL).x+44*scr.ui,(scr.h-TALL*k)/2};SVHit h[4];int n=0;const int own=p->level>0,next=p->level+1;const BOOL last=p->level>=HR_LAST;
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,o.x,o.y);CGContextScaleCTM(cx,k,k);
    #define TAP(X,Y,WW,HH,PICK) {h[n]=press(CGRectMake(o.x+(X)*k,o.y+(Y)*k,(WW)*k,(HH)*k),0,"");h[n++].pick=PICK;}
    folio(CGRectMake(0,0,W,TALL));rim(CGRectInset(CGRectMake(0,0,W,TALL),13,13),0,HEX(0x5b3a1e,.42),1);
    const CGFloat tw=fit(own?@(p->name):@(p->place),34,82,BRUSH,56,INK,L_,360);text(own?F(@"大本营　%@",@(HRANK[p->level].name)):@"补水补粮的停靠点",34+tw+22,80,KAI,24,SEPIA,L_);
    {const CGRect r=CGRectMake(W-34-104,32,104,54);groove(r,hot(1000+1));text(own?@"收起":@"先不买",CGRectGetMidX(r),69,KAI,25,UMBER,C_);TAP(r.origin.x-10,r.origin.y-10,124,74,1)}
    flourish(W/2,110,W-68,HEX(0x5b3a1e,.8));
    if(own)text(last?@"该盖的都盖起来了。":@"一级一级往上盖，盖好一级，城里就多一样能用的。",34,152,KAI,25,INK,L_);
    else{text(@"这片岸可以买下来，做你的大本营，一步步盖成自己的港城。",34,146,KAI,25,INK,L_);text(@"一生只能选一处，选了不能换。",34,179,KAI,25,RED,L_);}
    const CGFloat top=own?196:216,step=own?68:66;text(@"花费",W-172,top-4,KAI,20,SEPIA,R_);text(@"每月税",W-34,top-4,KAI,20,SEPIA,R_);
    for(int i=1;i<=HR_LAST;i++){
        const CGFloat y=top+6+(i-1)*step;const BOOL done=i<=p->level,now=i==next;const Ink a=done?HEX(0x7a5937,.75):now?RED:INK,b=done?HEX(0x7a5937,.75):UMBER;if(now)groove(CGRectMake(24,y+3,W-48,step-6),1);
        if(done){ink(HEX(0x7a5937,.8),2.6);CGContextBeginPath(cx);CGContextMoveToPoint(cx,38,y+35);CGContextAddLineToPoint(cx,45,y+43);CGContextAddLineToPoint(cx,57,y+25);CGContextStrokePath(cx);}
        else if(now){CGPoint t[4]={{47,y+25},{55,y+34},{47,y+43},{39,y+34}};poly(t,4,RED);}
        text(@(HRANK[i].name),70,y+45,BRUSH,33,a,L_);fit(@(HRANK[i].gain),156,y+43,KAI,23,done?b:INK,L_,W-172-156-110);text(done?@"已盖好":wan(HRANK[i].cost),W-172,y+43,KAI,done?21:25,done?b:a,R_);text(wan(HRANK[i].tax),W-34,y+43,KAI,23,b,R_);if(i<HR_LAST)rule(34,y+step,W-34,y+step,HEX(0x5b3a1e,.22),1);
    }
    const CGFloat foot=top+6+5*step+16;                       // 底下一条：左边起名或税箱，右边动手的那一下
    if(!own){
        text(@"城名",34,foot+44,KAI,25,UMBER,L_);const CGRect r=CGRectMake(96,foot,276,64);groove(r,p->naming||hot(1000+3));if(!p->naming){text(@(p->name),r.origin.x+20,foot+45,BRUSH,35,INK,L_);text(@"改",CGRectGetMaxX(r)-20,foot+43,KAI,22,RED,R_);}TAP(r.origin.x,r.origin.y-6,r.size.width,76,3)
    }else{
        text(p->owed?F(@"税箱里有 %@",wan(p->owed)):@"税箱还空着",34,foot+42,KAI,25,p->owed?INK:SEPIA,L_);if(p->owed){const CGRect r=CGRectMake(270,foot+4,102,56);groove(r,hot(1000+4));text(@"领取",CGRectGetMidX(r),foot+43,BRUSH,30,RED,C_);TAP(r.origin.x-10,r.origin.y-10,122,76,4)}
    }
    if(!last){
        const long long cost=HRANK[next].cost;const BOOL can=p->gold>=cost;const CGRect r=CGRectMake(396,foot,W-34-396,64);CGContextSaveGState(cx);if(can&&p->young)CGContextSetAlpha(cx,.35);if(can){box(r,4,HEX(0x9a2a1e,.94));rim(CGRectInset(r,5,5),2,HEX(0xf3dfae,.75),1.4);if(hot(1000+2))groove(CGRectInset(r,-7,-7),1);}else groove(r,0);
        const Ink c=can?HEX(0xfff2d0,1):HEX(0x7a5937,.6);text(own?F(@"动工　盖成%@",@(HRANK[next].name)):F(@"买下立旗　%@",wan(cost)),CGRectGetMidX(r),foot+45,BRUSH,34,c,C_);CGContextRestoreGState(cx);if(can)TAP(r.origin.x,r.origin.y-6,r.size.width,76,2)
        text(can?F(@"身上 %@ 金币",num(p->gold)):F(@"身上 %@，还差 %@",wan(p->gold),wan(cost-p->gold)),CGRectGetMidX(r),foot+94,KAI,22,can?SEPIA:RED,C_);
    }else text(F(@"身上 %@ 金币",num(p->gold)),W-34,foot+42,KAI,24,SEPIA,R_);
    #undef TAP
    CGContextRestoreGState(cx);publish(deedHit,&nDeed,h,n);
}
// 起名的框在画布上哪儿：系统输入框盖上去（deed.inc）
CGRect sv_deedName(double *size){const CGFloat k=MIN(scr.ui,(scr.h-40)/700.);const CGPoint o={corner(TL).x+44*scr.ui,(scr.h-700*k)/2};const CGFloat foot=216+6+5*66+16;*size=35*k;return CGRectMake(o.x+(96+20)*k,o.y+(foot+45)*k,(276-40)*k,0);}
const void *sv_deedFont(void){static CTFontRef f;static dispatch_once_t once;dispatch_once(&once,^{CTLineRef l=line(@"字",BRUSH,40,INK);CTRunRef r=(CTRunRef)CFArrayGetValueAtIndex(CTLineGetGlyphRuns(l),0);f=(CTFontRef)CFRetain(CFDictionaryGetValue(CTRunGetAttributes(r),kCTFontAttributeName));CFRelease(l);});return f;}
// 城名只收原程序字表里有的字（国标双字节），半角转全角，超长截住。规矩同 names.h 的 nmTidy，那份在城里那半边，够不着
NSString *sv_cityName(NSString *s,int max){
    const NSStringEncoding gb=CFStringConvertEncodingToNSStringEncoding(kCFStringEncodingGB_18030_2000);NSMutableString *t=[s mutableCopy],*o=[NSMutableString new];CFStringTransform((__bridge CFMutableStringRef)t,NULL,kCFStringTransformFullwidthHalfwidth,true);
    [t enumerateSubstringsInRange:NSMakeRange(0,t.length) options:NSStringEnumerationByComposedCharacterSequences usingBlock:^(NSString *c,NSRange r,NSRange e,BOOL *stop){
        NSData *d=[c dataUsingEncoding:gb];const uint8_t *b=d.bytes;if([c isEqualToString:@"　"]||d.length!=2||b[0]<0xa1||b[1]<0xa1||(b[0]>0xa9&&b[0]<0xb0)||b[0]>0xf7)return;
        if((int)[o dataUsingEncoding:gb].length+2>max){*stop=YES;return;}[o appendString:c];}];return o;
}
CGImageRef sv_deed(const SVDeed *p,double k){return paint(sv_frame(SV_DEED),k,^{drawEstate(p);});}
// 盖着的时候底下一条：正做到哪一步，日头走到哪；落了山换月亮
CGImageRef sv_work(const SVWork *w,double k){return paint(sv_frame(SV_WORK),k,^{pinned(BC,^{
    const CGRect r=CGRectMake(960-330,1036-74,660,74);NSString *const hold=byTouch()?@"按住快进":F(@"按住 ⟦%@⟧ 快进",nm(ACT_OK));folio(r);text(@(w->doing),r.origin.x+28,r.origin.y+48,BRUSH,31,INK,L_);const CGFloat a=r.origin.x+248,b=MIN(CGRectGetMaxX(r)-150,CGRectGetMaxX(r)-54-widthOf(hold,KAI,22)),x=a+(b-a)*w->at/200.,y=r.origin.y+37;rule(a,y,b,y,HEX(0x5b3a1e,.35),2);rule(a,y,x,y,RED,2.6);
    if(w->night){box(CGRectMake(x-10,y-10,20,20),10,HEX(0xf6ecc8,1));box(CGRectMake(x-4,y-13,18,18),9,HEX(0xe6d2a2,1));}else{for(int i=0;i<8;i++){const CGFloat q=i*M_PI/4;rule(x+cos(q)*11,y+sin(q)*11,x+cos(q)*16,y+sin(q)*16,RED,2);}box(CGRectMake(x-8,y-8,16,16),8,RED);}
    text(w->fast?@"快进":hold,CGRectGetMaxX(r)-24,r.origin.y+46,KAI,22,w->fast?RED:SEPIA,R_);});});}
// 盖成了：名号写在天上
CGImageRef sv_rank(const SVRank *r,double k){return paint(sv_frame(SV_RANK),k,^{CGContextSaveGState(cx);CGContextTranslateCTM(cx,scr.w/2,scr.h*(r->low?.76:.17));CGContextScaleCTM(cx,scr.ui,scr.ui);haloed(@(r->name),0,60,BRUSH,120,HEX(0xfff4d8,1),C_);haloed(@(r->note),0,118,KAI,32,HEX(0xfff4d8,1),C_);CGContextRestoreGState(cx);});}
