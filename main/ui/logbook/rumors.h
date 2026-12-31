// 航海日志第五页「传闻」：左边海图上晕出那片海，右边照抄听来的原话。正在凑的古老地图排第一张。
static int rmCount(void){return lbRumors.n+(lbRumors.map>=0);}
static LBRumor *rmAt(int i){i-=lbRumors.map>=0;return i<0||i>=lbRumors.n?NULL:&lbRumors.list[i];}   // 空＝古老地图那张
static CGPoint rmC;static double rmU;
static CGPoint rmOn(double x,double y){return CGPointMake(586+(x-rmC.x)/rmU,548+(y-rmC.y)/rmU);}
static void rmChart(double x,double y,double u){             // 同一套海图，对准 (x,y)，每像素 u 单位
    rmU=u;rmC.x=MAX(HT_X0+586*u,MIN(HT_X0+HT_W*HTU-600*u,x));rmC.y=MAX(HT_Y0+548*u,MIN(HT_Y0+HT_H*HTU-532*u,y));const CGRect see=whole();
    CGPoint o=htFar(rmC.x,rmC.y);CGFloat k=HTF/u;
    const CGFloat X=MAX(CGRectGetMaxX(see)-CGRectGetMaxX(CHART)*k,MIN(see.origin.x-CHART.origin.x*k,586-o.x*k)),Y=MAX(CGRectGetMaxY(see)-CGRectGetMaxY(CHART)*k,MIN(see.origin.y-CHART.origin.y*k,548-o.y*k));put(k,X,Y);chartSheet(7);unpin();   // 整张世界海图垫底，近景图没画到的地方也是真的海和陆地
    if(u<=11){double w=1024*HTU/u;CGPoint a=rmOn(HT_X0,HT_Y0);for(int j=0;j*1024<HT_H;j++)for(int i=0;i*1024<HT_W;i++){CGRect r=CGRectMake(a.x+i*w,a.y+j*w,w,w);if(!CGRectIntersectsRect(r,see))continue;
        CGImageRef m=art(F(@"hunt/near/%d%02d.webp",j,i));if(m)image(m,CGRectMake(r.origin.x,r.origin.y,CGImageGetWidth(m)*HTU/u+.6,CGImageGetHeight(m)*HTU/u+.6));}}
}
static void rmWash(CGPoint c,CGFloat a,CGFloat b){           // 水彩晕开：外面压暗，里面染一层暖色，边缘不成线
    CGContextSaveGState(cx);CGContextBeginTransparencyLayer(cx,NULL);wash(HEX(0x2a170a,.42));CGContextSetBlendMode(cx,kCGBlendModeDestinationOut);
    CGContextTranslateCTM(cx,c.x,c.y);CGContextScaleCTM(cx,1,b/a);hrGlow(CGPointZero,a*.45,a*1.25,HEX(0x000000,1),HEX(0x000000,0));CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);
    CGContextSaveGState(cx);CGContextSetBlendMode(cx,kCGBlendModeMultiply);CGContextTranslateCTM(cx,c.x,c.y);CGContextScaleCTM(cx,1,b/a);hrGlow(CGPointZero,a*.1,a*1.05,HEX(0xd9753a,.42),HEX(0xd9753a,0));CGContextRestoreGState(cx);
}
static void rmSketch(int id,CGRect in){                      // 没见过的东西：只有一个墨影
    CGImageRef m=art(F(@"real/item/%03d.webp",id));if(!m)return;in=YS(in);CGRect r=footed(m,CGRectGetMidX(in),CGRectGetMaxY(in),in.size.width,in.size.height);CGContextSaveGState(cx);CGContextTranslateCTM(cx,r.origin.x,CGRectGetMaxY(r));CGContextScaleCTM(cx,1,-1);CGRect z=CGRectMake(0,0,r.size.width,r.size.height);CGContextClipToMask(cx,z,m);
    CGContextSetAlpha(cx,.5);CGContextDrawImage(cx,z,m);CGContextSetAlpha(cx,1);CGContextSetBlendMode(cx,kCGBlendModeColor);fill(HEX(0x7a5230,1));CGContextFillRect(cx,z);CGContextSetBlendMode(cx,kCGBlendModeNormal);fill(HEX(0x4a2c16,.62));CGContextFillRect(cx,z);CGContextRestoreGState(cx);
}
static int rmPlate(int item){                               // 拿这张图去对海岸；返回 0：它眼下不指什么地方
    static LBOldMap m;if(!lb_plate(item,&m))return 0;int on=atomic_load(&lbOpen);NSString *old=toast;toast=nil;lb_sound(SE_OK);if(huntCoast(&m)&&!m.found)lb_plated(m.item);toast=old;atomic_store(&lbOpen,on);lb_rumors();dirty=1;return 1;
}
static CGImageRef rmSheet(int id,double x,double y){float u;NSString *n=plateMake(id,x,y,&u);return n?plArt([n stringByAppendingString:@"s"]):NULL;}
static void rmTop(void){ramp(across(whole().origin.y,170*Z),HEX(0x1c0e05,.80),HEX(0x1c0e05,0),0);}   // 页名压在海图上，要有深底
static void drawRumors(void){
    int n=rmCount(),at=sel[RUMORS];if(!n){onStage(586,paperLeft(PG));rmChart(20000,8000,HTF);rmWash(CGPointMake(-4000,0),10,10);rmTop();offStage();onPaper(PG);vellum9(PG);text(@"还没听到什么传闻",(PA+PB)/2,520,BRUSH,44,INK,C_);text(@"酒馆、旅馆、公会里，常有人说起宝物",(PA+PB)/2,572,KAI,23,SEPIA,C_);offPaper();return;}
    onStage(586,paperLeft(PG));LBRumor *q=rmAt(at);CGFloat x=PA,x2=PB,m=(x+x2)/2;
    if(q){
        const double *r=q->rect;double w=r[2]-r[0],h=r[3]-r[1];if(q->found){rmChart(q->x,q->y,6);CGPoint c=rmOn(q->x,q->y);rmWash(c,300,230);bloom(c.x,c.y,150,.4);image(art(@"hunt/cross.webp"),CGRectMake(c.x-44,c.y-44,88,88));}
        else if(w>0){rmChart((r[0]+r[2])/2,(r[1]+r[3])/2,MAX(5.,MAX(w/900,h/720)*1.12));CGPoint a=rmOn(r[0],r[1]),b=rmOn(r[2],r[3]),c=CGPointMake((a.x+b.x)/2,(a.y+b.y)/2);rmWash(c,(b.x-a.x)*.52,(b.y-a.y)*.54);
            CGContextSaveGState(cx);lift(0,12,.8);spaced(zh(q->areaName),c.x,c.y+16,56,14,HEX(0xfff1cd,1));CGContextRestoreGState(cx);}
        else rmChart(20000,8000,HTF);
        rmTop();offStage();onPaper(PG);vellum9(PG);CGContextSaveGState(cx);CGContextClipToRect(cx,YR(CGRectInset(PG,8,8)));hrGlow(CGPointMake(m,YY(276)),20,230,HEX(0xfff8dc,.9),HEX(0xfff8dc,0));CGContextRestoreGState(cx);rmSketch(q->item,q->plate?CGRectMake(m-274,160,250,210):CGRectMake(m-130,150,260,230));if(q->plate){CGContextSaveGState(cx);lift(4,12,.5);image(rmSheet(q->plate,q->x,q->y),CGRectMake(m-2,132,225,270));CGContextRestoreGState(cx);}if(n>1)of(at,n);
        fit(zh(q->name),m,446,BRUSH,50,INK,C_,560);text(w>0?F(@"%@　藏在%@",zh(q->kindName),zh(q->areaName)):zh(q->kindName),m,484,KAI,22,SEPIA,C_);if(q->plate){head(q->found?@"藏着的地方":@"地图在手",x,800,x2);para(q->found?geo(q->x,q->y):@"图上只有一段海岸和一个红叉。拿它去和海图比一比，海岸对上了，就知道宝物在哪。",x,822,x2-x,120,23,35,INK);}
        head(@"听来的话",x,540,x2);CGFloat y=562;
        for(int k=q->n-1,a;k>=0&&!(q->plate&&y>620);k=a-1){__typeof__(q->said[0]) *s=&q->said[k];      // 新的在上；同一个人当天连着说的归一段，照说的次序写，落款写一次。有地图的下头还要写地图，最多两句
            for(a=k;a&&!(q->plate&&a<k)&&!strcmp(q->said[a-1].who,s->who)&&!strcmp(q->said[a-1].town,s->town)&&q->said[a-1].year==s->year&&q->said[a-1].month==s->month&&q->said[a-1].day==s->day;)a--;
            for(int t=a;t<=k;t++)y=para([zh(q->said[t].say) stringByReplacingOccurrencesOfString:@"\n" withString:@""],x,y,x2-x,150,23,35,INK)+(t<k?8:0);
            y+=26;text(F(@"%@%@　%@",*s->who?F(@"%@　",zh(s->who)):@"",*s->town?zh(s->town):@"海上",F(DATE_SAY,s->year,s->month,s->day)),x2,y,KAI,19,SEPIA,R_);y+=20;if(a)rule(x+120,y-4,x2-120,y-4,HEX(0x8a6030,.3),1);y+=10;}
        if(!q->n)text(@"还没听人细说过",m,600,KAI,23,SEPIA,C_);
    }else{
        LBRumors *g=&lbRumors;if(g->found){rmChart(g->x,g->y,6);CGPoint c=rmOn(g->x,g->y);rmWash(c,300,230);bloom(c.x,c.y,150,.4);image(art(@"hunt/cross.webp"),CGRectMake(c.x-44,c.y-44,88,88));}else{rmChart(20000,8000,HTF);}
        rmTop();offStage();onPaper(PG);vellum9(PG);if(n>1)of(at,n);CGRect p=CGRectMake(m-243,184,486,320);CGContextSaveGState(cx);lift(6,16,.5);
        CGContextRestoreGState(cx);for(int i=0;i<4;i++){char ok=lbRumors.piece[i];if(ok){CGContextSaveGState(cx);lift(4,12,.5);image(art(F(@"oldmap/%03d.webp",g->map*5+1+i)),p);CGContextRestoreGState(cx);}}
        spaced(@"古老地图",m,580,50,6,INK);text(F(@"已得残片 %d / 4",g->got),m,622,KAI,23,SEPIA,C_);
        head(g->found?@"藏宝的海域":g->got==4?@"残片齐了":@"还缺残片",x,690,x2);para(g->found?geo(g->x,g->y):g->got==4?@"拿它去和海图比一比，海岸对上了，就知道宝物在哪。":@"多走几个港口，剩下的残片会陆续到手。",x,712,x2-x,120,23,35,INK);
    }
    offPaper();rail(960);tagRow(at,n,&top[RUMORS],^NSString*(int i){LBRumor *e=rmAt(i);return e?zh(e->name):@"古老地图";},^NSString*(int i){LBRumor *e=rmAt(i);return e?*e->areaName?zh(e->areaName):zh(e->kindName):F(@"残片 %d / 4",lbRumors.got);});
}
static void rmPress(unsigned b){
    int n=rmCount(),d=b&LEFT?-1:b&RIGHT?1:b&UP?-5:b&DOWN?5:0;if(!n)return;if(d)step(&sel[RUMORS],d,n);
    {LBRumor *q=rmAt(sel[RUMORS]);if(b&A_&&q&&q->plate){lb_gesture(0,0);rmPlate(q->plate);return;}}
    if(b&A_&&!rmAt(sel[RUMORS])){int on=atomic_load(&lbOpen);lb_gesture(0,0);lb_original(LB_OLDMAP,0);atomic_store(&lbOpen,on);lb_rumors();dirty=1;}
}
