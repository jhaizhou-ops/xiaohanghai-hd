// 爱情线的两页，由 pages.m 引入。一幕：整屏一幅画，话写在底下的纸条上，点哪儿都是下一句。托付：左边海图标出要去的城，右边一张纸写着找什么、下一步。
// 婚礼那一幕是现合的：wed_地名.avif 垫底，主角号_10.avif、_10b.avif 是新人。
// 画在 art/love/几号线_幕号.avif，同一幕的第二、三张在后面加 b、c；台词走到哪句换哪张，旧的化成新的。还没画的先用现成的：酒馆里是她交心那幅，码头是码头的底图。
#include "love.h"
static NSString *lvPic,*lvWas,*lvTitle;static int lvId,lvScene,lvRoom;static const LoveLine *lvL;static LoveSay lvSay[48];static NSString *(*lvFind)(int pic);static NSString *lvMate,*lvLead;static void (*lvNext)(void); /* 换一句时出什么声，空着是界面那一声 */ static void (*lvAlive)(double t,CGRect slip); /* 画会动的（雨、灯影，合成时在显卡上算）：告诉它化到几成、纸条占了哪儿 */  /* 地下黑市也用这一页（play/lantern/page.h）：lvFind 按第几张给画；lvMate、lvLead 是 "M"、"H" 的名字 */ static int lvN,lvAt,lvAt0;static uint64_t lvCame;
// 每一幕的纸条靠哪边（L 左 C 中 R 右），别压住要紧的东西；小写的是要紧处在画的下边，长屏裁高的时候留下边。次序照 LS_*，没写到的和第二张往后都靠左；只有递海图那张要留下边
static const char *const LVSIDE[LOVE_LINES]={"RLLRLLRCLLL","RLRRRRRCLRRRRRr","rLlLLRRClLL","lLlLLllClRL","LRLLLRrCLLR","RLrLLrCCLLL","rLrLRlrClRl","LlrrLLLLlrLLLLL"};static char lvSide,lvWasSide;
static int lvHas(NSString *n){return [NSFileManager.defaultManager fileExistsAtPath:near([@"../ui/logbook/art/" stringByAppendingString:n])];}
static NSString *lvPicture(int id,int s,int room,int pic){
    if(s==LS_WED)return pic?@"wedb":@"wed";                  // 现合的，见 lvWed
    if(s>=0)for(int k=pic;k>=0;k--){NSString *n=k?F(@"love/%d_%02d%c.avif",id,s,'a'+k):F(@"love/%d_%02d.avif",id,s);if(lvHas(n))return n;}
    if(s==LS_BACK1)return lvPicture(id,LS_OPEN,room,0);   // 头一趟回来没有另画的，还在开头那个地方
    if(s==LS_NEW||s==LS_HEARD)return lvL->bust>=0?F(@"tavern/h%d_2.jpg",lvL->bust):lvPicture(id,LS_OPEN,room,0);      // 朋友的几幕没有另画的：花还没种齐，先在酒馆里说
    if(s==LS_TOLD)return lvL->bust>=0?lvPicture(id,LS_BACK2,room,0):lvPicture(id,LS_LAST,room,2);      // 院子里；她把钥匙递过来
    if(s==LS_TIP&&lvL->place==LP_DOCK)return lvPicture(id,LS_LAST,room,0);      // 谢乌德还站在那段矮墙边
    if(s==LS_GOT0||s==LS_GOT1||s==LS_GOT2||s==LS_ABOARD||(lvL->place==LP_DOCK&&s>=0))return @"scene/quay.jpg";
    if(s==LS_TIP)return F(@"tavern/%da.jpg",room);NSString *own=F(@"love/%d.avif",id);if(lvHas(own))return own;
    return lvL->bust>=0?F(@"tavern/h%d_2.jpg",lvL->bust):F(@"tavern/%da.jpg",room);
}
// 只留前后两张，先铺好成整屏像素，化的时候两张按比例混：每次重画两张大图要 49 毫秒，这样 1 毫秒；看过的画也不攒着占内存
static NSMutableData *lvPix[2];
static CGImageRef lvOpen(NSString *n){                       // 只画这一回，解开的像素不让系统留着；用完自己放
    CGImageSourceRef f=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:near([@"../ui/logbook/art/" stringByAppendingString:n])],NULL);CGImageRef m=f?CGImageSourceCreateImageAtIndex(f,0,(__bridge CFDictionaryRef)@{(id)kCGImageSourceShouldCache:@NO}):NULL;if(f)CFRelease(f);if(!m)NSLog(@"[爱情线] 缺图 %@",n);return m;
}
static void lvFill(CGContextRef c,CGImageRef m,CGFloat W,CGFloat H,CGFloat top,CGFloat z){   // 铺满，多的裁掉，不照镜子；top：多出来的高度从上边裁几成；z：再推近几倍
    const CGFloat w=CGImageGetWidth(m),h=CGImageGetHeight(m),k=MAX(W/w,H/h)*z;CGContextDrawImage(c,CGRectMake((W-w*k)/2,(H-h*k)*(1-top),w*k,h*k),m);
}
// 婚礼：背景照玩家选的大本营，新人单独一层透明底，两层在这里合。远景那张人站小一点，露出城和海；近景那张背景推近、虚掉
static NSString *const LVHOME[]={@"narvik",@"karibib",@"cod",@"montevideo",@"tahiti",@"hainan"};   // 次序照大本营存档里的 hpMore[1]；没有大本营时画鳕角
static void lvWed(CGContextRef c,CGFloat W,CGFloat H,int hero,int site,int near_){
    CGImageRef b=lvOpen(F(@"love/wed_%@.avif",LVHOME[site<0||site>5?2:site])),m=lvOpen(F(@"love/%d_10%s.avif",hero,near_?"b":""));
    if(b&&near_){                                          // 缩到一成二，再一倍一倍放回去，就虚了。一口气放大八倍会露出一格格的方块
        CGImageRef s=NULL;CGColorSpaceRef rgb=CGColorSpaceCreateDeviceRGB();
        for(int i=0;i<4;i++){const size_t w=W*.12*(1<<i),h=H*.12*(1<<i);CGContextRef t=CGBitmapContextCreate(NULL,w,h,8,0,rgb,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGContextSetInterpolationQuality(t,kCGInterpolationHigh);
            if(s){CGContextDrawImage(t,CGRectMake(0,0,w,h),s);CGContextSetAlpha(t,.5);CGContextDrawImage(t,CGRectMake(1,1,w,h),s);}else lvFill(t,b,w,h,.35,1.45);CGImageRelease(s);s=CGBitmapContextCreateImage(t);CGContextRelease(t);}
        CGContextDrawImage(c,CGRectMake(0,0,W,H),s);CGImageRelease(s);CGColorSpaceRelease(rgb);
    }else if(b)lvFill(c,b,W,H,.3,1);
    if(m){const CGFloat w=CGImageGetWidth(m),h=CGImageGetHeight(m),k=near_?MAX(W/w,H/h):MAX(W/w*.86,H/h*.9),edge=strchr("1567",'0'+hero)?1:.45;   // 裙摆、头纱画到右边沿的，靠右对齐；底边和脸谁也不让
        const CGFloat y=near_?(H-h*k)*.85:MIN(0,H*.95-h*k);CGContextDrawImage(c,CGRectMake((W-w*k)*edge,y,w*k,h*k),m);}
    CGImageRelease(b);CGImageRelease(m);
}
static CGFloat lvCut(NSString *n){                          // 黑市的画在长屏上要裁掉一成八，上边占几成：人像头顶贴着上沿，多从下边裁；要紧的东西在地上的反过来；远景上下对半
    for(NSString *k in @[@"lamp/z_letter",@"lamp/z_fork"])if([n hasPrefix:k])return .95;
    for(NSString *k in @[@"lamp/quay",@"lamp/whole"])if([n hasPrefix:k])return .5;return [n hasPrefix:@"lamp/"]?.10:.5;
}
static int lvPlate(int i,NSString *n,char side){             // 铺好第 i 张；已经铺过、屏幕也没变就不动，返回 0。side 小写的留下边，大写的留上边：头顶都在那儿。塞拉那条两个人都站得高，小写的只往下挪一半
    const size_t W=CGBitmapContextGetWidth(cx),H=CGBitmapContextGetHeight(cx),row=CGBitmapContextGetBytesPerRow(cx);if(lvPix[i].length==row*H)return 0;
    NSMutableData *d=[NSMutableData dataWithLength:row*H];CGColorSpaceRef rgb=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(d.mutableBytes,W,H,8,row,rgb,CGBitmapContextGetBitmapInfo(cx));CGColorSpaceRelease(rgb);
    CGContextSetRGBFillColor(c,.07,.04,.024,1);CGContextFillRect(c,CGRectMake(0,0,W,H));CGContextSetInterpolationQuality(c,kCGInterpolationHigh);   // 临时的画布，画完就放：在 cx 上画，它会把每张大图解开的像素都留着，看一张多占 12 MB
    if([n hasPrefix:@"wed"])lvWed(c,W,H,lvId,lvRoom,[n hasSuffix:@"b"]);else if(n)for(NSString *one in [n componentsSeparatedByString:@"#"]){CGImageRef m=lvOpen(one);if(m)lvFill(c,m,W,H,lvFind?lvCut(n):side>'Z'?lvId==7||lvScene==LS_PAL?.5:.85:.15,1);CGImageRelease(m);}      // # 后头是盖上去的一块；地上那滩血往上抬，别让字条压住
    CGContextRelease(c);lvPix[i]=d;return 1;
}
static void lvBlend(int t){                                  // t：0 全是旧的，256 全是新的
    const size_t row=CGBitmapContextGetBytesPerRow(cx),h=CGBitmapContextGetHeight(cx);uint8_t *to=CGBitmapContextGetData(cx);const uint8_t *a=lvPix[0].bytes,*b=lvPix[1].bytes;if(t>=256){memcpy(to,b,row*h);return;}
    dispatch_apply(8,dispatch_get_global_queue(QOS_CLASS_USER_INTERACTIVE,0),^(size_t k){for(size_t i=row*(h*k/8),e=row*(h*(k+1)/8);i<e;i++)to[i]=(a[i]*(256-t)+b[i]*t)>>8;});
}
static void lvSlip(const LoveSay *q){                       // 有名字的是说话，没名字的是旁白
    NSString *n=*q->who=='M'&&!q->who[1]?lvMate:*q->who=='H'&&!q->who[1]?lvLead:U(q->who),*s=U(q->say);const int big=lvFind!=NULL;const CGFloat size=big?phone?52:44:28,lead=big?phone?72:62:42,sign=big?phone?34:30:21,most=big?phone?1364:1160:phone?640:860;   // 夜里的画暗，字要大
    const CGFloat w=MIN(most,MAX(widthOf(s,KAI,size)+4,n.length?widthOf(n,KAI,sign):0)),top=n.length?(big?sign+38:48):big?30:22;CTLineRef probe=line(s,KAI,size,INK);CFRelease(probe);
    int rows=0;{NSAttributedString *a=[[NSAttributedString alloc]initWithString:s attributes:@{(id)kCTFontAttributeName:(__bridge id)face(KAI,legible(size))}];CTTypesetterRef t=CTTypesetterCreateWithAttributedString((__bridge CFAttributedStringRef)a);for(CFIndex i=0;i<(CFIndex)s.length;rows++)i+=MAX(1,CTTypesetterSuggestLineBreak(t,i,w));CFRelease(t);}
    const CGFloat h=top+rows*MAX(lead,legible(size)*1.22)+18;const char at=lvSide&~32;const CGRect r=CGRectMake(at=='L'?64:at=='R'?1792-w:928-w/2,1048-h,w+64,h);pin(EDGE_BOTTOM|(at=='L'?EDGE_LEFT:at=='R'?EDGE_RIGHT:0),r);slip(r,n.length>0);if(lvAlive)lvAlive(1,CGRectApplyAffineTransform(YR(r),CGContextGetCTM(cx)));
    if(n.length)text(n,r.origin.x+32,r.origin.y+(big?sign+20:36),KAI,sign,WINE,L_);para(s,r.origin.x+32,r.origin.y+top-4,w+2,h,size,lead,n.length?INK:SEPIA);unpin();
}
static void lvTurn(void){                                   // 走到一句：该换画就换
    const int k=lvSay[lvAt].pic;NSString *n=lvFind?lvFind(k):lvPicture(lvId,lvScene,lvRoom,k);if([n isEqual:lvPic])return;lvWas=lvPic;lvWasSide=lvSide;lvPic=n;lvPix[0]=lvWas?lvPix[1]:nil;lvPix[1]=nil;lvAt0=0;lvCame=mach_absolute_time();lvSide=k||lvFind?lvId==7&&lvScene==LS_LAST&&k==1&&!lvFind?'l':'L':lvScene<0?'R':lvScene<(int)strlen(LVSIDE[lvId])?LVSIDE[lvId][lvScene]:'L';
}
static void lvNow(void){
    if(lvPlate(1,lvPic,lvSide)|lvPlate(0,lvWas,lvWasSide)&&!lvAt0)lvCame=mach_absolute_time();lvAt0=1;   // 铺画的工夫不算在化的时间里
    double t=MIN(1,(mach_absolute_time()-lvCame)/24e6/(lvWas?.9:.6));t=t*t*(3-2*t);lvBlend((int)(t*256));if(lvAlive)lvAlive(t,CGRectZero);
    if(lvTitle){pin(EDGE_TOP|EDGE_LEFT,CGRectMake(40,28,700,66));const CGFloat w=widthOf(lvTitle,BRUSH,40)+52;slip(CGRectMake(40,28,w,60),0);text(lvTitle,66,72,BRUSH,40,INK,L_);unpin();}
    if(t<1){dirty=1;return;}if(*lvSay[lvAt].say)lvSlip(&lvSay[lvAt]);spot(CGRectMake(-4000,-4000,9000,9000),HIT_KEY,A_);
}
// 不用 records.h 的 page()：它每次先铺一遍桌面底，收页时又把“页面开着”清零，城里的场景会跟着装回来，多占 300 MB
static void lvRun(void){
    int k=0,over=0;nHit=0;dirty=1;lb_pad();
    do{
        float x,y;const unsigned b=lb_pad_as(0);const int go=k&&(b&(A_|B_)||lb_tap(&x,&y));
        if(go){if(lvNext)lvNext();else lb_sound(SE_OK);dirty=1;if(++lvAt<lvN)lvTurn();else over=1;}
        if(dirty&&!over){dirty=0;dispatch_sync(easel(),^{@autoreleasepool{surface();nHit=0;CGContextSaveGState(cx);lvNow();CGContextRestoreGState(cx);hand();}});}
        if(!k++)atomic_store(&lbOpen,1);
    }while(!over&&turnOver());
}
void logbook_love(int id,int scene,int room,const char *again){   // id 几号线；scene -1：只说 again 那一句
    const LoveLine *l=love_line(id);if(!l)return;lvL=l;lvFind=NULL;lvAlive=NULL;lvNext=NULL;lvMate=U(l->mate);lvLead=U(l->hero);lvN=lvAt=0;lvPic=lvWas=nil;lvId=id;lvScene=scene;lvRoom=room;lvTitle=scene==LS_OPEN?U(l->title):nil;
    if(scene<0)lvSay[lvN++]=(LoveSay){"M",again};else for(int i=0;i<LOVE_TALK&&l->say[scene][i].say;i++){const LoveSay *q=&l->say[scene][i];if(!q->when||q->when==(loveTurn?1:2))lvSay[lvN++]=*q;}
    if(!lvN)return;lvTurn();lvRun();lvPix[0]=lvPix[1]=nil;
}
// ---- 托付 ----
static void lvBook(LBLove *all,int m){                      // 一位一段：谁托的、去哪座城、城里哪儿、找什么、下一步。两位都在走，字收一号，上下排
    int area=all->home.area;for(int k=0;k<m;k++){if(all[k].home.area!=area||all[k].nShore)area=7;for(int i=0;i<all[k].n;i++)if(all[k].to[i].id>=0&&all[k].to[i].area!=area)area=7;}
    cArea=area<7?area:7;{const LBSpot *mid=&all->home;for(int k=0;k<m;k++)if(all[k].nShore)mid=all[k].shore;/* 六处要一起看见：以头一处为当中，哪位主角都一样 */LBSpot all_[16];int z=0;for(int k=0;k<m;k++){if(!all[k].nShore)all_[z++]=all[k].home;for(int i=0;i<all[k].n&&z<16;i++)all_[z++]=all[k].to[i];for(int i=0;i<all[k].nShore&&z<16;i++)all_[z++]=all[k].shore[i];}seaTurn(mid,all_,z);}onChart(paperLeft(boardAt(980)));seaBase(0);ports(all->home.id,-1);
    for(int k=0;k<m;k++)for(int i=0;i<all[k].n;i++)if(all[k].to[i].id!=all[k].home.id)way(&all[k].home,&all[k].to[i]);
    LBSpot put[16];int up[16],n=0;for(int k=0;k<m;k++){if(all[k].nShore)continue;/* 人已经在船上，老家不用去 */pinAt(&all[k].home,U(all[k].mate),HEX(0x1f5a57,1),1);put[n]=all[k].home;up[n++]=1;}
    for(int k=0;k<m;k++){const LBLove *q=&all[k];for(int i=0;i<q->n;i++){      // 牌子朝上还是朝下：平常看它在出身城的上头还是下头，和前一座挨得近就换到另一边；同一座城只插一块
        const CGPoint at=onMap(q->to[i].x,q->to[i].y);int same=0,u=at.y<onMap(q->home.x,q->home.y).y;
        for(int j=0;j<n&&!same;j++){const CGPoint b=onMap(put[j].x,put[j].y);if(put[j].id==q->to[i].id)same=1;else if(fabs(b.x-at.x)<220&&fabs(b.y-at.y)<90)u=!up[j];}
        if(same)continue;pinAt(&q->to[i],q->done[i]?@"找到了":m>1?F(@"替%@去",U(q->mate)):@"要去",q->done[i]?LEAF:HEX(0xa32a22,1),u);put[n]=q->to[i];up[n++]=u;}
        for(int i=0;i<q->nShore;i++)pinAt(&q->shore[i],q->own?@"大本营":@"能买",HEX(0xa32a22,1),(i==1&&m==1)||i==3||i==5?0:1);}
    offStage();mapTop(@"托付");board(980);const CGFloat x=PX+34,x2=PX+PW-34;CGFloat y=m>1?178:196;const int two=m>1;
    for(int k=0;k<m;k++){
        const LBLove *q=&all[k];
        if(two){fit(U(q->mate),x,y,BRUSH,44,INK,L_,300);text(U(q->title),x2,y-4,KAI,25,WINE,R_);y+=16;}
        else{fit(U(q->title),x,y,BRUSH,54,INK,L_,x2-x);y+=42;text(U(q->mate),x,y,KAI,25,WINE,L_);y+=20;}
        rule(x,y,x2,y,HEX(0x8a6030,.45),1);y+=two?6:20;
        for(int i=0;i<q->n;i++){                            // 哪座城、城里哪儿、找什么
            const Ink c=q->done[i]?fade(SEPIA,.7):INK;NSString *t=U(q->town[i]),*u=U(q->place[i]),*v=q->done[i]?@"找到了":U(q->what[i]);const CGFloat z=two?34:40,x3=x+widthOf(t,BRUSH,z)+18;
            text(t,x,y+z,BRUSH,z,c,L_);text(u,x3,y+z-2,KAI,25,SEPIA,L_);
            if(two&&x3+widthOf(u,KAI,25)+24+widthOf(v,KAI,25)<=x2){text(v,x2,y+z-2,KAI,25,q->done[i]?LEAF:INK,R_);y+=52;continue;}      // 两位都在走：要找的东西和城写在一行，放不下才换行
            if(q->done[i])text(@"找到了",x2,y+z-2,KAI,25,LEAF,R_);y=para(U(q->what[i]),x,y+z+12,x2-x,90,two?25:27,two?34:40,c)+4;if(!two)rule(x,y-12,x2,y-12,HEX(0x8a6030,.25),1);
        }
        if(!two&&q->nShore&&!q->own){                       // 能买的六处各在哪儿
            static const int in[6]={5,0,2,1,3,4};for(int i=0;i<6;i++,y+=40){text(U(love_shore(in[i],0)),x,y+32,KAI,28,INK,L_);text(U(love_shore(in[i],1)),x2,y+32,KAI,25,SEPIA,R_);rule(x,y+40,x2,y+40,HEX(0x8a6030,.25),1);}
            y+=46;
        }
        if(two){y=para(U(q->next),x,y+8,x2-x,300,25,36,SEPIA)+58;continue;}
        if(!q->nShore||q->own)y=MAX(y+10,q->n?600:320);head(q->wed?@"往后":@"下一步",x,y,x2);para(U(q->next),x,y+20,x2-x,400,28,44,INK);
    }
    offPaper();{CGFloat x=1868;KEY(@"B",@"返回",B_)}   // 交互线的写法：触屏画到左上角，手柄和键盘写在底下
}
void logbook_love_book(LBLove *q,int n){page(^{lvBook(q,n);},^unsigned(unsigned b){if(b&(A_|B_)){lb_sound(SE_BACK);return 1;}return 0;},^(int w,int a){});}
