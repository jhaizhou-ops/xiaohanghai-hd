// 分占有率给麾下：左边海图钉着那座城，右边先列能分的城，底下拨给几成，写明两家各变成多少。规则见 grantrules.h
static const LBGrant *gr;static int grAt,grTop,grTown=-1,grRows=6,grGive=20,grDone;static CGFloat grH=62;static NSString *grSaid;
static int grMost(void){return gr->n?gr->c[grAt].most:0;}
static void grFit(void){grGive=MAX(GRANT_STEP,MIN(grGive,grMost()/GRANT_STEP*GRANT_STEP));}
static void grBar(NSString *who,int was,int now,CGFloat x,CGFloat x2,CGFloat y,Ink c){      // 一家：名字，原来几成，变成几成，一道条
    fit(who,x,y,KAI,24,INK,L_,x2-x-190);text(F(@"%d%%",now),x2,y+1,NUM,28,c,R_);text(F(@"%d%%  →",was),x2-76,y,KAI,22,SEPIA,R_);meter(x,y+12,x2-x,8,now/100.,0,c,HEX(0x5b3a1e,.18));
}
static void grantNow(void){
    NSString *me=zh(gr->mine),*he=zh(gr->name);const CGFloat m=PX+PW/2;
    if(!gr->n){cArea=ch.start<7?ch.start:0;onChart(paperLeft(boardAt(980)));seaBase(0);ports(-1,-1);offStage();mapTop(F(@"分占有率给%@",he));board(980);text(@"眼下没有能分的城",m,470,BRUSH,42,INK,C_);para(@"要自家占到两成以上、城里站着的商会还不到三家，才分得出去。",PX+60,510,PW-120,200,24,38,SEPIA);offPaper();kb(@"B",@"返回",B_);kbDraw();return;}
    const LBGrantTown *t=gr->c+grAt;cArea=t->at.area<7?t->at.area:7;seaTurn(&t->at,NULL,0);onChart(paperLeft(boardAt(980)));seaBase(0);ports(t->at.id,-1);
    for(int i=0;i<gr->n;i++){const LBGrantTown *q=gr->c+i;if(!q->his||i==grAt||(cArea<7&&q->at.area!=cArea))continue;const CGPoint p=onMap(q->at.x,q->at.y);halo(p.x,p.y-5,24);city(p.x,p.y,.9,1,0,0);}      // 他们已经站着脚的城亮一点
    pinAt(&t->at,@"分给他们",LEAF,1);offStage();mapTop(F(@"分占有率给%@",he));board(980);const CGFloat x=PX+34,x2=PX+PW-34;
    text(@"能分的城",x+14,152,KAI,21,SEPIA,L_);text(@"自家",x2-104,152,KAI,21,SEPIA,R_);text(@"他们",x2-14,152,KAI,21,SEPIA,R_);
    grRows=rowsOf(62,6,gr->n,&grH);grTop=keep(grAt,grTop,gr->n,grRows);
    for(int i=grTop;i<gr->n&&i<grTop+grRows;i++){const LBGrantTown *q=gr->c+i;const int on=i==grAt;const CGFloat y=166+(i-grTop)*grH;const CGRect r=CGRectMake(PX+22,y+(grH-54)/2,PW-50,50);if(on)hrGroove(r,1);else rule(r.origin.x+4,CGRectGetMaxY(r)+3,CGRectGetMaxX(r)-4,CGRectGetMaxY(r)+3,HEX(0x8a6030,.25),1);spot(CGRectInset(r,0,(50-grH)/2),HIT_ROW,i);
        const Ink a=on?WINE:INK;fit(zh(q->at.name),r.origin.x+14,r.origin.y+34,KAI,26,a,L_,220);text(F(@"%d%%",q->own),x2-104,r.origin.y+35,NUM,24,a,R_);text(q->his?F(@"%d%%",q->his):@"—",x2-14,r.origin.y+35,NUM,24,q->his?LEAF:SEPIA,R_);}
    slider(PX+PW-20,168,grRows*grH-8,grTop,gr->n,grRows);
    CGFloat y=552;rule(x,y,x2,y,HEX(0x8a6030,.45),1);
    grFit();const CGRect less=CGRectMake(x,y+20,72,58),more=CGRectMake(x2-72,y+20,72,58);      // 拨几成
    for(int k=0;k<2;k++){const CGRect r=k?more:less;const int ok=k?grGive+GRANT_STEP<=grMost():grGive>GRANT_STEP;hrGroove(r,ok);text(k?@"＋":@"－",CGRectGetMidX(r),CGRectGetMidY(r)+13,KAI,36,ok?WINE:fade(SEPIA,.5),C_);if(ok)spot(CGRectInset(r,-6,-4),HIT_KEY,k?RIGHT:LEFT);}
    text(F(@"分给他们 %d%%",grGive),m,y+62,BRUSH,38,WINE,C_);
    grBar(me,t->own,t->own-grGive,x,x2,y+126,OCHRE);grBar(he,t->his,t->his+grGive,x,x2,y+184,LEAF);
    NSMutableString *s=[NSMutableString stringWithString:@"他们的船队会来这儿做买卖。想拿回来，得靠卖流行的货一点点挣。"];if(t->due)[s appendFormat:@"每月少 %d 金币上缴。",t->due];
    para(s,x,y+212,x2-x,892-y-212,22,32,t->due?INK:SEPIA);press_(CGRectMake(x-6,900,x2-x+12,58),@"A",@"就这样分",A_);offPaper();
    kb(@"B",@"返回",B_);kbDraw();if(grSaid){const CGFloat w=widthOf(grSaid,KAI,24)+64;const CGRect q=CGRectMake(52,926,w,52);pin(EDGE_BOTTOM|EDGE_LEFT,q);slip(q,1);text(grSaid,52+w/2,960,KAI,24,LEAF,C_);unpin();}
}
int logbook_grant(const LBGrant *g,int *town,int *give){      // 1 分：哪座城、几成；0 不分了
    if(gr!=g)grAt=grTop=0,grGive=20,grSaid=nil;gr=g;for(int i=0;i<g->n;i++)if(g->c[i].at.id==grTown)grAt=i;grTown=-1;grAt=MAX(0,MIN(grAt,g->n-1));grDone=0;pageRow=(int)(62*Z);pageRoll=^(int by){slide(by,&grAt,&grTop,gr->n,grRows);};if(g->n)grFit();
    page(^{grantNow();},^unsigned(unsigned b){
        if(b&B_){lb_sound(SE_BACK);return 1;}if(!gr->n)return 0;if(b&(UP|DOWN))grSaid=nil;if(b&UP)step(&grAt,-1,gr->n);if(b&DOWN)step(&grAt,1,gr->n);
        if(b&(LEFT|RIGHT)){const int to=grGive+(b&RIGHT?GRANT_STEP:-GRANT_STEP);if(to>=GRANT_STEP&&to<=grMost()){grGive=to;grSaid=nil;dirty=1;lb_sound(SE_MOVE);}}
        if(b&A_){lb_sound(SE_OK);grDone=1;return 1;}return 0;},^(int w,int a){if(w==HIT_ROW){grAt=a;grSaid=nil;lb_sound(SE_MOVE);}});
    if(!grDone)return gr=NULL,0;const LBGrantTown *t=g->c+grAt;*town=grTown=t->at.id;*give=grGive;grSaid=F(@"%@，分给他们 %d%%",zh(t->at.name),grGive);return 1;
}
