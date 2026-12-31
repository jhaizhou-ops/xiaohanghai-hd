// 画布页：能做的事和手势。由 table.m 包含一次
// ---------- 从旧画过到新画 ----------
static void dab(double x,double y,double r){               // 这一团已经变了
    const double q=x/4,w=y/4,R=r/4;for(int j=MAX(0,w-R);j<MIN(256,w+R+1);j++)for(int i=MAX(0,q-R);i<MIN(256,q+R+1);i++){const double d=hypot(i+.5-q,j+.5-w)/R;const int a=255*cut((1-d)/.55);uint8_t *m=touched+j*256+i;if(a>*m)*m=a;}
}
static void change(CrestTrack *k,NSArray *to,double tail,void (^show)(CrestTrack*)){
    then(k,^{busy=1;id<MTLTexture> t=Tpaint;Tpaint=Tprev;Tprev=t;trans=(typeof(trans)){.use=1};memset(touched,0,65536);dispatch_async(shelf(),^{@autoreleasepool{redraw(to);dispatch_async(desk(),^{trans.ready=1;soilAll();});}});});
    hold(k,^BOOL{return trans.ready;});if(show)show(k);
    run(k,tail,io,^(double u){trans.mix=u;});then(k,^{trans.use=0;items=to;keep();busy=0;});
}
static void shrug(NSString *what,int words){nag=(typeof(nag)){what,1,words};crest_sound(CS_LAY,.2,.8);once(words?1500:360,even,^(double u){nag.t=1-u;if(u>=1)nag.id=nil;});}
static void commit(int quiet);
static void settle(void){if(live)commit(1);}
static CrestItem *redone(CrestItem *i,NSData *p){CrestItem *t=i.twin;t->p=p;return t;}
// 抹顺：骨刮沿着每一笔走一遍，走到哪儿哪儿顺
static void smoothOut(void){
    settle();NSMutableArray *to=[NSMutableArray new];NSMutableArray<NSData*> *runs=[NSMutableArray new];NSMutableArray<NSNumber*> *wide=[NSMutableArray new];double all=0;double ends_[512];int n=0;
    for(CrestItem *i in items){NSData *p=i->k=='s'&&i.dots>4?tdSmooth(i.dot,i.dots):nil;[to addObject:p?redone(i,p):i];if(!p||n>510)continue;const int m=(int)(p.length/sizeof(CrestDot));all+=tdLen(p.bytes,m);ends_[n++]=all;Dots e=tdEven(p.bytes,m,64);[runs addObject:[NSData dataWithBytesNoCopy:e.p length:64*sizeof(CrestDot)]];[wide addObject:@(BRUSHES[i->b])];}
    if(!n){shrug(@"smooth",0);return;}mark();crest_sound(CS_CLOTH2,.35,1.2);NSData *E_=[NSData dataWithBytes:ends_ length:n*8];const double ms=tdClamp(420+all*.42,620,1700);__block int done=0;
    CrestTrack *k=begin();change(k,to,170,^(CrestTrack *k){run(k,ms,even,^(double t){
        const double q=t<.1?t*t*5:t>.9?1-(1-t)*(1-t)*5:.05+(t-.1)/.8*.9,at=q*all;const double *e=E_.bytes;int r=0;while(r<n-1&&at>e[r])r++;
        for(;done<r;done++){const CrestDot *p=runs[done].bytes;for(int i=0;i<64;i++)dab(p[i].x,p[i].y,wide[done].doubleValue*.8+52);}
        const CrestDot *p=runs[r].bytes;const double from=r?e[r-1]:0,i=cut((at-from)/((e[r]-from)?:1))*63;const int j=i;const CrestDot A=p[j],B=p[MIN(63,j+1)];for(int m=0;m<=j;m++)dab(p[m].x,p[m].y,wide[r].doubleValue*.8+52);
        const double x=mix(A.x,B.x,i-j),y=mix(A.y,B.y,i-j),an=atan2(B.y-A.y,B.x-A.x),r0=bone.on?bone.r:-.5;bone.x=bone.on?mix(bone.x,x,.7):x;bone.y=bone.on?mix(bone.y,y,.7):y;bone.r=r0+(tdClamp(sin(an)*.35,-.35,.35)-.5-r0)*.15;bone.a=cut(fmin(t*12,(1-t)*12));bone.on=t<1;});});
}
// 对折：画好的半幅掀起来，沿中线合到另半边上，按实，再翻回去，印子就留下了
static void foldTo(int a,int more){
    const Inked q=tdInk(canvas_.c);const int from=a==0?(q.left>=q.right?-1:1):(q.top>=q.low?-1:1);CrestItem *f=[CrestItem new];f->k='f';f->a=a;f->o=from;NSArray *to=[items arrayByAddingObject:f];
    busy=1;sheetFx=(typeof(sheetFx)){1,a,from,0,0};crest_sound(CS_CLOTH,.45,1.1);CrestTrack *k=begin();run(k,560,io,^(double u){sheetFx.t=u;});then(k,^{crest_sound(CS_PAT,.9,.8);});run(k,170,io,^(double u){sheetFx.dent=sin(u*M_PI);});
    change(k,to,170,^(CrestTrack *k){then(k,^{memset(touched,255,65536);crest_sound(CS_CLOTH2,.45,1);});run(k,620,io,^(double u){sheetFx.t=1-u;if(u>=1)sheetFx.on=0;});});if(more)then(k,^{foldTo(1,0);});
}
static void fold(int four){settle();if(!tdInk(canvas_.c).n){shrug(four?@"fold4":@"fold",0);return;}mark();foldTo(0,four);}
// 扶正：认出圆、方、直线，钉一根线拉着粉笔划出正的来，颜料跟过去
static int chalkPts(const Guide *g,double u,CrestDot *o){
    int n=0;if(g->kind==3){for(int i=0;i<=72*u;i++){const double a=g->a+g->d*i/72*TURN;o[n++]=(CrestDot){g->x+cos(a)*g->rx,g->y+sin(a)*g->ry,1};}return n;}
    CrestDot c[14];const int m=g->n+(g->kind==2);for(int i=0;i<m;i++)c[i]=(CrestDot){g->c[i%g->n][0],g->c[i%g->n][1],1};Dots e=tdEven(c,m,72);for(int i=0;i<72*u;i++)o[n++]=e.p[i];free(e.p);return n;
}
static void trueUp(void){
    settle();NSMutableArray *to=[NSMutableArray new];typedef struct{Guide g;double z;Dots far;}Hit;NSMutableArray *hits=[NSMutableArray new];
    for(CrestItem *i in items){CrestItem *t=i;if(i->k=='s'){Hit h={0};NSData *p=tdTrue(i.dot,i.dots,&h.g);if(p){t=redone(i,p);h.z=BRUSHES[i->b];h.far=tdEven(i.dot,i.dots,60);[hits addObject:[NSValue valueWithBytes:&h objCType:@encode(Hit)]];}}
        else if(i->k=='d'){const double r=tdSnap(i->r,M_PI/2,.36);if(fabs(r-i->r)>.004){t=i.twin;t->r=r;Hit h={0};[hits addObject:[NSValue valueWithBytes:&h objCType:@encode(Hit)]];}}[to addObject:t];}
    const int N=(int)hits.count;if(!N){shrug(@"true",0);return;}mark();const double each=N>4?300:N>1?430:620;CrestTrack *k=begin();
    change(k,to,170,^(CrestTrack *k){then(k,^{for(int n=0;n<N;n++){Hit h;[hits[n] getValue:&h];CrestTrack *q=begin();if(!h.g.kind){rest(q,200);then(q,^{dab(512,512,900);});continue;}
            rest(q,n*each*.55+1);CrestChalk *l=[CrestChalk new];l->g=h.g;l->a=1;then(q,^{[chalks addObject:l];crest_sound(CS_CLOTH2,.18,1.7);});
            run(q,each,io,^(double u){l->t=u;for(int i=0;i<ceil(u*60);i++)dab(h.far.p[i].x,h.far.p[i].y,h.z*.7+44);CrestDot o[80];for(int i=0,m=chalkPts(&l->g,u,o);i<m;i++)dab(o[i].x,o[i].y,h.z*.7+44);});run(q,700,io,^(double u){l->a=1-u;});then(q,^{[chalks removeObject:l];free(h.far.p);});}});rest(k,(N-1)*each*.55+each+20);});
}
// 居中：弹两道粉线，画整个挪过去
static void middle(void){
    settle();const Inked h=tdInk(canvas_.c);const double x=round(512-(h.b[0]+h.b[2])/2),y=round(512-(h.b[1]+h.b[3])/2);if(!h.n||(fabs(x)<5&&fabs(y)<5)){shrug(@"centre",0);return;}
    mark();CrestChalk *l=[CrestChalk new];l->snap=1;l->a=1;[chalks addObject:l];busy=1;crest_sound(CS_PAT,.5,1.6);CrestTrack *k=begin();run(k,260,io,^(double u){l->t=u;});run(k,420,io,^(double u){trans.x=x/1024*u;trans.y=y/1024*u;});
    then(k,^{CrestItem *m=[CrestItem new];m->k='m';m->x=x;m->y=y;items=[items arrayByAddingObject:m];crest_add(&canvas_,m,NULL);soilAll();trans.x=trans.y=0;keep();busy=0;});run(k,500,io,^(double u){l->a=1-u;});then(k,^{[chalks removeObject:l];});
}
static void undo(void){
    if(busy)return;if(coming){shrug(@"undo",0);return;}if(live){crest_sound(CS_CLOTH2,.3,1);live=nil;if(liveWas){NSArray *w=liveWas;liveWas=nil;change(begin(),w,150,nil);}return;}
    CrestPast *p=past.lastObject;if(!p){shrug(@"undo",0);return;}[past removeLastObject];crest_sound(CS_CLOTH2,.25,1.4);dress=p->dress;const uint8_t *to[3]={CREST_BOLT[dress.base],CREST_BOLT[dress.flag],CREST_DYE[dress.edge]};for(int i=0;i<3;i++)for(int j=0;j<3;j++)tint[i][j]=to[i][j]/255.f;
    if(p->items==items)keep();else change(begin(),p->items,150,nil);
}
// ---------- 花样 ----------
static void pick(int n){
    if(busy)return;busy=1;row=0;slab.still=0;crest_sound(CS_FOLD,.3,1.2);CrestItem *d=[CrestItem new];d->k='d';d->plate=n;d->x=512;d->y=500;d->s=.62;d->c=colour;d->z=1;d->e=chance()*1e9;d->w=@[];live=d;liveWas=nil;liveGrow=0;paperZ=1;inkPlate();
    CrestTrack *k=begin();run(k,260,soft,^(double u){paperZ=1-u;});then(k,^{for(int i=0;i<3;i++){CrestTrack *q=begin();rest(q,i*120+1);then(q,^{crest_sound(CS_PAT,.35,1.1+i*.12);});}});run(k,430,io,^(double u){liveGrow=u;});then(k,^{busy=0;});
}
static void pickUp(int i){mark();liveWas=items;NSMutableArray *a=items.mutableCopy;CrestItem *d=[items[i] twin];[a removeObjectAtIndex:i];dispatch_sync(shelf(),^{redraw(a);});soilAll();items=a;live=d;paperZ=0;liveGrow=1;inkPlate();row=0;crest_sound(CS_FOLD,.3,1.3);}
static void curl(CrestItem *d,double ms){peel=(typeof(peel)){1,d,0,oilPaper(d->plate,384,.92,0,d->c)};once(ms,io,^(double u){if(peel.d==d){peel.t=u;if(u>=1)peel=(typeof(peel)){0};}});}
static void commit(int quiet){
    if(!live)return;CrestItem *it=live;if(!liveWas)mark();live=nil;liveWas=nil;items=[items arrayByAddingObject:it];crest_add(&canvas_,it,NULL);soilAll();keep();
    CGContextSaveGState(damp);CGContextSetBlendMode(damp,kCGBlendModePlusLighter);CGContextTranslateCTM(damp,it->x,it->y);CGContextRotateCTM(damp,it->r);CGContextScaleCTM(damp,it->s*(it->f?-1:1),it->s);CGContextTranslateCTM(damp,-500,-500);CGContextSetGrayFillColor(damp,.8,1);CGContextAddPath(damp,crest_plate(it->plate));CGContextEOFillPath(damp);CGContextRestoreGState(damp);wetDirty=1;wetFor=9;
    crest_sound(CS_FOLD,.35,1);curl(it,quiet?260:420);
}
static void toss(void){if(!live)return;CrestItem *d=live;live=nil;if(liveWas)keep();liveWas=nil;crest_sound(CS_FOLD,.3,.9);curl(d,300);}
static void recolour(int k,const uint8_t *to){float a[3];memcpy(a,tint[k],sizeof a);const float b[3]={to[0]/255.f,to[1]/255.f,to[2]/255.f};const simd_float3 A={a[0],a[1],a[2]},B={b[0],b[1],b[2]};once(620,io,^(double u){for(int i=0;i<3;i++)tint[k][i]=mix(A[i],B[i],u);});}
static void ashore(void);static int canSail(void);static void embark(void);static void sailOut(int slow);static int aboardYet(void);static int aground(void);
static void seaFade(double a);
// ---------- 缝上去 ----------
static Pt crestUV(double x,double y,double *size){         // 纹章上的一点落在帆的哪里（0–1）
    const double a=L.sw2/L.sh;if(!dress.lay){const double s=fmin(.80,a*.8);if(size)*size=s;return (Pt){.5+(x/1024-.5)*s/a,.49+(y/1024-.5)*s};}
    const double m=.075/a,cols=fmax(2,floor(a*3*.92+.5)),w=a*(1-2*m)/cols,h=.85/3,s=fmin(w,h)*.86,i=floor((cols-1)/2);if(size)*size=s;return (Pt){m+(1-2*m)*((i+1)/cols)+(x/1024-.5)*s/a,.075+.85*.5+(y/1024-.5)*s};
}
static void onSail(double x,double y,double *to){const Pt u=crestUV(x,y,NULL);float p[3];clAt(&sail,u.x,u.y,p);for(int i=0;i<3;i++)to[i]=p[i];}
static Pt toScreen(const double *p){const Cam c=far_;const double x=p[0]+(p[0]-c.eye.x)*p[2]/c.eye.z,y=p[1]+(p[1]-c.eye.y)*p[2]/c.eye.z;return (Pt){(x-c.cam.x)*c.cam.z+c.to.x,(y-c.cam.y)*c.cam.z+c.to.y};}
static Hem hemAt(int i){return fin.pts[((fin.s0+i)%fin.n+fin.n)%fin.n];}
static Pt goesIn(int i){const Hem p=hemAt(i);return (Pt){p.x+p.nx*10,p.y+p.ny*10};}   // 从布底下由外往里挑，露在面上的是上一针出口到这一针进口的那道斜线
static Pt comesOut(int i){const Hem p=hemAt(i),q=hemAt(i+1);const double l=hypot(q.x-p.x,q.y-p.y)?:1;return (Pt){p.x-p.nx*8+(q.x-p.x)/l*11,p.y-p.ny*8+(q.y-p.y)/l*11};}
static void thread1(CGContextRef c,Pt a,Pt b){            // 露在布面上的一针
    const double l=hypot(b.x-a.x,b.y-a.y)?:1,ux=(b.x-a.x)/l,uy=(b.y-a.y)/l;if(l>70)return;CGContextSetLineCap(c,kCGLineCapRound);
    for(int k=0;k<2;k++){const Pt q=k?b:a;CGContextAddEllipseInRect(c,CGRectMake(q.x-3.6,q.y-3.6,7.2,7.2));crest_ink(c,(double[]){.157,.086,.039},.55,0);}
    for(int k=0;k<2;k++){CGContextSetLineWidth(c,k?4.6:6.6);CGContextMoveToPoint(c,a.x,a.y);CGContextAddLineToPoint(c,b.x,b.y);crest_ink(c,k?(double[]){.933,.878,.745}:(double[]){.439,.329,.196},1,1);}
    CGContextSetLineWidth(c,1.1);for(int j=1;j<l/5;j++){const double x=a.x+ux*j*5,y=a.y+uy*j*5;CGContextMoveToPoint(c,x-ux*1.6+uy*2.2,y-uy*1.6-ux*2.2);CGContextAddLineToPoint(c,x+ux*1.6-uy*2.2,y+uy*1.6+ux*2.2);}crest_ink(c,(double[]){.55,.424,.259},.75,1);
}
static void stitch(int i){if(hemAt(i).gap)return;thread1(sewn,comesOut(i-1),goesIn(i));sewDirty=1;}
static void (^allStitches(void))(CGContextRef){            // 整圈针脚，交给船上那张贴图用
    NSMutableData *d=[NSMutableData data];for(int i=1;i<=fin.n;i++)if(!hemAt(i).gap){const Pt q[2]={comesOut(i-1),goesIn(i)};[d appendBytes:q length:sizeof q];}
    return ^(CGContextRef c){const Pt *q=d.bytes;for(NSUInteger i=0;i<d.length/sizeof(Pt[2]);i++)thread1(c,q[i*2],q[i*2+1]);};
}
static void focus(double x,double y){onSail(x,y,fin.foc);}
// 没有船可开时的收尾：拉远，把帆升起来，停在那儿
static void hoist(int slow){
    // 拉远：剩下的针脚一路跑完；横桁已经放下来了
    CrestTrack *k=begin();__block int done=slow;then(k,^{fin.i=slow;fin.t=0;crest_sound(CS_CLOTH2,.3,1);CrestTrack *q=begin();run(q,420,io,^(double u){fin.gone=u;fin.t=u*.10;});then(q,^{fin.needle=0;});});
    run(k,1500,swell,^(double u){fin.k=1-u;const int n=round(mix(slow,fin.n,cut(u*1.15)));while(done<n)stitch(done++);if(u>=1)while(done<=fin.n)stitch(done++);});rest(k,180);run(k,500,io,^(double u){sail.sheet=1-u;sail.wind=mix(.10,.34,u);});
    for(int i=0;i<3;i++){const double a=1-i/3.,b=1-(i+1)/3.;then(k,^{crest_sound(CS_CLOTH,.35,.75+i*.06);crest_sound(CS_LAY,.25,.6);});run(k,560,even,^(double u){const double e=u<.62?soft(u/.62)*1.035:mix(1.035,1,io((u-.62)/.38));fin.low=mix(a,b,e);});rest(k,70);}
    then(k,^{fin.low=0;crest_sound(CS_FLAP,.9,.9);once(620,io,^(double u){flag.wind=mix(.5,1.1,u);});once(260,io,^(double u){sail.sheet=u;});});run(k,420,soft,^(double u){sail.wind=mix(.34,1.55,u);});then(k,^{crest_sound(CS_THUD,.4,.6);});run(k,700,io,^(double u){sail.wind=mix(1.55,1,u);});
    then(k,^{flag.wind=1;keep();});rest(k,500);then(k,^{fin.end=1;busy=0;once(400,io,^(double u){fin.endA=u;});});
}
static void finish(void){
    if(busy)return;if(coming){shrug(@"needle",0);return;}settle();if(!tdInk(canvas_.c).n){shrug(@"needle",1);return;}
    memset(&fin,0,sizeof fin);fin.n=tdOutline(canvas_.c,fin.pts);if(!fin.n)return;busy=1;fin.on=1;row=0;if(!sewn){sewn=easelOf(1024,1024);Tsew=blankTex(1024,1024,MTLPixelFormatRGBA8Unorm,1);}CGContextClearRect(sewn,CGRectMake(0,0,1024,1024));sewDirty=1;
    // 凑近的那几针：颜料连着、弯得最少的一段，差不多的挑靠左下的，手在右边
    const int slow=MIN(5,fin.n-1);int s0=0;double least=1e9;for(int i=0;i<fin.n;i++){double bend=0;for(int k=-1;k<=slow+1;k++){const Hem *a=fin.pts+(i+k+fin.n)%fin.n,*b=fin.pts+(i+k+1+fin.n)%fin.n;bend+=b->gap*3+hypot(b->nx-a->nx,b->ny-a->ny)+.02*fabs(hypot(b->x-a->x,b->y-a->y)-26);}bend-=(fin.pts[i].y-fin.pts[i].x*.3)*.0006;if(bend<least){least=bend;s0=i;}}fin.s0=s0;{const CrestDress d=dress;crest_bake(&canvas_,crest_key(items));crest_wear_sewn(items,&d,allStitches());}      // 布上这张就是画好的，先留底：后台印帆直接拿它，不从头一笔画起（内测 某位玩家：缝完半天不显示）
    const int sea=canSail();if(sea)embark();   // 船上那张帆换上刚画的，带着这一圈针脚
    double size;crestUV(0,0,&size);fin.z=1;fin.fz=tdClamp((phone?74:92)/(26*size*L.sh/1024),3.2,dress.lay?11:14);if(sea)fin.fz=fmax(fin.fz,UH*(dress.lay?2.3:3)/(size*L.sh));const double w0=sail.wind;focus(hemAt(0).x,hemAt(0).y);
    crest_sound(CS_CLOTH,.4,.9);once(900,io,^(double u){sail.wind=mix(w0,.10,u);flag.wind=mix(1,.5,u);});once(500,io,^(double u){fin.ui=u;});
    CrestTrack *k=begin();run(k,1150,swell,^(double u){fin.k=u;focus(hemAt(0).x,hemAt(0).y);});then(k,^{fin.needle=1;if(!sea){fin.low=1;clShift(&sail,L.low);clShift(&flag,L.low*1.25);focus(hemAt(0).x,hemAt(0).y);}});   // 没有船可开的，后面还要升帆：横桁先放下去，布跟着整个挪，镜头里看不出来
    static const double MS[5]={1080,820,640,520,440};
    for(int i=0;i<slow;i++){__block int A=0,B=0,laid=0;run(k,MS[i],even,^(double u){fin.i=i;fin.t=u;const Hem a=hemAt(i),b=hemAt(i+1);const double t=io(cut((u-.55)/.45));focus(mix(a.x,b.x,t),mix(a.y,b.y,t));if(u>.17&&!A){A=1;crest_sound(CS_PAT,.20,2.1);}if(u>.62&&!B){B=1;crest_sound(CS_CLOTH2,.18,1.8);}if(u>.82&&!laid){laid=1;if(i)stitch(i);}});}
    if(sea)hold(k,^BOOL{return aboardYet();});then(k,^{if(sea&&!aground())sailOut(slow);else hoist(slow);});
}
static void again(void){if(busy)return;busy=1;const int sea=canSail()&&fin.end;crest_sound(CS_CLOTH,.4,1);row=0;CrestTrack *k=begin();run(k,620,io,^(double u){fin.ui=1-u;fin.endA=fmax(0,1-u*1.3);if(sea)seaFade(1-u);});then(k,^{ashore();memset(&fin,0,sizeof fin);CGContextClearRect(sewn,CGRectMake(0,0,1024,1024));sewDirty=1;busy=0;});}
static int hinting;static void puff(int isFlag){Cloth *c=isFlag?&flag:&sail;once(520,even,^(double u){c->wind=1+.45*sin(u*M_PI);});}   // 选中了，布自己鼓一下
static double leaving;static void leave(void){if(busy||leaving)return;settle();leaving=1e-6;}
// ---------- 长案子：花样、画具、帆布三段连着 ----------
static int segment(void){return row==1?-1:row==2?1:0;}
static void goTo(int s){s=MAX(-1,MIN(1,s));if(s&&live)settle();if(s!=segment()){row=s<0?1:s?2:0;slab.still=0;crest_sound(CS_CLOTH2,.2,1.1);}}
static double stretch(double s){const double o=fabs(s)-1;return o<=0?s:copysign(1+.20*(1-exp(-o*4)),s);}   // 到头了再拖，越拖越拖不动
static void glide(double dt){                              // 松手以后：带着手上的速度滑到那一段，轻轻过一点再停稳
    if(push.moved)return;const double w=15,z=.76,to=segment();for(int i=0;i<4;i++){const double h=dt/4;slab.v+=(-w*w*(slab.at-to)-2*z*w*slab.v)*h;slab.at+=slab.v*h;}
    if(!slab.still&&fabs(slab.at-to)<.004&&fabs(slab.v)<.05){slab.at=to;slab.v=0;slab.still=1;crest_sound(CS_LAY,.14,1.15);}
}
static void pushBench(double x,double y,double t){
    const double dx=x-push.x0,dy=y-push.y0,far=(screen_.tap>0?screen_.tap/K:36)*10/44;
    if(!push.moved){if(fabs(dx)<=far||fabs(dx)<fabs(dy))return;push.moved=1;push.x0=push.x=x;push.t=t;push.v=0;press=nil;slab.still=0;return;}
    const double h=fmax(t-push.t,.001),v=-(x-push.x)/L.span/h;push.v+=(v-push.v)*fmin(1,h/.045);push.x=x;push.t=t;slab.at=stretch(push.s0-(x-push.x0)/L.span);
}
static void letBench(double t){                            // 按速度看它会滑到哪，过了近三成就过去，最多一段
    if(t-push.t>.09)push.v=0;const int from=(int)round(push.s0);const double to=slab.at+push.v*.17;slab.v=tdClamp(push.v,-9,9);goTo(fabs(to-from)>.27?from+(to>from?1:-1):from);push.on=push.moved=0;slab.still=0;
}
static void hint(void){                                    // 头一次进来，案子自己往左带一点再回来，露出两边的东西。只做一次，手指一碰就停
    NSUserDefaults *u=NSUserDefaults.standardUserDefaults;if([u boolForKey:@"纹章案子推过"])return;[u setBool:YES forKey:@"纹章案子推过"];slab.nudge=0;hinting=1;
    CrestTrack *k=begin();rest(k,350);then(k,^{if(hinting)crest_sound(CS_CLOTH2,.16,.9);});run(k,520,io,^(double u){if(hinting)slab.nudge=.17*u;});run(k,620,io,^(double u){if(hinting)slab.nudge=.17-.24*u;});run(k,460,io,^(double u){if(hinting)slab.nudge=-.07*(1-u);});then(k,^{hinting=0;});
}
// ---------- 手 ----------
@interface CrestHit:NSObject{@public NSString *id;double x,y,w,h;dispatch_block_t fn;}@end
@implementation CrestHit @end
static NSMutableArray<CrestHit*> *hits;static NSMutableDictionary<NSString*,NSNumber*> *glow;
static struct{int show;double x,y;}ptr;static struct{double x,y,r,l;}hand={0,0,-.6,1};
static struct{int on;CrestItem *o;double x,y,r0,l0,l,a;int gx,gy;}drag;static struct{int id;double x,y;}finger[2];static int touching;   // on：1 挪 2 拽角 3 两指
static CrestHit *hitAt(double x,double y){                 // 没正好点中的，指头大小以内最近的那个算点中
    CrestHit *to=nil;double best=screen_.tap/K/2+.01;for(CrestHit *h in hits.reverseObjectEnumerator){const double d=hypot(fmax(fmax(h->x-x,x-h->x-h->w),0),fmax(fmax(h->y-y,y-h->y-h->h),0));if(d==0)return h;if(d<best&&y>L.U){best=d;to=h;}}return to;
}
static int inFrame(double x,double y,double m){return x>L.cx-m&&x<L.cx+L.cs+m&&y>L.cy-m&&y<fmin(L.cy+L.cs+m,L.U);}
static void pinsOf(Pt p[4]){static const int A[4][2]={{-1,-1},{1,-1},{1,1},{-1,1}};const double r=PM*.90*live->s,c=cos(live->r),s=sin(live->r);for(int i=0;i<4;i++)p[i]=(Pt){live->x+(A[i][0]*c-A[i][1]*s)*r,live->y+(A[i][0]*s+A[i][1]*c)*r};}
static CrestCloth plateCloth(void){return (CrestCloth){canvas_.tmp,NULL,canvas_.n};}
static void feedPlate(BOOL done){CGContextSaveGState(canvas_.tmp);CGContextTranslateCTM(canvas_.tmp,512,512);CrestCloth q=plateCloth();[pen feed:&q wet:NULL done:done];CGContextRestoreGState(canvas_.tmp);plateDirty=1;}
static void startStroke(double x,double y,double t){
    stroke=[CrestItem new];stroke->k=tool==3?'e':'s';stroke->b=tool==3?0:tool;stroke->c=colour;stroke->z=1;stroke->e=chance()*1e9;strokeDots=[NSMutableData data];strokeAt=t;strokeV=0;rubbing=tool==3&&live;Pt p=rubbing?onPlate(live,onSheet(x,y).x,onSheet(x,y).y):onSheet(x,y);if(rubbing)stroke->z=1/live->s;
    const CrestDot d={round(p.x*10)/10,round(p.y*10)/10,1};[strokeDots appendBytes:&d length:sizeof d];stroke->p=strokeDots;pen=[[CrestPen alloc]initWith:stroke];
}
static void addDot(double x,double y,double t,double force){
    const Pt q=onSheet(x,y);const CrestDot *a=strokeDots.bytes;const int n=(int)(strokeDots.length/sizeof *a);const CrestDot was=a[n-1];
    if(rubbing){const Pt p=onPlate(live,q.x,q.y);const CrestDot d={p.x,p.y,1};[strokeDots appendBytes:&d length:sizeof d];return;}
    const double l=hypot(q.x-was.x,q.y-was.y);if(l<1.6)return;const double ms=fmax(1,(t-strokeAt)*1000);strokeV+=(l/ms-strokeV)*.35;strokeAt=t;const double w=force>0?tdClamp(.45+force*.9,.4,1.35):tdClamp(1.18-strokeV*.16,.55,1.12);const CrestDot d={round(q.x*10)/10,round(q.y*10)/10,round(mix(was.w,w,.4)*100)/100};[strokeDots appendBytes:&d length:sizeof d];
}
static void lay_(int from,BOOL done){                      // 喂多少画多少；画脏了哪一块记下来
    const int s=stroke->k=='s';[pen feed:&canvas_ wet:s?damp:NULL done:done];const CrestDot *p=strokeDots.bytes;const int n=(int)(strokeDots.length/sizeof *p);double a[4]={1e9,1e9,-1e9,-1e9};for(int i=MAX(0,from-3);i<n;i++){a[0]=fmin(a[0],p[i].x);a[1]=fmin(a[1],p[i].y);a[2]=fmax(a[2],p[i].x);a[3]=fmax(a[3],p[i].y);}
    const double m=(s?BRUSHES[stroke->b]*1.5:118/2*1.3)+10;soil(CGRectMake(a[0]-m,a[1]-m,a[2]-a[0]+m*2,a[3]-a[1]+m*2));if(s){wetDirty=1;wetFor=9;}
}
static int fedTo;
static void moreStroke(void){const int n=(int)(strokeDots.length/sizeof(CrestDot));if(n==fedTo)return;if(rubbing)feedPlate(NO);else{lay_(fedTo,NO);crest_rub(fmin(.16,.02+strokeV*.05),stroke->k=='e'?3:stroke->b);}fedTo=n;}
static void endStroke(void){
    if(!stroke)return;crest_rub(0,0);CrestItem *it=stroke;if(rubbing){feedPlate(YES);it->p=strokeDots.copy;live=live.twin;live->w=[live->w arrayByAddingObject:it];stroke=nil;pen=nil;rubbing=0;return;}
    lay_(fedTo,YES);it->p=strokeDots.copy;mark();NSArray *a=items;
    if(it->k=='e'){NSMutableArray *b=[NSMutableArray new];for(CrestItem *d in items){CrestItem *to=d;if(d->k=='d'){NSMutableData *q=[NSMutableData data];int hit=0;for(int i=0;i<it.dots;i++){const Pt u=onPlate(d,it.dot[i].x,it.dot[i].y);const CrestDot o={round(u.x*10)/10,round(u.y*10)/10,1};hit|=fabs(o.x)<620&&fabs(o.y)<620;[q appendBytes:&o length:sizeof o];}   // 花样自己也记住这道擦痕，再提起来时还在
            if(hit){to=d.twin;CrestItem *w=[CrestItem new];w->k='e';w->e=it->e;w->z=1/d->s;w->p=q;to->w=[d->w arrayByAddingObject:w];}}[b addObject:to];}a=b;}
    items=[a arrayByAddingObject:it];stroke=nil;pen=nil;keep();
}
static void downAt(int id,double x,double y,double t){
    ptr=(typeof(ptr)){0,x,y};hinting=0;if(busy){rush=fin.on?1:2.4;return;}CrestHit *h=hitAt(x,y);if(book.on){if(h)press=h->id;return;}if(y>L.U-4&&!fin.on&&!push.on)push=(typeof(push)){1,id,0,x,y,slab.at,x,t,0};if(h){press=h->id;return;}if(fin.on||coming||y>L.U-4)return;
    if(live){
        if(touching<2)finger[touching++]=(typeof(finger[0])){id,x,y};
        if(touching==2){const Pt a=onSheet((finger[0].x+finger[1].x)/2,(finger[0].y+finger[1].y)/2);drag=(typeof(drag)){3,live.twin,a.x,a.y,0,0,hypot(finger[0].x-finger[1].x,finger[0].y-finger[1].y),atan2(finger[1].y-finger[0].y,finger[1].x-finger[0].x)};return;}
        const Pt q=onSheet(x,y);Pt p[4];pinsOf(p);for(int i=0;i<4;i++){const Pt s=onPage(p[i].x,p[i].y);if(hypot(s.x-x,s.y-y)<(phone?46:34)){drag=(typeof(drag)){2,live.twin,q.x,q.y,atan2(q.y-live->y,q.x-live->x)-live->r,hypot(q.x-live->x,q.y-live->y)/live->s};return;}}
        if(tool==3&&inFrame(x,y,0)){startStroke(x,y,t);fedTo=1;return;}const Pt u=onPlate(live,q.x,q.y);if(fabs(u.x)<PM&&fabs(u.y)<PM)drag=(typeof(drag)){1,live.twin,q.x,q.y};else if(inFrame(x,y,20))commit(0);return;}
    if(row==1&&inFrame(x,y,0)){const Pt q=onSheet(x,y);for(int i=(int)items.count-1;i>=0;i--){CrestItem *d=items[i];if(d->k=='d'&&hypot(q.x-d->x,q.y-d->y)<d->s*470){pickUp(i);drag=(typeof(drag)){1,live.twin,q.x,q.y};finger[0]=(typeof(finger[0])){id,x,y};touching=1;return;}}goTo(0);return;}
    if(row==2&&x>L.R&&y<L.U){const int f=x>L.mx&&y<L.fy0+L.fh+20;if(f!=dyeing){dyeing=f;crest_sound(CS_CLOTH2,.25,1.4);puff(f);}return;}
    if(inFrame(x,y,6)){goTo(0);ptr.show=1;hand.x=x;hand.y=y;hand.l=.6;startStroke(x,y,t);fedTo=1;return;}
    if(x>L.R&&y<L.U&&row==0){dyeing=x>L.mx&&y<L.fy0+L.fh+20;goTo(1);puff(dyeing);}
}
static void moveTo(int id,double x,double y,double t,double force){
    if(push.on&&push.id==id){pushBench(x,y,t);if(push.moved)return;}
    if(stroke){addDot(x,y,t,force);ptr.x=x;ptr.y=y;ptr.show=1;return;}for(int i=0;i<touching;i++)if(finger[i].id==id){finger[i].x=x;finger[i].y=y;}
    if(drag.on&&live){
        const Pt q=onSheet(x,y);CrestItem *o=drag.o,*d=live.twin;
        if(drag.on==3){const double l=hypot(finger[0].x-finger[1].x,finger[0].y-finger[1].y),an=atan2(finger[1].y-finger[0].y,finger[1].x-finger[0].x);const Pt m=onSheet((finger[0].x+finger[1].x)/2,(finger[0].y+finger[1].y)/2);d->s=tdClamp(o->s*l/(drag.l?:1),.10,1.5);d->r=tdSnap(o->r+an-drag.a,M_PI/4,.06);d->x=o->x+m.x-drag.x;d->y=o->y+m.y-drag.y;}
        else if(drag.on==2){d->r=tdSnap(atan2(q.y-d->y,q.x-d->x)-drag.r0,M_PI/4,.06);d->s=tdClamp(hypot(q.x-d->x,q.y-d->y)/(drag.l0?:1),.10,1.5);}
        else{const double a=tdClamp(o->x+q.x-drag.x,-100,1124),b=tdClamp(o->y+q.y-drag.y,-100,1124);d->x=fabs(a-512)<11?512:a;d->y=fabs(b-512)<11?512:b;drag.gx=d->x==512;drag.gy=d->y==512;}
        live=d;return;}
    if(press){CrestHit *h=hitAt(x,y);if(!h||![h->id isEqual:press])press=nil;}
}
static void upAt(int id,double x,double y,double t,int lost){
    rush=1;if(push.on&&push.id==id){if(push.moved){letBench(t);return;}push.on=0;}for(int i=0;i<touching;i++)if(finger[i].id==id){finger[i]=finger[1];touching--;break;}
    if(stroke){endStroke();ptr.show=0;return;}if(drag.on){drag=(typeof(drag)){0};if(touching==1&&live){const Pt q=onSheet(finger[0].x,finger[0].y);drag=(typeof(drag)){1,live.twin,q.x,q.y};}return;}
    NSString *p=press;press=nil;if(!p||lost||busy)return;CrestHit *h=hitAt(x,y);if(h&&[h->id isEqual:p])h->fn();
}
