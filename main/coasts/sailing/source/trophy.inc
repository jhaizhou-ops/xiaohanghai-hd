// ---------- 战利品墙 ----------
// 打完海怪不出两军的战报：舱壁上一盏灯，左边画框里是这一仗真实的一刻，当中木牌挂战利品，右边纸上写战损和收获，
// 底下四个位子，四种海怪打一种添一件。坐标按中间那块 1920×1080，画布更大时整张居中，木板往外接。出场次序同 hud.inc 的战报。
// 手机上墙、画框、木牌、纸都不动，只把纸上的字放大，火漆和「继续航行」并排，腾出来的高度给字。
static CGRect onWall(CGRect r,int k){(void)k;return CGRectOffset(r,ox/2,oy/2);}
static NSString *const PREY[5]={@"",@"怪鱼",@"大墨鱼",@"鲨鱼",@"白鲸"};
static NSString *const BITTEN[5]={@"",@"被怪鱼咬中",@"被大墨鱼缠住",@"被鲨鱼咬中",@"被白鲸撞中"};
static CGImageRef sceneShot;
static CGRect wallPart(int k){
    CGRect r;switch(k){
    case SW_WALL:return CGRectMake(-ox/2,-oy/2,1920+ox,1080+oy);
    case SW_TITLE:r=CGRectMake(560,20,810,150);break;
    case SW_SCENE:r=CGRectMake(80,170,630,570);break;
    case SW_PRIZE:r=CGRectMake(734,170,460,500);break;
    case SW_DEED:r=CGRectMake(1230,40,660,770);break;
    case SW_SHELF:r=CGRectMake(430,810,1060,270);break;
    case SW_GAIN:r=RP.small?CGRectMake(1270,90,580,570):CGRectMake(1300,150,520,460);break;
    default:r=RP.small?CGRectMake(1270,630,580,150):CGRectMake(1410,560,300,240);}
    return r;
}
CGRect sv_wallFrame(int k){return onWall(wallPart(k),k);}
// 画框里的那一帧：四个方向的小块里取最匀的一块，颜色就成了一笔一笔，像照着那一刻画的油画。
void sv_scene(const unsigned char *in,int w,int h){
    if(sceneShot){CGImageRelease(sceneShot);sceneShot=NULL;}if(!in)return;enum{R=3};unsigned char *to=malloc(4*w*h);
    double all=0;for(int k=0;k<w*h;k+=7)all+=.11*in[4*k]+.59*in[4*k+1]+.3*in[4*k+2];const float gain=MIN(1.3,MAX(1,104/(all/((w*h+6)/7)+1)));   // 阴天和夜里的一仗也看得清
    dispatch_apply(h,dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^(size_t y){for(int x=0;x<w;x++){
        float least=1e9;int best[3]={0};
        for(int q=0;q<4;q++){int n=0,s[3]={0};float t=0,t2=0;for(int j=0;j<=R;j++)for(int i=0;i<=R;i++){int u=x+(q&1?i:-i),v=(int)y+(q&2?j:-j);if(u<0||v<0||u>=w||v>=h)continue;const unsigned char *c=in+4*(v*w+u);float l=.11f*c[0]+.59f*c[1]+.3f*c[2];for(int k=0;k<3;k++)s[k]+=c[k];t+=l;t2+=l*l;n++;}
            float var=t2/n-t*t/(n*(float)n);if(var<least){least=var;for(int k=0;k<3;k++)best[k]=s[k]/n;}}
        unsigned char *o=to+4*(y*w+x);for(int k=0;k<3;k++){float v=best[k]*gain;o[k]=v<150?v:MIN(246,150+(v-150)*.62f);}o[3]=255;}});
    CGColorSpaceRef s=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGContextRef c=CGBitmapContextCreate(to,w,h,8,4*w,s,(CGBitmapInfo)kCGImageAlphaNoneSkipFirst|kCGBitmapByteOrder32Little);sceneShot=CGBitmapContextCreateImage(c);CGContextRelease(c);CGColorSpaceRelease(s);free(to);
}
static CGImageRef prizeOf(int kind){return art(F(@"hunt/wall/%d.webp",kind));}
static void drawWall(void){
    CGImageRef m=art(@"hunt/wall/wall.jpg");
    for(int t=1;t*26<oy/2+26;t++)for(int i=-1;i<2;i++){    // 底边只有最下面一窄条是净木板，来回翻着接
        CGFloat y=1080+26*(t-1);CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectMake(-1920,y-.4,5760,26.8));CGContextTranslateCTM(cx,960+1920*i,t&1?y:y+26);CGContextScaleCTM(cx,i?-1:1,t&1?-1:1);image(m,CGRectMake(-960.3,-1080,1920.6,1080));CGContextRestoreGState(cx);}
    for(int t=1;t*140<oy/2+140;t++)for(int i=-1;i<2;i++){  // 顶上同样，画框以上有一窄条净木板
        CGFloat y=-140*t;CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectMake(-1920,y-.4,5760,140.8));CGContextTranslateCTM(cx,960+1920*i,t&1?y+140:y);CGContextScaleCTM(cx,i>0?-1:1,t&1?-1:1);image(m,CGRectMake(-960.3,0,1920.6,1080));CGContextRestoreGState(cx);}
    for(int i=-1;i<2;i++){                                 // 比 16:9 宽：右边照镜子接，左边平着接，左边照镜子会照出半个画框
        if(i&&ox<1)continue;CGContextSaveGState(cx);CGContextTranslateCTM(cx,960+1920*i,540);CGContextScaleCTM(cx,i>0?-1:1,1);image(m,CGRectMake(-960.3,-540.3,1920.6,1080.6));CGContextRestoreGState(cx);}
}
static void gilt(NSString *s,CGFloat x,CGFloat y,CGFloat z){  // 灯下的金漆字
    CGContextSaveGState(cx);CGContextSetShadowWithColor(cx,CGSizeMake(0,3),9,(__bridge CGColorRef)(id)CFBridgingRelease(CGColorCreateSRGB(.05,.02,.01,.9)));text(s,x,y,BRUSH,z,HEX(0xf4d696,1),C_);CGContextRestoreGState(cx);
}
static NSString *wallTitle(const SVReport *p){
    NSString *n=PREY[p->prey.kind];return p->wiped?@"全军覆没":p->result==1?[@"降服" stringByAppendingString:n]:p->result==2?@"旗舰沉没":p->prey.gone?@"白鲸远去":[@"避开" stringByAppendingString:n];
}
static void drawWallTitle(const SVReport *p){
    NSString *t=wallTitle(p);CGFloat z=92,g=10,w=-g;for(NSUInteger i=0;i<t.length;i++)w+=widthOf([t substringWithRange:NSMakeRange(i,1)],BRUSH,z)+g;CGFloat x=964-w/2;
    for(NSUInteger i=0;i<t.length;i++){NSString *c=[t substringWithRange:NSMakeRange(i,1)];CGFloat a=widthOf(c,BRUSH,z);gilt(c,x+a/2,128,z);x+=a+g;}
}
static void drawScene(const SVReport *p){
    CGRect r=CGRectMake(121,210,542,412);
    if(sceneShot){
        CGContextSaveGState(cx);CGContextClipToRect(cx,r);image(sceneShot,r);CGContextSetBlendMode(cx,kCGBlendModeMultiply);fill(HEX(0xffe2b0,.7));CGContextFillRect(cx,r);CGContextSetBlendMode(cx,kCGBlendModeNormal);   // 压进灯光的暖色里
        Ink a=HEX(0x140a04,.62),b=HEX(0x140a04,0);ramp(CGRectMake(r.origin.x,r.origin.y,r.size.width,26),a,b,0);ramp(CGRectMake(r.origin.x,r.origin.y,20,r.size.height),a,b,1);ramp(CGRectMake(CGRectGetMaxX(r)-16,r.origin.y,16,r.size.height),b,a,1);ramp(CGRectMake(r.origin.x,CGRectGetMaxY(r)-14,r.size.width,14),b,a,0);CGContextRestoreGState(cx);
    }
    text(F(@"%@　%@",@(p->place),dateSaid(p->day)),392,RP.small?708:704,KAI,RP.small?31:24,HEX(0xe2c896,1),C_);
}
static void hang(CGImageRef m,CGFloat x,CGFloat y,CGFloat w,CGFloat drop){
    if(!m)return;CGFloat h=w*CGImageGetHeight(m)/CGImageGetWidth(m);CGContextSaveGState(cx);lift(drop*1.6,drop*1.9,.8);image(m,CGRectMake(x-w/2,y-h/2,w,h));CGContextRestoreGState(cx);
}
static void drawPrize(const SVReport *p){                   // 没打下来，木牌就空着
    if(p->result==1){CGImageRef m=prizeOf(p->prey.kind);if(!m)return;CGFloat k=CGImageGetWidth(m)/(CGFloat)CGImageGetHeight(m),w=MIN(362,372*k);hang(m,964,418,w,14);}
    else if(p->prey.gone&&p->prey.gift){CGImageRef m=art(@"item/117.jpg");if(!m)return;CGFloat k=CGImageGetWidth(m)/(CGFloat)CGImageGetHeight(m),h=300,w=h*k;if(w>330){w=330;h=w/k;}CGRect r=CGRectMake(964-w/2,418-h/2,w,h);CGContextSaveGState(cx);lift(12,20,.8);fill(HEX(0x2a170a,1));CGContextFillRect(cx,CGRectInset(r,-7,-7));CGContextRestoreGState(cx);image(m,r);rim(CGRectInset(r,-2,-2),0,HEX(0xc99a52,.9),2);}
}
#define LEFT_ (RP.small?1308:1320)
#define RIGHT_ (RP.small?1812:1800)
static int wallRows(const SVReport *p){const SVPrey *q=&p->prey;return 3+(q->bites>0)+(q->ate[0]!=0)+(p->result==2&&!p->wiped)+(p->wiped?1:(p->result==1?2:0)+(q->gift!=0)+!q->adrift);}      // 两个标题在内一共几行
static CGFloat wallStep(const SVReport *p){return RP.small?MIN(60,450./(wallRows(p)-1)):46;}      // 手机上照行数能放多大放多大
static CGFloat jot(NSString *k,NSString *v,CGFloat y,CGFloat st,Ink c){
    const CGFloat f=st/46,a=text(k,LEFT_,y,KAI,22*f,SEPIA,L_);fit(v,RIGHT_,y+1,KAI,26*f,c,R_,RIGHT_-LEFT_-a-24);rule(LEFT_,y+13*f,RIGHT_,y+13*f,HEX(0x8a6030,.8),1);return y+st;
}
static CGFloat drawLoss(const SVReport *p,int ink){          // 战损；ink=0 只量高度
    const CGFloat st=wallStep(p),f=st/46;CGFloat y=RP.small?114+38*f:172;NSString *b=PREY[p->prey.kind];const SVPrey *q=&p->prey;int left=p->ship[0].hp;
    if(ink)text(@"战损",LEFT_,y,BRUSH,38*f,INK,L_);y+=st;
#define LOSS(k_,v_,y_,c_) do{if(ink)jot(k_,v_,y_,st,c_);y+=st;}while(0)
    NSString *mine=RP.small?hullSaid(p->ship[0].hull):[@"旗舰　" stringByAppendingString:hullSaid(p->ship[0].hull)];      // 手机上字大，只写船名
    if(p->result==2)LOSS(mine,F(@"耐久 %d → 沉没",q->was),y,RED);else if(left>=q->was)LOSS(mine,@"毫发无伤",y,INK);else LOSS(mine,F(@"耐久 %d → %d",q->was,left),y,left*2<p->ship[0].cap?RED:INK);
    if(q->bites)LOSS(BITTEN[q->kind],F(@"%d 次",q->bites),y,RED);
    if(q->ate[0])LOSS(@"船首像",F(@"%@　被%@吃掉",@(q->ate),b),y,RED);
    if(p->result==2&&!p->wiped)LOSS(@"接任旗舰",hullSaid(p->heir),y,INK);
#undef LOSS
    return y+(RP.small?14:28);
}
static void drawDeed(const SVReport *p){
    CGImageRef m=art(@"hero/deed.png");CGRect r=CGRectMake(1260,70,600,700);CGContextSaveGState(cx);lift(12,24,.75);image(m,r);CGContextRestoreGState(cx);drawLoss(p,1);
}
static void drawGain(const SVReport *p,double count){
    const CGFloat st=wallStep(p),f=st/46;CGFloat y=drawLoss(p,0);const SVPrey *q=&p->prey;NSString *b=PREY[q->kind];Ink gold=HEX(0x78480a,1),green=HEX(0x285c3c,1);
    if(p->wiped){text(@"航程",LEFT_,y,BRUSH,38*f,INK,L_);jot(@"进度",@"回到上次出海的时候",y+st,st,INK);return;}
    text(p->result==1||q->gift?@"收获":@"宝藏",LEFT_,y,BRUSH,38*f,INK,L_);y+=st;
    if(p->result==1){const int all=q->kind==4?100:0;     // 打赢白鲸，全队另加 100（e1570）
        y=jot(@"提督经验",F(@"＋%d",(int)((q->exp*2+all)*count+.5)),y,st,gold);y=jot(@"各职位经验",F(@"＋%d",(int)((q->exp+all)*count+.5)),y,st,gold);}
    if(q->gift)y=jot(q->gone?@"它留下的":@"另得",@"白鲸像",y,st,gold);
    if(q->adrift)return;                                  // 随机遇上的，没有守着什么
    if(p->result==1)jot(@"宝藏",@"守卫已除，可登岸寻宝",y,st,green);else jot(@"守卫",[b stringByAppendingString:@"还在原处"],y,st,INK);
}
static void drawShelf(const SVReport *p){
    for(int k=1;k<5;k++){
        CGFloat x=569+260.5*(k-1),y=916;CGImageRef m=prizeOf(k);if(!m)continue;CGFloat a=CGImageGetWidth(m)/(CGFloat)CGImageGetHeight(m),w=MIN(150,150*a);int have=p->prey.kept>>(k-1)&1,now=have&&k==p->prey.kind&&p->result==1;
        if(now){CGFloat c[8]={1,.80,.42,.42,1,.72,.30,0};CGColorSpaceRef s=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGGradientRef g=CGGradientCreateWithColorComponents(s,c,NULL,2);CGContextSaveGState(cx);CGContextSetBlendMode(cx,kCGBlendModeScreen);CGContextDrawRadialGradient(cx,g,CGPointMake(x,y),0,CGPointMake(x,y),128,0);CGContextRestoreGState(cx);CGGradientRelease(g);CGColorSpaceRelease(s);}   // 刚添上的这一格亮着
        if(have)hang(m,x,y,w,8);
        else{CGFloat h=w/a;CGRect r=CGRectMake(x-w/2,y-h/2,w,h);CGContextSaveGState(cx);CGContextSetAlpha(cx,.42);CGContextBeginTransparencyLayer(cx,NULL);image(m,r);CGContextSetBlendMode(cx,kCGBlendModeSourceAtop);fill(HEX(0x22140b,1));CGContextFillRect(cx,CGRectInset(r,-3,-3));CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);}   // 还没打过的只在木牌上留一道烫印
        text(have?PREY[k]:@"？",x,RP.small?1061:1058,BRUSH,RP.small?36:28,have?HEX(0xeccE92,1):HEX(0x96703f,1),C_);
    }
}
static void drawWax(const SVReport *p){
    const CGFloat big=RP.small?36:28;CGFloat x=RP.small?1420:1560,y=RP.small?702:640,h=RP.small?104:118;CGImageRef m=art(@"hero/seal.png");CGFloat w=h*410/520;CGRect r=CGRectMake(x-w/2,y-h/2,w,h);CGContextSaveGState(cx);lift(6,14,.55);CGContextBeginTransparencyLayer(cx,NULL);CGContextSetShadowWithColor(cx,CGSizeZero,0,NULL);image(m,r);
    if(p->result==2){CGContextSetBlendMode(cx,kCGBlendModeSourceAtop);fill(HEX(0x0c0a0c,.80));CGContextFillRect(cx,r);}CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
    NSString *t=p->wiped?@"重新出海":@"继续航行";const CGFloat k=widthOf(t,BRUSH,big)+(RP.small?52:42);const CGRect g=RP.small?CGRectMake(x+72,y-30,k,60):CGRectMake(x-k/2,y+64,k,42);groove(g,hot(36));SVHit t_=press(onWall(CGRectUnion(r,CGRectInset(g,-10,-6)),SW_SEAL),36,"\r");publish(&reportHit,&nReport,&t_,1);text(t,CGRectGetMidX(g),RP.small?y+13:y+95,BRUSH,big,RED,C_);
}
CGImageRef sv_wall(const SVReport *p,int k,double count,double scale){
    return paint(wallPart(k),scale,^{switch(k){case SW_WALL:drawWall();break;case SW_TITLE:drawWallTitle(p);break;case SW_SCENE:drawScene(p);break;case SW_PRIZE:drawPrize(p);break;case SW_DEED:drawDeed(p);break;case SW_SHELF:drawShelf(p);break;case SW_GAIN:drawGain(p,count);break;default:drawWax(p);}});
}
