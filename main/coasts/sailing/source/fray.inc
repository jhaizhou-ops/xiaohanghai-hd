// ---------- 海战 ----------
// 与海上同一套：顶上一条纸是两军对阵的名册（那里只有天，从来没有船），右下还是那只罗经，多画出舷炮打得到的扇面，
// 要紧的一句话写在底下的小纸条上，炮口对着的敌船自己牵一张签。坐标按 1920×1080，窗口更大时顶条居中、罗经靠右下。
static const CGFloat FT=36,FH=108,FM=58;static CGFloat FL=210,FC=62;       // 顶条的上沿、高；当中半宽、旗舰一格、僚舰一格
static SVHit frayHit[16],frayTool[8],frayNote,frayMenu[9];static int nFray,nFrayTool,nFrayNote,nFrayMenu;
// 每一件只说自己在中间那块 1920×1080 里的哪儿；贴哪条边、放大几倍、让开刘海，由 frayhud.inc 的 seatOf 一处换算。
static int tight_;static CGFloat roomW=1920,roomH=1080;static int finger_;void sv_frayRoom(int tight,int finger,double w,double h){tight_=tight;finger_=finger;roomW=w;roomH=h;}      // 手机上字要放大：右上角三件竖着排，展开的签排成两列；room、dial 是整个画布和罗经圆心，按设计单位，图解用
static CGFloat rollHalf=1e4;void sv_frayRoll(double half){rollHalf=half;}      // 顶条从当中往一边最多能伸多远。偏方的小屏上不够长，先收窄旗舰那一格，再收僚舰
static int menuRows(int home){return (home?7:8)-(display_here()?0:3);}static CGFloat menuTall(int rows){return 186+(tight_?76:66)*rows;}      // 设置页几行、多高。头三行只有电脑上有
CGRect sv_frayFrame(int k){
    switch(k){
    case SF_ROLL:return CGRectMake(310,0,1300,190);
    case SF_RANGE:return CGRectMake(904,40,112,66);
    case SF_GUST:return CGRectMake(958,108,32,32);
    case SF_NOTE:return CGRectMake(560,900,800,150);
    case SF_TAG:return CGRectMake(0,0,430,170);
    case SF_MATE:return CGRectMake(0,0,300,250);
    case SF_CLASH:return CGRectMake(0,0,240,130);
    case SF_SHEET:return CGRectMake(0,0,900,430);
    case SF_NEWS:return CGRectMake(410,160,1100,190);
    case SF_SAY:return CGRectMake(14,140,600,200);
    case SF_TOOLS:return CGRectMake(1480,0,440,450);
    case SF_DECK:case SF_BAND:case SF_YARD:return CGRectMake(1676,836,200,200);      // 右下，右手拇指够得着；切成自己调帆才有
    case SF_HOLD:return tight_?CGRectMake(1400,916,270,40):CGRectMake(1636,1034,280,40);      // 小屏上那一圈贴着屏幕底，头上又是右边那一竖排，写在它左边
    case SF_PLATE:return CGRectMake(0,0,roomW,roomH);
    default:{const CGFloat H=menuTall(menuRows(0))+80;return CGRectMake(635,520-H/2,650,H);}      // 设置页那张纸，四边各留 40 给落影。照行数最多的算：从前写死 630，多添一行就把上下切掉了
    }
}
int sv_frayHits(int page,const SVHit **out){                // 0 打着 1 设置页 2 赏景 3 图解；位置在设计框里，pick 是哪一件
    static SVHit show[32];int n=0;pthread_mutex_lock(&lbLock);
    #define TAKE(H,N,PART) for(int i=0;i<N;i++){show[n]=H[i];show[n++].pick=PART;}
    if(page==1)TAKE(frayMenu,nFrayMenu,SF_MENU)else if(!page){TAKE(frayTool,nFrayTool,SF_TOOLS)TAKE(frayHit,nFray,SF_ROLL)TAKE((&frayNote),nFrayNote,SF_NOTE)}
    #undef TAKE
    pthread_mutex_unlock(&lbLock);*out=show;return n;
}
#define GREEN HEX(0x23564c,1)
static void gauge(CGFloat x,CGFloat y,CGFloat w,CGFloat h,CGFloat v,Ink c){   // 刻进纸里的一道槽，剩多少填多少墨
    CGRect r=CGRectMake(x,y,w,h);box(r,h/2,HEX(0x6e441d,.30));CGContextSaveGState(cx);path(r,h/2);CGContextClip(cx);if(v>0){fill(c);CGContextFillRect(cx,CGRectMake(x,y,MAX(3,w*MIN(1,v)),h));fill(HEX(0xfff0c8,.16));CGContextFillRect(cx,CGRectMake(x,y,w*MIN(1,v),h*.4));}ink(HEX(0x2e1c10,.55),1.6);CGContextBeginPath(cx);CGContextMoveToPoint(cx,x,y+.4);CGContextAddLineToPoint(cx,x+w,y+.4);CGContextStrokePath(cx);CGContextRestoreGState(cx);rim(CGRectInset(r,-.6,-.6),h/2,HEX(0x3b2414,.55),.9);
}
static void portraitRaw(const SVFray *p,int foe,CGRect r){   // 旗舰一格坐着提督；没有名姓的演练和海怪就画船和怪
    CGFloat q=5;CGContextSaveGState(cx);path(r,q);CGContextClip(cx);ramp(r,HEX(0xd9bd86,1),HEX(0xa07a48,1),0);
    CGImageRef m=p->bust[foe]>=0?art(F(@"bust/%03d.webp",p->bust[foe])):NULL;if(m){CGFloat w=r.size.width*1.18,h=w*CGImageGetHeight(m)/CGImageGetWidth(m);mellow(m,CGRectMake(CGRectGetMidX(r)-w/2,r.origin.y+4,w,h),.10);}
    CGContextRestoreGState(cx);rim(CGRectInset(r,-1,-1),q+1,HEX(0x3b2414,.9),1.6);rim(CGRectInset(r,-4,-4),q+3,HEX(0x5b3a1e,.45),.9);
}
static void portraitOf(const SVFray *p,int foe,CGRect r){if(p->bust[foe]>=0&&!art(F(@"bust/%03d.webp",p->bust[foe]))){portraitRaw(p,foe,r);return;}stay(F(@"像%d",p->bust[foe]),r,16,^{portraitRaw(p,foe,r);});}
static void vesselRaw(const SVHull *h,CGRect r){             // 一格里的船：我方朝右、敌方朝左，都冲着中线
    CGImageRef m=hullFloat(h->hull);if(!m)return;int gone=h->fate;CGFloat k=MIN(r.size.width/CGImageGetWidth(m),r.size.height/CGImageGetHeight(m)),w=CGImageGetWidth(m)*k,t=CGImageGetHeight(m)*k;
    CGContextSaveGState(cx);CGContextTranslateCTM(cx,CGRectGetMidX(r),CGRectGetMaxY(r));if(!h->foe)CGContextScaleCTM(cx,-1,1);if(gone)CGContextSetAlpha(cx,.38);mellow(m,CGRectMake(-w/2,-t,w,t),gone?.6:.16);CGContextRestoreGState(cx);
}
static void vesselIn(const SVHull *h,CGRect r){if(!hullFloat(h->hull))return;stay(F(@"影%d %d %d",h->hull,h->foe,h->fate!=0),r,4,^{vesselRaw(h,r);});}
static void lozenge(CGFloat x,CGFloat y){CGPoint t[4]={{x,y-6},{x+6,y},{x,y+6},{x-6,y}};poly(t,4,RED);}   // 炮口正对着的那艘
// 敌方旗舰的徽记：海面上那枚红棱锥缩小了画在她提督的名字前头（海面上的见 main/prism.h）。x 正中、y 底面正中，h 多高
static void prismMark(CGFloat x,CGFloat y,CGFloat h){
    const CGFloat w=h*.50,d=h*.17,m=h*.10;const CGPoint L={x-w,y},R={x+w,y-d*.2},F={x+m,y+d},B={x-m,y-d*1.2},T={x+m*.2,y+h};
    CGPoint top[4]={L,B,R,F},left[3]={L,F,T},right[3]={F,R,T};poly(left,3,HEX(0xd8281a,1));poly(right,3,HEX(0x8e120d,1));poly(top,4,HEX(0xa81a12,1));
    CGContextSaveGState(cx);CGContextSetRGBStrokeColor(cx,.85,.64,.255,1);CGContextSetLineWidth(cx,h*.055);CGContextSetLineJoin(cx,kCGLineJoinRound);
    CGContextMoveToPoint(cx,L.x,L.y);for(int i=1;i<4;i++)CGContextAddLineToPoint(cx,top[i].x,top[i].y);CGContextClosePath(cx);CGContextMoveToPoint(cx,L.x,L.y);CGContextAddLineToPoint(cx,T.x,T.y);CGContextAddLineToPoint(cx,R.x,R.y);CGContextMoveToPoint(cx,F.x,F.y);CGContextAddLineToPoint(cx,T.x,T.y);CGContextStrokePath(cx);CGContextRestoreGState(cx);
}
static const char *FATE[4]={"","沉","俘","走"};
static int drawRoll_(const SVFray *p,SVHit *h){             // 顶条
    int n=0,many[2]={0,0};for(int i=0;i<p->n;i++)many[p->ship[i].foe]++;FL=MAX(many[0],many[1])<=3?300:210;FC=MIN(62,248./MAX(1,MAX(many[0],many[1])-1));      // 最宽就是四条僚舰那么宽；五条船来守港、再加一座炮台，格子收窄，不能伸到右边工具条底下
    {const int m=MAX(0,MAX(many[0],many[1])-1);const CGFloat room=rollHalf-FM-12;if(FL+FC*m>room)FL=MAX(210,room-FC*m);if(m&&FL+FC*m>room)FC=MAX(40,(room-FL)/m);}
    CGFloat c=960,wide[2]={FM+FL+FC*MAX(0,many[0]-1),FM+(p->beast?MAX(FL,MIN(300,rollHalf-FM-12)):FL)+FC*MAX(0,many[1]-1)};
    CGRect all=CGRectMake(c-wide[0]-12,FT,wide[0]+wide[1]+24,FH);folio(all);
    int seat[2]={0,0};
    for(int i=0;i<p->n;i++){
        const SVHull *v=&p->ship[i];int f=v->foe,s=f?1:-1;Ink tone=f?RED:GREEN;CGFloat full=MAX(1,v->cap),low=v->hp*3<v->cap;int aim=i==p->aim&&!v->fate;
        if(v->lead){
            CGFloat w=f&&p->beast?MAX(FL,MIN(300,rollHalf-FM-12)):FL;CGRect g=CGRectMake(f?c+FM:c-FM-w,FT+8,w,FH-16);
            CGFloat pw=62,px=f?CGRectGetMaxX(g)-pw-14:g.origin.x+14;CGRect face=CGRectMake(px,FT+18,pw,FH-37);
            if(p->bust[f]>=0)portraitOf(p,f,face);else if(!(f&&p->beast))vesselIn(v,CGRectMake(f?CGRectGetMaxX(g)-84:g.origin.x+8,FT+16,78,FH-34));
            CGFloat x=f?g.origin.x+12:CGRectGetMaxX(face)+16,x2=f?(p->beast?CGRectGetMaxX(g)-14:face.origin.x-16):CGRectGetMaxX(g)-12;
            if(f&&!p->beast&&p->bust[1]>=0&&!v->fate)prismMark(face.origin.x+3,FT+9,27);      // 压在头像角上，不挤名字
            fit(p->who[f][0]?@(p->who[f]):hullSaid(v->hull),x,FT+31,BRUSH,25,v->fate?SEPIA:INK,L_,x2-x-(v->fate?36:aim&&p->n>2?18:0));
            if(v->fate)text(f&&p->beast==2?@"降":@(FATE[v->fate]),x2,FT+33,BRUSH,30,RED,R_);
            gauge(x,FT+40,x2-x,9,v->hp/full,v->hurt?HEX(0xd8472f,1):tone);
            text(f&&p->beast==2?@"武装":@"耐久",x,FT+70,KAI,17,SEPIA,L_);text(F(@"%d",v->hp),x2,FT+71,NUM,21,v->hurt||low?RED:INK,R_);
            if(!(f&&p->beast)){text(@"水手",x,FT+91,KAI,17,SEPIA,L_);CGFloat u=x2-text(F(@"%d",v->men),x2,FT+92,NUM,21,v->men<v->need?RED:INK,R_);if(v->fell>0)text(F(@"−%d",v->fell),u-7,FT+91,NUM,16,RED,R_);}
            else text(F(@"/ %d",v->cap),x2,FT+92,NUM,17,SEPIA,R_);
            if(aim&&p->n>2)lozenge(x2-6,FT+22);
            continue;
        }
        int k=seat[f]++;CGFloat x=c+s*(FM+FL+FC*(k+.5));CGRect g=CGRectMake(x-FC/2+2,FT+8,FC-4,FH-16);        vesselIn(v,CGRectMake(x-(FC-10)/2,FT+17,FC-10,44));
        if(v->fate){text(@(FATE[v->fate]),x,FT+54,BRUSH,34,HEX(0xa3241a,.95),C_);}
        else{gauge(x-(FC-16)/2,FT+69,FC-16,7,v->hp/full,v->hurt?HEX(0xd8472f,1):tone);text(F(@"%d",v->hp),x,FT+94,NUM,18,v->hurt||low?RED:INK,C_);if(aim)lozenge(x,FT+13);}
    }
    for(int s=-1;s<2;s+=2)rule(c+s*(FM-3),FT+18,c+s*(FM-3),FT+FH-18,HEX(0x5b3a1e,.38),1);
    text(@"相距",c,FT+29,KAI,17,SEPIA,C_);text(@"风",c-13,FT+94,KAI,18,SEPIA,C_);      // 几米、风往哪吹时时在变，各自一小层（sv_range、sv_gust）
    h[n++]=press(all,0,"");return n;
}
CGImageRef sv_fray(const SVFray *p,double k){__block SVHit h[16];__block int n;SVHit *to=h;CGImageRef m=paint(sv_frayFrame(SF_ROLL),k,^{n=drawRoll_(p,to);});publish(frayHit,&nFray,h,n);return m;}

// 当中：离多远，够不着时朱字
CGImageRef sv_range(const SVRange *p,double k){return paint(sv_frayFrame(SF_RANGE),k,^{const CGFloat c=960;NSString *d=F(@"%d",p->dist);CGFloat w=widthOf(d,NUM,40)+4+widthOf(@"米",KAI,18),x=c-w/2;x+=text(d,x,FT+66,NUM,40,p->reach?RED:INK,L_)+4;text(@"米",x,FT+64,KAI,18,UMBER,L_);});}
// 箭头是风往画面哪边吹：画正的，由图层去转
CGImageRef sv_gust(double k){return paint(sv_frayFrame(SF_GUST),k,^{CGContextSaveGState(cx);CGContextTranslateCTM(cx,974,FT+88);CGPoint q[7]={{0,-12},{7,-2},{2,-3},{2,11},{-2,11},{-2,-3},{-7,-2}};poly(q,7,GREEN);CGContextRestoreGState(cx);});}

// 底下的小纸条：平常一句话，能做的事写成朱字、圈一道槽
static void drawOrder(const SVOrder *p){
    if(!p->text[0]&&!p->act[0]){publish(&frayNote,&nFrayNote,&frayNote,0);return;}
    NSString *s=@(p->text),*w=@(p->act);CGFloat z=25,a=s.length?widthOf(s,KAI,z):0,cap=w.length&&!byTouch()?widthOf(nm(ACT_OK),NUM,20)+10:0,b=w.length?28+cap+widthOf(w,BRUSH,33):0,gap=a&&b?24:0,W=a+b+gap+44,c=960;CGRect r=CGRectMake(c-W/2,964,W,58);folio(r);CGFloat x=r.origin.x+22,y=r.origin.y+38;
    if(a)text(s,x,y,KAI,z,p->bad?RED:INK,L_);
    if(b){CGRect g=CGRectMake(x+a+gap,r.origin.y+8,b,42);groove(g,hot(p->code));if(p->lit)box(CGRectInset(g,4,4),3,RED);const Ink ink=p->lit?HEX(0xfff4d8,1):RED;if(cap)text(nm(ACT_OK),g.origin.x+13,y-1,NUM,20,p->lit?ink:HEX(0x8a6030,1),L_);text(w,CGRectGetMidX(g)+cap/2,y+1,BRUSH,33,ink,C_);SVHit t=press(r,p->code,p->key);publish(&frayNote,&nFrayNote,&t,1);}else publish(&frayNote,&nFrayNote,&frayNote,0);
}
CGImageRef sv_order(const SVOrder *p,double k){return paint(sv_frayFrame(SF_NOTE),k,^{drawOrder(p);});}
CGImageRef sv_news(const SVNews *p,double k){return paint(sv_frayFrame(SF_NEWS),k,^{
    CGFloat c=960;Ink w=HEX(0xfff4d8,1);NSString *t=@(p->text);if(p->big){haloed(t,c,276,BRUSH,92,w,C_);haloed(@(p->sub),c,330,KAI,30,HEX(0xfff4d8,1),C_);return;}
    if(p->paper){const CGFloat s=34,wide=widthOf(t,BRUSH,s)+72;folio(CGRectMake(c-wide/2,166,wide,58));text(t,c,207,BRUSH,s,p->bad?INK:RED,C_);return;}
    CGFloat z=36;while(z>22&&widthOf(t,BRUSH,z)>1080)z-=1;haloed(t,c,206,BRUSH,z,p->bad?HEX(0xffb59a,1):w,C_);});}
// 有人说话：左上角一条羊皮纸，说话的人半身站在纸前头，名字在上，话在下。和城里的对话框一个样子，小一号；不挡中间的船，不用点，自己收
static void drawTalk(const SVTalk *p){
    const CGRect r=CGRectMake(24,226,580,104);folio(r);CGContextSaveGState(cx);path(CGRectInset(r,6,6),4);CGContextClip(cx);CGContextSetAlpha(cx,.45);{const CGFloat h=r.size.height+10,w=h*2544/530;image(art(@"say.webp"),CGRectMake(CGRectGetMaxX(r)-w-6,r.origin.y-5,w,h));}CGContextRestoreGState(cx);
    CGImageRef m=p->bust>=0?art(F(@"say/%03d.webp",p->bust)):NULL;CGFloat x=48;
    if(m){const CGFloat h=182,u=h/998;x=200;CGContextSaveGState(cx);CGContextClipToRect(cx,CGRectMake(0,130,196,CGRectGetMaxY(r)-7-130));lift(2,5,.5);image(m,CGRectMake(32-390*u,146-190*u,(768+780)*u,(998+280)*u));CGContextRestoreGState(cx);}      // 真半身图四周比立绘多出一圈，见 ui/logbook/say.h
    const CGFloat w=CGRectGetMaxX(r)-22-x;NSString *n=@(p->who),*t=@(p->text);CGFloat z=25;while(z>17&&widthOf(n,BRUSH,z)>w)z-=1;text(n,x,254,BRUSH,z,RED,L_);
    CGFloat s=24;while(s>20&&widthOf(t,KAI,s)>w)s-=1;if(widthOf(t,KAI,s)<=w){text(t,x,296,KAI,s,INK,L_);return;}      // 略缩一点放得下就一行，放不下才断，尽量断在标点后头，别把词拆开
    s=24;NSUInteger most=t.length,cut;while(most>1&&widthOf([t substringToIndex:most],KAI,s)>w)most--;NSString *const stop=@"，。！？…、；";for(cut=most;cut>1&&![stop containsString:[t substringWithRange:NSMakeRange(cut-1,1)]];cut--);
    if(cut<=1||widthOf([t substringFromIndex:cut],KAI,17)>w){cut=most;while(cut>1&&cut<t.length&&[stop containsString:[t substringWithRange:NSMakeRange(cut,1)]])cut--;}
    NSString *a=[t substringToIndex:cut],*b=[t substringFromIndex:cut];text(a,x,284,KAI,s,INK,L_);while(s>16&&widthOf(b,KAI,s)>w)s-=1;text(b,x,314,KAI,s,INK,L_);
}
CGImageRef sv_talk(const SVTalk *p,double k){return paint(sv_frayFrame(SF_SAY),k,^{drawTalk(p);});}
const char *sv_hullName(int hull){return hullSaid(hull).UTF8String;}

// 炮口对着的敌船牵一张签：线头在桅顶，签上是什么船、还剩多少
CGPoint sv_tagAt(const SVTag *p){return CGPointMake(p->flip?400:30,150);}
static void drawTag(const SVTag *p){
    CGPoint a=sv_tagAt(p);CGFloat s=p->flip?-1:1;NSString *t=@(p->name),*v=p->men>=0?F(@"耐久 %d　水手 %d",p->hp,p->men):F(p->men==-2?@"武装 %d":@"耐久 %d",p->hp);CGFloat w=MAX(widthOf(t,KAI,22),widthOf(v,KAI,19))+34;
    CGPoint b={a.x+s*(p->crowned?74:34),a.y-46};CGContextSaveGState(cx);lift(0,5,.9);rule(a.x,a.y,b.x,b.y,HEX(0xfff4d8,.95),1.6);box(CGRectMake(a.x-4,a.y-4,8,8),4,HEX(0xfff4d8,1));CGContextRestoreGState(cx);
    CGRect r=CGRectMake(s>0?b.x:b.x-w,b.y-64,w,66);folio(r);CGFloat x=r.origin.x+17;text(t,x,r.origin.y+28,KAI,22,INK,L_);text(v,x,r.origin.y+54,KAI,19,p->hurt?RED:UMBER,L_);
}
CGImageRef sv_tag(const SVTag *p,double k){return paint(sv_frayFrame(SF_TAG),k,^{drawTag(p);});}

// 僚舰：桅顶一张小签写它照什么打；点中了展开成一张大的，当前那一样圈着槽
static NSString *const WAY[4]={@"侧舷对射",@"直冲接舷",@"",@"打了就退"},*const PICKS[3]={@"旗舰",@"最弱的",@"最近的"};
static NSString *mateWord(const SVMate *p,NSString **t){
    *t=p->kind==0&&p->way>=0?[@"打" stringByAppendingString:PICKS[p->prey]]:nil;
    return p->kind==1?@"驶往那里":p->kind==2?@"炮击":p->kind==3?@"接舷":p->kind==4?@"想逃　不听令":p->way<0?@"跟随旗舰":WAY[p->way];
}
CGPoint sv_mateAt(const SVMate *p){return CGPointMake(150,238);}
CGRect sv_mateBox(const SVMate *p){NSString *t,*s=mateWord(p,&t);CGFloat w=MAX(widthOf(s,KAI,21),t?widthOf(t,KAI,17):0)+26,h=t?56:36;return CGRectMake(150-w/2,212-h-p->rise*50,w,h);}
static void stem(CGPoint a,CGPoint b){CGContextSaveGState(cx);lift(0,5,.9);rule(a.x,a.y,b.x,b.y,HEX(0xfff4d8,.95),1.6);box(CGRectMake(a.x-3.5,a.y-3.5,7,7),3.5,HEX(0xfff4d8,1));CGContextRestoreGState(cx);}
CGImageRef sv_mate(const SVMate *p,double k){return paint(sv_frayFrame(SF_MATE),k,^{
    NSString *t,*s=mateWord(p,&t);CGRect r=sv_mateBox(p);CGPoint a=sv_mateAt(p);stem(a,CGPointMake(a.x,CGRectGetMaxY(r)));folio(r);if(p->picked){box(CGRectInset(r,4,4),3,GREEN);rim(CGRectInset(r,4,4),3,HEX(0xfff0c8,.7),1.4);}
    text(s,a.x,r.origin.y+25,KAI,21,p->picked?HEX(0xfff4d8,1):p->kind==4||p->kind==3||(p->kind==0&&p->way==1)?RED:INK,C_);if(t)text(t,a.x,r.origin.y+47,KAI,17,p->picked?HEX(0xf0dfb6,1):UMBER,C_);});}
CGPoint sv_sheetAt(const SVSheet *p){return CGPointMake(p->flip?870:30,(p->over?(tight_||finger_)?410:330:20)-p->fall);}
CGRect sv_sheetBox(const SVSheet *p){NSString *v=F(@"耐久 %d　水手 %d",p->hp,p->men);CGFloat own=MAX(widthOf(@(p->name),KAI,23),widthOf(v,KAI,18)),w=MAX(p->pick?258:p->way>=0?330:196,own+40+(p->fleet?(tight_||finger_)?144:128:0)),h=p->pick?(tight_||finger_)?160:134:(tight_||finger_)?p->way>=0?346:240:274;if((tight_||finger_)&&!p->pick)w=MAX(w,p->way>=0?396:392);return CGRectMake(p->flip?836-w:64,p->over?((tight_||finger_)?364:284)-h:66,w,h);}
// 全队照此：名字右边本来空着的那一角。编号 0x140，键盘 8，手柄 Y
static CGRect fleetBox(const SVSheet *p){const CGRect r=sv_sheetBox(p);const BOOL big=tight_||finger_;const CGFloat w=big?136:120;return CGRectMake(CGRectGetMaxX(r)-14-w,r.origin.y+(big?9:14),w,big?56:44);}
int sv_sheetHits(const SVSheet *p,SVHit *h){
    CGRect r=sv_sheetBox(p);CGFloat x=CGRectGetMidX(r)-(p->pick?113:p->way>=0?149:82),y=r.origin.y+75;int n=0;
    if(p->fleet==1)h[n++]=press(fleetBox(p),0x140,"");
    if(p->pick){for(int i=0;i<2;i++)h[n++]=press(CGRectMake(x+i*116,y,110,(tight_||finger_)?74:46),0x130+i,"");return n;}
    static const int W[4]={-1,0,1,3};
    if((tight_||finger_)){                                             // 手机：打法两列，先打谁横着排，每一处都够一根手指
        x=CGRectGetMidX(r)-178;for(int i=0;i<4;i++)h[n++]=press(CGRectMake(x+(i&1)*180,y+(i>>1)*78,176,74),0x111+W[i],"");
        if(p->way>=0)for(int i=0;i<3;i++)h[n++]=press(CGRectMake(x+i*120,y+188,116,74),0x120+i,"");return n;
    }for(int i=0;i<4;i++)h[n++]=press(CGRectMake(x,y+i*48,164,44),0x111+W[i],"");
    if(p->way>=0)for(int i=0;i<3;i++)h[n++]=press(CGRectMake(x+182,y+48+i*48,116,44),0x120+i,"");
    return n;
}
static void drawChoice(const SVSheet *p){
    CGRect r=sv_sheetBox(p);CGPoint a=sv_sheetAt(p);if(p->pick!=3)stem(a,CGPointMake(p->flip?CGRectGetMaxX(r)-1:r.origin.x+1,MIN(MAX(a.y,r.origin.y+12),CGRectGetMaxY(r)-12)));folio(r);CGFloat x=r.origin.x+20,x2=CGRectGetMaxX(r)-20;
    text(@(p->name),x,r.origin.y+34,KAI,23,INK,L_);text(p->men>=0?F(@"耐久 %d　水手 %d",p->hp,p->men):F(@"耐久 %d",p->hp),x,r.origin.y+58,KAI,18,UMBER,L_);
    rule(x,r.origin.y+69,x2,r.origin.y+69,HEX(0x5b3a1e,.35),1);
    if(p->fleet){const CGRect g=fleetBox(p);const BOOL done=p->fleet==2;if(!done)groove(g,hot(0x140));NSString *const by=hand_now()==HAND_KEYS?@"8":padded()?nm(ACT_SIDE):@"";const BOOL key=!done&&by.length;if(key)text(by,g.origin.x+8,CGRectGetMidY(g)+6,NUM,15,HEX(0x7a5937,.8),L_);text(done?@"全队已照此":@"全队照此",CGRectGetMidX(g)+(key?6:0),CGRectGetMidY(g)+8,KAI,(tight_||finger_)?24:22,done?UMBER:RED,C_);}
    SVHit h[8];int n=sv_sheetHits(p,h);
    for(int i=0;i<n;i++){
        const int c=h[i].code,at=i-(p->fleet==1),way=c<0x120;if(c==0x140)continue;const int now=p->pick?c-0x130==p->way:way?c-0x111==p->way:c-0x120==p->prey;NSString *s=p->pick?(c==0x130?@"炮击":@"接舷"):way?(c==0x110?@"跟随旗舰":WAY[c-0x111]):PICKS[c-0x120];CGRect g=h[i].r;
        if(now)groove(CGRectInset(g,0,2),0);if(hand_now()==HAND_KEYS)text(F(@"%d",at+1),g.origin.x+9,CGRectGetMidY(g)+6,NUM,15,HEX(0x7a5937,.8),L_);text(s,CGRectGetMidX(g),CGRectGetMidY(g)+9,now?BRUSH:KAI,now?29:23,now||hot(c)?RED:UMBER,C_);
        if(p->pick>1&&!now&&padded())text(nm(ACT_MAIN),g.origin.x+7,CGRectGetMidY(g)+6,NUM,15,HEX(0x7a5937,.8),L_);
    }
    if(!p->pick&&p->way>=0&&(tight_||finger_))text(@"先打谁",CGRectGetMidX(r),r.origin.y+256,KAI,18,SEPIA,C_);
    else if(!p->pick&&p->way>=0){CGFloat m=CGRectGetMidX(r)+24;rule(m,r.origin.y+82,m,CGRectGetMaxY(r)-16,HEX(0x5b3a1e,.35),1);text(@"先打谁",CGRectGetMidX(h[4+(p->fleet==1)].r),r.origin.y+104,KAI,18,SEPIA,C_);}
}
CGImageRef sv_sheet(const SVSheet *p,double k){return paint(sv_frayFrame(SF_SHEET),k,^{drawChoice(p);});}

// 自己调帆：和航行罗盘当中那一圈是同一件东西，只留船、帆和绿的一段，不要罗盘。三层叠着，船头朝哪儿就转到哪儿
CGImageRef sv_frayTrim(int part,const SVTrim *t,int hull,float set,double k){return paint(sv_frayFrame(part),k,^{if(part==SF_HOLD){CGContextTranslateCTM(cx,(tight_?1535:1776)-CX,(tight_?943:1062)-(CY+CR+31));drawHold();return;}CGContextTranslateCTM(cx,1776-CX,936-CY);
    if(part==SF_DECK){const CGFloat R=94;CGContextSaveGState(cx);path(CGRectMake(CX-R,CY-R,2*R,2*R),R);CGContextClip(cx);fill(HEX(0x1c0f08,.34));CGContextFillRect(cx,CGRectMake(CX-R,CY-R,2*R,2*R));CGContextRestoreGState(cx);drawShip(hull);}
    else if(part==SF_BAND)drawBand(t);else drawSail(set,t);});}
static int drawFrayTools(const SVTools *p,SVHit *h){       // 四件：暂停、视角、赏景、设置；大小、间距与海上那几件一样。停着时往下走的按钮在底下的小纸条上，这里不再摆一个
    int n=0;const int skip=p->held&&!p->log;const bool deck=p->held&&p->log;      // log：停着时第一格换成甲板，换人用
    const CGFloat len=350-82*skip;CGRect r=tight_?CGRectMake(1768,36,108,20+92*(4-skip)):CGRectMake(1526+82*skip,36,len,108);folio(r);NSString *const S[4]={deck?@"甲板":@"暂停",p->fixed?@"自由":@"跟随",@"赏景",@"设置"};NSString *const A[4]={deck?@"wheel":@"pause",@"view",@"scene",@"set"};const unsigned short C[4]={(unsigned short)(deck?0x103:35),8,4,0x101};const char *const K[4]={deck?"u":"p","c","h","s"};
    for(int i=skip;i<4;i++){
        CGRect g=tight_?CGRectMake(1785,50+(i-skip)*92,74,84):CGRectMake(1541+i*82,r.origin.y+12,74,84);int at=hot(C[i]);groove(g,at);h[n++]=press(g,C[i],K[i]);const CGFloat z=!i?50:58;
        inside(art(F(@"sea/%@.png",A[i])),CGRectMake(CGRectGetMidX(g)-z/2,g.origin.y+33-z/2,z,z));text(S[i],CGRectGetMidX(g),g.origin.y+76,KAI,18,at||(i==1&&p->fixed)?RED:UMBER,C_);
        static const int PADS[4]={ACT_PAUSE,ACT_LOCK,ACT_VIEW,ACT_SET};NSString *const pad=!i&&deck?@"↓":nm(PADS[i]);if(padded()&&tight_)text(pad,i==3?CGRectGetMaxX(g)-8:g.origin.x+8,g.origin.y+21,KAI,18,RED,i==3?R_:L_);else if(padded())haloed(pad,CGRectGetMidX(g),r.origin.y+r.size.height+26,KAI,18,HEX(0xf0dfb6,1),C_);      // 手柄上是哪个钮，和航行一样写在底下；小屏竖着排，写在格子角上（写在纸的左边会被顶条压住）
    }
    h[n++]=press(r,0,"");return n;
}
CGImageRef sv_frayTools(const SVTools *t,double k){__block SVHit h[6];__block int n;SVHit *to=h;CGImageRef m=paint(sv_frayFrame(SF_TOOLS),k,^{n=drawFrayTools(t,to);});publish(frayTool,&nFrayTool,h,n);return m;}

static int drawFrayMenu(const SVFight *p,SVHit *h){
    const int from=display_here()?0:3,rows=menuRows(p->home);
    int n=0;CGFloat W=570,H=menuTall(rows),X=960,x=X-251,x2=X+251;CGRect r=CGRectMake(X-W/2,520-H/2,W,H);folio(r);rim(CGRectInset(r,13,13),0,HEX(0x5b3a1e,.42),1);
    CGFloat y=r.origin.y;text(@"设置",X,y+76,BRUSH,54,INK,C_);flourish(X,y+104,x2-x,HEX(0x5b3a1e,.8));y+=120;
    struct{NSString *s,*t;const char *key;unsigned short c;}T[8]={{@"全屏显示",p->full?@"现在是全屏":@"现在是窗口","1",18},{@"画质",@(p->look),"2",19},{@"拖动转头",p->drag<0?@"往哪边拖看哪边":@"画面跟着手走","-",27},{@"战场声音",p->loud?@"开着":@"已静音","3",20},{@"调帆",p->trim?@"自己转帆":@"归水手管","4",21},{@"少晃",p->steady?@"镜头放稳了":@"关着，头晕就打开","5",23},{@"翻开图解",@"怎么打","6",22},{@"重新开战",@"从头打起","7",26}};
    for(int i=from;i<from+rows;i++,y+=tight_?76:66){entry(CGRectMake(x,y,x2-x,56),T[i].s,T[i].t,hand_now()==HAND_KEYS?T[i].key:"",hot(T[i].c));h[n++]=press(CGRectMake(x-9,y+2,x2-x+21,52),T[i].c,T[i].key);}
    text(byTouch()?@"点别处合上":F(@"点别处或按 ⟦%@⟧ 合上",nm(padded()?ACT_BACK:ACT_SET)),X,CGRectGetMaxY(r)-34,KAI,20,SEPIA,C_);h[n++]=press(r,0,"");return n;
}
CGImageRef sv_frayMenu(const SVFight *m,double k){__block SVHit h[9];__block int n;SVHit *to=h;CGImageRef i=paint(sv_frayFrame(SF_MENU),k,^{n=drawFrayMenu(m,to);});publish(frayMenu,&nFrayMenu,h,n);return i;}
CGImageRef sv_frayPlate(const SVPlan *p,double k){return paint(sv_frayFrame(SF_PLATE),k,^{
    const CGFloat W=roomW,H=roomH;const int west=p->at[0].x<=p->at[1].x;             // 哪艘在左，字就写在它左边，两条线不相交
    for(int i=0;i<2;i++){int l=i?!west:west;CGPoint a=p->at[i],b={l?MAX(470,a.x-150):MIN(W-(tight_?760:480),a.x+150),MAX(H*.23,a.y-120)};
        callout(a,b,i?@"船舷对着敌船　炮自己会打":@"点敌船选接舷　贴上去就是白刃战",i?@"越近威力越大":@"驶出战场　就是脱离",l?R_:L_);}
    if(finger_&&byTouch()){const CGFloat z=250,x=W*.07,y=H*.80-z/2;CGContextSaveGState(cx);CGContextSetAlpha(cx,.8);image(art(@"sea/wheel.png"),CGRectMake(x,y,z,z));CGContextRestoreGState(cx);      // 和航行的图解一个说法
        haloed(@"左手按住推　掌舵",x+z+26,y+z*.5,BRUSH,33,HEX(0xfff4d8,1),L_);haloed(@"推得越多转得越快，松手就不转了",x+z+26,y+z*.5+32,KAI,20,HEX(0xf0dfb6,1),L_);haloed(@"点铁锚停船，停着也能原地转",x+z+26,y+z*.5+60,KAI,20,HEX(0xf0dfb6,1),L_);}
    else callout(CGPointMake(W*.245,H*(tight_?.67:.787)),CGPointMake(W*.21,H*(tight_?.70:.833)),padded()?F(@"⟦%@⟧　推得越多转得越快",nm(ACT_STEER)):@"点海面　船往那里去",F(padded()?@"%@　停船、开船":@"⟦← →⟧ 转舵　　⟦↑ ↓⟧ 加帆、减帆　　⟦%@⟧ 停船、开船",nm(ACT_MOOR)),C_);
    haloed(@"船边的弧线是炮打得到的地方",W*.80,H*.74,BRUSH,33,HEX(0xfff4d8,1),C_);haloed(@"变红就是对上了",W*.80,H*.74+32,KAI,20,HEX(0xf0dfb6,1),C_);
    if(!byTouch())haloed(padded()?F(@"暂停时　⟦← →⟧ 选僚舰　　⟦↑ ↓⟧ 换打法，或选打哪条敌船　　⟦%@⟧ 先打谁，炮击还是接舷　　⟦%@⟧ 全队照此",nm(ACT_MAIN),nm(ACT_SIDE)):@"暂停时　⟦← →⟧ 选僚舰　　⟦↑ ↓⟧ 换打法，或选打哪条敌船　　⟦X⟧ 先打谁，炮击还是接舷　　数字键照签上写的　　按住右键拖也能转头",W/2,H-78,KAI,22,HEX(0xf0dfb6,1),C_);
    haloed(byTouch()?@"海面上左右拖　转头看　　上下拖、两指开合　拉近推远　　点别处合上":padded()?F(@"⟦%@⟧ 转头、拉近推远　　⟦%@⟧ 暂停　　⟦%@⟧ 视角　　⟦%@⟧ 自己调帆　　⟦%@⟧ 赏景　　⟦%@⟧ 设置　　⟦%@⟧ 合上",nm(ACT_LOOK),nm(ACT_PAUSE),nm(ACT_LOCK),nm(ACT_TRIM),nm(ACT_VIEW),nm(ACT_SET),nm(ACT_BACK)):@"左右拖、⟦[ ]⟧ 转头　上下拖、滚轮、⟦- =⟧ 推远拉近　⟦空格⟧ 暂停　⟦C⟧ 视角　⟦T⟧ 自己调帆　⟦Q E⟧ 转帆　⟦H⟧ 赏景　⟦M⟧ 静音　⟦Esc⟧ 设置　⟦W A S D⟧ 和方向键一样",W/2,H-36,KAI,22,HEX(0xf0dfb6,1),C_);
});}
#include "verdict.inc"

// 接舷混战：两船当中挂一枚旧铜章，两把弯刀在图层里自己磕；底下一条纸，左边我方、右边敌方还剩多少人，人多的那边字大
CGImageRef sv_clash(const SVClash *p,double k){return paint(sv_frayFrame(SF_CLASH),k,^{
    CGPoint o={120,42};CGContextSaveGState(cx);lift(0,4,.75);box(CGRectMake(o.x-37,o.y-37,74,74),37,HEX(0x6b4a22,1));CGContextRestoreGState(cx);
    box(CGRectMake(o.x-34,o.y-34,68,68),34,HEX(0xc79a52,1));box(CGRectMake(o.x-29,o.y-29,58,58),29,HEX(0x4a1f16,1));rim(CGRectMake(o.x-29,o.y-29,58,58),29,HEX(0x2c1009,.8),1.6);rim(CGRectMake(o.x-36,o.y-36,72,72),36,HEX(0xffe6ae,.55),1.2);
    CGRect r=CGRectMake(48,84,144,40);folio(r);const BOOL up=p->ours>=p->theirs;rule(120,90,120,118,HEX(0x6e441d,.45),1.2);
    text(F(@"%d",p->ours),84,up?114:112,KAI,up?27:21,GREEN,C_);text(F(@"%d",p->theirs),156,up?112:114,KAI,up?21:27,RED,C_);});}
CGImageRef sv_sabre(double k){return paint(CGRectMake(0,0,60,96),k,^{
    CGContextSaveGState(cx);lift(0,2,.8);CGContextBeginPath(cx);CGContextMoveToPoint(cx,28,74);CGContextAddCurveToPoint(cx,27,50,25,30,14,6);CGContextAddCurveToPoint(cx,30,26,35,50,33.5,74);CGContextClosePath(cx);fill(HEX(0xe9e2d0,1));CGContextFillPath(cx);CGContextRestoreGState(cx);
    CGContextBeginPath(cx);CGContextMoveToPoint(cx,30,72);CGContextAddCurveToPoint(cx,29.5,50,28,31,17,10);CGContextSetStrokeColorWithColor(cx,(__bridge CGColorRef)(id)CFBridgingRelease(CGColorCreateSRGB(.42,.38,.31,.8)));CGContextSetLineWidth(cx,1.1);CGContextStrokePath(cx);
    box(CGRectMake(21,73,20,4.5),2.2,HEX(0xd9aa57,1));box(CGRectMake(28,77,5.5,13),2.4,HEX(0x3a2314,1));box(CGRectMake(27,89,7.5,5),2.5,HEX(0xd9aa57,1));});}
