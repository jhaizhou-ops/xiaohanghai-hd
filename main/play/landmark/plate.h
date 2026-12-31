// 发现名胜、遗迹，奇观落成：一整屏的画，底下写名字、来历和得了什么。画是一层，字是另一层：画先亮出来慢慢推近，字随后浮上来。
// 海上（instruments.m，开关在 wonder.inc）和城里（pages.m，最下面那一段）同一套排法。画：ui/logbook/art/wonder/名字.jpg（make/全幅.py 出），1920×1080，铺满整屏：手机裁上下，平板裁两边
static CGFloat even(NSString *s,CGFloat x,CGFloat y,CGFloat w,CGFloat h,CGFloat z,CGFloat lead,Ink c){const CGFloat all=widthOf(s,KAI,z),n=ceil(all/w);return para(s,x,y,MIN(w,all/n+2.4*z),h,z,lead,c);}      // 几行匀开，不甩一个字到下一行
// 字那一层。W、H 整屏多大，l、r、b 字的左右边和底线，都已经除过界面倍数；hint 右下角那句，手指玩的时候没有
static void plateWords(const SVSight *p,CGFloat W,CGFloat H,CGFloat l,CGFloat r,CGFloat b,NSString *hint){
    ramp(CGRectMake(0,b-420,W,H-b+420),HEX(0x100804,0),HEX(0x100804,.92),0);
    const Ink gold=HEX(0xf6d692,1),cream=HEX(0xfbeecb,1);const CGFloat side=MIN(470,(r-l)*.36),x=r-side,wide=MIN(1040,x-l-70);CGContextSaveGState(cx);
    lift(0,9,.95);
    // 左边三行字以内照原位；小屏手机上字大，写不下的先空写一遍量出来，整块往上让，末一句不许截掉
    CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectZero);const CGFloat top=b-MAX(0,even(@(p->say),l,b-84,wide,900,29,42,cream)-MAX(42,legible(29)*1.22/tightK)-(b+42));CGContextRestoreGState(cx);
    text(@(p->tag),l,top-198,KAI,27,gold,L_);fit(@(p->name),l-3,top-104,BRUSH,88,cream,L_,wide);even(@(p->say),l,top-84,wide,126+b-top,29,42,cream);
    // 右边一栏：照每样真写了几行往下排，末一行落在底线上头；先空写一遍量出来，太高就整栏往上让
    CGFloat (^list)(CGFloat)=^CGFloat(CGFloat y){                                // 回末一行的基线
        for(int i=0;i<2;i++)if(p->gain[i][0]){                                    // 头一样是势力值，第二样写怎么来的、得了什么
            if(i&&p->why[0]&&p->built!=2){fit(@(p->why),x,y-6,KAI,24,HEX(0xdcc79a,1),L_,side);y+=36;}NSString *g=@(p->gain[i]);if(widthOf(g,BRUSH,40)<=side)text(g,x,y,BRUSH,40,gold,L_),y+=58;else y=even(g,x,y-34,side,200,29,40,gold)+18;}
        return y-58;};
    CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectZero);const CGFloat up=MAX(0,list(b-138)-(b+4));CGContextRestoreGState(cx);
    rule(x-34,b-206-up,x-34,b+6,HEX(0xf6d692,.5),1.4);text(p->built==2?@(p->why):p->built?@"落成之后":@"这次得到",x,b-194-up,KAI,24,HEX(0xdcc79a,1),L_);list(b-138-up);
    if(hint)text(hint,r,b+34,KAI,20,HEX(0xdcc79a,1),R_);CGContextRestoreGState(cx);
}
#ifdef SV_LOGBOOK
CGImageRef sv_plate_art(const SVSight *p,double k){return paint(sv_frame(SV_VIEW),k,^{
    CGImageRef m=(CGImageRef)CFBridgingRetain(opened(F(@"wonder/%s.jpg",p->art)));if(!m)return;const CGFloat W=scr.w,H=scr.h,w=CGImageGetWidth(m),h=CGImageGetHeight(m),s=MAX(W/w,H/h);      // 不进 art 的柜子：看一眼就走，八兆不留着
    imageRaw(m,CGRectMake((W-w*s)/2,(H-h*s)*.15,w*s,h*s));CGImageRelease(m);});}
CGImageRef sv_plate_words(const SVSight *p,double k){return paint(sv_frame(SV_VIEW),k,^{
    const CGFloat u=scr.ui;CGContextSaveGState(cx);CGContextScaleCTM(cx,u,u);
    plateWords(p,scr.w/u,scr.h/u,corner(BL).x/u+72,(corner(BR).x+1920*u)/u-72,(corner(BC).y+1080*u)/u-54,byTouch()?nil:F(@"⟦%@⟧ 继续航行",nm(ACT_OK)));CGContextRestoreGState(cx);});}
#else
// 城里走进遗迹：原程序的号角一响，画从黑里亮出来，慢慢推近，字随后浮上来，点一下走。只有这一屏，看完就走，右键也退（海上那屏也是；内测 某位玩家）。画在显卡上，字只写一回，用登岸寻宝那套（landing.h）。缺画返回 0
int logbook_ruin(const SVSight *p){
    if(!art(F(@"wonder/%s.jpg",p->art)))return 0;const int was=atomic_load(&lbOpen);fdAct=9;fdStep=-1;fdEnd=0;nHit=0;groundLend=fdLend_;lb_pad();
    dispatch_sync(easel(),^{@autoreleasepool{fdPic[0]=fdFlat(F(@"wonder/%s.jpg",p->art),0,nil);}});int k=0,go=0;const double at=now_();
    do{
        float x,y;const unsigned b=lb_pad_as(B_);const double t=now_()-at;const int tap=tapOn(&x,&y);if(k&&t>1.8&&(b&(A_|B_|X_|Y_|PLUS)||tap)){go=1;lb_sound(SE_OK);}
        if(!go)dispatch_sync(easel(),^{@autoreleasepool{
            if(!cx||resized()||seenHand!=hand_turns()){surface();fdDrawn=1;}
            const CGFloat W=canvas.w,H=canvas.h,q=MAX(W/1920,H/1080)*(1+.045*ease_(t/18));groundNext.has[0]=1;groundNext.base[0]=(W-1920*q)/2*dens;groundNext.base[1]=(H-1080*q)*(p->built==2?.06:.5)*dens;groundNext.base[2]=q*dens;fdShown=0;
            if(fdKept(0,ease_((t-1.1)/.8),1-ease_(t/.9)))return;unpin();put(canvas.ui,-MX,-MY);const CGFloat u=canvas.ui;
            plateWords(p,W/u,H/u,MAX(canvas.left,44*u)/u+28,(W-MAX(canvas.right,44*u))/u-28,(H-MAX(canvas.bottom*.55,44*u))/u-10,byTouch()?nil:F(@"⟦%@⟧ 好",@(hand_word(ACT_OK))));fdOver();}});
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    dispatch_sync(easel(),^{fdPic[0]=nil;});atomic_store(&lbOpen,was);dirty=1;return 1;
}
#endif
