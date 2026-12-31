// 场景：每一页都发生在船长世界里的一个地方，不再是皮面上摆格子。底图在 art/scene/，实物在 art/real/{goods,item}/，水线以上的船在 art/float/（出图见 界面/场景/、界面/船图/浮船.py）。
// 滑动要跟得上手：不变的东西先烤成一张图，每帧只搬位置，不再重算阴影和缩放
static CGImageRef baked(NSString *k,CGFloat w,CGFloat h,void (^draw)(void)){   // 按此刻的放大倍数烤，贴上去还是一个像素对一个像素
    CGFloat z=zoomOf(),was=tightK;if(fabs(z-1)<.001)z=1;else k=F(@"%@@%.3f",k,z);if(tightK!=1||leastText)k=F(@"%@~",k);
    static NSCache *c;if(!c){c=larder();c.totalCostLimit=200<<20;}id v=[c objectForKey:k];
    if(!v){CGContextRef keep=cx;int W=ceil(w*z),H=ceil(h*z);cx=freshPad(W,H);if(!cx){cx=keep;return NULL;}tightK=1;CGContextTranslateCTM(cx,0,H);CGContextScaleCTM(cx,z,-z);CGContextSetShouldSmoothFonts(cx,false);const int once=bakeOnce;bakeOnce=1;draw();bakeOnce=once;tightK=was;v=CFBridgingRelease(CGBitmapContextCreateImage(cx));CGContextRelease(cx);cx=keep;if(!v)return NULL;objc_setAssociatedObject(v,&artTag,k,OBJC_ASSOCIATION_RETAIN);[c setObject:v forKey:k cost:W*H*4];}
    return lent(v);
}
static void lay(CGImageRef m,CGRect r){if(!m)return;r=YS(r);CGFloat z=zoomOf(),w=CGImageGetWidth(m),h=CGImageGetHeight(m);int same=fabs(r.size.width*z-w)<1&&fabs(r.size.height*z-h)<1;if(same){CGAffineTransform t=CGContextGetCTM(cx);r=CGRectMake((round(r.origin.x*t.a+t.tx)-t.tx)/t.a,(round(r.origin.y*t.d+t.ty)-t.ty)/t.d,w/z,h/z);}   // 原大小直接贴；滑动中缩放用快的，停下来那一帧用好的
    void (^put_)(void)=^{CGContextSaveGState(cx);CGContextTranslateCTM(cx,r.origin.x,CGRectGetMaxY(r));CGContextScaleCTM(cx,1,-1);CGContextSetInterpolationQuality(cx,same?kCGInterpolationNone:moving?kCGInterpolationLow:kCGInterpolationHigh);CGContextDrawImage(cx,CGRectMake(0,0,r.size.width,r.size.height),m);CGContextRestoreGState(cx);};
    if(same)put_();else kept(objc_getAssociatedObject((__bridge id)m,&artTag),r,put_);}      // 烤好的又缩了一道：缩过的也留着
static void stayedIn(CGRect r,NSString *k,void (^draw)(void)){   // 滑动时纸上写的不变：第一帧把 r 这一块烤下来，停稳了再照常画。纸上能点的地方一起记着，每一帧照样登记，贴的是图也点得动
    static id m;static NSString *was;static __typeof__(hit[0]) held[160];static int n,seal;if(!moving){m=nil;was=nil;draw();return;}const CGFloat z=zoomOf(),q=tightK;k=F(@"%@@%.3f",k,z);
    if(!m||![was isEqual:k]){const CGRect here=onCanvas(r);const int from=nHit,spotWas=seal_.spot;seal_.spot=-1;
        CGContextRef keep=cx;cx=freshPad(ceil(r.size.width*z),ceil(r.size.height*z));if(!cx){cx=keep;seal_.spot=spotWas;draw();return;}CGContextScaleCTM(cx,z,-z);CGContextTranslateCTM(cx,-r.origin.x,-r.origin.y-ceil(r.size.height*z)/z);CGContextSetShouldSmoothFonts(cx,false);
        const CGRect pad=onCanvas(r);draw();n=0;for(int i=from;i<nHit;i++){held[n]=hit[i];held[n].r=CGRectOffset(hit[i].r,here.origin.x-pad.origin.x,here.origin.y-pad.origin.y);n++;}seal=seal_.spot-from;if(seal<0)seal_.spot=spotWas;nHit=from;      // 小画布上的坐标，挪回屏幕上
        m=CFBridgingRelease(CGBitmapContextCreateImage(cx));CGContextRelease(cx);cx=keep;was=k;}
    if(seal>=0)seal_.spot=nHit+seal,seal_.r=held[seal].r;for(int i=0;i<n&&nHit<160;i++)hit[nHit++]=held[i];
    tightK=1;lay((__bridge CGImageRef)m,CGRectMake(r.origin.x,r.origin.y,ceil(r.size.width*z)/z,ceil(r.size.height*z)/z));tightK=q;
}
static void stayed(NSString *k,void (^draw)(void)){stayedIn(YR(CGRectMake(1120,60,800,1000)),k,draw);}      // 已经 onPaper(PG) 的，按纸上的坐标
static void hrGlow(CGPoint c,CGFloat r0,CGFloat r1,Ink a,Ink b){CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGFloat v[8]={a.r,a.g,a.b,a.a,b.r,b.g,b.b,b.a};CGGradientRef g=CGGradientCreateWithColorComponents(s,v,NULL,2);CGContextDrawRadialGradient(cx,g,c,r0,c,r1,kCGGradientDrawsBeforeStartLocation|kCGGradientDrawsAfterEndLocation);CGGradientRelease(g);CGColorSpaceRelease(s);}
static void hrRing(CGRect r,CGFloat q,CGFloat in,CGFloat dx,CGFloat dy){CGRect i=CGRectOffset(CGRectInset(r,in,in),dx,dy);CGPathRef p=CGPathCreateWithRoundedRect(i,MAX(1,q-in),MAX(1,q-in),NULL);CGContextAddPath(cx,p);CGPathRelease(p);}
static void hrGroove(CGRect r,int on){                     // 能改的地方：纸面齐平，四周压一圈凹槽，与海上那套一致；指着时槽里填朱
    if(on&&rowGroove)rowGroove(r);
    r=YR(r);
    CGFloat q=7,c=5.2;CGContextSaveGState(cx);CGContextBeginPath(cx);CGContextAddRect(cx,CGRectInset(r,-6,-6));hrRing(r,q,0,0,0);CGContextEOClip(cx);CGContextBeginPath(cx);hrRing(r,q,0,.8,1.1);ink(HEX(0xfff8e2,.5),1.4);CGContextStrokePath(cx);CGContextRestoreGState(cx);
    CGContextSaveGState(cx);CGContextBeginPath(cx);hrRing(r,q,0,0,0);hrRing(r,q,c,0,0);CGContextEOClip(cx);fill(on?HEX(0x9a2a1e,.82):HEX(0x6e441d,.5));CGContextFillRect(cx,r);
    CGContextBeginPath(cx);hrRing(r,q,0,.6,.9);ink(HEX(0x3a2110,.8),3);CGContextStrokePath(cx);CGContextBeginPath(cx);hrRing(r,q,c,.5,.7);ink(HEX(0x3a2110,.2),1.2);CGContextStrokePath(cx);CGContextBeginPath(cx);hrRing(r,q,0,-.7,-1);ink(HEX(0xffedc4,.42),2);CGContextStrokePath(cx);CGContextRestoreGState(cx);
}
static NSData *ground_(NSString *n,void (^draw)(void)){     // 整屏底图：解成像素存着，直接铺。存不了的（正在挪动）还回空
    static NSCache *c;if(!c){c=larder();c.countLimit=3;}CGAffineTransform t=CGContextGetCTM(cx);const size_t W=CGBitmapContextGetWidth(cx),H=CGBitmapContextGetHeight(cx),row=CGBitmapContextGetBytesPerRow(cx);
    if(CGContextGetClipBoundingBox(cx).size.width*t.a<W-1||W!=(size_t)pxOf(canvas.w)||H!=(size_t)pxOf(canvas.h)){draw();return nil;}NSString *k=F(@"%@ %zux%zu %.3f %.1f %.1f",n,W,H,t.a,t.tx,t.ty);
    NSMutableData *d=[c objectForKey:k];if(!d){bakeOnce=1;@autoreleasepool{draw();}bakeOnce=0;d=[NSMutableData dataWithBytes:CGBitmapContextGetData(cx) length:row*H];if(!d){lb_tidy();return nil;}[c setObject:d forKey:k];return d;}memcpy(CGBitmapContextGetData(cx),d.bytes,row*H);return d;
}
static void backdrop(NSString *n,void (^draw)(void)){ground_(n,draw);}
// 酒馆、王宫、会馆、码头那几幅整屏的画，只在上面留铺好的一份。文件解开的那份不进 art 的柜子，铺完就放；进门时后台先解好的（soon），用一张少一张，出门没用上的也放
// 码头那两张进城就备好，逛店不许把它们挤掉、清掉：出门时后台正忙着造海，现解会撞上
static NSCache *soonIn(int quay){static NSCache *c[2];static dispatch_once_t o;dispatch_once(&o,^{for(int i=0;i<2;i++)c[i]=larder(),c[i].countLimit=4;});return c[quay];}
static void soon(NSString *n,int quay){if(![soonIn(quay) objectForKey:n]){id v=opened(n);if(v)[soonIn(quay) setObject:v forKey:n];}}
static void soonDrop(void){[soonIn(0) removeAllObjects];}
static CGImageRef once(NSString *n){id v=nil;for(int i=0;i<2&&!v;i++)if((v=[soonIn(i) objectForKey:n]))[soonIn(i) removeObjectForKey:n];return lent(v?:opened(n));}
static BOOL drawn_(NSString *n){return !access(near([@"../ui/logbook/art/" stringByAppendingString:n]).fileSystemRepresentation,R_OK);}
// 换一幅画：旧的垫底，新的按 t 成叠上去。两幅都用铺好的那份，不再解图、缩图
static void crossed(NSString *was,NSString *now,double t,uint64_t *came,NSString *tag,void (^one)(NSString*)){      // came：几时换的。新画头一回要解图、铺开，几十毫秒，备好了才起算，不然一露面就已经叠了一截
    NSString *a=[was stringByAppendingString:tag],*b=[now stringByAppendingString:tag];if(t>=1||!was.length){if(now.length)backdrop(b,^{one(now);});return;}
    NSData *d=now.length?ground_(b,^{one(now);}):nil;backdrop(a,^{one(was);});if(!now.length)return;
    if(d){                                                  // 两幅都是铺好的整屏：逐行直接合，几个核一起算。交给系统叠，4K 一张要四十毫秒，叠化就一顿一顿的
        const size_t H=CGBitmapContextGetHeight(cx),row=CGBitmapContextGetBytesPerRow(cx);uint8_t *to=CGBitmapContextGetData(cx);const uint8_t *b_=d.bytes;const int k=(int)lround(MAX(0,MIN(1,t))*256);
        dispatch_apply(8,dispatch_get_global_queue(QOS_CLASS_USER_INTERACTIVE,0),^(size_t n){for(size_t q=row*(H*n/8),e=row*(H*(n+1)/8);q<e;q++)to[q]=(to[q]*(256-k)+b_[q]*k)>>8;});
    }else{CGContextSaveGState(cx);CGContextSetAlpha(cx,t);one(now);CGContextRestoreGState(cx);}
    if(t<=0)*came=mach_absolute_time();
}
static void scene(NSString *n){backdrop(n,^{NSString *p=F(@"scene/%@.jpg",n);if(!bakeOnce){spread(art(p));return;}id m=opened(p);spread((__bridge CGImageRef)m);});}
static void pool(CGFloat x,CGFloat y,CGFloat rx,CGFloat ry,Ink c){y=YY(y);CGContextSaveGState(cx);CGContextTranslateCTM(cx,x,y);CGContextScaleCTM(cx,1,ry/rx);CGContextBeginPath(cx);CGContextAddArc(cx,0,0,rx,0,7,0);CGContextClip(cx);hrGlow(CGPointZero,rx*.25,rx,c,fade(c,0));CGContextRestoreGState(cx);}   // 扁圆的影或光
static CGRect footed(CGImageRef m,CGFloat x,CGFloat y,CGFloat w,CGFloat h){CGFloat a=m?CGImageGetWidth(m):1,b=m?CGImageGetHeight(m):1,k=MIN(w/a,h/b);return CGRectMake(x-a*k/2,y-b*k,a*k,b*k);}   // 底边落在 y，居中于 x
static void real(NSString *dir,int id,CGFloat x,CGFloat y,CGFloat w,CGFloat h,int on,CGFloat alpha){   // 一件实物立在面上：脚下有影，指着时脚下亮一圈
    CGImageRef m=art(F(@"real/%@/%03d.webp",dir,id));if(!m)return;const CGFloat was=tightK;y=YY(y);w*=SNUG;h*=SNUG;tightK=1;CGRect r=footed(m,x,y,w,h);CGContextSaveGState(cx);CGContextSetAlpha(cx,alpha);
    if(on)pool(x,y-h*.06,MAX(w*.78,40),MAX(w*.3,16),HEX(0xffe7a0,.95));pool(x+w*.03,y-h*.02,r.size.width*.62,MAX(7,w*.13),HEX(0x1c0d04,.62));
    if(on)r=CGRectOffset(CGRectInset(r,-r.size.width*.05,-r.size.height*.05),0,-h*.06);CGFloat W=ceil(r.size.width),H=ceil(r.size.height);lay(baked(F(@"real/%@/%d/%.0fx%.0f",dir,id,W,H),W,H,^{image(m,CGRectMake(0,0,W,H));}),CGRectMake(r.origin.x,r.origin.y,W,H));CGContextRestoreGState(cx);tightK=was;
}
static CGImageRef floatArt(int type);static NSString *floatTag(int type);static int strangers;   // afloat.h：自己的船带着玩家的纹章；画的是别人的船时先把 strangers 置 1
static void afloat(int type,CGFloat x,CGFloat y,CGFloat w,CGFloat h){y=YY(y);const CGFloat was=tightK;tightK=1;CGImageRef m=floatArt(type);if(m)image(m,footed(m,x,y,w,h));tightK=was;}
static void vellumRaw(CGRect r){                             // 任意大小的一张旧纸：证书那张九宫拉开，纸边不变形
    CGImageRef m=art(@"hero/deed.png");if(!m)return;CGFloat W=CGImageGetWidth(m),H=CGImageGetHeight(m),e=200,k=.38,sx[4]={0,e,W-e,W},sy[4]={0,e,H-e,H},dx[4]={r.origin.x,r.origin.x+e*k,CGRectGetMaxX(r)-e*k,CGRectGetMaxX(r)},dy[4]={r.origin.y,r.origin.y+e*k,CGRectGetMaxY(r)-e*k,CGRectGetMaxY(r)};
    CGContextSaveGState(cx);lift(10,30,.6);CGContextBeginTransparencyLayer(cx,NULL);for(int j=0;j<3;j++)for(int i=0;i<3;i++)part(m,CGRectMake(sx[i],sy[j],sx[i+1]-sx[i],sy[j+1]-sy[j]),CGRectMake(dx[i]-.3,dy[j]-.3,dx[i+1]-dx[i]+.6,dy[j+1]-dy[j]+.6));CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
}
static void vellum9(CGRect r){r=YR(r);const CGFloat was=tightK;if(was<1){r.origin.y-=HEADROOM;r.size.height+=HEADROOM;}tightK=1;CGFloat w=r.size.width+120,h=r.size.height+120;lay(baked(F(@"vellum%.0fx%.0f",w,h),w,h,^{vellumRaw(CGRectMake(60,60,r.size.width,r.size.height));}),CGRectMake(r.origin.x-60,r.origin.y-60,w,h));tightK=was;}
static void backLeaf(int b){                               // 返回：每页都在左上角同一处、同一个样子，躲开刘海；点不准时外面一圈也算
    const CGFloat w=BACKW-12;const CGRect r=CGRectMake(40,tagY,w,tagH);const int was=backWas;backWas=0;pin(EDGE_TOP|EDGE_LEFT,r);backWas=was;backAt=1;
    slip(r,0);chevron(r,WINE);spot(CGRectInset(r,-14,-14),HIT_KEY,b);unpin();
}
static void caption(NSString *s,CGFloat x,CGFloat y,CGFloat z,int al){CGContextSaveGState(cx);CGColorSpaceRef q=CGColorSpaceCreateDeviceRGB();CGFloat v[4]={1,.96,.84,.95};CGColorRef c=CGColorCreate(q,v);CGContextSetShadowWithColor(cx,CGSizeZero,10*dens,c);CGColorRelease(c);CGColorSpaceRelease(q);text(s,x,y,BRUSH,z,INK,al);text(s,x,y,BRUSH,z,INK,al);CGContextRestoreGState(cx);}   // 写在天上的标题
static void sealBy(CGRect r,NSString *what,int ready,NSString *k,int b){   // 火漆＝把这件事定下来
    r=YS(r);const CGFloat was=tightK;tightK=1;
    const unsigned mark=(unsigned)(what.hash<<1)^(unsigned)b<<8;const CGFloat ink=ready?ghostInk(CGRectInset(r,-14,-30),mark|1,looseNext):1;
    CGContextSaveGState(cx);if(!ready)CGContextSetAlpha(cx,.4);else if(ink<1)CGContextSetAlpha(cx,ink);{CGFloat k,turn,high;sealPose(mark,&k,&turn,&high);const CGFloat mx=CGRectGetMidX(r),my=r.origin.y+r.size.height*.4;CGContextTranslateCTM(cx,mx,my);CGContextRotateCTM(cx,turn*M_PI/180);CGContextScaleCTM(cx,k,k);CGContextTranslateCTM(cx,-mx,-my);lift(5*high,12*high,.5);inside(art(@"hero/seal.png"),r);}CGContextRestoreGState(cx);const int keyed=ready&&k&&!byTouch();CGFloat z=29,x=CGRectGetMidX(r)-(widthOf(what,BRUSH,z)+(keyed?38:0))/2,y=r.origin.y-12;if(keyed)knob(k,x+13,y-9);text(what,keyed?x+38:CGRectGetMidX(r),y,BRUSH,z,ready?fade(WINE,ink):fade(SEPIA,.8),keyed?L_:C_);if(ready)spot(CGRectInset(CGRectUnion(r,CGRectMake(x,y-30,40,40)),-14,0),HIT_KEY,b),sealSet(b,mark);tightK=was;
}
static void sealRow(CGRect r,NSString *what,int ready,NSString *k,int b){if(!sealShut)sealBy(r,what,ready,k,b);}      // 办完还留在原页的：盖过就收起来（页里盖完设 sealShut=1，点行、换行清零）
static void otherWay(CGRect seal,NSString *what){           // 火漆左边写另一条路：不办了。和左上角的返回是一回事
    const CGFloat z=27,w=widthOf(what,BRUSH,z),x2=seal.origin.x-26,y=YY(CGRectGetMidY(seal))+10,q=lead(38);const CGFloat was=tightK;tightK=1;const CGRect r=CGRectMake(x2-w-q-34,y-38,w+q+34,58);
    hrGroove(r,0);if(q>0)knob(@"B",r.origin.x+30,y-9);text(what,x2-17,y,BRUSH,z,INK,R_);spot(CGRectInset(r,-8,-14),HIT_KEY,B_);tightK=was;
}
static void sealAct(CGRect r,NSString *what,int ready){sealBy(r,what,ready,@"X",X_);}
// 码头：船靠着石岸，每条船的货卸在船前。交易所和分配货物共用。
static struct{int n,sea,fine;struct{int type,cargo;}ship[5];}dock;      // sea：不在码头，在海上，见 drawFleet；fine：分两排时每件货底下要写两行字（交易所），货小一点、两排拉开。手机的字有下限，写不下两行，不拉
static CGFloat tCol(void){return dock.n>3?1464./dock.n:488;}
static CGFloat tX(int s){CGFloat w=tCol();return 768-w*dock.n/2+w*(s+.5);}
static int tTwo(void){return dock.n>3;}                 // 船多时每条船的货分两排放
static CGPoint tFoot(int s,int k){int c=dock.ship[s].cargo;CGFloat x=tX(s);if(!tTwo()){return CGPointMake(x+(k-(c-1)/2.)*92,652);}const int up=MIN(3,c),f=dock.fine&&!phone;return k<3?CGPointMake(x+(k-(up-1)/2.)*90,f?614:630):CGPointMake(x+(k-3-(c-4)/2.)*90,f?704:716);}
static CGFloat tSize(void){return tTwo()?dock.fine&&!phone?54:62:86;}
static void moored(int type,CGFloat x,CGFloat y,CGFloat w,CGFloat h,CGFloat far);      // stage.h
static void planks(void){                                  // 海上没有码头，货摊在自家甲板上：板材取柜台那块木头，刷淡，板缝朝天边收；下头还是那张柜台
    CGImageRef q=art(@"scene/quay.jpg");const CGFloat x=-CHART.origin.x,y=-CHART.origin.y,top=506;
    for(int k=-1;k<2;k++){CGContextSaveGState(cx);if(k){CGContextTranslateCTM(cx,k<0?0:3840,0);CGContextScaleCTM(cx,-1,1);}part(q,CGRectMake(x,742+y,1920,118),CGRectMake(0,top,1920,236));part(q,CGRectMake(x,741+y,1920,339),CGRectMake(0,741,1920,339));CGContextRestoreGState(cx);}
    box(CGRectMake(-1920,top,5760,235),0,HEX(0xefe2c0,.52));CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectMake(-1920,top+18,5760,217));for(int i=-24;i<=24;i++){const CGFloat a=768+i*92,b=768+i*150;rule(a,top+18,b,742,HEX(0x4a2c12,.42),2.2);rule(a+2,top+18,b+2.6,742,HEX(0xfff4d8,.35),1.4);}CGContextRestoreGState(cx);
    ramp(CGRectMake(-1920,top+18,5760,30),HEX(0x2a1306,.42),HEX(0x2a1306,0),0);box(CGRectMake(-1920,top,5760,18),0,HEX(0x6b4320,1));box(CGRectMake(-1920,top,5760,4),0,HEX(0xc89a5e,1));rule(-1920,741,3840,741,HEX(0x2a1306,.8),4);      // 船舷压在板头上，下沿是柜台的边
}
static void drawFleet(void){                              // 在 onStage 里调；船和货排在 onFloor(FLOORW) 里
    if(dock.sea){
        onFloor(FLOORW);for(int s=0;s<dock.n;s++)moored(dock.ship[s].type,tX(s),YY(498),MIN(tCol()*1.0,430),dock.n<3?372:tTwo()?344:362,0);offFloor();
        const CGFloat l=floor(whole().origin.x),w=ceil(whole().size.width)+1,h=ceil(CGRectGetMaxY(whole()))-506;lay(baked(F(@"planks%.0fx%.0f",w,h),w,h,^{CGContextTranslateCTM(cx,-l,-506);planks();}),CGRectMake(l,506,w,h));return;
    }
    onFloor(FLOORW);for(int s=0;s<dock.n;s++){
        CGFloat x=tX(s),W=tCol();
        afloat(dock.ship[s].type,x,530,MIN(W*1.04,430),dock.n<3?400:tTwo()?372:390);
    }
    offFloor();CGImageRef m=art(@"scene/quay.jpg");part(m,CGRectMake(-CHART.origin.x,513-CHART.origin.y,1536,50),CGRectMake(0,513,1536,50));   // 石岸压住船底。底图多画过一圈，场景的 (0,0) 在图里 (400,240)
    if(!dock.n)text(@"眼下没有船停在这里",768,630,KAI,28,SEPIA,C_);
}
static void moorName(int s,NSString *a,int used,int on){NSString *b=F(@"%d/%d",used,dock.ship[s].cargo);CGFloat x=tX(s),w=MIN(widthOf(a,BRUSH,27),190),v=widthOf(b,NUM,20),t=x-(w+v+12)/2;fit(a,t,552,BRUSH,27,on?WINE:INK,L_,190);text(b,t+w+12,551,NUM,20,used<dock.ship[s].cargo?LEAF:SEPIA,L_);}
static void hollow(CGPoint p,CGFloat z,int on){p.y=YY(p.y);const CGFloat was=tightK;tightK=1;if(on)pool(p.x,p.y-z*.2,z*.7,z*.3,HEX(0xffe7a0,.9));CGContextSaveGState(cx);CGFloat d[2]={7,6};CGContextSetLineDash(cx,0,d,2);CGContextSetLineCap(cx,kCGLineCapRound);ink(HEX(0x7a5937,on?.9:.42),1.8);CGContextStrokeEllipseInRect(cx,CGRectMake(p.x-z*.44,p.y-z*.42,z*.88,z*.4));CGContextRestoreGState(cx);text(@"空",p.x,p.y-z*.15,KAI,19,fade(SEPIA,.85),C_);tightK=was;}
// 船体剖面铺满整屏（甲板、改造共用）：底图 1280×960 放大到 1440×1080，右边接着镜像过去，多半在纸底下
static CGFloat hullX;                                    // 改造多出船尾一列，整条船往左挪一点
static CGRect cabinAt(int x,int y){return CGRectMake((x-320)*1.125+hullX,(y-60)*1.125,128,128);}
static void hullRaw(int hull){
    CGImageRef m=art(F(@"deck/hull%02d.jpg",hull));image(m,CGRectMake(hullX,0,1440,1080));CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectMake(hullX+1439,0,520,1080));CGContextTranslateCTM(cx,2879+hullX,0);CGContextScaleCTM(cx,-1,1);image(m,CGRectMake(0,0,1440,1080));CGContextRestoreGState(cx);
    CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectMake(1860,0,60,1080));image(m,CGRectMake(480,0,1440,1080));CGContextRestoreGState(cx);   // 纸右边只露船尾和水，镜像到这里会把舱室映出来
}
static void seabed(void){                                  // 偏方的屏：船体图底下接着往深处画，一直到海底（界面/场景/海底.py）。17 张船体图最底一行水色都是 (3,37,56)，它的上沿也是，中间化过去
    const CGRect r=whole();const CGFloat B=CGRectGetMaxY(r),room=B-1000;CGImageRef m=art(@"deck/deep.jpg");if(!m)return;const CGFloat w=CGImageGetWidth(m),h=CGImageGetHeight(m),k=MAX(r.size.width/w,room/h),H=MIN(h,room/k);   // 贴着屏幕下沿；不够高就少露上头的空水
    CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectMake(r.origin.x,1000,r.size.width,room));CGContextBeginTransparencyLayer(cx,NULL);box(CGRectMake(r.origin.x,1000,r.size.width,room),0,HEX(0x032538,1));part(m,CGRectMake((w-r.size.width/k)/2,h-H,r.size.width/k,H),CGRectMake(r.origin.x,B-H*k,r.size.width,H*k));
    CGContextSetBlendMode(cx,kCGBlendModeDestinationIn);ramp(CGRectMake(r.origin.x,1000,r.size.width,78),HEX(0,0),HEX(0,1),0);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
}
static void hullBack(int hull){backdrop(F(@"hull%d-%.0f",hull,hullX),^{spread(baked(F(@"hull%d-%.0f",hull,hullX),1920,1080,^{hullRaw(hull);}));if(CGRectGetMaxY(whole())<1082)toEdge(930,HEX(0x04101a,0),HEX(0x04101a,.82));else seabed();sideShade(HEX(0x04101a,.9));});}
static void cabinName(CGRect r,NSString *s,int on,CGFloat a){   // 舱名写在门楣下的暗处，不另贴牌子
    ramp(CGRectMake(r.origin.x,r.origin.y+76,r.size.width,52),HEX(0x0d0502,0),HEX(0x0d0502,.9),0);fit(s,CGRectGetMidX(r),r.origin.y+118,KAI,20,on?HEX(0xffe9b8,1):HEX(0xfff3d6,a),C_,120);
}
static void cabinRim(CGRect r,int on,int soft,CGFloat a){
    rim(r,3,HEX(0x3c2410,a),5);rim(CGRectInset(r,1,1),3,HEX(0xc89a55,a),1.8);if(on){CGContextSaveGState(cx);lift(0,22,1);rim(CGRectInset(r,-5,-5),6,soft?fade(GILT,.75):HEX(0xffe9b8,1),4.5);CGContextRestoreGState(cx);}
}
static void shipTitle(NSString *a,NSString *b,CGFloat *x){CGFloat w=widthOf(a,BRUSH,42),v=MIN(widthOf(b,KAI,23),420);CGRect r=CGRectMake(40,20,w+v+66,60);tagY=20;tagH=60;slip(r,0);text(a,62,63,BRUSH,42,INK,L_);fit(b,62+w+20,61,KAI,23,SEPIA,L_,420);*x=CGRectGetMaxX(r)+16;}
static void crowd(int i,CGFloat x,CGFloat y,CGFloat h){y=YY(y);h*=SNUG;const CGFloat was=tightK;tightK=1;CGImageRef m=art(F(@"real/sailor/%03d.webp",i%12));if(!m){tightK=was;return;}CGFloat k=h/460;pool(x+h*.05,y-h*.01,h*.24,h*.05,HEX(0x1c0d04,.55));CGFloat w=CGImageGetWidth(m)*k,v=CGImageGetHeight(m)*k;image(m,CGRectMake(x-w/2,y-v,w,v));tightK=was;}   // 码头上的水手，同一比例，脚落在 y
