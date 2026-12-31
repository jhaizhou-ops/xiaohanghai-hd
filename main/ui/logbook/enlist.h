// 伙伴入队：单独一屏。底下还是当时那座城、那片海，压暗；人从暗里亮出来，名字一笔一笔写上去，羊皮纸上是 TA 说的话、担得起的差事和拿手的本事。
// 前后两秒多，之后停住不再重画，点一下就收。数和话由 enlistrules.h 给，这里只画。
typedef struct{int w,h;uint8_t *lit,*now;CGFloat x,y;}EnFigure;      // 摆好大小的人像，屏幕像素；now 是这一格的明暗
typedef struct{int w,h;uint8_t *a;uint16_t *at;CGFloat x,y;}EnBrush;  // 一行毛笔字：每个像素什么时候落墨
static const LBEnlist *en;static EnFigure enMan;static EnBrush enName[2];static double enPace;static int enChain;      // enChain：上一位刚收，紧接着又来一位，底下一直暗着
static void enFree(void){free(enMan.lit);free(enMan.now);memset(&enMan,0,sizeof enMan);for(int i=0;i<2;i++){free(enName[i].a);free(enName[i].at);}memset(enName,0,sizeof enName);}
static CGContextRef enPad(int w,int h,void *p,int gray){CGColorSpaceRef s=gray?NULL:CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(p,w,h,8,gray?w:w*4,s,gray?(CGBitmapInfo)kCGImageAlphaOnly:(CGBitmapInfo)kCGImageAlphaPremultipliedLast);if(s)CGColorSpaceRelease(s);return c;}
static void enPut(const uint8_t *p,int w,int h,int gray,CGFloat x,CGFloat y,CGFloat alpha,Ink c){      // 屏幕像素对屏幕像素贴上去；gray：只有浓淡，用 c 这个颜色
    const CGAffineTransform t=CGContextGetCTM(cx);CGDataProviderRef d=CGDataProviderCreateWithData(NULL,p,(size_t)w*h*(gray?1:4),NULL);CGColorSpaceRef s=gray?NULL:CGColorSpaceCreateDeviceRGB();CGImageRef m;
    if(gray){static const CGFloat turn[2]={1,0};m=CGImageMaskCreate(w,h,8,8,w,d,turn,false);}else m=CGImageCreate(w,h,8,32,w*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast,d,NULL,false,kCGRenderingIntentDefault);
    CGContextSaveGState(cx);CGContextConcatCTM(cx,CGAffineTransformInvert(t));CGContextSetInterpolationQuality(cx,kCGInterpolationNone);CGContextSetAlpha(cx,alpha);fill(c);CGContextDrawImage(cx,CGRectMake(x,y,w,h),m);CGContextRestoreGState(cx);
    CGImageRelease(m);CGDataProviderRelease(d);if(s)CGColorSpaceRelease(s);
}
static CGRect enPaper(void){const CGFloat h=*en->say?380:236;return CGRectMake(940,1020-h,900,h);}      // 没有话，纸就短一截
static CGFloat enSide(void){return MAX(canvas.left*.5,0);}
static void enSeat(void){                                  // 人像：脚下齐屏幕底边，头顶留一点；落在纸左边那一段的正中
    CGImageRef m=figure([@"say/" stringByAppendingString:bust(en->p.bust).lastPathComponent]);if(!m)return;const CGFloat W=CGImageGetWidth(m),H=CGImageGetHeight(m);
    put(1,-MX,-MY);const CGAffineTransform t=CGContextGetCTM(cx);const CGFloat s=hypot(t.a,t.b),free=canvas.w-900*Z-80*Z,k=MIN(canvas.h*1.06/H,(free-enSide())*1.44/W),mid=enSide()+(free-enSide())*.52;
    const int w=ceil(W*k*s),h=ceil(H*k*s);enMan.w=w;enMan.h=h;enMan.lit=calloc(h,w*4);enMan.now=malloc((size_t)w*h*4);CGContextRef c=enPad(w,h,enMan.lit,0);CGContextSetInterpolationQuality(c,kCGInterpolationHigh);CGContextDrawImage(c,CGRectMake(0,0,w,h),m);CGContextRelease(c);
    const CGPoint q=CGPointApplyAffineTransform(CGPointMake(mid-W*k/2,canvas.h),t);enMan.x=round(q.x);enMan.y=floor(q.y);unpin();
}
static void enLight(double t){                             // 光从头上往下、从纸那边往里落。t 0–1
    const int w=enMan.w,h=enMan.h;static uint16_t lut[1025];const double front=t*1.9;for(int i=0;i<=1024;i++){const double d=front-i/1024.;const double v=ease_(d/.62),hot=v*(1-v)*.55;lut[i]=(uint16_t)(256*(.035+.965*v+hot));}
    for(int y=0;y<h;y++){const uint32_t *p=(uint32_t*)(enMan.lit+(size_t)y*w*4);uint32_t *q=(uint32_t*)(enMan.now+(size_t)y*w*4);int at=(int)(65536.*1024*(.74*y/h+.26)),step=(int)(-65536.*1024*.26/w);
        if(t>=1){memcpy(q,p,w*4);continue;}
        for(int x=0;x<w;x++,at+=step){const uint32_t v=p[x],a=v>>24;if(!a){q[x]=0;continue;}const uint32_t l=lut[MAX(0,at)>>16];uint32_t r=(v&255)*l>>8,g=(v>>8&255)*l>>8,b=(v>>16&255)*l>>8;q[x]=MIN(r,a)|MIN(g,a)<<8|MIN(b,a)<<16|a<<24;}}
}
// 一行字的落墨次序：一个字一个字来；字里连着的墨算一块，块按左上到右下排，每块横的从左往右、竖的从上往下；边上带一点毛
static void enWrite(EnBrush *o,NSString *s,CGFloat x,CGFloat base,CGFloat size,CGFloat max,double from,double to){
    CGFloat wide=widthOf(s,BRUSH,size);if(wide>max){size*=max/wide;wide=max;}const CGAffineTransform t=CGContextGetCTM(cx);const CGFloat k=hypot(t.a,t.b);const int pad=ceil(size*k*.12),w=ceil(wide*k)+2*pad,h=ceil(size*k*1.35)+2*pad,n=(int)s.length;
    o->w=w;o->h=h;o->a=calloc(h,w);o->at=calloc((size_t)w*h,2);CGContextRef c=enPad(w,h,o->a,1);const CGFloat foot=size*k*.32+pad;
    CTLineRef l=line(s,BRUSH,size*k,INK);CGContextSetGrayFillColor(c,0,1);CGContextSetTextPosition(c,pad,foot);CTLineDraw(l,c);CGContextRelease(c);CGFloat cut[65];for(int i=0;i<=n&&i<65;i++)cut[i]=pad+CTLineGetOffsetForStringIndex(l,i,NULL);CFRelease(l);
    const CGPoint q=CGPointApplyAffineTransform(CGPointMake(x,base),t);o->x=round(q.x-pad);o->y=round(q.y-foot);
    int *mark=calloc((size_t)w*h,4),*heap=malloc((size_t)w*h*4);typedef struct{int x0,y0,x1,y1,n,glyph;double from,span;}Blot;static Blot b[512];int nb=1;
    for(int i=0;i<w*h&&nb<512;i++){if(o->a[i]<24||mark[i])continue;int top=0,end=0;Blot q={w,h,0,0,0,0,0,0};heap[end++]=i;mark[i]=nb;
        while(top<end){const int p=heap[top++],px=p%w,py=p/w;q.n++;q.x0=MIN(q.x0,px);q.x1=MAX(q.x1,px);q.y0=MIN(q.y0,py);q.y1=MAX(q.y1,py);for(int dy=-1;dy<2;dy++)for(int dx=-1;dx<2;dx++){const int nx=px+dx,ny=py+dy;if(nx<0||ny<0||nx>=w||ny>=h)continue;const int z=ny*w+nx;if(o->a[z]>=24&&!mark[z])mark[z]=nb,heap[end++]=z;}}
        const double mid=(q.x0+q.x1)/2.;while(q.glyph<n-1&&mid>cut[q.glyph+1])q.glyph++;b[nb++]=q;}
    for(int g=0;g<n;g++){int id[512],m=0;double sum=0;for(int i=1;i<nb;i++)if(b[i].glyph==g){int j=m++;while(j&&b[id[j-1]].y0+.55*b[id[j-1]].x0>b[i].y0+.55*b[i].x0)id[j]=id[j-1],j--;id[j]=i;sum+=sqrt(b[i].n);}
        double at=from+(to-from)*g/n;const double each=(to-from)/n;for(int j=0;j<m;j++){b[id[j]].from=at;b[id[j]].span=each*sqrt(b[id[j]].n)/sum;at+=b[id[j]].span;}}
    for(int i=0;i<w*h;i++){const int m=mark[i];if(!m)continue;const Blot *z=&b[m];const double u=(i%w-z->x0)/(double)MAX(1,z->x1-z->x0),v=(i/w-z->y0)/(double)MAX(1,z->y1-z->y0),ww=z->x1-z->x0+1,hh=z->y1-z->y0+1,lean=ww/(ww+hh),
        rag=((((i/w/2)*2654435761u>>24)+((i%w/2)*1640531527u>>24))/510.-.5)*.05;o->at[i]=(uint16_t)(65535*MAX(0,MIN(1,z->from+z->span*(u*lean+v*(1-lean)+rag))));}
    free(mark);free(heap);
}
static void enInk(const EnBrush *o,double t,Ink c){         // 把写到 t 这一刻的字贴上去
    if(!o->a||t<=0)return;if(t>=1){enPut(o->a,o->w,o->h,1,o->x,o->y,1,c);return;}
    const int n=o->w*o->h,now=(int)(t*65535),soft=900;uint8_t *p=malloc(n);for(int i=0;i<n;i++){const int d=now-o->at[i];p[i]=!o->a[i]||d<=0?0:d>=soft?o->a[i]:(uint8_t)(o->a[i]*d/soft);}enPut(p,o->w,o->h,1,o->x,o->y,1,c);free(p);
}
static void enPin(void){pinTo(EDGE_RIGHT|EDGE_BOTTOM,enPaper(),Z,80,60+MAX(0,canvas.h-1080)*.3/Z);}      // 高屏上往中间提一点
static void enNames(void){                                 // 名大字，姓跟在下面
    NSMutableArray *p=[[zh(en->p.name) componentsSeparatedByString:@"·"] mutableCopy];NSString *head=p[0];[p removeObjectAtIndex:0];NSString *rest=[p componentsJoinedByString:@"·"];const double cut=rest.length?.55:1;
    enPin();const CGRect r=enPaper();const CGFloat x=r.origin.x+20,y=r.origin.y,k=MIN(1,(onCanvas(r).origin.y+MY-MAX(canvas.top,26))/Z/(rest.length?330:240));      // 矮屏上字跟着缩，不顶到上沿
    if(rest.length)enWrite(enName+1,rest,x+8,y-52*k,76*k,r.size.width-60,cut,.97);enWrite(enName,head,x,y-(rest.length?162:76)*k,176*k,r.size.width-40,.02,cut);unpin();
}
static void enSheet(CGFloat a){                             // 纸：TA 说的话在上，差事和本事在下
    const CGRect r=enPaper();const CGFloat x=r.origin.x+58,x2=CGRectGetMaxX(r)-58;const LBPerson *p=&en->p;CGFloat y=r.origin.y+34;enPin();CGContextSetAlpha(cx,a);if(a<1)CGContextBeginTransparencyLayer(cx,NULL);vellum9(r);
    if(*en->say){NSString *s=zh(en->say);const CGFloat z=MIN(40,40*(x2-x)/widthOf(s,KAI,40));if(z>=32&&![s containsString:@"\n"])fit(s,x,r.origin.y+104,KAI,40,INK,L_,x2-x);else para(s,x,y,x2-x,112,36,54,INK);rule(x,r.origin.y+166,x2,r.origin.y+166,HEX(0x8a6030,.42),1);y=r.origin.y+180;}else y=r.origin.y+60;
    NSMutableArray *job=[NSMutableArray new];for(int need=9999;job.count<4;){int best=-1;for(int j=0;j<21;j++)if(p->able>>j&1&&*lbPost[j].name&&lbPost[j].need<need&&(best<0||lbPost[j].need>lbPost[best].need))best=j;if(best<0)break;need=lbPost[best].need;for(int j=0;j<21;j++)if(p->able>>j&1&&lbPost[j].need==need&&*lbPost[j].name&&job.count<4&&![job containsObject:zh(lbPost[j].name)])[job addObject:zh(lbPost[j].name)];}
    if(job.count){text(@"担得起",x,y+38,KAI,28,SEPIA,L_);fit([job componentsJoinedByString:@"　"],x+124,y+40,BRUSH,40,WINE,L_,x2-x-124);y+=64;}
    int top[3]={-1,-1,-1};for(int i=0;i<3;i++)for(int k=1;k<10;k++)if(k!=top[0]&&k!=top[1]&&(top[i]<0||p->skill[k]>p->skill[top[i]]))top[i]=k;
    for(int i=0;i<3;i++){const CGFloat w=(x2-x-60)/3,at=x+i*(w+30);text(U(SKILL[top[i]]),at,y+42,KAI,30,INK,L_);text(F(@"%d",p->skill[top[i]]),at+w,y+42,NUM,34,WINE,R_);meter(at,y+58,w,9,p->skill[top[i]]/(CGFloat)FULL,0,HEX(0x9b6d2c,1),HEX(0x5b3a1e,.2));}
    if(a<1)CGContextEndTransparencyLayer(cx);unpin();
}
#define ENEND 2.4
static void enNow(double t){                               // t：秒，按 enPace 走快了的
    surface();nHit=0;CGContextSaveGState(cx);CGContextClearRect(cx,whole());if(!enMan.lit){enSeat();enNames();}
    const CGFloat dark=enChain?1:ease_(t/.35);wash(HEX(0x0a0502,.66*dark));
    if(enMan.lit&&t>.05){const double lit=MIN(1,(t-.3)/1.05);enLight(MAX(0,lit));enPut(enMan.now,enMan.w,enMan.h,0,enMan.x-round((1-ease_((t-.05)/1.2))*36),enMan.y,ease_((t-.05)/.3),INK);}
    for(int i=0;i<2;i++)enInk(enName+i,(t-.75)/1.05,i?HEX(0xe9cf98,1):HEX(0xffe3a2,1));
    const CGFloat sheet=ease_((t-1.7)/.55);if(sheet>.01)enSheet(sheet);
    if(t>=ENEND){enPin();const CGRect r=enPaper();if(byTouch())seal(CGRectGetMaxX(r)-34,CGRectGetMaxY(r)-30,30);else knob(@"A",CGRectGetMaxX(r)-36,CGRectGetMaxY(r)-32);unpin();}
    CGContextRestoreGState(cx);hand();
}
int logbook_enlist(const LBEnlist *q){
    en=q;enPace=q->back?2:1;static mach_timebase_info_data_t tb;if(!tb.denom)mach_timebase_info(&tb);static uint64_t shut;enChain=shut&&(mach_absolute_time()-shut)*1e-9*tb.numer/tb.denom<.6;const int was=atomic_load(&lbOpen);__block double cost=0,worst=0;__block int n=0;int k=0,go=0,still=0;double drawn=-9;lb_pad();seal_.spot=-1;uint64_t from=0;
    do{
        float x,y;const unsigned b=lb_pad_as(0);const double t=k?(mach_absolute_time()-from)*1e-9*tb.numer/tb.denom*enPace:0;
        if(k&&t>.6*enPace&&(b&(A_|B_|X_|Y_|PLUS)||tapOn(&x,&y)))go=1;      // 前半秒多不收：话是连着点过来的，手快的人会把这一屏点没
        if(resized()){still=0;drawn=-9;dispatch_sync(easel(),^{enFree();});}
        if(!go&&!still&&t-drawn>.031*enPace){drawn=t;if(t>=ENEND)still=1;dispatch_sync(easel(),^{@autoreleasepool{const uint64_t a=mach_absolute_time();enNow(still?ENEND:t);const double ms=(mach_absolute_time()-a)*1e-6*tb.numer/tb.denom;if(k)cost+=ms,worst=MAX(worst,ms),n++;}});}
        if(!k++)from=mach_absolute_time(),atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    NSLog(@"[入队] 画了 %d 格，平均 %.1f 毫秒，最长 %.1f",n,n?cost/n:0,worst);atomic_store(&lbStay,3);atomic_store(&lbOpen,was);dispatch_sync(easel(),^{enFree();});dirty=1;shut=mach_absolute_time();return 1;
}
