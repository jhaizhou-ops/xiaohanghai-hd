// 选项、生日：盖在画面上的小页。
static void veil(CGFloat a){surface();nHit=0;CGContextSaveGState(cx);CGContextClearRect(cx,whole());if(under){under();nHit=0;}wash(HEX(0x0a0502,a));}
static void desk(CGRect p,NSString *title){CGContextSaveGState(cx);lift(12,40,.7);box(p,8,HULL);CGContextRestoreGState(cx);hide(p,8);text(title,p.origin.x+44,p.origin.y+70,BRUSH,46,GILT,L_);rule(p.origin.x+44,p.origin.y+94,CGRectGetMaxX(p)-44,p.origin.y+94,HEX(0xdcb271,.45),1);}
static int touched(int *what,int *arg){float x,y;if(!tapOn(&x,&y))return 0;for(int i=nHit-1;i>=0;i--)if(CGRectContainsPoint(hit[i].r,CGPointMake(x,y))){*what=hit[i].what;*arg=hit[i].arg;return 1;}return 0;}
static void chide(void){if(toast){CGFloat w=widthOf(toast,KAI,24)+64;CGRect r=CGRectMake(960-w/2,1006,w,50);pin(EDGE_BOTTOM,r);hide(r,5);text(toast,960,1039,KAI,24,HEX(0xfff3d6,1),C_);unpin();}}
#define FOOT(k,w,b,yy) {CGFloat o=x;x=key(k,w,x,yy);spot(CGRectMake(x+20,(yy)-34,o-x-14,52),HIT_KEY,b);}
// ---- 生日 ----
static int bM,bD;static const int *bDays;static const char *(*bSign)(int,int,int*);
static CGRect bMonth(int i){return CGRectMake(524+i%3*118,350+i/3*106,108,98);}
static CGRect bDay(int i){return CGRectMake(928+i%7*65,370+i/7*76,60,64);}
static void bNow(void){
    veil(.45);CGRect p=CGRectMake(480,190,960,664);pin(0,p);desk(p,@"生日");static NSString *const N[12]={@"一",@"二",@"三",@"四",@"五",@"六",@"七",@"八",@"九",@"十",@"十一",@"十二"};
    int z=0;NSString *s=zh(bSign(bM,bD,&z));CGFloat w=text(s,1396,258,KAI,28,GILT,R_);image(art(F(@"zodiac/%02d.png",z)),CGRectMake(1396-w-58,226,44,44));text(F(@"%d 月 %d 日",bM+1,bD+1),1396-w-84,258,KAI,28,CREAM,R_);
    for(int i=0;i<12;i++){CGRect r=bMonth(i);leaf(r,i==bM,[N[i] stringByAppendingString:@"月"],27);spot(r,HIT_TAB,i);}
    sheet(CGRectMake(912,350,484,416));
    for(int i=0;i<bDays[bM];i++){CGRect r=bDay(i);int on=i==bD;if(on)plate(r,1);text(F(@"%d",i+1),CGRectGetMidX(r),r.origin.y+39,NUM,29,on?HEX(0x832318,1):INK,C_);spot(r,HIT_ROW,i);}
    CGFloat x=1396;if(!byTouch())FOOT(@"B",@"不改了",B_,818)FOOT(@"A",@"就这天",A_,818)knob(@"L",542,811);knob(@"R",578,811);text(@"换月份",604,818,KAI,21,HEX(0xc9b084,1),L_);spot(CGRectMake(522,786,38,50),HIT_KEY,TL);spot(CGRectMake(560,786,38,50),HIT_KEY,TR);
    unpin();if(byTouch())backLeaf(B_);CGContextRestoreGState(cx);hand();
}
int logbook_birthday(int *month,int *day,const int *days,const char *(*sign)(int,int,int*)){
    bM=*month;bD=*day;bDays=days;bSign=sign;int go=0,k=0;dirty=1;lb_pad();
    do{
        unsigned b=lb_pad();int w,a,m=bM,d=bD;
        if(k&&!go){
            if(touched(&w,&a)){if(w==HIT_KEY)b|=a;else if(w==HIT_TAB)bM=a;else bD=a;}
            if(b&TL)bM=(bM+11)%12;if(b&TR)bM=(bM+1)%12;int n=days[bM];if(b&LEFT)bD=(bD+n-1)%n;if(b&RIGHT)bD=(bD+1)%n;if(b&UP&&bD>=7)bD-=7;if(b&DOWN&&bD+7<n)bD+=7;bD=MIN(bD,n-1);
            if(m!=bM||d!=bD){dirty=1;lb_sound(m!=bM?SE_PAGE:SE_MOVE);}
            if(b&B_){go=2;lb_sound(SE_BACK);}else if(b&(A_|X_)){go=1;lb_sound(SE_OK);}
        }
        if(dirty&&!go){dirty=0;painted(!k,^{bNow();});}
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    if(!under)atomic_store(&lbOpen,0);dirty=1;if(go!=1)return 0;*month=bM;*day=bD;return 1;
}
