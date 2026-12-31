// ---------- 单挑收场 ----------
// 打完以后甲板压暗，两个人的立绘从两边进来，胜者留着颜色、身后透出金光，败者褪成黑白、斜着划一道朱笔，底下写名字、败者的退场词和两边折了多少水手。
// 立绘在 ui/logbook/art/stand（stand.py 裁的，所有人的脸一样大、在同一处）。整页按 1760×1040 排，放进安全边距以内居中；手机上只放大字，人已经够大。
enum{VD_MINE,VD_THEIRS,VD_MINE_END,VD_THEIRS_END,VD_SHADE,VD_SLASH,VD_WIN,VD_LOSE,VD_NAME_MINE,VD_NAME_THEIRS,VD_SAY_MINE,VD_SAY_THEIRS,VD_TOLL_MINE,VD_TOLL_THEIRS,VD_PARTS};
typedef struct SVVerdict{int won,bust[2],fell[2];char name[2][64],say[128];}SVVerdict;      // won：0 我方胜 1 敌方胜；fell：旗舰折了几个水手
static struct{CGFloat k,x,y,gap,z,w,h;}VD={1,80,20,470,1,1920,1080};                       // k 整页放大几倍；x、y 页的左上角；gap 两人各离正中多远；z 字放大几倍
void sv_verdictRoom(double w,double h,double left,double top,double right,double bottom,double ui){
    const double W=w-left-right,H=h-top-bottom;VD.w=w;VD.h=h;VD.k=MIN(W/1760,H/1040);VD.x=left+W/2-880*VD.k;VD.y=top+H/2-520*VD.k;VD.gap=MIN(560,MAX(430,W/VD.k/2-440));VD.z=ui>1.2?1.36:1;
}
#include "standbox.inc"
static CGFloat vdAt(int who){return 880+(who?VD.gap:-VD.gap);}
static CGRect vdStand(int who){return CGRectMake(vdAt(who)-360*1.9,-56,720*1.9,570*1.9);}      // 整张立绘铺在哪儿
// 页上的位置。立绘只算有画的那一块，四周空的不存；胜者揭晓后那一层只是身后的光，人还是原来那张
static CGRect vdRect(const SVVerdict *v,int p){
    if(p<=VD_THEIRS_END){
        const CGRect r=vdStand(p&1);if(p>=VD_MINE_END&&(p&1)==v->won)return CGRectMake(CGRectGetMidX(r)-465,r.origin.y+81,930,930);
        const int b=v->bust[p&1];if(b<0||b>=(int)(sizeof standBox/sizeof *standBox))return r;const short *q=standBox[b];if(!q[2])return r;const CGFloat u=r.size.width/2160;
        return CGRectInset(CGRectMake(r.origin.x+q[0]*u,r.origin.y+q[1]*u,(q[2]-q[0])*u,(q[3]-q[1])*u),-2,-2);}
    const int lost=!v->won;const CGFloat a=vdAt(p==VD_SLASH||p==VD_LOSE?lost:p==VD_WIN?v->won:p&1),in=(p==VD_WIN?v->won:lost)?-1:1;
    switch(p){
        case VD_SHADE:return CGRectMake(0,590,1760,450);
        case VD_SLASH:return CGRectMake(a-330,70,660,800);
        case VD_WIN:return CGRectMake(880-in*150-190,150,380,400);
        case VD_LOSE:return CGRectMake(880-in*150-190,330,380,360);
        case VD_NAME_MINE:case VD_NAME_THEIRS:return CGRectMake(vdAt(p==VD_NAME_THEIRS)-450,720,900,150);
        case VD_SAY_MINE:case VD_SAY_THEIRS:return CGRectMake(vdAt(p==VD_SAY_THEIRS)-450,840,900,90);
        case VD_TOLL_MINE:case VD_TOLL_THEIRS:return CGRectMake(vdAt(p==VD_TOLL_THEIRS)-450,880,900,158);
        default:return CGRectZero;
    }
}
CGRect sv_verdictFrame(const SVVerdict *v,int p){const CGRect r=vdRect(v,p);if(p==VD_SHADE)return CGRectMake(0,VD.y+r.origin.y*VD.k,VD.w,VD.h-VD.y-r.origin.y*VD.k);return CGRectMake(VD.x+r.origin.x*VD.k,VD.y+r.origin.y*VD.k,r.size.width*VD.k,r.size.height*VD.k);}
CGPoint sv_verdictHeart(int who){const CGRect r=vdStand(who);return CGPointMake(VD.x+CGRectGetMidX(r)*VD.k,VD.y+CGRectGetMidY(r)*VD.k);}      // 立绘绕着整张的正中放大缩小
static void vdMan(const SVVerdict *v,int who,int end){
    CGRect r=vdStand(who);NSString *n=F(@"stand/%03d.webp",v->bust[who]);CGImageRef m=v->bust[who]>=0?art(n):NULL;if(!m)return;
    if(!end){image(m,r);return;}
    if(who==v->won){                                            // 身后一团暖光，到图边正好收完
        CGColorSpaceRef q=CGColorSpaceCreateDeviceRGB();CGFloat c[12]={1,.74,.36,.62,.95,.60,.22,.22,.9,.5,.15,0},t[3]={0,.55,1};CGGradientRef g=CGGradientCreateWithColorComponents(q,c,t,3);const CGPoint o={CGRectGetMidX(r),r.origin.y+546};
        CGContextDrawRadialGradient(cx,g,o,60,o,465,0);CGGradientRelease(g);CGColorSpaceRelease(q);return;}
    const CGRect in=CGRectInset(r,3,3);image(m,r);CGContextSetBlendMode(cx,kCGBlendModeSaturation);fill(HEX(0x808080,1));CGContextFillRect(cx,in);CGContextSetBlendMode(cx,kCGBlendModeNormal);fill(HEX(0x0c0a0c,.34));CGContextFillRect(cx,in);      // 和战报里输的一方同一种黑白；缩进 3 是免得图边那半个像素裁不掉，留一道线
    CGContextSetBlendMode(cx,kCGBlendModeDestinationIn);image(m,r);CGContextSetBlendMode(cx,kCGBlendModeNormal);
}
static double vdRand(unsigned *s){*s=*s*1664525u+1013904223u;return(*s>>8)/16777216.;}
static void vdSlash(CGRect r){                                  // 一笔朱砂，右上落笔、左下收：几百根笔毫各走各的，起笔重，收笔散成飞白
    unsigned s=77;const CGPoint a={CGRectGetMaxX(r)-70,r.origin.y+50},b={r.origin.x+60,CGRectGetMaxY(r)-50};const CGFloat L=hypot(b.x-a.x,b.y-a.y),ux=(b.x-a.x)/L,uy=(b.y-a.y)/L;
    CGContextSaveGState(cx);CGContextSetLineCap(cx,kCGLineCapRound);
    for(int i=0;i<420;i++){
        const double e=vdRand(&s)*2-1,side=e*(1-.22*fabs(e)),dry=pow(fabs(side),1.6),from=.03*vdRand(&s)+.02*dry,to=1-.03*vdRand(&s)-(.10+.30*vdRand(&s))*pow(vdRand(&s),1.4)*(.5+dry),wob=vdRand(&s)*6.28;
        const double tone=vdRand(&s);const Ink c=HEX(tone<.3?0x7d130e:tone<.9?0xa92017:0xc93a26,.45+.4*vdRand(&s));CGFloat px=0,py=0;double skip=0;
        for(int k=0;k<=40;k++){const double t=from+(to-from)*k/40,fat=(15+10*sin(M_PI*MIN(1,t*1.15))+7*exp(-pow((t-.05)/.05,2)))*(t<.03?.6+.4*t/.03:1)*(1-.35*MAX(0,t-.7)/.3),off=side*fat+1.6*sin(t*17+wob),bow=26*sin(M_PI*t);
            const CGFloat x=a.x+ux*L*t-uy*(off+bow),y=a.y+uy*L*t+ux*(off+bow);
            if(k&&skip<=0){ink(c,(.7+1.5*vdRand(&s))*(1-.5*MAX(0,t-.6)/.4));CGContextMoveToPoint(cx,px,py);CGContextAddLineToPoint(cx,x,y);CGContextStrokePath(cx);}
            if(skip>0)skip--;else if(t>.22&&vdRand(&s)<.62*(t-.22)*(.7+dry))skip=1+3*vdRand(&s);px=x;py=y;}
    }
    CGContextRestoreGState(cx);
}
static void vdGlyph(NSString *s,CGFloat x,CGFloat y,CGFloat z,Ink a,Ink b){      // 大字：上浅下深，四周一层柔暗
    const CGFloat w=widthOf(s,BRUSH,z);CGContextSaveGState(cx);lift(0,34*VD.k,.95);text(s,x,y,BRUSH,z,b,C_);lift(4,10*VD.k,.9);text(s,x,y,BRUSH,z,b,C_);CGContextRestoreGState(cx);
    unichar u=[s characterAtIndex:0];CGGlyph g;CTFontRef f=face(BRUSH,z);CTFontGetGlyphsForCharacters(f,&u,&g,1);const CGAffineTransform t=CGAffineTransformMake(1,0,0,-1,x-w/2,y);CGPathRef q=CTFontCreatePathForGlyph(f,g,&t);if(!q)return;
    CGContextSaveGState(cx);CGContextBeginPath(cx);CGContextAddPath(cx,q);CGContextClip(cx);ramp(CGRectMake(x-w,y-z*.86,w*2,z*1.05),a,b,0);CGContextRestoreGState(cx);CGPathRelease(q);
}
static void vdName(const SVVerdict *v,int who){                 // 胜负揭晓之前两边一个颜色
    const CGFloat x=vdAt(who),y=826-14*(VD.z-1);CGContextSaveGState(cx);lift(0,18*VD.k,.95);fit(@(v->name[who]),x,y,BRUSH,54*VD.z,HEX(0xffe8bd,1),C_,820);CGContextRestoreGState(cx);
    flourish(x,y+22*VD.z,430,HEX(0xffe0a0,.85));
}
static void vdSay(const SVVerdict *v,int who){                  // 败者的退场词
    if(who!=v->won&&v->say[0])haloed(@(v->say),vdAt(who),826+(VD.z>1?52:60)*VD.z,KAI,31*VD.z,HEX(0xf6ecd6,1),C_);
}
static void vdToll(const SVVerdict *v,int who){                 // 折了多少水手：这一页最要紧的数，数字用朱红大字
    if(v->fell[who]<=0)return;const CGFloat z=VD.z>1?1.2:1,y=826+(VD.z>1?178:156);NSString *n=F(@"%d",v->fell[who]),*k=@"旗舰死伤水手";const CGFloat a=widthOf(k,KAI,38*z),b=widthOf(n,NUM,104*z),c=widthOf(@"人",KAI,38*z),g=20*z;CGFloat x=vdAt(who)-(a+b+c+2*g)/2;
    haloed(k,x,y,KAI,38*z,HEX(0xffe8bd,1),L_);x+=a+g;CGContextSaveGState(cx);lift(0,22*VD.k,.95);text(n,x,y+4*z,NUM,104*z,HEX(0xf0492e,1),L_);lift(2,6*VD.k,.9);text(n,x,y+4*z,NUM,104*z,HEX(0xf0492e,1),L_);CGContextRestoreGState(cx);haloed(@"人",x+b+g,y,KAI,38*z,HEX(0xffe8bd,1),L_);
}
static void drawVerdict(const SVVerdict *v,int p){
    const CGRect r=vdRect(v,p);
    if(p<=VD_THEIRS_END)vdMan(v,p&1,p>=VD_MINE_END);else if(p==VD_SLASH)vdSlash(r);
    else if(p==VD_WIN)vdGlyph(@"胜",CGRectGetMidX(r),r.origin.y+300,300,HEX(0xfff0c0,1),HEX(0xe0962f,1));
    else if(p==VD_LOSE)vdGlyph(@"败",CGRectGetMidX(r),r.origin.y+250,210,HEX(0xd9d4ca,1),HEX(0x8b857b,1));
    else if(p<=VD_NAME_THEIRS)vdName(v,p==VD_NAME_THEIRS);else if(p<=VD_SAY_THEIRS)vdSay(v,p==VD_SAY_THEIRS);else vdToll(v,p==VD_TOLL_THEIRS);
}
CGImageRef sv_verdict(const SVVerdict *v,int p,double scale){
    if(p==VD_SHADE)return paint(CGRectMake(0,0,4,256),1,^{for(int i=0;i<256;i++){const double t=i/255.;fill(HEX(0x0c0704,.90*t*t*(3-2*t)));CGContextFillRect(cx,CGRectMake(0,i,4,1));}});      // 名字底下压一层暗，立绘的亮衣服不抢字
    return paint(vdRect(v,p),scale*VD.k*(p<=VD_THEIRS_END&&p>=VD_MINE_END&&(p&1)==v->won?.25:1),^{drawVerdict(v,p);});}      // 光是糊的，存四分之一细
