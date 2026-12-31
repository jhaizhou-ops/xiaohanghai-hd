// 回主菜单、退出游戏之前问一句要不要存档，是、否两枚火漆（作者 2026-12-26）。“功能”里点的盖在日记上，海上的设置里点的盖在海面上。
static int ptQuit,ptTo;                                    // 答“是”存到第几格，从 0 数，-1 是五十格都满了
static void ptNow(void){
    const CGRect c=CGRectMake(630,290,660,470);veil(.5);if(display_here())spot(CGRectMake(-9999,-9999,29999,29999),HIT_KEY,B_);pinTo(0,c,MIN(Z,canvas.w*.92/c.size.width),0,0);vellum9(c);if(display_here())spot(c,HIT_KEY,0);      // 电脑上点纸外头算没点过，点在纸的空白上不算数。触屏不加：手指点偏一点要照旧吸到火漆上
    text(@"要不要存档？",960,382,BRUSH,56,INK,C_);rule(c.origin.x+60,410,CGRectGetMaxX(c)-60,410,HEX(0x8a6030,.45),1);text(ptTo<0?@"五十格都满了，按“是”再挑一格":F(@"按“是”，存到第 %d 格",ptTo+1),960,462,KAI,29,INK,C_);
    sealBy(CGRectMake(763,520,134,170),@"是",1,@"A",A_);sealBy(CGRectMake(1023,520,134,170),@"否",1,@"X",X_);
    CGFloat x=CGRectGetMaxX(c)-44;if(!byTouch())FOOT(hand_now()==HAND_PAD?@"B":@"Esc",ptQuit?@"先不退出":@"先不回主菜单",B_,CGRectGetMaxY(c)+44)unpin();if(byTouch())backLeaf(B_);CGContextRestoreGState(cx);hand();
}
int logbook_part(int to,int over,int quit){                         // 1 是 0 否 -1 不走了
    if(!over)under=NULL;ptTo=to;ptQuit=quit;toast=nil;nHit=0;lb_pad();dirty=1;int got=-2,k=0;
    do{
        float x,y;unsigned b=lb_pad();if(k&&tapOn(&x,&y))for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){b=hit[i].arg;break;}
        if(k&&b&(A_|X_|B_|PLUS)){got=b&A_?1:b&X_?0:-1;lb_sound(got<0?SE_BACK:SE_OK);}
        @autoreleasepool{if(dirty&&got==-2){dirty=0;painted(!k,^{ptNow();});}}
        if(!k++)atomic_store(&lbOpen,1);
    }while(got==-2&&turnOver());
    if(!over)atomic_store(&lbOpen,0);under=NULL;dirty=1;return got==-2?-1:got;
}
