// 还没办完的事：左边海图翻到选中那条的那片海、钉上地方，右边纸上一条条列，底下是那人亲口说的话。数据见 duerules.h
static const LBDues *du;static int duAt,duTop,duRows=6;static CGFloat duH=90;
static void duIcon(const LBDue *d,CGFloat x,CGFloat y){        // 要的东西；没有东西的画托的人
    if(d->good<NOGOODS)real(@"goods",d->good,x+34,y+68,64,58,0,1);else if(d->item<NOITEM)real(@"item",d->item,x+34,y+70,60,60,0,1);else if(d->bust>=0)faceOf(d->bust,CGRectMake(x+6,y+12,56,56));else real(@"purse",0,x+34,y+68,52,48,0,1);
}
static NSString *duWhere(const LBDue *d){return *d->place?F(@"%@　%@",U(d->where),U(d->place)):U(d->where);}
static void duRow(int i,CGFloat y,CGFloat h){                // 一条：要的东西、哪座城，底下谁要的、还差什么
    const LBDue *d=du->d+i;const int on=i==duAt;const CGRect r=CGRectMake(PX+22,y+(h-90)/2,PW-50,84);if(on)hrGroove(r,1);else rule(r.origin.x+4,CGRectGetMaxY(r)+3,CGRectGetMaxX(r)-4,CGRectGetMaxY(r)+3,HEX(0x8a6030,.25),1);spot(CGRectInset(r,0,(84-h)/2),HIT_ROW,i);
    duIcon(d,r.origin.x+4,r.origin.y+2);const CGFloat a=r.origin.x+82,b=CGRectGetMaxX(r)-14;NSString *w=U(d->where);const CGFloat ww=MIN(130,widthOf(w,KAI,22));fit(w,b,r.origin.y+36,KAI,22,on?WINE:SEPIA,R_,130);fit(U(d->what),a,r.origin.y+38,KAI,28,on?WINE:INK,L_,b-a-ww-16);
    NSString *q=U(d->by),*l=U(d->left);const CGFloat z=MAX(90,MIN(widthOf(q,KAI,21),b-a-widthOf(l,KAI,21)-20));fit(q,a,r.origin.y+70,KAI,21,SEPIA,L_,z);fit(l,b,r.origin.y+70,KAI,21,d->ready?LEAF:d->have?WINE:INK,R_,b-a-z-14);
}
static void duesNow(void){
    if(!du->n){                                               // 一条都没有
        cArea=ch.start<7?ch.start:0;onChart(paperLeft(boardAt(980)));seaBase(0);ports(-1,-1);offStage();mapTop(@"还没办完的事");board(980);const CGFloat m=PX+PW/2;
        text(@"眼下没有要办的事",m,470,BRUSH,44,INK,C_);para(du->heard?F(@"有人托你办事、城主开口要料、剧情里有人跟你要东西，都会记在这里。另外听说过 %d 件宝物，在“传闻”那页。",du->heard):@"行会里接了委托，城主开口要料，剧情里有人跟你要东西，都会记在这里。",PX+60,510,PW-120,260,24,38,SEPIA);offPaper();kb(@"B",@"返回",B_);kbDraw();return;
    }
    const LBDue *s=du->d+duAt;cArea=s->to.id>=0&&s->to.area<7?s->to.area:7;seaTurn(&s->to,NULL,0);onChart(paperLeft(boardAt(980)));seaBase(0);ports(s->to.id,-1);
    for(int i=0;i<du->n;i++){const LBDue *d=du->d+i;if(i==duAt||d->to.id<0||d->to.id==s->to.id||d->wide)continue;if(cArea<7&&d->to.area!=cArea)continue;const CGPoint p=onMap(d->to.x,d->to.y);halo(p.x,p.y-5,24);city(p.x,p.y,.9,1,0,0);}      // 别的几件也在这片海的，亮一点，不挂牌子
    if(s->wide){const CGPoint p=onMap(s->to.x,s->to.y);NSString *n=F(@"在这片海　%@",zh(s->to.name));const CGFloat w=widthOf(n,KAI,27)+34;const CGRect r=CGRectMake(p.x-w/2,p.y-23,w,46);halo(p.x,p.y,130);CGContextSaveGState(cx);lift(3,10,.55);box(r,5,HEX(0xf8e8c0,.98));CGContextRestoreGState(cx);rim(r,5,HEX(0xa32a22,1),2);text(n,p.x,p.y+10,KAI,27,INK,C_);}else pinAt(&s->to,s->ready?@"去办":@"要去",s->ready?LEAF:HEX(0xa32a22,1),1);
    offStage();mapTop(@"还没办完的事");board(980);const CGFloat x=PX+34,x2=PX+PW-34;duRows=rowsOf(90,6,du->n,&duH);const CGFloat h=duH;duTop=keep(duAt,duTop,du->n,duRows);
    text(F(@"%d 件",du->n),x+18,152,KAI,22,SEPIA,L_);if(du->heard)text(F(@"另听说过 %d 件宝物",du->heard),x2-18,152,KAI,20,SEPIA,R_);
    for(int i=duTop;i<du->n&&i<duTop+duRows;i++)duRow(i,166+(i-duTop)*h,h);
    if(h>90&&duTop+duRows<du->n){                             // 还有的：下一行照常画，往下淡出去，底下一个箭头，和收藏那页一样
        const CGFloat at=166+duRows*h,end=714;const CGRect r=YR(CGRectMake(PX+20,at,PW-46,end-at));CGContextSaveGState(cx);CGContextClipToRect(cx,r);CGContextBeginTransparencyLayerWithRect(cx,r,NULL);duRow(duTop+duRows,at,h);
        CGContextSetBlendMode(cx,kCGBlendModeDestinationOut);rampRaw(r,HEX(0,0),HEX(0,1),0);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
        const CGFloat m=PX+PW*.63,y=YY(end-9);CGContextSaveGState(cx);CGContextSetLineCap(cx,kCGLineCapRound);CGContextSetLineJoin(cx,kCGLineJoinRound);ink(WINE,3.4);CGContextMoveToPoint(cx,m-17,y-5);CGContextAddLineToPoint(cx,m,y+6);CGContextAddLineToPoint(cx,m+17,y-5);CGContextStrokePath(cx);CGContextRestoreGState(cx);
    }
    slider(PX+PW-20,168,duRows*h-8,duTop,du->n,duRows);
    CGFloat y=720;rule(x,y,x2,y,HEX(0x8a6030,.45),1);fit(duWhere(s),x,y+48,BRUSH,40,INK,L_,x2-x);fit(U(s->who),x,y+82,KAI,22,SEPIA,L_,x2-x);para(U(s->say),x,y+98,x2-x,968-y-98,23,33,INK);offPaper();
    kb(@"B",@"返回",B_);kbDraw();
}
void logbook_dues(const LBDues *q){
    du=q;duAt=MIN(duAt,MAX(0,q->n-1));duTop=0;pageRow=(int)(90*Z);pageRoll=^(int by){slide(by,&duAt,&duTop,du->n,duRows);};
    page(^{duesNow();},^unsigned(unsigned b){if(b&B_){lb_sound(SE_BACK);return 1;}if(du->n){if(b&UP)step(&duAt,-1,du->n);if(b&DOWN)step(&duAt,1,du->n);}return 0;},^(int w,int a){if(w==HIT_ROW){duAt=a;lb_sound(SE_MOVE);}});
}
