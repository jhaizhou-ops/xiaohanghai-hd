// 登岸寻宝两幕：滩头（点洞口进去）→ 黑里亮起来，宝物就在台上，镜头推过去。霸者之证亮出来以后接着拿到手里，在 relic.h。
// 底图 art/hunt/land/地方_{a,b}.webp：a 滩头、b 里头。d 是垫在宝物脚下的那点当地的土。八片海域各三处，构图各不相同，第二十五处只给方鼎；出图脚本 界面/寻宝/登岸/画景.py。
static const struct{const char *name;short door[2],hint,foot[2],wide,lamp[2],ship[3];}LAND[25]={   // 洞口、提示写在哪、石台面、台面多宽、那盏小灯、我们的船泊在哪（水线、多宽，0 看不见海），1920×1080 坐标
    {"med1",{1056,519},330,{906,572},208,{314,593},{640,292,76}},{"med2",{1008,522},330,{928,572},384,{211,538},{150,470,130}},{"med3",{1440,362},180,{819,490},400,{294,480},{0}},
    {"north1",{1289,427},245,{768,642},380,{272,801},{104,522,112}},{"north2",{1164,480},230,{922,553},350,{266,442},{0}},{"north3",{1056,672},470,{715,614},403,{281,560},{0}},
    {"africa1",{1188,480},300,{726,780},576,{278,426},{0}},{"africa2",{1488,314},120,{864,638},456,{348,629},{0}},{"africa3",{1104,550},300,{826,668},384,{467,468},{0}},
    {"arabia1",{976,628},440,{730,726},608,{128,455},{0}},{"arabia2",{1312,308},180,{912,700},880,{314,432},{0}},{"arabia3",{1328,404},210,{704,688},464,{208,458},{0}},
    {"india1",{1168,480},260,{752,681},528,{742,290},{0}},{"india2",{992,689},560,{970,614},288,{352,666},{0}},{"india3",{1424,240},90,{896,690},336,{362,753},{0}},
    {"seasia1",{1066,416},290,{682,617},384,{198,538},{0}},{"seasia2",{1168,420},250,{966,693},736,{320,423},{0}},{"seasia3",{1328,634},500,{986,684},736,{390,686},{0}},
    {"east1",{1072,474},330,{950,677},358,{304,599},{0}},{"east2",{1478,314},190,{896,546},240,{422,641},{0}},{"east3",{1040,324},190,{600,700},704,{208,506},{0}},
    {"carib1",{1226,228},110,{762,588},448,{230,698},{0}},{"carib2",{960,720},500,{912,470},240,{278,641},{0}},{"carib3",{1408,404},140,{600,592},608,{102,449},{0}},
    {"yin",{1100,600},470,{880,708},900,{310,505},{0}},
};
// 底图、黑影、光晕每格都变，在显卡上合（ground.h）；这里只画字、宝物和金尘。字一幕只写一回，淡入、压黑也交给显卡
// 231 件宝物多大：2 戒指、种子 3 头盔、书 4 刀剑、盾 5 战甲、船首像 6 殷代方形鼎（一米多高，单有一处大墓给它）。摆着就是这么大，亮出来时镜头推近，东西不变
static const char FD_BIG[232]="224332242442333252323233444444444434445445335454444334555455553555554545543334333223243234333233323333432333334333555555555523322244433523223335432453233433333333333333333333333323323343332453434336355344343522224322222243442233222";static const short FD_BOX[5][2]={{125,115},{160,150},{205,195},{250,235},{440,425}};
static LBFind *fd;static int fdAct,fdShown;static double fdT,fdEnd;static id<MTLTexture> fdPic[2];    // 0 滩头 1 里头
static CGAffineTransform fdStage(void){                    // 这两幕没有纸，整幅铺满：宽屏裁掉脚下，高屏裁掉两边，洞口和石台都留着
    const CGFloat s=MAX(canvas.w/1920,canvas.h/1080);return CGAffineTransformMake(s,0,0,s,MAX(canvas.w-1920*s,MIN(0,canvas.w/2-1060*s)),0);
}
static CGAffineTransform fdPx(void){return CGAffineTransformConcat(fdStage(),CGAffineTransformMakeScale(dens,dens));}      // 场景 → 这一页的像素（y 朝下），交给显卡的位置都按它
static CGContextRef fdSheet(int w,int h){CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(NULL,w,h,8,w*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGColorSpaceRelease(s);CGContextSetShouldSmoothFonts(c,false);return c;}
static id<MTLTexture> fdFlat(NSString *n,int still,void(^more)(void)){    // 先画成一张现成的贴图。still：这一幕底图不动，照屏幕缩好，一个像素对一个像素
    CGContextRef was=cx;cx=fdSheet(1920,1080);CGContextTranslateCTM(cx,0,1080);CGContextScaleCTM(cx,1,-1);image(art(n),CGRectMake(0,0,1920,1080));if(more)more();
    if(still){CGImageRef m=CGBitmapContextCreateImage(cx);CGContextRelease(cx);const int H=pxOf(canvas.h);const CGAffineTransform q=fdStage();cx=fdSheet(pxOf(canvas.w),H);CGContextTranslateCTM(cx,MX*dens,H-MY*dens);CGContextScaleCTM(cx,dens,-dens);put(q.a,q.tx-MX,q.ty-MY);rough=1;spread(m);rough=0;unpin();CGImageRelease(m);}
    const int w=CGBitmapContextGetWidth(cx),h=CGBitmapContextGetHeight(cx);MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];d.usage=MTLTextureUsageShaderRead;
    static id<MTLDevice> dev;if(!dev)dev=MTLCreateSystemDefaultDevice();id<MTLTexture> t=[dev newTextureWithDescriptor:d];[t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:CGBitmapContextGetData(cx) bytesPerRow:w*4];CGContextRelease(cx);cx=was;return t;
}
static void fdShip(int hull,CGFloat x,CGFloat y,CGFloat w){ // 我们自己的船泊在远处：隔着一层海气，水里有倒影
    CGImageRef m=floatArt(hull);if(!m)return;CGRect r=footed(m,x,y,w,w*1.2);
    for(int k=1;k>=0;k--){CGContextSaveGState(cx);if(k){CGContextClipToRect(cx,CGRectMake(r.origin.x-9,y,r.size.width+18,w*.22));CGContextSetAlpha(cx,.34);CGContextTranslateCTM(cx,0,2*y);CGContextScaleCTM(cx,1,-1);}CGContextBeginTransparencyLayer(cx,NULL);image(m,r);CGContextSetBlendMode(cx,kCGBlendModeSourceAtop);
        fill(HEX(0x7e93a4,.42));CGContextFillRect(cx,r);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);}
}
static void fdItem(int id,CGFloat x,CGFloat y,CGFloat w,CGFloat h,CGFloat lit){   // 立在石台上：头顶受光，底下沉暗，脚下有影
    CGImageRef m=art(F(@"real/item/%03d.webp",id));if(!m)return;CGRect r=footed(m,x,y+h*.02,w,h);pool(x+r.size.width*.05,y,r.size.width*.56,MAX(6,r.size.width*.10),HEX(0x140802,.72));
    CGContextSaveGState(cx);CGContextBeginTransparencyLayer(cx,NULL);image(m,r);CGContextSetBlendMode(cx,kCGBlendModeSourceAtop);ramp(r,HEX(0xffd690,.26),HEX(0x1c0a02,.50),0);fill(HEX(0x1c0a02,.42*(1-lit)));CGContextFillRect(cx,r);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
}
static CGFloat fdSize(int i,int h){const int id=fd->item[i].id;return FD_BOX[(id<231?FD_BIG[id]:'3')-'2'][h]*(fd->n>1?.78:1);}
static CGFloat fdWide(void){CGFloat w=0;for(int i=0;i<fd->n;i++)w+=fdSize(i,0)*.94;return w;}
static CGFloat fdTall(void){CGFloat h=0;for(int i=0;i<fd->n;i++)h=MAX(h,fdSize(i,1));return h;}
static CGFloat fdNear(CGFloat k){return 1+(MAX(1.2,MIN(MIN(2.1,410/fdTall()),(fd->n>1?600:470)/fdWide()))-1)*k;}      // 镜头推近几倍：小东西推得近些
static void fdPlace(CGFloat k,CGFloat lit){                 // k：镜头推到几成
    const short *f=LAND[fd->place].foot;const CGFloat z=fdNear(k);CGFloat x=f[0]-fdWide()*z/2;for(int i=0;i<fd->n;i++){const CGFloat w=fdSize(i,0)*z;fdItem(fd->item[i].id,x+w*.47,f[1]+.045*fdTall()*z,w,fdSize(i,1)*z,lit);x+=w*.94;}
    // 脚下垫一点当地的土，东西是坐着的，不踮着脚
    CGImageRef m=art(F(@"hunt/land/%@_d.webp",U(LAND[fd->place].name)));if(!m)return;const CGFloat W=MIN(fdWide()*1.26+30,LAND[fd->place].wide*1.04)*z/2,H=(.12*fdTall()+8)*z,y=f[1]+5*z;CGMutablePathRef p=CGPathCreateMutable();
    for(int i=0;i<=48;i++){const CGFloat u=i/24.-1,q=pow(1-u*u,.42);CGPoint a={f[0]+u*W,y-H*q*(.80+.34*rnd_(i/3+fd->place*7,3)+.10*rnd_(i,5))};i?CGPathAddLineToPoint(p,NULL,a.x,a.y):CGPathMoveToPoint(p,NULL,a.x,a.y);}
    for(int i=48;i>=0;i--){const CGFloat u=i/24.-1;CGPathAddLineToPoint(p,NULL,f[0]+u*W,y+H*.42*(1-u*u)*(.85+.3*rnd_(i/2,9)));}CGPathCloseSubpath(p);
    pool(f[0]+W*.06,y+H*.2,W*1.06,MAX(6,H*.5),HEX(0x140802,.6));CGContextSaveGState(cx);CGContextAddPath(cx,p);CGContextClip(cx);image(m,CGRectMake(f[0]-330*z,f[1]-90*z,660*z,150*z));ramp(CGRectMake(f[0]-W,y-H,2*W,H*1.5),HEX(0xffd690,.16*lit),HEX(0x1c0a02,.46),0);CGContextRestoreGState(cx);CGPathRelease(p);
}
// 往场景里记一笔，坐标都是 1920×1080 的，记成这一页的像素。底图围着 (px,py) 放大 z 倍
static void fdBase(int pic,CGFloat z,CGFloat px,CGFloat py){const CGAffineTransform q=fdPx();const CGPoint o=upon(q,CGPointMake(px*(1-z),py*(1-z)));groundNext.has[0]=1;groundNext.base[0]=o.x;groundNext.base[1]=o.y;groundNext.base[2]=z*q.a;fdShown=pic;if(pic){const CGPoint c=upon(q,CGPointMake(px,py));groundNext.base[0]=c.x*(1-z);groundNext.base[1]=c.y*(1-z);groundNext.base[2]=z;}}
static void fdGlow(int i,CGFloat x,CGFloat y,CGFloat r,CGFloat a){const CGAffineTransform q=fdPx();const CGPoint o=upon(q,CGPointMake(x,y));const float v[4]={o.x,o.y,r*q.a,a};memcpy(groundNext.glow[i],v,sizeof v);}
static void fdTint(float *to,Ink c){const float v[4]={c.r,c.g,c.b,c.a};memcpy(to,v,sizeof v);}
static void fdShadow(CGFloat a){                            // 里头的黑：只有画上那盏小灯照开一圈
    if(a<=.01)return;const short *p=LAND[fd->place].lamp;const CGAffineTransform q=fdPx();const CGFloat w=1+.035*sin(fdT*9)+.02*sin(fdT*23+1);fdTint(groundNext.shade,HEX(0x080301,a));groundNext.has[2]=1;
    const CGPoint l=upon(q,CGPointMake(p[0],p[1]));const float v[2][4]={{l.x,l.y,20*q.a,330*w*q.a},{-9e4,0,1,2}};memcpy(groundNext.hole,v,sizeof v);
}
static void fdRoom(void){fdPic[1]=fdFlat(F(@"hunt/land/%@_b.webp",U(LAND[fd->place].name)),1,nil);}
// 夹在光中间的两层：0 宝物 1 金尘（黑底，加上去）。各占场景里一个框，另画一张小的，像素和整页对齐。交画时抄走，画着的那张不给人看见
static CGContextRef fdCx[2];static CGRect fdBox[2];static int fdFresh[2];static uint8_t *fdOut[2];
static void fdLayer(int k,CGRect r,void(^draw)(void)){
    const CGAffineTransform q=fdStage();r=CGRectIntersection(CGRectIntegral(CGRectApplyAffineTransform(r,fdPx())),CGRectMake(0,0,pxOf(canvas.w),pxOf(canvas.h)));const int w=r.size.width,h=r.size.height;if(w<1||h<1)return;
    if(!fdCx[k]||!CGRectEqualToRect(r,fdBox[k])){if(fdCx[k])CGContextRelease(fdCx[k]);free(fdOut[k]);fdOut[k]=malloc((size_t)w*h*4);CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();fdCx[k]=CGBitmapContextCreate(NULL,w,h,8,w*4,s,kCGImageAlphaPremultipliedLast);CGColorSpaceRelease(s);fdBox[k]=r;
        CGContextTranslateCTM(fdCx[k],MX*dens-r.origin.x,CGRectGetMaxY(r)-MY*dens);CGContextScaleCTM(fdCx[k],dens,-dens);}
    CGContextRef was=cx;cx=fdCx[k];CGContextSaveGState(cx);if(k)wash(HEX(0,1));else CGContextClearRect(cx,whole());put(q.a,q.tx-MX,q.ty-MY);draw();unpin();CGContextRestoreGState(cx);cx=was;fdFresh[k]=1;
}
static void fdShowLayer(int k){if(!fdCx[k])return;const CGRect r=fdBox[k];const float v[4]={r.origin.x,r.origin.y,r.size.width,r.size.height};memcpy(k?groundNext.add:groundNext.under,v,sizeof v);}
static void fdLend(void){                                   // 在锁里交出去
    lbGroundPic=fdPic[fdShown];
    for(int k=0;k<2;k++)if(fdFresh[k]){fdFresh[k]=0;memcpy(fdOut[k],CGBitmapContextGetData(fdCx[k]),(size_t)CGBitmapContextGetBytesPerRow(fdCx[k])*CGBitmapContextGetHeight(fdCx[k]));lbGroundPx[k]=fdOut[k];lbGroundVer[k]++;}
}
static void (^const fdLend_)(void)=^{fdLend();};
static void fdPutAway(void){pthread_mutex_lock(&lbLock);for(int k=0;k<2;k++){lbGroundPx[k]=NULL;if(fdCx[k])CGContextRelease(fdCx[k]);fdCx[k]=NULL;free(fdOut[k]);fdOut[k]=NULL;fdFresh[k]=0;}pthread_mutex_unlock(&lbLock);}   // 演完了，两层当场还掉
static void fdWords(NSString *s,CGFloat x,CGFloat y,CGFloat z,CGFloat a,int al){if(a<=.01)return;CGContextSaveGState(cx);CGContextSetAlpha(cx,a);CGContextBeginTransparencyLayer(cx,NULL);lift(0,z*.42,1);for(int k=0;k<4;k++)text(s,x,y,KAI,z,HEX(0xfbeecb,1),al);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);}
// 场景记好了，再管上头那页字。a 字显出几成，dark 整屏黑几成。这一幕写过就只交场景（返回 1）；step 往上走了，在写好的上头添（2）；头一回，擦净重写（0）
static int fdStep=-1,fdFor,fdDrawn;static CGFloat fdUp;
static int fdKept(int step,CGFloat a,CGFloat dark){groundNext.top[0]=a;groundNext.top[1]=dark;const int more=!fdDrawn&&fdFor==fdAct&&fdStep>=0;if(more&&step<=fdStep){handAgain();return 1;}
    fdFor=fdAct;fdStep=step;if(!more){if(!fdDrawn)surface();nHit=0;CGContextSaveGState(cx);CGContextClearRect(cx,whole());}else CGContextSaveGState(cx);fdDrawn=0;const CGAffineTransform q=fdStage();put(q.a,q.tx-MX,q.ty-MY);return more?2:0;}
static void fdOver(void){offStage();CGContextRestoreGState(cx);hand();}
enum{FD_LIT=1};                                            // 进来几秒以后亮
static void fdNow(void){
    if(!cx||resized()||seenHand!=hand_turns()){const int w=pxOf(canvas.w),h=pxOf(canvas.h);surface();fdDrawn=1;if(w!=pxOf(canvas.w)||h!=pxOf(canvas.h))fdRoom();}   // 屏幕变了，场景要照新的量，缩好的底图也重来
    double t=fdT;const short *d=LAND[fd->place].door,*f=LAND[fd->place].foot;CGFloat dark=0;
    if(fdAct==0){                                            // 滩头：慢慢推近；点了洞口就走进去
        CGFloat go=fdEnd?ease_((t-fdEnd)/1.1):0,z=1+.018*MIN(1,t/14)+1.5*go*go;fdBase(0,z,d[0],d[1]);dark=t<.7?1-t/.7:0;if(go)dark=ease_((t-fdEnd-.35)/.7);
        CGFloat a=ease_((t-1.2)/.8)*(1-MIN(1,go*4));fdGlow(0,d[0],d[1]+40,190,(.10+.05*sin(t*2.4))*a);if(fdKept(0,a,dark))return;a=1;fdWords(byTouch()?@"点洞口　进去看看":by(@"A",@"进去看看"),MIN(d[0],CGRectGetMaxX(whole())-150),LAND[fd->place].hint,38,a,C_);
        if(*fd->clue){NSString *s=[zh(fd->clue) stringByReplacingOccurrencesOfString:@"\n" withString:@""];CGFloat w=widthOf(s,KAI,25),h=w<470?132:w<930?168:204;const int low=d[1]>600;CGRect r=CGRectMake(low?1352:770,1030-h,520,h);pinOver(low?EDGE_BOTTOM|EDGE_RIGHT:EDGE_BOTTOM,r,low?40:0,10);CGContextSetAlpha(cx,a);CGContextBeginTransparencyLayer(cx,NULL);sheet(r);text(zh(fd->who),r.origin.x+26,r.origin.y+44,BRUSH,30,WINE,L_);rule(r.origin.x+26,r.origin.y+58,CGRectGetMaxX(r)-26,r.origin.y+58,HEX(0x8a6030,.5),1);para(s,r.origin.x+26,r.origin.y+66,470,h-72,25,36,INK);CGContextEndTransparencyLayer(cx);unpinOver();}
    }else{                                                   // 里头：黑里先认出那盏灯和一个影子，再亮起来，镜头推过去
        const CGFloat k=ease_((t-FD_LIT)/1.7),z=fdNear(k),mid=f[1]-fdTall()*z/2;fdShadow(.74*(1-k));dark=1-ease_(t/.9);fdBase(1,z,f[0],f[1]);
        fdGlow(0,f[0],mid,620,.30*k);if(fdUp!=k||fdDrawn){fdUp=k;fdLayer(0,CGRectMake(f[0]-480,f[1]-470,960,570),^{fdPlace(k,1);if(k<1){CGContextSaveGState(cx);CGContextSetBlendMode(cx,kCGBlendModeSourceAtop);fill(HEX(0x080301,.70*(1-k)));CGContextFillRect(cx,CGRectMake(f[0]-480,f[1]-470,960,570));CGContextRestoreGState(cx);}});}fdShowLayer(0);
        fdGlow(2,f[0],mid,300,.10*k);fdGlow(3,f[0],f[1],240,.14*k);
        fdLayer(1,CGRectMake(f[0]-460,-300,920,f[1]+580),^{{CGImageRef m=art(@"hunt/mote.webp");CGContextSaveGState(cx);CGContextSetBlendMode(cx,kCGBlendModePlusLighter);for(int i=0;i<46;i++){double q=fmod(t*(.045+.05*rnd_(i,1))+rnd_(i,2),1);CGFloat y=40+q*(f[1]-60),w=60+y*.26,x=f[0]-70+y*.09+(rnd_(i,3)-.5)*2*w+14*sin(t*.8+i),z=5+9*rnd_(i,4);CGContextSetAlpha(cx,k*.55*sin(q*M_PI)*(.6+.4*sin(t*3+i)));CGContextDrawImage(cx,CGRectMake(x,y,z,z),m);}CGContextRestoreGState(cx);}});fdShowLayer(1);   // 光柱里一直有浮尘
        if(fdEnd)dark=ease_((t-fdEnd)/.45);if(fd->proof){if(!fdKept(0,0,dark))fdOver();return;}      // 霸者之证的字在后头
        CGFloat a=ease_((t-FD_LIT-1.2)/.7);{const CGAffineTransform q=fdPx();const float v[4]={(phone?900:1180)*q.a+q.tx,pxOf(canvas.w),.76*a};memcpy(groundNext.edge,v,sizeof v);}
        const int step=fdKept(t>FD_LIT+2,a,dark);if(step==1)return;CGFloat x=1326,y=fd->n>1?246:300;a=1;if(!step){pinOver(EDGE_RIGHT,CGRectMake(1326,200,524,700),24,0);CGContextSetAlpha(cx,a);CGContextBeginTransparencyLayer(cx,NULL);
            for(int i=0;i<fd->n;i++){LBItem *q=&fd->item[i];CGContextSaveGState(cx);lift(0,12,.9);fit(zh(q->name),x,y+62,BRUSH,fd->n>1?50:72,HEX(0xf6d692,1),L_,526);CGContextRestoreGState(cx);
                if(fd->n==1){rule(x,y+100,x+524,y+100,HEX(0xbe9254,1),2);y=para(zh(q->text),x,y+118,526,300,30,45,CREAM)+14;}else y+=76;
                text(zh(q->kindName),x,y+30,KAI,25,HEX(0xc8a876,1),L_);if(effect(q).length)text(effect(q),x+250,y+30,KAI,25,HEX(0xc8a876,1),C_);text(F(@"估价 %@",num(q->value)),x+524,y+30,KAI,25,HEX(0xc8a876,1),R_);y+=fd->n>1?62:0;}
            if(fd->fame>0){CGContextSaveGState(cx);lift(0,10,.9);text(F(@"势力值上升了%d！",fd->fame),x,y+98,KAI,34,HEX(0xffe2a4,1),L_);CGContextRestoreGState(cx);}
            CGContextEndTransparencyLayer(cx);unpinOver();}
        if(t>FD_LIT+2){offStage();CGFloat x=1868;KEY(@"A",@"带回船上",A_)const CGAffineTransform q=fdStage();put(q.a,q.tx-MX,q.ty-MY);}
    }
    fdOver();
}
static int relicFound(LBFind *f);
int logbook_landing(LBFind *find){                          // 0 程序要退出
    fd=find;if(fd->item[0].id==197)fd->place=24;else{const int b=fd->place/3*3,at=fd->place%3;const CGFloat w=fdWide()*.86;int best=fd->place;for(int i=0;i<3;i++){const int p=b+(at+i)%3;if(LAND[p].wide>=w){best=p;break;}if(LAND[p].wide>LAND[best].wide)best=p;}fd->place=best;}fdAct=0;fdEnd=0;      // 台面搁不下的，换这片海里宽些的那处
    nHit=0;lb_pad();fdStep=-1;fdUp=-1;groundLend=fdLend_;NSString *b=U(LAND[fd->place].name);
    dispatch_sync(easel(),^{@autoreleasepool{fdPic[0]=fdFlat(F(@"hunt/land/%@_a.webp",b),0,^{const short *p=LAND[fd->place].ship;if(p[2])fdShip(fd->hull,p[0],p[1],p[2]);});}});
    dispatch_async(easel(),^{@autoreleasepool{fdRoom();}});     // 滩头在演的时候把石室备好
    int k=0,go=0,was=0,rang=0;double at=now_();
    do{
        float x,y;unsigned b=lb_pad_as(0);const int down=pen(&x,&y),press=k&&down&&!was;const double t=now_();fdT=t-at;lb_tap(&(float){0},&(float){0});
        @autoreleasepool{
            if(press)for(int i=nHit-1;i>=0;i--)if(hit[i].what==HIT_KEY&&CGRectContainsPoint(hit[i].r,CGPointMake(x,y)))b|=hit[i].arg;
            const CGPoint p=within_(fdStage(),x,y);           // 按场景里的位置算
            if(fdAct==0){
                const short *q=LAND[fd->place].door;if(!fdEnd&&fdT>.8&&(b&A_||press&&hypot(p.x-q[0],p.y-q[1])<230)){fdEnd=fdT;lb_sound(SE_OK);}
                if(fdEnd&&fdT-fdEnd>1.1){fdAct=1;at=t;fdT=fdEnd=0;}
            }else{
                const int hit_=b&(A_|B_)||press,full=fdT>FD_LIT+2;if(!rang&&fdT>FD_LIT){rang=1;lb_sound(fd->proof?0xf:0x31);}
                if(fdEnd)go=fdT-fdEnd>.45;else if(fd->proof){if(fdT>FD_LIT+2.3||hit_&&fdT>FD_LIT)fdEnd=fdT;}else if(hit_&&full){lb_sound(SE_OK);go=1;}else if(hit_&&fdT>.4){at=t-(FD_LIT+2.05);fdT=t-at;}      // 没亮完先点：直接亮完
            }
            was=down;if(!go)dispatch_sync(easel(),^{@autoreleasepool{if(fdAct)fdPic[0]=nil;fdNow();}});   // 演过的画当场还掉
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    dispatch_sync(easel(),^{fdPic[0]=fdPic[1]=nil;fdPutAway();});dirty=1;if(go&&fd->proof)go=relicFound(fd);return go;
}
