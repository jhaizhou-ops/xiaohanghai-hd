// 标题选单那一排毛笔字：写在船下面的海面上，没有面板。海面上的活标题（instruments.m）和单独在城里试玩的标题（title.h）都用它画。
// box 收下每一项能点的那块；pad 是手柄键钮，触屏不画
typedef struct{const char *text;int id,on;}TitleItem;
enum{TITLE_LOOK=90,TITLE_FULL,TITLE_FINE,TITLE_BACK,TITLE_AGAIN,TITLE_LOGS,TITLE_PACK,TITLE_FRESH,TITLE_SITE,TITLE_BAIDU,TITLE_QUARK,TITLE_FOLD,TITLE_ASKED};      // 0 载入 1 开始是原程序的编号；画质、日志、存档这三个小钮在右上角（作者 2026-12-26）
static int titleSide(int id){return id==TITLE_LOOK||id==TITLE_LOGS||id==TITLE_PACK||id==TITLE_FRESH||id==TITLE_ASKED;}      // FRESH：“有新版”，收起来以后留下的小钮
static int titleCard(int id){return id>=TITLE_SITE&&id<=TITLE_FOLD;}      // “有新版了”那张纸上的四个钮：三个去处、收起来
// 右上角那几个小钮，电脑上靠右排成一行，手机上排不下（会压住 logo），竖着排；底下小字是刚办的那件事怎么样了，room 是它左边最多伸出去多远，长了折行，别压住 logo
static void titleNook(const TitleItem *t,int n,int at,const char *note,int stack,CGFloat room,CGFloat right,CGFloat top,CGFloat u,CGFloat tall,CGRect *to){
    CGFloat x=right,y=top;const CGFloat z=30*u,h=MAX(58*u,tall),gap=14*u;
    for(int j=0;j<n;j++){const int i=stack?j:n-1-j;
        to[i]=CGRectZero;if(!titleSide(t[i].id))continue;const int on=i==at;NSString *s=@(t[i].text);const CGFloat w=widthOf(s,KAI,z)+44*u;x-=w;const CGRect r=CGRectMake(x,y+(h-58*u)/2,w,58*u);
        CGContextSaveGState(cx);lift(2,10,.45);box(r,8*u,HEX(0x1a120b,on?.62:.42));CGContextRestoreGState(cx);rim(r,8*u,on?HEX(0xffdf8e,.95):HEX(0xf0dfb6,.55),on?2:1.2);text(s,CGRectGetMidX(r),CGRectGetMidY(r)+z*.35,KAI,z,on?HEX(0xffdf8e,1):HEX(0xfff6e2,1),C_);
        to[i]=CGRectMake(x-gap/2,y,w+gap,h);if(stack)x=right,y+=MAX(h,72*u);else x-=gap;
    }
    if(!note||!*note)return;NSString *s=@(note);const CGFloat size=legible(26*u);CGFloat low=(stack?y:top+h)+12*u+size;
    NSAttributedString *a=[[NSAttributedString alloc]initWithString:s attributes:@{(id)kCTFontAttributeName:(__bridge id)face(KAI,size)}];CTTypesetterRef k=CTTypesetterCreateWithAttributedString((__bridge CFAttributedStringRef)a);
    CGContextSaveGState(cx);lift(2,10,.95);for(CFIndex i=0,m;i<(CFIndex)s.length;i+=m,low+=size*1.3){m=MAX(1,CTTypesetterSuggestLineBreak(k,i,MAX(room,size*5)));NSString *l=[[s substringWithRange:NSMakeRange(i,m)] stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];for(int j=0;j<2;j++)text(l,right,low,KAI,size,HEX(0xfff6e2,1),R_);}
    CGContextRestoreGState(cx);CFRelease(k);
}
static void titleBar(const TitleItem *t,int n,int at,CGFloat W0,CGFloat mid,CGFloat u,CGFloat gap,CGFloat tall,CGFloat left,CGFloat right,int pad,CGRect *box){
    static int told=-1;if(told<0)told=getenv("ROW_LOG")!=NULL;if(told){{fprintf(stderr,"ROWS 标题\t%d",at);for(int i=0;i<n;i++)fprintf(stderr,"\t4:%d:0:0:%s%s",i,t[i].text,t[i].on?"":"/灰着");fputc('\n',stderr);}}      // 走查照名字找，见 rows.h
    CGFloat W=-gap,w[12],z[12];n=MIN(n,12);
    for(int i=0;i<n;i++){if(titleSide(t[i].id)||titleCard(t[i].id)){box[i]=CGRectZero;continue;}z[i]=(t[i].id<2?72:46)*u;w[i]=MAX(widthOf(@(t[i].text),BRUSH,z[i]),88);W+=w[i]+gap;}   // 载入和开始写大，「画面」点开的那几样写小
    const CGFloat k=MIN(1,(W0-left-right-80)/W);CGFloat x=(W0+left-right)/2-W*k/2;
    for(int i=0;i<n;i++){
        if(titleSide(t[i].id)||titleCard(t[i].id))continue;const int on=i==at,ok=t[i].on;const CGFloat a=w[i]*k,q=z[i]*k,y=mid+q*.34;
        CGContextSaveGState(cx);lift(2,on?16:12,ok?.95:.35);const Ink c=!ok?HEX(0xeaf1f4,.62):on?HEX(0xffdf8e,1):HEX(0xfff6e2,1);for(int j=0;j<1+ok;j++)text(@(t[i].text),x+a/2,y,BRUSH,q,c,C_);
        CGContextRestoreGState(cx);if(on&&pad)knob(@"A",x-30,mid);
        box[i]=ok?CGRectMake(x-gap*k*.4,mid-tall/2,a+gap*k*.8,tall):CGRectZero;x+=a+gap*k;
    }
}
