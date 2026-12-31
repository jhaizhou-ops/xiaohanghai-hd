// 推门进自己家：一整屏的屋子，架子上摆着到手的东西，点哪件说哪件。画在 instruments.m 里，用它的画图工具；开关和点按在 room.inc。
// 图：ui/logbook/art/home/地名.jpg（2560×1920，中间 16:9 是原画，上下接高的那截给平板看）、00–11.webp（贴片，六间屋共用，见 界面/大本营/贴片.py）
static NSString *const ROOMS[6]={@"narvik",@"karibib",@"cod",@"montevideo",@"tahiti",@"hainan"};      // 次序同 swap.h 的 HP_LIKE
#include "../casino/gems.h"
// 位子同 guests.h 的 home_shown()；头七件的来历写在 gems.h；框按原画 2560×1440 算（贴片.py 出的 spots.json）
static const struct{const char *name,*what,*from;float at[4];}PIECE[12]={
    {"沉船里的祖母绿十字","海战打赢，战利品的钱多五成","",{64,168,195,261}},
    {"三兄弟","签约、投资都打九折","",{282,264,204,197}},
    {"大汗的金牌","进任何港，水和粮免费补满","",{48,480,278,106}},
    {"加纳王的金块","卖货多得半成","",{336,490,150,134}},
    {"鸡蛋大的钻石","找上门的敌船和战利品的钱，都多五成","",{77,662,144,157}},
    {"海之花号上的手镯","海战里水手死伤少三成","",{278,666,208,128}},
    {"黄金茶室的茶碗","航行时，坏血病、鼠患、大雾、停风都近不了身","",{147,838,195,173}},
    {"怪鱼的颌骨","打赢大怪鱼留下的","",{2245,749,261,230}},
    {"大墨鱼的嘴","打赢大墨鱼留下的","",{2053,240,200,230}},
    {"鲨鱼的颌","打赢巨鲨留下的","",{2256,208,227,246}},
    {"白鲸的尾","打赢白鲸留下的","",{2050,723,193,231}},
    {"霸者之证","从各片海寻来的","",{2046,461,453,262}}
};
static const float TABLE[4]={560,800,1440,590};             // 圆桌连椅子，六间屋一样大、一个位置
static void drawRoom(const SVRoom *p){
    SVHit h[16];int n=0;CGImageRef m=art(F(@"home/%@.jpg",ROOMS[MAX(0,MIN(5,p->site))]));if(!m)return;
    const CGFloat W=scr.w,H=scr.h,tall=2560.*CGImageGetHeight(m)/CGImageGetWidth(m),skip=(tall-1440)/2,k=MAX(W/2560,H/tall);      // 先铺满宽，屏再方也不裁两边的架子
    const CGPoint o=corner(TL);const CGFloat u=scr.ui;
    const CGFloat x0=(W-2560*k)/2,y0=MIN(0,MAX((H-tall*k)/2,o.y+118*u-(skip+160)*k));      // 宽屏上往下让一点，头一排宝物不压在“出门”牌底下
    image(m,CGRectMake(x0,y0,2560*k,tall*k));
    CGRect at[12];for(int i=0;i<12;i++){const float *a=PIECE[i].at;at[i]=CGRectMake(x0+a[0]*k,y0+(skip+a[1])*k,a[2]*k,a[3]*k);if(p->have>>i&1)image(art(F(@"home/%02d.webp",i)),at[i]);}
    if(p->gone>0&&p->gone<=7){const CGRect r=at[p->gone-1];NSString *a=F(@"在%@身上",@(p->mate));const CGFloat z=22,w=MIN(widthOf(a,KAI,z)+28,r.size.width/u*1.25);      // 送出去的那件：格子空着，留张纸条
        CGContextSaveGState(cx);CGContextTranslateCTM(cx,CGRectGetMidX(r),CGRectGetMaxY(r)-48*u);CGContextScaleCTM(cx,u,u);folio(CGRectMake(-w/2,-24,w,46));fit(a,0,6,KAI,z,UMBER,C_,w-20);CGContextRestoreGState(cx);}
    const int look=p->look>=0&&p->look<12&&(p->have>>p->look&1)?p->look:-1;
    if(look>=0){                                             // 指着的那件亮着，别处暗下去
        const CGRect r=at[look];CGContextSaveGState(cx);CGContextAddRect(cx,CGRectMake(0,0,W,H));CGContextAddEllipseInRect(cx,CGRectInset(r,-r.size.width*.28,-r.size.height*.28));CGContextEOClip(cx);fill(HEX(0x140b06,.42));CGContextFillRect(cx,CGRectMake(0,0,W,H));CGContextRestoreGState(cx);
        CGContextSaveGState(cx);CGContextSetShadowWithColor(cx,CGSizeZero,40*k*scr.ui,(__bridge CGColorRef)(id)CFBridgingRelease(CGColorCreateSRGB(1,.84,.5,.9)));image(art(F(@"home/%02d.webp",look)),at[look]);CGContextRestoreGState(cx);}
    // 左上角：出门
    NSString *name=@(p->name);const CGFloat w=MAX(210,widthOf(name,KAI,24)+150);const CGRect tag=CGRectMake(44,36,w,72);
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,o.x,o.y);CGContextScaleCTM(cx,u,u);folio(tag);CGPoint t[3]={{66,72},{80,60},{80,84}};poly(t,3,RED);text(@"出门",92,83,BRUSH,34,INK,L_);if(name.length)text(name,CGRectGetMaxX(tag)-18,81,KAI,22,UMBER,R_);CGContextRestoreGState(cx);
    h[n]=press(CGRectMake(o.x+30*u,o.y+22*u,(w+28)*u,100*u),53,"\x1b");n++;
    for(int i=0;i<12;i++)if(p->have>>i&1){h[n]=press(CGRectInset(at[i],-6*u,-6*u),0,"");h[n++].pick=i;}
    if(p->table&&look<0){                                    // 七位都在：桌边一张牌子，点桌子就坐下
        const CGRect r=CGRectMake(x0+TABLE[0]*k,y0+(skip+TABLE[1])*k,TABLE[2]*k,TABLE[3]*k);NSString *a=@"再打一局";const CGFloat w=widthOf(a,BRUSH,34)+64;
        CGContextSaveGState(cx);CGContextTranslateCTM(cx,CGRectGetMidX(r),MIN(r.origin.y+r.size.height*.62,corner(BC).y+(1080-92)*u));CGContextScaleCTM(cx,u,u);folio(CGRectMake(-w/2,-36,w,72));text(a,0,12,BRUSH,34,INK,C_);CGContextRestoreGState(cx);h[n++]=press(r,SV_TABLE,"");
    }
    if(look==11){                                            // 霸者之证：七片海一行一件。到手的写名字、哪天得的，没到手的只写是哪片海
        int got=0;for(int i=0;i<7;i++)got+=p->proof[i].item>0;const CGFloat wide=MIN(at[look].origin.x/u-48,860),row=MIN(54,((corner(BC).y-o.y)/u+1036-118-118)/7),tallCard=118+7*row;const CGPoint q=corner(BC);      // 最矮的屏上收一收，不压“出门”那块牌
        CGContextSaveGState(cx);CGContextTranslateCTM(cx,MIN(W/2,at[look].origin.x-24*u-wide*u/2),q.y+1080*u);CGContextScaleCTM(cx,u,u);
        const CGRect r=CGRectMake(-wide/2,-44-tallCard,wide,tallCard);folio(r);rim(CGRectInset(r,10,10),0,HEX(0x5b3a1e,.42),1);const CGFloat x=r.origin.x+44,x2=CGRectGetMaxX(r)-44;
        const CGFloat t=text(got==7?@"七件霸者之证，齐了":@"霸者之证",x,r.origin.y+62,BRUSH,42,INK,L_);text(F(@"%d / 7",got),got==7?x2:x+t+20,r.origin.y+60,NUM,30,RED,got==7?R_:L_);rule(x,r.origin.y+80,x2,r.origin.y+80,HEX(0x5b3a1e,.4),1.2);
        for(int i=0;i<7;i++){
            const CGFloat y=r.origin.y+86+i*row,m=y+row/2;const int item=p->proof[i].item-1;if(i)rule(x,y,x2,y,HEX(0x5b3a1e,.18),1);text(@(p->proof[i].sea),x,m+9,KAI,26,item<0?UMBER:INK,L_);
            if(item<0){text(@"还没找到",x+150+row+8,m+9,KAI,23,HEX(0x5b3a1e,.5),L_);continue;}
            const CGFloat z=row-4;image(art(F(@"real/item/%03d.webp",item)),CGRectMake(x+146,m-z/2,z,z));const CGFloat d=p->proof[i].day>0?text(dateSaid(p->proof[i].day),x2,m+8,KAI,20,UMBER,R_):0;fit(@(p->proof[i].name),x+150+row+8,m+10,KAI,28,RED,L_,x2-d-24-(x+150+row+8));
        }
        CGContextRestoreGState(cx);
    }else if(look>=0||!p->have){                             // 底下一张纸：是什么、管什么、哪来的
        NSString *a=look<0?@"架子还空着":@(PIECE[look].name),*b=look<0?@"赢来的珍宝、打来的战利品，回家都摆在这里":@(PIECE[look].what),*c=look<0?@"":@(look<GEM_ALL?GEM_FROM[look]:PIECE[look].from);
        const CGFloat wide=MIN(W/u-120,MAX(620,MAX(widthOf(b,KAI,27),widthOf(c,KAI,23))+96)),tallCard=c.length?168:122;const CGPoint q=corner(BC);
        CGContextSaveGState(cx);CGContextTranslateCTM(cx,W/2,q.y+1080*u);CGContextScaleCTM(cx,u,u);const CGRect r=CGRectMake(-wide/2,-44-tallCard,wide,tallCard);folio(r);rim(CGRectInset(r,10,10),0,HEX(0x5b3a1e,.42),1);
        text(a,0,r.origin.y+56,BRUSH,40,INK,C_);fit(b,0,r.origin.y+98,KAI,27,RED,C_,wide-60);if(c.length)fit(c,0,r.origin.y+138,KAI,23,UMBER,C_,wide-60);CGContextRestoreGState(cx);
    }
    publish(roomHit,&nRoom,h,n);
}
CGImageRef sv_room(const SVRoom *p,double k){return paint(sv_frame(SV_ROOM),k,^{drawRoom(p);});}
