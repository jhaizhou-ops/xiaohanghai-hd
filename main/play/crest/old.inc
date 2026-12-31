// 存的纹章：留过底的（shelf.m 的 crest.kept）挑一枚换上；身上这枚晒成一张图，从别人晒的图里收一枚。由 table.m 包含一次，在 drawn.inc 里头
// 画架和桅杆当中挂一小块旧帆布，布上就是最近留底的那枚；点开是一排排布样，头一枚是帆上这枚，点一枚就换上，身上这枚先留底，退一步也退得回来。
// 留底是一字不差地存的，同一枚画存过几回会有几份，只差一个流水号：按画的样子认，一样的只摆最近一份，身上这枚不摆。认不出来的跳过，不删
static NSData *looksOf(NSArray<CrestItem*> *a,const CrestDress *d){return crest_write(a,d,0);}
static void gather(void){                                  // 重新点一遍有哪些，在后台读
    NSArray<NSDictionary*> *(^read)(void)=oldRead;if(!read||!items)return;NSArray *have=items;const CrestDress d=dress;NSArray<CrestOld*> *was=olds;
    dispatch_async(shelf(),^{@autoreleasepool{NSMutableSet *seen=[NSMutableSet setWithObject:looksOf(have,&d)];NSMutableArray *to=[NSMutableArray new];int odd=0;
        for(NSDictionary *q in read()){CrestDress e={0};NSArray *a=crest_parse(q[@"json"],&e);if(!a){odd++;continue;}if(!a.count)continue;NSData *k=looksOf(a,&e);if(!k||[seen containsObject:k])continue;[seen addObject:k];
            CrestOld *o=nil;for(CrestOld *w in was)if([w->face isEqualToData:k])o=w;if(!o){o=[CrestOld new];o->items=a;o->d=e;o->face=k;o->id=[NSString stringWithFormat:@"旧%lu",(unsigned long)to.count];}const time_t at=(time_t)([q[@"at"] doubleValue]/1000);struct tm m;localtime_r(&at,&m);o->day=[NSString stringWithFormat:@"%d月%d日 %02d:%02d",m.tm_mon+1,m.tm_mday,m.tm_hour,m.tm_min];[to addObject:o];}
        if(odd)NSLog(@"[纹章] 留底里有 %d 枚认不出来，跳过",odd);dispatch_async(desk(),^{if(!Tpaint)return;for(NSUInteger i=0;i<to.count;i++)((CrestOld*)to[i])->id=[NSString stringWithFormat:@"旧%lu",(unsigned long)i];olds=to;if(!olds.count)book.on=0;});}});
}
static void edge_(CGContextRef c,double m){CGContextBeginPath(c);CGContextAddRect(c,CGRectMake(m,m,200-2*m,200-2*m));}
static CGContextRef clothOf(CrestOld *o,int n,CrestCloth *have){      // 一块布样：帆布、镶边、纹章。在后台画，填色都走 crest_ink，不和画面那条线程串色。have：画好的那张，没有就现画
    CGContextRef c=easelOf(n,n);CGContextScaleCTM(c,n/200.,n/200.);uint32_t r=o->d.base*7+3;double (^rgb)(const uint8_t*,int)=^double(const uint8_t *q,int i){return q[i]/255.;};const uint8_t *b=CREST_BOLT[o->d.base],*e=CREST_DYE[o->d.edge];
    CGContextBeginPath(c);for(int i=0;i<4;i++)for(int j=0;j<16;j++){static const int A[5][2]={{0,0},{1,0},{1,1},{0,1},{0,0}};const double t=j/16.,x=3+194*mix(A[i][0],A[i+1][0],t)+(crest_rnd(&r)-.5)*2.4,y=3+194*mix(A[i][1],A[i+1][1],t)+(crest_rnd(&r)-.5)*2.4;if(i||j)CGContextAddLineToPoint(c,x,y);else CGContextMoveToPoint(c,x,y);}CGContextClosePath(c);CGContextClip(c);
    const double fine=n>660?.8:2;edge_(c,0);crest_ink(c,(double[]){rgb(b,0),rgb(b,1),rgb(b,2)},1,0);
    for(int k=0;k<2;k++){CGContextBeginPath(c);for(int i=0;i<(int)(200/fine);i++){const double x=(i*2+crest_rnd(&r))*fine/2;if(k){CGContextMoveToPoint(c,0,x);CGContextAddLineToPoint(c,200,x);}else{CGContextMoveToPoint(c,x,0);CGContextAddLineToPoint(c,x,200);}}CGContextSetLineWidth(c,.35*fine);crest_ink(c,k?(double[]){1,.97,.88}:(double[]){.16,.09,.03},k?.10:.12,1);}
    for(int i=0;i<o->d.hem;i++){edge_(c,14+i*12);CGContextSetLineWidth(c,i?4:7);crest_ink(c,(double[]){rgb(e,0),rgb(e,1),rgb(e,2)},.95,1);}
    CrestCloth q=have?*have:crest_cloth(n>330?512:256);if(!have)crest_render(&q,o->items);const unsigned near_=CREST_NEAR[o->d.base];for(int g=0;g<2;g++){const unsigned m=near_&(g?CREST_DARK:CREST_PALE);uint8_t *k=m?crest_rim(q.c,m):NULL;if(k){crest_under(q.c,k,g);free(k);}}
    CGImageRef m=CGBitmapContextCreateImage(q.c);const double in_=o->d.hem?14+o->d.hem*11:10,z=200-2*in_;CGContextSaveGState(c);CGContextTranslateCTM(c,in_,in_+z);CGContextScaleCTM(c,1,-1);CGContextSetInterpolationQuality(c,kCGInterpolationHigh);CGContextDrawImage(c,CGRectMake(0,0,z,z),m);CGContextRestoreGState(c);CGImageRelease(m);if(!have)crest_uncloth(&q);
    for(int i=0;i<5;i++){edge_(c,i*1.6);CGContextSetLineWidth(c,3.2);crest_ink(c,(double[]){.14,.07,.02},.16-.03*i,1);}      // 边上压暗一点，看着有厚度
    return c;
}
static id<MTLTexture> swatch(CrestOld *o,int n){CGContextRef c=clothOf(o,n,NULL);id<MTLTexture> t=blankTex(n,n,MTLPixelFormatRGBA8Unorm,0);send(t,c,CGRectMake(0,0,n,n));CGContextRelease(c);return t;}
static void piece(CrestOld *o,double x,double y,double s,double r,double al){      // 正中在 x、y，边长 s；还没画好先不露
    if(!o->tex){if(!o->asked){o->asked=1;const int n=(int)fmin(640,ceil(s*pxl));dispatch_async(shelf(),^{@autoreleasepool{id<MTLTexture> t=swatch(o,n);dispatch_async(desk(),^{o->tex=t;o->born=now;});}});}return;}
    al*=cut((now-o->born)/.18);under(x+4,y+9,s*1.22,s*1.20,.50*al);picTex(o->tex,x-s/2,y-s/2,s,s,r,al);
}
static CrestOld *mine,*bare;                               // 帆上这枚；还没有旧的可挂时挂的那块空布
static NSArray<CrestOld*> *pieces(void){return mine?[@[mine] arrayByAddingObjectsFromArray:olds?:@[]]:olds;}
static void openBook(void){if(busy||(!olds.count&&!doorPick))return;settle();mine=nil;if(items.count){mine=[CrestOld new];mine->items=items;mine->d=dress;mine->id=@"旧现";mine->day=@"帆上这枚";}book.word=nil;book.on=1;book.page=0;aim=nil;ptr.show=0;crest_sound(CS_CLOTH,.4,1.1);}
static void shutBook(void){book.on=0;aim=nil;crest_sound(CS_CLOTH2,.25,1);}
static void wearOld(CrestOld *o){                          // 换上：身上这枚先留底
    if(busy)return;settle();shutBook();void (^s)(NSData*)=oldSpare;if(items.count&&s)dispatch_async(shelf(),^{if(wornNow.length)s(wornNow);});
    mark();dress=o->d;recolour(0,CREST_BOLT[dress.base]);recolour(1,CREST_BOLT[dress.flag]);recolour(2,CREST_DYE[dress.edge]);CrestTrack *k=begin();change(k,o->items,260,nil);then(k,^{gather();});
}
static void oldHang(void){                                 // 挂在画架和桅杆当中那片天上的一小块
    const double f=fin.on?fin.ui:0;if((!olds.count&&!doorPick)||f>=1||(fin.on&&fin.end))return;flatLook(0,0);NSString *id=@"old";const double s=phone?84:124,x=mix(L.R,L.mx,phone?.42:.40),y=(phone?26:52)+s/2-f*260+held(id)*2,g=lit(id),r=sin(now*.8)*.018,z=phone?25:31;
    for(int k=-1;k<2;k+=2)ropeLine(x+k*s*.40,-8,x+k*s*.44,y-s*.46,0,phone?2.6:3.4,0);if(g>.05)glowAt(x,y,s*.9,g*.8);if(!olds.count&&!bare){bare=[CrestOld new];bare->items=@[];bare->d=dress;}piece(olds.count?olds[0]:bare,x,y,s*(1+.04*g),r,1);say(doorPick?@"存的纹章":@"从前画的",x,y+s/2+z*1.12,BRUSH,z,hue(g>.5),1);if(!busy)hit(id,x-s*.62,0,s*1.24,y+s/2+z*1.5,^{openBook();});
}
static void dropTex(int from,int n){NSArray<CrestOld*> *a=pieces();for(int i=0;i<(int)a.count;i++)if(i<from||i>=from+n){CrestOld *o=a[i];if(o->tex&&o!=olds.firstObject)o->tex=nil,o->asked=0;}}      // 挂着的那一枚一直留着
// ---------- 晒纹章、收纹章 ----------
// 图和捏船的晒船图是同一套方块码，挑图、交图也走同一个门（main/app/link.h 的 core_photos）。压法在 post.h
static void tellBook(NSString *s){dispatch_async(desk(),^{doorBusy=0;if(!Tpaint)return;book.word=s.length?s:nil;book.wordAt=now;});}
static CGContextRef poster(CGContextRef cloth,CGImageRef *m,int k){       // 上头布样，底下一排码，末了一行说怎么收
    enum{W=1680,Q=404,S=1060,H=36+S+40+Q+90};      // 近乎方的：聊天软件按长边缩，方的缩得最少。最多四块，一块四百，缩到 1280 每小格还有三个点
    CGContextRef was=cx;cx=freshPad(W,H);if(!cx){cx=was;return NULL;}CGContextTranslateCTM(cx,0,H);CGContextScaleCTM(cx,1,-1);CGContextSetShouldSmoothFonts(cx,false);
    void (^lay)(CGImageRef,CGRect)=^(CGImageRef i,CGRect r){CGContextSaveGState(cx);CGContextTranslateCTM(cx,0,2*r.origin.y+r.size.height);CGContextScaleCTM(cx,1,-1);CGContextDrawImage(cx,r,i);CGContextRestoreGState(cx);};
    fill(HEX(0xeed9ae,1));CGContextFillRect(cx,CGRectMake(0,0,W,H));CGImageRef p=picture(@"leaf.jpg");if(p){const double z=fmax(W/(double)CGImageGetWidth(p),H/(double)CGImageGetHeight(p));CGContextSetInterpolationQuality(cx,kCGInterpolationHigh);CGContextSetAlpha(cx,.22);lay(p,CGRectMake(0,0,CGImageGetWidth(p)*z,CGImageGetHeight(p)*z));CGContextSetAlpha(cx,1);}
    CGImageRef c=CGBitmapContextCreateImage(cloth);CGContextSaveGState(cx);CGContextSetShadow(cx,CGSizeMake(0,-12),30);lay(c,CGRectMake((W-S)/2,36,S,S));CGContextRestoreGState(cx);CGImageRelease(c);
    CGContextSetInterpolationQuality(cx,kCGInterpolationNone);for(int i=0;i<k;i++){const double x0=(W-k*Q-(k-1)*13)/2.+i*(Q+13),y0=36+S+40,e=CGImageGetWidth(m[i]),b=e*fmax(1,floor((Q-6)/e));fill(HEX(0xffffff,1));CGContextFillRect(cx,CGRectMake(x0,y0,Q,Q));lay(m[i],CGRectMake(x0+floor((Q-b)/2),y0+floor((Q-b)/2),b,b));}
    text(@"把这张图存好，在船厂的画架上点“存的纹章”，再点“收纹章”选这张图，就能挂上这一枚。",W/2,H-34,KAI,38,INK,C_);CGContextRef to=cx;cx=was;return to;
}
static void sendOut(void){                                 // 晒：身上这枚。布样和码在后台做，写字借画面这条线，压成图又回后台
    if(busy||doorBusy||!items.count||!doorGive)return;doorBusy=1;book.word=@"正在做图";book.wordAt=now+60;NSArray *a=items;const CrestDress d=dress;__block CrestCloth q=crest_cloth(CREST_SIZE);crest_copy(q.c,canvas_.c);void (^give)(NSString*,void(^)(NSString*))=doorGive;
    dispatch_async(shelf(),^{@autoreleasepool{
        CGImageRef *m=calloc(POST_CODES,sizeof *m);NSData *f=nil;const int k=crest_post(a,&d,q.c,m,&f),tile=((const uint8_t*)f.bytes)[0]==2;
        CrestOld *o=[CrestOld new];o->items=a;o->d=d;CGContextRef c=k?clothOf(o,1060,&q):NULL;crest_uncloth(&q);if(!c){free(m);tellBook(@"图做不出来，看看还有没有空地方");return;}
        dispatch_async(desk(),^{CGContextRef p=Tpaint?poster(c,m,k):NULL;CGContextRelease(c);for(int i=0;i<k;i++)CGImageRelease(m[i]);free(m);if(!p){tellBook(nil);return;}
            dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{@autoreleasepool{CGImageRef i=CGBitmapContextCreateImage(p);CGContextRelease(p);NSString *to=[NSTemporaryDirectory() stringByAppendingPathComponent:[@"纹章" stringByAppendingPathExtension:@"jpg"]];CGImageDestinationRef w=CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:to],CFSTR("public.jpeg"),1,NULL);int ok=0;if(w){CGImageDestinationAddImage(w,i,(__bridge CFDictionaryRef)@{(__bridge id)kCGImageDestinationLossyCompressionQuality:@.93});ok=CGImageDestinationFinalize(w);CFRelease(w);}CGImageRelease(i);NSLog(@"[纹章] 晒图：%lu 笔，存%@，%d 块码%@",(unsigned long)a.count,tile?@"小图":@"笔画",k,ok?@"":@"，没存下来");
                if(ok)dispatch_async(dispatch_get_main_queue(),^{give(to,^(NSString *s){tellBook(s);});});else tellBook(@"图存不下来，看看还有没有空地方");}});});}});
}
static void takeIn(void){                                  // 收：挑一张图，认出来就换上，身上这枚照样先留底
    if(busy||doorBusy||!doorPick)return;doorBusy=1;book.word=nil;void (^pick)(void(^)(NSString*))=doorPick;
    dispatch_async(dispatch_get_main_queue(),^{pick(^(NSString *f){if(!f){tellBook(nil);return;}dispatch_async(desk(),^{book.word=@"正在认图";book.wordAt=now+60;});dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{@autoreleasepool{
        __block CrestOld *o=nil;const int r=share_read(f.fileSystemRepresentation,^(NSData *d,int *ok){CrestDress e={0};NSArray *a=crest_parse(crest_unfold(d),&e);if(!a.count)return;o=[CrestOld new];o->items=a;o->d=e;*ok=1;});[NSFileManager.defaultManager removeItemAtPath:f error:nil];NSLog(@"[纹章] 收图：%@",o?[NSString stringWithFormat:@"认出来了，%lu 笔",(unsigned long)o->items.count]:r==2?@"是晒船图":r==3?@"缺了几块":@"没认出来");
        if(!o){tellBook(r==2?@"这是晒船图，要在船厂的“捏船”里收":r==3?@"图被压过了，请他发原图":@"这张图里没找到纹章。要晒出来的原图，别裁掉底下的方块");return;}
        tellBook(nil);dispatch_async(desk(),^{if(!Tpaint)return;CrestTrack *k=begin();hold(k,^BOOL{return !busy&&!coming&&!stroke&&!fin.on;});then(k,^{wearOld(o);});});}});});});
}
static void doors(int turning,double e){                   // 底下两张签；有上一页、下一页时让到两边
    const double h=phone?58:64,w=phone?168:190,y=UH-L.ib-h-(phone?8:24),z=phone?29:33;for(int k=0;k<2;k++){const int can=!doorBusy&&(k||items.count);NSString *id=k?@"旧收":@"旧晒";const double off=turning?110+w+26:18,x=k?UW/2+off:UW/2-off-w;tag(k?@"收纹章":@"晒纹章",x,y+held(id)*2,w,h,z,lit(id)>.5,e*(can?1:.4));if(can&&book.on)hit(id,x,y,w,h,^{if(k)takeIn();else sendOut();});}
    if(book.word&&now-book.wordAt<5){const double z1=phone?25:28,w1=widthOf(book.word,BRUSH,z1)+64;tag(book.word,UW/2-w1/2,y-h-(phone?6:10),w1,h-6,z1,0,e*cut((5-now+book.wordAt)/.5));}      // 盖在最下一排上面
}
static void oldPage(double dt){                            // 摊开来挑。底下照旧画着，压暗
    book.t+=((book.on?1:0)-book.t)*(1-exp(-dt*14));if(!book.on&&book.t<.01){if(book.t>0)dropTex(0,1);book.t=0;return;}flatLook(0,0);const double e=book.t;Mat m={0};m.a[0]=(simd_float4){.055,.024,.008,.80*e};with(SHADE,m);quad(0,0,UW,UH,0,0,0,1,1);NSArray<CrestOld*> *all=pieces();
    const double s=phone?158:208,gx=phone?34:44,gy=phone?46:62,left=L.il+(phone?26:80),right=UW-L.ir-(phone?26:80),top=L.home[3]+(phone?34:66),low=UH-L.ib-(phone?46:104);const int cols=MAX(1,(int)((right-left+gx)/(s+gx))),rows=MAX(1,(int)((low-top+8)/(s+gy))),per=cols*rows,n=(int)all.count,pages=MAX(1,(n+per-1)/per);book.page=MAX(0,MIN(pages-1,book.page));book.pages=pages;static int seen;if(seen!=book.page){seen=book.page;dropTex(seen*per,per);}      // 翻过去的那页，布样放掉
    if(book.on)[hits removeAllObjects];if(book.on)hit(@"外头",0,0,UW,UH,^{shutBook();});const int from=book.page*per,many=MIN(per,n-from),across=MIN(cols,many);const double x0=(left+right)/2-(across*(s+gx)-gx)/2;
    for(int i=0;i<many;i++){CrestOld *o=all[from+i];const double g=lit(o->id),x=x0+(i%cols)*(s+gx)+s/2,y=top+(i/cols)*(s+gy)+s/2+held(o->id)*3+(1-e)*18;if(g>.05)glowAt(x,y,s*.86,g*e);piece(o,x,y,s*(1+.045*g),wob(from+i)*.022,e);say(o->day,x,y+s/2+(phone?26:34),KAI,phone?21:25,hue(g>.5),e);if(book.on&&!busy)hit(o->id,x-s/2-gx*.4,y-s/2,s+gx*.8,s+gy*.8,^{if(o==mine)shutBook();else wearOld(o);});}
    if(!n)say(@"还没有存过纹章",(left+right)/2,(top+low)/2,KAI,phone?30:36,PLAIN,e);
    if(doorPick)doors(pages>1,e);
    if(pages>1){const double h=phone?58:64,w=phone?168:190,y=UH-L.ib-h-(phone?8:24),z=phone?29:33;for(int k=0;k<2;k++){const int can=k?book.page<pages-1:book.page>0;NSString *id=k?@"旧后":@"旧前";const double x=k?UW/2+110:UW/2-110-w;tag(k?@"下一页":@"上一页",x,y+held(id)*2,w,h,z,lit(id)>.5,e*(can?1:.4));if(can&&book.on)hit(id,x,y,w,h,^{book.page+=k?1:-1;aim=nil;crest_sound(CS_FOLD,.25,1.2);});}
        say([NSString stringWithFormat:@"%d / %d",book.page+1,pages],UW/2,y+h*.66,NUM,z,PLAIN,e);}
}
void crest_page_past(NSArray<NSDictionary*> *(^read)(void),void (^spare)(NSData*)){dispatch_async(desk(),^{oldRead=[read copy];oldSpare=[spare copy];if(Tpaint)gather();});}
void crest_page_door(void (^pick)(void (^)(NSString*)),void (^give)(NSString*,void (^)(NSString*))){dispatch_async(desk(),^{doorPick=[pick copy];doorGive=[give copy];});}
