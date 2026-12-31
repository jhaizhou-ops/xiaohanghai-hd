// 起名：主人公三段姓名、势力名、船名。就在要改的那一栏里写，用系统输入法（pen.m），不另开键盘。
// 选人时直接写在证书的凹槽里；别处（选项、船厂）出一张小卡片。
static LBName *nm;static NSString *nmText[3];static int nmF,nmBad;
static int nmBytes(NSString *s){return (int)[s dataUsingEncoding:CFStringConvertEncodingToNSStringEncoding(kCFStringEncodingGB_18030_2000)].length;}
static NSString *nmTidy(NSString *s,int max){             // 只留原程序字表里有的字：国标汉字、假名、全角字母数字和记号；半角自动转全角
    NSMutableString *t=[s mutableCopy];CFStringTransform((__bridge CFMutableStringRef)t,NULL,kCFStringTransformFullwidthHalfwidth,true);NSMutableString *o=[NSMutableString new];
    [t enumerateSubstringsInRange:NSMakeRange(0,t.length) options:NSStringEnumerationByComposedCharacterSequences usingBlock:^(NSString *c,NSRange r,NSRange e,BOOL *stop){
        if([c isEqualToString:@"　"])return;NSData *d=[c dataUsingEncoding:CFStringConvertEncodingToNSStringEncoding(kCFStringEncodingGB_18030_2000)];const uint8_t *b=d.bytes;
        if(d.length!=2||b[0]<0xa1||b[1]<0xa1||(b[0]>0xa9&&b[0]<0xb0)||b[0]>0xf7){nmBad=1;return;}
        if(nmBytes(o)+2>max){nmBad=2;*stop=YES;return;}[o appendString:c];}];
    return o;
}
static void yardNow(void);static CGRect yField;               // 造船厂：船名就写在那张纸上
#define NMB 148                                            // 手指写字时，栏右边给“写好了”让出多宽
static CGRect nmBox(int i){
    if(hrPen==4)return yField;
    if(hrPen==3)return hrField(2);if(hrPen==2){CGRect r=hrField(1);CGFloat w=(r.size.width-24)/3;return CGRectMake(r.origin.x+i*(w+12),r.origin.y,w,r.size.height);}
    CGFloat w=(CGRectGetWidth(nm->n>1?CGRectMake(0,0,1120,0):CGRectMake(0,0,620,0))-(nm->n-1)*22)/nm->n,x=960-(w*nm->n+(nm->n-1)*22)/2;if(byTouch())w-=(NMB+22.)/nm->n;return CGRectMake(x+i*(w+22),472,w,84);
}
static CGFloat nmSize(void){return hrPen==2?27:hrPen?30:36;}
static CGFloat nmBase(void){return nmBox(0).origin.y+(hrPen==4?41:hrPen?48:54);}
static Board nmPane;                                       // 要写的那一栏在哪块板上
static void nmDip(void){                                   // 把笔放到当前这一栏
    CGRect r=nmBox(nmF);CGFloat p=hrPen==2?16:22;const CGPoint at=onBoard(nmPane,CGPointMake(r.origin.x+p,nmBase()));const CGFloat k=nmPane.t.a;LBPen q={.x=at.x+MX,.y=at.y+MY,.w=(r.size.width-2*p)*k,.size=nmSize()*k,.wide=canvas.w,.max=nm->f[nmF].max,.center=!hrPen,.font=face(KAI,nmSize())};
    lb_pen_open(&q,nmText[nmF],nm->f[nmF].must?@"":@"可空",(unsigned)lround(WINE.r*255)<<16|(unsigned)lround(WINE.g*255)<<8|(unsigned)lround(WINE.b*255),nmTidy);nmBad=0;
}
// 手指写字：写好了就在栏跟前点，跟栏同一行，键盘弹着也在。证书上占的是那枚印的地方，印这时收着；要说的话写在栏上头，屏底叫键盘挡着
static void nmPress(void){
    const CGRect a=nmBox(0),z=nmBox(nm->n-1);const CGFloat y=CGRectGetMidY(a),x=hrPen==2||hrPen==3?CGRectGetMidX(HRS):CGRectGetMaxX(z)+(hrPen==4?14:22)+NMB/2,h=hrPen==2||hrPen==3?70:MIN(a.size.height,66);const CGFloat w=rounded(@"写好了",x,y,h);spot(CGRectMake(x-w/2-14,y-h/2-16,w+28,h+32),HIT_KEY,A_);
    if(toast){const CGFloat q=widthOf(toast,KAI,24)+48;const CGRect r=CGRectMake(MIN(a.origin.x,CGRectGetMaxX(z)-q),a.origin.y-60,q,50);slip(r,1);text(toast,CGRectGetMidX(r),r.origin.y+34,KAI,24,WINE,C_);}
}
static void nmNow(void){
    if(hrPen){surface();nHit=0;CGContextSaveGState(cx);if(hrPen==4)yardNow();else hrDeed();nHit=0;if(hrPen==4)onPaper(PG);else onPaperBy(HRP,HRK);}
    else{veil(.5);CGFloat w=nm->n>1?1220:720;CGRect c=CGRectMake(960-w/2,312,w,356);pinTo(0,c,MIN(Z,canvas.w*.92/w),0,0);vellum9(c);text(U(nm->title),c.origin.x+50,c.origin.y+74,BRUSH,46,INK,L_);rule(c.origin.x+50,c.origin.y+94,CGRectGetMaxX(c)-50,c.origin.y+94,HEX(0x8a6030,.45),1);}
    nmPane=boardNow();for(int i=0;i<nm->n;i++){
        CGRect r=nmBox(i);int on=i==nmF;CGFloat p=hrPen==2?16:22;hrGroove(r,on);spot(r,HIT_TAB,i);
        if((hrPen&&hrPen<4)||nm->n>1)text(U(nm->f[i].label?:nm->title),r.origin.x+4,r.origin.y-12,KAI,21,on?WINE:SEPIA,L_);
        if(on)text(F(@"最多 %d 字",nm->f[i].max/2),CGRectGetMaxX(r)-4,r.origin.y-12,KAI,19,hrPen==4?SEPIA:WINE,R_);
        else{NSString *s=nmText[i];int no=!s.length;fit(no&&!nm->f[i].must?@"可空":s,hrPen?r.origin.x+p:CGRectGetMidX(r),nmBase(),KAI,nmSize(),no?fade(SEPIA,.5):INK,hrPen?L_:C_,r.size.width-2*p);}
    }
    if(byTouch())nmPress();if(hrPen){offPaper();keysIn();}CGFloat x=hrPen?1868:960+(nm->n>1?610:360)-44,y=hrPen?1052:716;const int pad=hand_now()==HAND_PAD;if(!byTouch()){FOOT(pad?@"B":@"Esc",@"不改了",B_,y)FOOT(pad?@"A":@"回车",@"写好了",A_,y)}if(nm->n>1&&!byTouch())FOOT(pad?@"R":@"Tab",@"下一栏",TR,y)
    unpin();if(byTouch())backLeaf(B_);else chide();CGContextRestoreGState(cx);hand();
}
static void nmPut(void){nmText[nmF]=lb_pen_text(1)?:nmText[nmF];}
static void nmGo(int f){nmPut();nmF=(f+nm->n)%nm->n;nmDip();lb_sound(SE_MOVE);dirty=1;}
static int nmDone(void){                                   // 1 可以定下
    nmPut();for(int i=0;i<nm->n;i++)if(nm->f[i].must&&!nmText[i].length){if(i!=nmF){nmF=i;nmDip();}say(nm->n>1?@"名和姓都要写":@"名字还空着");lb_sound(SE_BACK);return 0;}
    lb_sound(SE_OK);return 1;
}
// 手指按返回：名字动过、该写的都有，就当写好，别叫人白写；没动过，或者空着，才是不改了
static int nmWrote(void){nmPut();int moved=0;for(int i=0;i<nm->n;i++){if(nm->f[i].must&&!nmText[i].length)return 0;moved|=![nmText[i] isEqualToString:zh(nm->f[i].text)?:@""];}return moved;}
int logbook_name(LBName *q){
    nm=q;nmF=0;toast=nil;for(int i=0;i<3;i++)nmText[i]=i<q->n?zh(q->f[i].text)?:@"":@"";int go=0,k=0;dirty=1;lb_pad();
    do{
        @autoreleasepool{
            if(dirty){dirty=0;dispatch_sync(easel(),^{@autoreleasepool{nmNow();}});if(!k)nmDip();}
            if(!k++)atomic_store(&lbOpen,1);
            else{
                unsigned b=lb_pad();int s=lb_pen_said();float x,y;
                if(tapOn(&x,&y)){int w=-1,a=0;for(int i=nHit-1;i>=0&&w<0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){w=hit[i].what;a=hit[i].arg;}
                    if(w==HIT_KEY)b|=a;else if(w==HIT_TAB){nmGo(a);}else if((go=nmDone())&&hrPen)lb_untap((x+MX)/canvas.w,(y+MY)/canvas.h);}   // 点到别处就是写好了，那一下仍然算数
                if(go);else if(s==PEN_QUIT||b&B_){go=byTouch()&&nmWrote()?1:2;lb_sound(go==1?SE_OK:SE_BACK);}else if(s==PEN_DONE||s==PEN_HIDE||b&(A_|X_))go=nmDone();
                else if(nm->n>1&&(s==PEN_NEXT||b&(TR|RIGHT)))nmGo(nmF+1);else if(nm->n>1&&(s==PEN_BACK||b&(TL|LEFT)))nmGo(nmF-1);
                if(nmBad){say(nmBad==1?@"这个字游戏里写不出来":@"写满了");nmBad=0;}
                if(toast&&(mach_absolute_time()-toastAt)/24000000.>2.6){toast=nil;dirty=1;}
            }
        }
    }while(!go&&turnOver());
    lb_pen_close();if(!hrPen)atomic_store(&lbOpen,0);dirty=1;toast=nil;hrPen=0;fprintf(stderr,"[起名] %s收笔：%s，%d 栏，这一栏 %d 个字\n",U(q->title).UTF8String?:"",go==1?"写好了":go==2?"不改了":"翻页打断",q->n,(int)nmText[nmF].length);if(go!=1)return 0;
    for(int i=0;i<q->n;i++){NSData *d=[nmText[i] dataUsingEncoding:CFStringConvertEncodingToNSStringEncoding(kCFStringEncodingGB_18030_2000)];int l=MIN((int)d.length,q->f[i].max);memcpy(q->f[i].text,d.bytes,l);q->f[i].text[l]=0;}
    return 1;
}
