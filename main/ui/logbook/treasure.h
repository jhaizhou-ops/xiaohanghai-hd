// 寻宝：残片拼成古地图，再拿到世界海图上对海岸。残图是半透明的，离对的地方越近纸边和岸线越亮，咬合一刻大亮。
// 素材 art/hunt/ 由 界面/寻宝/样图/脚本/ 的 近图.py（世界近景海图，2.5 单位一像素）和 残图.py（残图、岸线光、纸边光）烘出来；位置表 place.h 由 全配.py、补配.py 配准。
#include "place.h"
enum{HT_U10=25,HT_X0=5600,HT_Y0=1600,HT_W=12640,HT_H=5520};static const double HTU=2.5,HTF=30400/1320.;    // 近景左上角的世界坐标、像素大小；HTF 是整图每像素多少单位
static double now_(void){static mach_timebase_info_data_t t;if(!t.denom)mach_timebase_info(&t);return mach_absolute_time()*1e-9*t.numer/t.denom;}
#include "plate.h"
static CGFloat ease_(CGFloat t){t=MAX(0,MIN(1,t));return t*t*(3-2*t);}
static void glow(CGImageRef m,CGRect r,CGFloat a){           // 加光；一遍不够就再叠一遍
    CGContextSaveGState(cx);CGContextSetBlendMode(cx,kCGBlendModePlusLighter);for(;a>.004;a-=1){CGContextSetAlpha(cx,MIN(1,a));CGContextSetInterpolationQuality(cx,kCGInterpolationLow);image(m,r);}CGContextRestoreGState(cx);
}
enum{AURA=110};
static CGImageRef aura(NSString *name,CGSize z){             // 沿这张纸的实际轮廓往外漫的光，算一次就留着；四周多出 AURA
    static NSCache *c;if(!c){c=larder();c.countLimit=6;}NSString *k=F(@"%@ %.0f %.0f",name,z.width,z.height);id v=[c objectForKey:k];
    if(!v){int w=(int)z.width+2*AURA,h=(int)z.height+2*AURA;CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGContextRef keep_=cx;cx=freshPad(w,h);if(!cx){cx=keep_;CGColorSpaceRelease(s);return NULL;}
        for(int i=0;i<4;i++){static const CGFloat B[4]={10,26,54,96},A[4]={.55,.62,.7,.8};CGFloat q[4]={1,i<1?.90:i<2?.80:.68,i<1?.62:i<2?.44:.30,A[i]};CGColorRef g=CGColorCreate(s,q);CGContextSaveGState(cx);CGContextSetShadowWithColor(cx,CGSizeMake(6000,0),B[i],g);CGColorRelease(g);
            CGContextTranslateCTM(cx,-6000,h);CGContextScaleCTM(cx,1,-1);CGContextSetBlendMode(cx,kCGBlendModePlusLighter);image(htArt(name),CGRectMake(AURA,AURA,z.width,z.height));CGContextRestoreGState(cx);}
        CGContextSaveGState(cx);CGContextTranslateCTM(cx,0,h);CGContextScaleCTM(cx,1,-1);CGContextSetBlendMode(cx,kCGBlendModeDestinationOut);for(int i=0;i<3;i++)image(htArt(name),CGRectMake(AURA,AURA,z.width,z.height));CGContextRestoreGState(cx);   // 光只在纸外，纸面留着看岸线
        CGImageRef m=CGBitmapContextCreateImage(cx);CGContextRelease(cx);cx=keep_;CGColorSpaceRelease(s);v=CFBridgingRelease(m);if(v)[c setObject:v forKey:k];}
    return lent(v);
}
static void bloom(CGFloat x,CGFloat y,CGFloat r,CGFloat a){  // 一团暖光
    if(a<=.004)return;CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGFloat v[12]={1,.90,.62,MIN(1,a),1,.72,.34,MIN(1,a)*.32,1,.6,.2,0},at[3]={0,.38,1};CGGradientRef g=CGGradientCreateWithColorComponents(s,v,at,3);
    CGContextSaveGState(cx);CGContextSetBlendMode(cx,kCGBlendModePlusLighter);CGContextDrawRadialGradient(cx,g,CGPointMake(x,y),0,CGPointMake(x,y),r,0);CGContextRestoreGState(cx);CGGradientRelease(g);CGColorSpaceRelease(s);
}
static float rnd_(int i,int k){unsigned h=i*2654435761u^k*40503u*2654435761u;h^=h>>15;h*=2246822519u;h^=h>>13;return (h&0xffff)/65535.f;}
static void motes(CGRect r,double t,int n){                   // 咬合时从纸边迸起的金尘，边升边散
    CGImageRef m=art(@"hunt/mote.webp");CGContextSaveGState(cx);CGContextSetBlendMode(cx,kCGBlendModePlusLighter);
    for(int i=0;i<n;i++){double life=.7+1.5*rnd_(i,1),q=(t-.12*rnd_(i,8))/life;if(q<=0||q>=1)continue;double s=rnd_(i,2)*2*(r.size.width+r.size.height),x,y,nx=0,ny=0;
        if(s<r.size.width){x=s;y=0;ny=-1;}else if((s-=r.size.width)<r.size.height){x=r.size.width;y=s;nx=1;}else if((s-=r.size.height)<r.size.width){x=s;y=r.size.height;ny=1;}else{x=0;y=s-r.size.width;nx=-1;}
        double go=(30+190*rnd_(i,3)*rnd_(i,4))*(1-pow(1-q,2.6)),z=(7+20*rnd_(i,5)*rnd_(i,6))*(1-.5*q);x+=r.origin.x+nx*go+26*sin(t*2.2+i)*q;y+=r.origin.y+ny*go-46*q*q;
        CGContextSetAlpha(cx,(1-q)*(1-q)*(.72+.28*sin(t*17+i*2.4)));CGContextDrawImage(cx,CGRectMake(x-z/2,y-z/2,z,z),m);}
    CGContextRestoreGState(cx);
}
static CGFloat flash_(double t){return t<0?0:t<.08?.45+.55*t/.08:exp(-(t-.09)*2.5);}       // 大亮：不到十分之一秒冲满，再慢慢收
// ---------- 手上这张纸：拖动、方向键、磁吸 ----------
typedef struct{double x,y,snapAt;int held,run;double gx,gy;}Paper;
static int pen(float *x,float *y){uint64_t v=atomic_load(&lbPen);*x=(v>>16&0xffff)/65535.*canvas.w-MX;*y=(v&0xffff)/65535.*canvas.h-MY;return v>>63;}
// ---------- 对海岸 ----------
static LBOldMap *ht;static Paper hp;static struct{double x,y,w,h,cx,cy,px,py;NSString *sheet,*shore;}hs;   // hs：手上这张图该在哪、多大（世界单位），红叉离左上角多远，素材四周留了几分之几的边
static int hNear,hGo;static double hCx,hCy,hLx,hLy,hHold;static float hWas[2];
static CGPoint htAt(double x,double y){return CGPointMake(960+(x-hCx)/HTU,560+(y-hCy)/HTU);}
static CGPoint htFar(double x,double y){return mapPoint(WHOLE,0,693,x,y);}
static int htTake(LBOldMap *m){                             // 把这张图拿到手上
    ht=m;if(m->plate){__block float u=2;__block NSString *n;dispatch_sync(easel(),^{@autoreleasepool{surface();n=plateMake(m->plate,m->x,m->y,&u);}});if(!n)return 0;hs.x=m->x;hs.y=m->y;hs.w=PL_W*u;hs.h=PL_H*u;hs.cx=hs.w/2;hs.cy=hs.h/2;hs.px=(double)PL_PAD/PL_W;hs.py=(double)PL_PAD/PL_H;hs.sheet=n;hs.shore=[n stringByAppendingString:@"g"];return 1;}
    const float *p=PLACE[m->id];hs.x=p[0];hs.y=p[1];hs.w=1216*p[2];hs.h=800*p[3];hs.cx=p[4]*p[2];hs.cy=p[5]*p[3];hs.px=64./608;hs.py=64./400;hs.sheet=F(@"hunt/%02d.webp",m->id);hs.shore=F(@"hunt/%02dg.webp",m->id);return 1;
}
#define HTP CGRectMake(1386,150,486,800)                    // 找海时右边那张纸
static CGFloat htOff(void){return hypot(hp.x-hs.x,hp.y-hs.y);}
static CGRect htSheet(double x,double y){CGPoint c=htAt(x,y);double w=hs.w/HTU,h=hs.h/HTU;return CGRectMake(c.x-w/2,c.y-h/2,w,h);}
static CGRect htSprite(CGRect r){return CGRectInset(r,-r.size.width*hs.px,-r.size.height*hs.py);}
static void htTiles(void){
    static NSCache *c;if(!c){c=larder();c.countLimit=18;}int x0=(int)lround((hCx-HT_X0)/HTU-960),y0=(int)lround((hCy-HT_Y0)/HTU-560);wash(HEX(0xba996e,1));const int L=x0-(int)MX,T=y0-(int)MY;
    for(int j=MAX(0,T/1024);j*1024<MIN(HT_H,T+(int)canvas.h);j++)for(int i=MAX(0,L/1024);i*1024<MIN(HT_W,L+(int)canvas.w+1);i++){
        NSNumber *k=@(j*100+i);id v=[c objectForKey:k];if(!v){v=(__bridge id)art(F(@"hunt/near/%d%02d.webp",j,i));if(!v)continue;[c setObject:v forKey:k];}
        CGImageRef m=lent(v);CGFloat w=CGImageGetWidth(m),h=CGImageGetHeight(m);CGContextSaveGState(cx);CGContextSetInterpolationQuality(cx,kCGInterpolationNone);CGContextTranslateCTM(cx,i*1024-x0,j*1024-y0+h);CGContextScaleCTM(cx,1,-1);CGContextDrawImage(cx,CGRectMake(0,0,w,h),m);CGContextRestoreGState(cx);}
}
static void htNote(NSString *s,CGFloat y,CGFloat z,CGFloat a){CGContextSaveGState(cx);CGContextSetAlpha(cx,a);CGContextBeginTransparencyLayer(cx,NULL);lift(0,14,.95);for(int k=0;k<2;k++)text(s,960,y,BRUSH,z,HEX(0xfbeecb,1),C_);CGContextEndTransparencyLayer(cx);CGContextRestoreGState(cx);}
static void htNear(void){
    double t=now_(),s=hp.snapAt?t-hp.snapAt:-1;CGFloat off=htOff(),close=hp.snapAt?1:pow(MAX(0,1-off/900),2.1),beat=1+.10*sin(t*(3+5*close))*close,f=flash_(s);htTiles();
    CGRect r=htSheet(hp.x,hp.y),q=htSprite(r);CGImageRef halo=aura(hs.sheet,q.size),shore=htArt(hs.shore);
    CGFloat rise=hp.snapAt?1-ease_(s/.22):1,dim=hp.snapAt?.52*(1-ease_((s-.5)/1.6))+.16:.52*close;                 // rise：纸离桌面的高度，咬合时落下贴住；dim：越近四周越暗，光才显得盛
    if(dim>.01)wash(HEX(0x1c0d04,dim));
    CGRect up=CGRectOffset(q,0,-7*rise);CGFloat mx=CGRectGetMidX(r),my=CGRectGetMidY(r)-7*rise;
    bloom(mx,my,r.size.width*(1.0+.9*f),.30*close*beat*(hp.snapAt?.5+.5*exp(-s*3):1)+.62*f);
    CGContextSaveGState(cx);lift(4+16*rise,8+22*rise,.30+.12*rise);CGContextSetAlpha(cx,hp.snapAt?1-.22*ease_((s-.3)/1.2):1);CGContextTranslateCTM(cx,0,-7*rise);image(htArt(hs.sheet),q);CGContextRestoreGState(cx);
    glow(halo,CGRectInset(up,-AURA,-AURA),hp.snapAt?.30+.95*exp(-s*3)+1.9*f:1.25*close*beat);glow(shore,up,hp.snapAt?.40+.45*exp(-s*3)+.8*f:.85*close*close*beat);
    if(hp.snapAt){
        motes(r,s,190);CGPoint x={r.origin.x+hs.cx/HTU,r.origin.y+hs.cy/HTU};bloom(x.x,x.y,120,.22*(1+sin(t*2.6))*ease_((s-.5)/.8));
        CGContextSaveGState(cx);CGContextSetAlpha(cx,.95*ease_((s-.2)/.4));image(art(@"hunt/cross.webp"),CGRectMake(x.x-24-3*exp(-s*4),x.y-24-3*exp(-s*4),48+6*exp(-s*4),48+6*exp(-s*4)));CGContextRestoreGState(cx);   // 红叉压在光上面
        if(f>.02){CGContextSaveGState(cx);CGContextSetBlendMode(cx,kCGBlendModePlusLighter);wash(HEX(0xffc870,.13*f));CGContextRestoreGState(cx);}
        htNote(@"海岸对上了",r.origin.y>330?r.origin.y-46:CGRectGetMaxY(r)+84,64,ease_((s-.35)/.5));
    }
}
static void sill(void){const CGFloat low=phone?22:0;put(Z,-MX,canvas.h-1080*Z-MY);bed(CGRectMake(-30,1012-low,canvas.w/Z+60,96+low),0);unpin();}   // 下沿的木条，压着按键
static void htFarNow(void){
    onChart(paperLeft(HTP));chartSheet(7);const CGRect all=whole();CGPoint c=htFar(hLx,hLy);const CGFloat lw=canvas.w*HTU/HTF,lh=canvas.h*HTU/HTF;CGRect l=CGRectMake(c.x-lw/2,c.y-lh/2,lw,lh);
    CGContextSaveGState(cx);CGContextAddRect(cx,all);CGContextAddRect(cx,l);fill(HEX(0x2a170a,.20));CGContextEOFillPath(cx);CGContextRestoreGState(cx);
    CGContextSaveGState(cx);lift(3,10,.6);rim(CGRectInset(l,-3,-3),3,HEX(0x5a3517,1),3);CGContextRestoreGState(cx);rim(l,2,WINE,2.4);rim(CGRectInset(l,-5,-5),5,HEX(0xffe9b0,.85),1.4);
    offStage();const CGRect p=HTP;roof=112;onPaper(p);roof=0;sheet(p);
    if(ht->plate){CGFloat w=440,h=w*PL_FH/PL_FW;fit(zh(ht->name),CGRectGetMidX(p),214,BRUSH,42,INK,C_,430);CGContextSaveGState(cx);lift(5,14,.5);image(plArt([hs.sheet stringByAppendingString:@"s"]),CGRectMake(CGRectGetMidX(p)-w/2,222,w,h));CGContextRestoreGState(cx);para(zh(ht->text),1424,222+h-18,410,930-(222+h-18),21,32,INK);offPaper();return;}
    spaced(@"古老地图",CGRectGetMidX(p),214,44,5,INK);CGRect m=CGRectMake(1416,244,426,280);CGContextSaveGState(cx);lift(4,12,.5);for(int i=0;i<4;i++)if(ht->got[i])image(art(F(@"oldmap/%03d.webp",ht->id*5+1+i)),m);CGContextRestoreGState(cx);
    CGFloat y=548;static NSString *const W[4]={@"左上",@"右上",@"左下",@"右下"};for(int i=0;i<4;i++){text(W[i],1418,y+24,BRUSH,23,WINE,L_);NSString *s=[zh(ht->note[i]) stringByReplacingOccurrencesOfString:@"\n" withString:@""];y=para(s,1468,y,374,100,19,26,INK)+8;}offPaper();
}
static void htNow(void){
    if(hNear)htNear();else htFarNow();beam(hNear?@"对海岸":@"找这片海");
    if(!hp.snapAt)pin(EDGE_TOP,CGRectMake(660,40,600,44)),text(hNear?hand_now()==HAND_PAD?@"十字键挪它，去对海岸":ht->plate?@"拖动地图，去对海岸　拖空处移动海图":@"拖动残图，去对海岸　拖空处移动海图":@"先选一片海，再凑近看",960,70,KAI,25,CREAM,C_);if(!hp.snapAt)unpin();
    if(hNear){CGFloat x=1868;sill();if(hp.snapAt){KEY(@"A",@"收好",A_)}else{KEY(@"B",@"看全图",B_)}}else{CGFloat x=1868;sill();KEY(@"B",@"返回",B_)KEY(@"A",@"凑近看",A_)}
}
static void htZoom(int in){                                 // 推近、拉远，由呈现端补中间帧
    const CGAffineTransform far=chartFor(paperLeft(HTP));const CGPoint c=upon(far,htFar(in?hLx:hCx,in?hLy:hCy)),m={960+MX,560+MY};double z=HTF/HTU/far.a;lbCam[0]=in?z:1/z;lbCam[1]=in?c.x:m.x;lbCam[2]=in?c.y:m.y;lbCam[3]=in?m.x:c.x;lbCam[4]=in?m.y:c.y;hNear=in;hHold=now_()+.42;atomic_store(&lbCamAt,atomic_load(&lbPage)+1);
    if(in){hCx=MAX(HT_X0+canvas.w/2*HTU,MIN(HT_X0+(HT_W-canvas.w/2)*HTU,hLx));hCy=MAX(HT_Y0+(560+MY)*HTU,MIN(HT_Y0+(HT_H-520-MY)*HTU,hLy));hp.x=hCx+520*HTU;hp.y=hCy+180*HTU;}lb_sound(in?SE_PAGE:SE_BACK);dirty=1;
}
static void htCam(void){hCx=MAX(HT_X0+canvas.w/2*HTU,MIN(HT_X0+(HT_W-canvas.w/2)*HTU,hCx));hCy=MAX(HT_Y0+(560+MY)*HTU,MIN(HT_Y0+(HT_H-520-MY)*HTU,hCy));hp.x=MAX(HT_X0+200,MIN(HT_X0+HT_W*HTU-200,hp.x));hp.y=MAX(HT_Y0,MIN(HT_Y0+HT_H*HTU,hp.y));}
static int huntCoast(LBOldMap *m){                          // 返回 1 对上了
    if(!htTake(m))return 0;memset(&hp,0,sizeof hp);hNear=hGo=0;hLx=20000;hLy=6000;hHold=0;int k=0;dirty=1;if(m->found){hp.x=hCx=hs.x;hp.y=hCy=hs.y;hp.snapAt=now_()-60;hNear=1;htCam();}   // 对过的，直接停在对好的地方
    lb_pad();float ox=0,oy=0;int was=0;double last=now_();
    do{
        float x,y;unsigned b=lb_pad(),d=lb_held();int down=pen(&x,&y);double t=now_(),dt=MIN(.05,t-last);last=t;int busy=t<hHold;lb_tap(&(float){0},&(float){0});
        @autoreleasepool{
            if(k&&!busy){
                int hitKey=0;if(down&&!was)for(int i=nHit-1;i>=0;i--)if(hit[i].what==HIT_KEY&&CGRectContainsPoint(CGRectInset(hit[i].r,-canvas.tap/4,-canvas.tap/4),CGPointMake(x,y))){b|=hit[i].arg;hitKey=1;break;}
                int vx=(d&RIGHT?1:0)-(d&LEFT?1:0),vy=(d&DOWN?1:0)-(d&UP?1:0);
                if(!hNear){
                    if(vx||vy){hp.run++;double v=MIN(620,160+hp.run*14)*dt*HTF;hLx+=vx*v;hLy+=vy*v;dirty=1;}else hp.run=0;
                    const int sea=down&&!hitKey&&x+MX<paperLeft(HTP)&&y+MY>120*Z&&y+MY<canvas.h-70*Z;if(sea){const CGPoint p=within_(chartFor(paperLeft(HTP)),x,y);hLx=21400+(p.x-700)*HTF;hLy=8500+(p.y-548)*HTF;dirty=1;}
                    if(!down&&was&&hp.held==3)htZoom(1);hp.held=sea?3:0;                        // 点哪里就凑近哪里
                    hLx=MAX(6800,MIN(36000,hLx));hLy=MAX(2600,MIN(14400,hLy));
                    if(b&A_)htZoom(1);if(b&B_){lb_sound(SE_BACK);hGo=2;}
                }else if(hp.snapAt){dirty=1;if(t-hp.snapAt>.9&&(b&(A_|B_)||down&&!was)){lb_sound(SE_OK);hGo=1;}}
                else{
                    if(b&B_){hLx=hCx;hLy=hCy;htZoom(0);}
                    else{
                        if(down&&!was&&!hitKey&&y+MY<canvas.h-70*Z&&y+MY>110*Z){CGRect r=htSheet(hp.x,hp.y);hp.held=CGRectContainsPoint(CGRectInset(r,-14,-14),CGPointMake(x,y))?1:2;ox=x;oy=y;if(hp.held==1)lb_sound(SE_MOVE);}
                        if(!down)hp.held=0;
                        if(hp.held==1){hp.x+=(x-ox)*HTU;hp.y+=(y-oy)*HTU;double e=620*dt*HTU,mx=x+MX<90?-e:x+MX>canvas.w-90?e:0,my=y+MY<170*Z?-e:y+MY>canvas.h-120*Z?e:0;double px=hCx,py=hCy;hCx+=mx;hCy+=my;htCam();hp.x+=hCx-px;hp.y+=hCy-py;}   // 拖到屏幕边，海图跟着走
                        if(hp.held==2){hCx-=(x-ox)*HTU;hCy-=(y-oy)*HTU;}
                        ox=x;oy=y;
                        if(vx||vy){hp.run++;double v=(hp.run<14?90:MIN(560,90+(hp.run-14)*11))*(1-.55*pow(MAX(0,1-htOff()/900),2))*dt*HTU;hp.x+=vx*v;hp.y+=vy*v;CGPoint c=htAt(hp.x,hp.y);if(vx*(c.x-960)>420)hCx+=vx*v;if(vy*(c.y-560)>190)hCy+=vy*v;}else hp.run=0;
                        htCam();double o=htOff();if(o<60){hp.x=hs.x;hp.y=hs.y;hp.snapAt=t;hp.held=0;lb_sound(0x31);}
                        dirty=1;
                    }
                }
            }
            was=down;
            if(dirty&&!hGo){dirty=0;painted(!k,^{surface();nHit=0;CGContextSaveGState(cx);htNow();CGContextRestoreGState(cx);hand();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!hGo&&turnOver());
    dirty=1;return hGo==1;
}
// ---------- 残片拼成一张 ----------
static CGRect const OLD={{68,166},{1232,800}};static double ofX,ofY,ofSnap;static int ofOn,oldKept;            // 刚到手的那块离它的位置多远
static CGRect oldPart(int i){return CGRectMake(OLD.origin.x+i%2*OLD.size.width/2,OLD.origin.y+i/2*OLD.size.height/2,OLD.size.width/2,OLD.size.height/2);}
static int oldFull(LBOldMap *m){return m->got[0]&&m->got[1]&&m->got[2]&&m->got[3];}
static void oldBase(LBOldMap *m){                           // 不动的部分，画一次就留着
    ground();beam(@"古老地图");const CGFloat right=canvas.w-MX-MAX(canvas.right,52);static NSString *const W[4]={@"左上",@"右上",@"左下",@"右下"};int n=0;for(int i=0;i<4;i++)n+=m->got[i];
    CGRect p=CGRectMake(52,150,1264,832),in=OLD;hide(p,3);CGContextSaveGState(cx);CGContextClipToRect(cx,in);
    for(int i=0;i<4;i++)if(!m->got[i]||ofOn&&i==m->fresh)text(@"？",in.origin.x+in.size.width*(i%2?.75:.25),in.origin.y+in.size.height*(i/2?.75:.25)+34,BRUSH,96,HEX(0xdcb271,.22),C_);
    CGContextSaveGState(cx);lift(4,14,.75);for(int i=0;i<4;i++)if(m->got[i]&&!(ofOn&&i==m->fresh))image(art(F(@"oldmap/%03d.webp",m->id*5+1+i)),in);CGContextRestoreGState(cx);CGContextRestoreGState(cx);
    text(F(@"已得残片 %d / 4",n),right,176,KAI,26,GILT,R_);text(@"残片背面的字迹",1358,176,KAI,26,CREAM,L_);
    for(int i=0;i<4;i++){
        CGRect r=CGRectMake(1358,206+i*198,right-1358,182);
        if(m->got[i]){sheet(r);text(W[i],r.origin.x+30,r.origin.y+44,BRUSH,26,WINE,L_);if(i==m->fresh)rounded(@"新得",CGRectGetMaxX(r)-60,r.origin.y+36,30);NSString *z=[zh(m->note[i]) stringByReplacingOccurrencesOfString:@"\n" withString:@""];para(z,r.origin.x+30,r.origin.y+58,r.size.width-54,120,23,33,INK);}
        else{CGRect q=r;box(q,4,HEX(0x0f0603,.42));rim(q,4,HEX(0xc89b56,.22),1);text(W[i],r.origin.x+30,r.origin.y+44,BRUSH,26,HEX(0xdcc79a,.6),L_);text(@"还没找到",CGRectGetMidX(r),r.origin.y+108,KAI,25,MUTED,C_);}
    }
}
static void oldNow(LBOldMap *m){
    static CGImageRef keep_;static int key_=-1;int k=m->id*64+(m->fresh+1)*8+ofOn*4+m->found+1;double t=now_(),s=ofSnap?t-ofSnap:-1;CGRect in=OLD,all=CGRectMake(0,0,canvas.w,canvas.h);k+=(int)(pxOf(canvas.w)+pxOf(canvas.h)*3)<<12;
    if(k!=key_||!oldKept){oldBase(m);CGImageRelease(keep_);keep_=CGBitmapContextCreateImage(cx);key_=k;oldKept=1;}
    else{CGContextSaveGState(cx);CGContextTranslateCTM(cx,-MX,canvas.h-MY);CGContextScaleCTM(cx,1,-1);CGContextSetInterpolationQuality(cx,kCGInterpolationNone);CGContextSetBlendMode(cx,kCGBlendModeCopy);CGContextDrawImage(cx,all,keep_);CGContextRestoreGState(cx);}
    if(m->fresh>=0){                                         // 手上这一块：半透明，近了发光，合上大亮
        CGRect q=oldPart(m->fresh);CGFloat close=ofOn?pow(MAX(0,1-hypot(ofX,ofY)/420),1.8):1,f=flash_(s),beat=1+.1*sin(t*(3+5*close))*close;NSString *own=F(@"oldmap/%03d.webp",m->id*5+1+m->fresh);CGImageRef halo=aura(own,in.size);CGRect wide=CGRectInset(in,-AURA,-AURA);
        if(ofOn){CGContextSaveGState(cx);lift(20,28,.6);CGContextSetAlpha(cx,.80);image(art(F(@"oldmap/%03d.webp",m->id*5+1+m->fresh)),CGRectOffset(in,ofX,ofY-6));CGContextRestoreGState(cx);
            glow(halo,CGRectOffset(wide,ofX,ofY-6),.16+1.5*close*beat);bloom(CGRectGetMidX(q)+ofX,CGRectGetMidY(q)+ofY,420,.12*close*beat);}
        else if(ofSnap&&s<2.6){glow(halo,wide,2.4*f);bloom(CGRectGetMidX(q),CGRectGetMidY(q),380+260*f,.55*f);motes(q,s,130);if(oldFull(m))bloom(CGRectGetMidX(in),CGRectGetMidY(in),900,.5*flash_(s-.4));}
    }
    CGFloat x=1868;KEY(@"B",@"返回",B_)if(ofOn){KEY(@"A",@"放上去",A_)}else if(oldFull(m)){if(m->found){pin(EDGE_BOTTOM|EDGE_LEFT,CGRectMake(68,1022,600,50));text(F(@"藏宝的海域　%@",geo(m->x,m->y)),68,1052,KAI,24,GILT,L_);unpin();}KEY(@"A",m->found?@"再看海图":@"去对海岸",A_)}
}
void logbook_oldmap(LBOldMap *m){
    int go=0,k=0,was=0,held=0,put=0;float ox=0,oy=0;double last=now_(),x0=0,y0=0,at=0;NSString *old=toast;toast=nil;nHit=0;dirty=1;lb_pad();
    oldKept=0;ofOn=m->fresh>=0;ofSnap=0;ofX=m->fresh>=0?m->fresh%2?-150:210:0;ofY=m->fresh>=0?m->fresh/2?-190:170:0;
    do{
        float x,y;unsigned b=lb_pad(),d=lb_held();int down=pen(&x,&y);double t=now_(),dt=MIN(.05,t-last);last=t;lb_tap(&(float){0},&(float){0});
        @autoreleasepool{
            if(k){
                int key_=0;if(down&&!was)for(int i=nHit-1;i>=0;i--)if(hit[i].what==HIT_KEY&&CGRectContainsPoint(CGRectInset(hit[i].r,-canvas.tap/4,-canvas.tap/4),CGPointMake(x,y))){b|=hit[i].arg;key_=1;break;}
                if(ofOn){
                    CGRect q=CGRectOffset(oldPart(m->fresh),ofX,ofY);if(down&&!was&&!key_&&CGRectContainsPoint(q,CGPointMake(x,y))){held=1;put=0;ox=x;oy=y;lb_sound(SE_MOVE);}if(!down)held=0;if(held){ofX+=x-ox;ofY+=y-oy;}
                    int vx=(d&RIGHT?1:0)-(d&LEFT?1:0),vy=(d&DOWN?1:0)-(d&UP?1:0);if(vx||vy){put=0;ofX+=vx*330*dt;ofY+=vy*330*dt;}
                    if(b&A_&&!put){put=1;at=t;x0=ofX;y0=ofY;}if(put){CGFloat e=ease_((t-at)/.5);ofX=x0*(1-e);ofY=y0*(1-e);}
                    ofX=MAX(-560,MIN(620,ofX));ofY=MAX(-380,MIN(380,ofY));if(hypot(ofX,ofY)<20){ofX=ofY=0;ofOn=0;ofSnap=t;lb_sound(0x31);}dirty=1;
                    if(b&B_){lb_sound(SE_BACK);go=1;}
                }else{
                    if(ofSnap&&t-ofSnap<2.7)dirty=1;
                    if(b&B_){lb_sound(SE_BACK);go=1;}
                    if(b&A_){if(!oldFull(m)){lb_sound(SE_BACK);go=1;}else{lb_sound(SE_OK);if(huntCoast(m)&&!m->found){m->found=1;lb_located(m->id);}m->fresh=-1;ofSnap=0;oldKept=0;dirty=1;}}
                }
            }
            was=down;ox=x;oy=y;
            if(dirty&&!go){dirty=0;painted(!k,^{surface();nHit=0;CGContextSaveGState(cx);oldNow(m);CGContextRestoreGState(cx);hand();});}
        }
        if(!k++)atomic_store(&lbOpen,1);
    }while(!go&&turnOver());
    atomic_store(&lbOpen,0);toast=old;dirty=1;
}
