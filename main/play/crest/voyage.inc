// 升帆出海，一镜到底：镜头从针脚一路往后退，满屏都是布的时候，练习帆化成自己船上那张帆（同一枚纹章、同一圈针脚，圆心和大小对齐）；接着风把帆鼓起来，上层帆一面面放下，露出整条船在海上开。船是船台那套真船（游戏线程上画好交来），海和天在这儿画。由 drawn.inc 包含一次
typedef struct{simd_float4 lens,at,way,hull,pic,size;}SeaLook;
static struct{int on,have,asked,slow,met,look,roll;        // slow：这台机器画一张船要五毫秒以上，隔一帧画一张；met 量过这条船了，2 是凑近又量准了一遍；look 正用第几个朝向量；roll 镜头开始退了
    CrestHull hull;double t,mist,time,sails;float flow[2],run;CrestSail want,as,cur;
    double tall,cx,cy,cr,cw;                               // 桅顶离水多高；最大那枚纹章离船身正中多远、多高、竖着横着多大，船身单位
    double px,was,from,near,far,turn[2],top,slack;}voyage;      // px 此刻一个船身单位几格，was 上一格的；from 起头，near 练习帆刚好化完，far 退到头；t 开出来几秒；sails 帆和旗走到第几秒，化进来以前先静着，量准的位置才一直是准的；mist 化进来几成
static id<MTLTexture> Tship[2],Tsky,Tsoft;static int shipAt;static os_unfair_lock helm=OS_UNFAIR_LOCK_INIT;static double skyHigh;
enum{EYE=6,FAR_=62};                                        // 船台那台镜头：眼睛离水、离船多远，船身单位（sea.h 的 Slip）
void crest_page_hull(const CrestHull *h){os_unfair_lock_lock(&helm);voyage.hull=*h;os_unfair_lock_unlock(&helm);}
int crest_page_wants(CrestSail *to){os_unfair_lock_lock(&helm);const int y=voyage.on&&voyage.asked;if(y){*to=voyage.want;voyage.asked=0;}os_unfair_lock_unlock(&helm);return y;}
void crest_page_shipped(const void *p,int w,int h,const CrestSail *as,double ms){
    if(!p||!gpu){os_unfair_lock_lock(&helm);voyage.on=0;os_unfair_lock_unlock(&helm);return;}const int k=!shipAt;id<MTLTexture> t=Tship[k];if(t.width!=w||t.height!=h)Tship[k]=t=blankTex(w,h,MTLPixelFormatRGBA8Unorm,0);
    [t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:p bytesPerRow:w*4];os_unfair_lock_lock(&helm);shipAt=k;voyage.as=*as;voyage.have=1;voyage.slow=ms>5;os_unfair_lock_unlock(&helm);
}
// 颜料画到圆外去的，船上把整枚缩一点放进圆里：量到的是圆，除一下才是纹章
static double shrunk(void){CrestLook l;crest_look(&l);return fmax(1,l.reach);}
// 挂横帆的船在 4.12 这个朝向，帆正对着人；顺着船挂的帆要 3.5。先试头一个，不正就换
void crest_page_found(const CrestSail *as,float top,const float b[4]){
    const double k=as->px*shrunk();os_unfair_lock_lock(&helm);const int good=b&&b[2]>b[3]*.8;voyage.asked=0;if(as->look<3)voyage.tall=fmax(voyage.tall,(as->y-top)/as->px);
    if(as->look==3){voyage.met=2;voyage.near=0;if(b){voyage.cx=(b[0]-as->x)/as->px;voyage.cy=(as->y-b[1])/as->px;voyage.cw=b[2]/k;voyage.cr=b[3]/k;}}
    else if(good||voyage.look){voyage.cr=0;if(b){voyage.cx=(b[0]-as->x)/as->px;voyage.cy=(as->y-b[1])/as->px;voyage.cw=b[2]/k;voyage.cr=b[3]/k;}voyage.turn[0]=as->turn;voyage.turn[1]=voyage.look?3.66:3.98;voyage.met=1;}
    else voyage.look=1;os_unfair_lock_unlock(&helm);
}
static void seaFade(double a){if(voyage.on)voyage.mist=io(a);crest_sea(.8*a);}
static int canSail(void){return voyage.hull.bow>0;}
static double farY(void){return UH*(phone?.845:.80);}
static void measure(void){                                 // 量好了，定镜头两头
    if(!(voyage.cr>0)){voyage.cx=0;voyage.cy=voyage.tall*.42;voyage.cr=voyage.cw=4;}
    voyage.far=fmin(fmin(UH*.0195,UW*.0140),(farY()-UH*.035)/fmax(20,voyage.tall));voyage.near=fmax(UH*.42,UW*.315)/voyage.cr;
}
enum{EARLY=128,LATE=94};                                   // 退到 near 的一又四分之一倍开始化，九成四化完：这一段满屏都是布
static double pulled(double px){return cut(log(voyage.near/px)/log(voyage.near/voyage.far));}
static void where(double px,double *x,double *y,double *turn){   // 镜头退到 px 时，船身正中的水线落在哪。单位：格。开头纹章居中，越退越往船最后待的地方让
    const double k=cut((voyage.near-px)/(voyage.near-voyage.far)),sway=1-exp(-voyage.t/9),n=fmax(px,voyage.near);
    const double x0=UW*.5-voyage.cx*n,y0=UH*.5+voyage.cy*n,x1=UW*(phone?.55:.545)-UW*.035*sway,y1=farY();*x=mix(x0,x1,k);*y=mix(y0,y1,k);*turn=mix(voyage.turn[0],voyage.turn[1],io(cut((pulled(px)-.12)/.88)))-.16*sway;
}
static void embark(void){                                  // 开始缝的时候：船先在后台摆好，只挂着有纹章的那面，瘪着
    os_unfair_lock_lock(&helm);const CrestHull h=voyage.hull;memset(&voyage,0,sizeof voyage);voyage.hull=h;voyage.on=1;voyage.time=voyage.sails=.02;voyage.top=voyage.slack=1;os_unfair_lock_unlock(&helm);(void)crest_texture(gpu);
}
static int aground(void){return !voyage.on;}               // 船画不出来
static int aboardYet(void){return voyage.have||!voyage.on;}
static double sprint(double u){enum{A=20};const double a=A/100.,w=(u<a?u*u/(2*a):u-a/2)/(1-a/2);return 1-pow(1-w,2.6);}   // 稳稳起步，越往后越慢
// 练习帆上纹章的半径，镜头没推的时候：横着、竖着。布是鼓的，照布上那四点量
static Pt sewScale(void){
    const double by=L.yy+L.sh*.42;double a[4][3];onSail(0,512,a[0]);onSail(1024,512,a[1]);onSail(512,0,a[2]);onSail(512,1024,a[3]);for(int i=0;i<4;i++){a[i][0]+=(a[i][0]-L.mx)*a[i][2]/2000;a[i][1]+=(a[i][1]-by)*a[i][2]/2000;}
    return (Pt){hypot(a[1][0]-a[0][0],a[1][1]-a[0][1])/2,hypot(a[3][0]-a[2][0],a[3][1]-a[2][1])/2};
}
static void sailOut(int slow){
    __block int done=slow;fin.i=slow;fin.t=0;crest_sound(CS_CLOTH2,.3,1);CrestTrack *q=begin();run(q,420,io,^(double u){fin.gone=u;fin.t=u*.10;});then(q,^{fin.needle=0;});
    const double from=fin.fz*sewScale().y/voyage.cr,to=voyage.far,lit_=log(voyage.near*EARLY/100.);voyage.from=voyage.px=voyage.was=from;voyage.roll=1;CrestTrack *k=begin();
    run(k,7600*tdClamp(log(from/to)/3.1,1,1.35),even,^(double u){const double l=mix(log(from),log(to),sprint(u));voyage.px=exp(l);voyage.mist=io(cut((lit_-l)/log(EARLY/(double)LATE)));
        const int n=voyage.mist>0?fin.n+1:round(mix(slow,fin.n+1,cut((log(from)-l)/(log(from)-lit_)*1.04)));while(done<n)stitch(done++);});
    then(k,^{keep();fin.k=fin.low=0;sail.sheet=sail.wind=flag.wind=1;fin.end=1;busy=0;});run(k,400,io,^(double u){fin.endA=u;});
    // 风来了：先抖两下，一口气鼓满；上层帆跟着放下来
    CrestTrack *w=begin();run(w,1500,even,^(double u){crest_sea(.30*u);});run(w,650,even,^(double u){voyage.slack=1-.16*u*fabs(sin(u*8));crest_sea(.30+.15*u);});then(w,^{crest_sound(CS_FLAP,.9,.9);});
    run(w,520,soft,^(double u){voyage.slack=mix(.84,0,u);});then(w,^{crest_sound(CS_THUD,.35,.6);crest_sound(CS_CLOTH,.4,.7);});run(w,2300,io,^(double u){voyage.top=1-u;crest_sea(.45+.35*u);});then(w,^{crest_sound(CS_FLAP,.4,1.1);});
}
static void ashore(void){os_unfair_lock_lock(&helm);voyage.on=voyage.have=voyage.asked=voyage.roll=0;voyage.mist=0;os_unfair_lock_unlock(&helm);Tship[0]=Tship[1]=nil;crest_sea(0);}
static id<MTLTexture> shipNow;static int shipHere;
// 一帧开头：定下这一帧用哪张船；后面练习帆、海、船都照它的镜头摆，才叠得准。再说下一张要什么样
static void helmsman(double dt){
    shipHere=0;shipNow=nil;if(!voyage.on)return;voyage.time+=dt;if(voyage.mist>0)voyage.t+=dt;if(voyage.mist>=1)voyage.sails+=dt;static unsigned beat;beat++;
    os_unfair_lock_lock(&helm);const int met=voyage.met;const CrestSail as=voyage.as;shipHere=voyage.have;shipNow=Tship[shipAt];os_unfair_lock_unlock(&helm);
    if(met&&!(voyage.near>0)){measure();voyage.px=voyage.near*EARLY/100.;}
    if(met){double x,y,turn;const double go=voyage.px;where(go,&x,&y,&turn);voyage.flow[0]+=cos(turn)*6.2*dt;voyage.flow[1]+=sin(turn)*6.2*dt;voyage.run+=6.2*dt;
        voyage.cur=as;if(!shipHere||voyage.mist<=0||(voyage.slow&&pulled(go)>.8)){voyage.cur=(CrestSail){.px=(voyage.mist>0?go:voyage.was?:go)*K,.turn=turn};where(voyage.cur.px/K,&x,&y,&turn);voyage.cur.x=x*K;voyage.cur.y=y*K;}voyage.was=go;
        os_unfair_lock_lock(&helm);if(!voyage.asked&&(!voyage.have||(voyage.roll&&go<voyage.near*1.45))&&(!voyage.slow||beat%2==0)){where(go,&x,&y,&turn);voyage.want=(CrestSail){go*K,x*K,y*K,turn,voyage.sails,voyage.top,voyage.slack,met<2?3:0};voyage.asked=1;}os_unfair_lock_unlock(&helm);
    }else if(crest_settled()){os_unfair_lock_lock(&helm);if(!voyage.asked){voyage.want=(CrestSail){fmin(UH*.0145,UW*.0105)*K,UW*.55*K,UH*.80*K,voyage.look?3.5:4.12,voyage.sails,1,1,1+voyage.look};voyage.asked=1;}os_unfair_lock_unlock(&helm);}
}
// 退的时候练习帆的镜头：纹章落在船上那枚的同一处、同样大小。开头对着的是最后一针，慢慢挪到纹章正中
static int rolling(void){return voyage.roll;}
static Cam sewingCam(double by,int last){
    const double px=voyage.cur.px/K,lead=cut(log(voyage.from/px)/log(voyage.from/(voyage.near*EARLY/100.))),e=io(lead);const Hem h=hemAt(last);onSail(mix(h.x,512,e),mix(h.y,512,e),fin.foc);const Pt R=sewScale();
    const double x=mix(UW*.5,voyage.cur.x/K+voyage.cx*px,e),y=mix(UH*(phone?.52:.50),voyage.cur.y/K-voyage.cy*px,e);
    return (Cam){{fin.foc[0]+(fin.foc[0]-L.mx)*fin.foc[2]/2000,fin.foc[1]+(fin.foc[1]-by)*fin.foc[2]/2000,voyage.cr*px/R.y,(voyage.cw/voyage.cr*R.y/R.x-1)*e},{x,y,UW,UH},{L.mx,by,2000,0}};
}
static void seaView(void){
    if(!voyage.on||!shipHere||voyage.mist<=0)return;id<MTLTexture> ship=shipNow;const CrestSail as=voyage.as;(void)as;double px=voyage.cur.px/K,x=voyage.cur.x/K,y=voyage.cur.y/K;const float c=cos(voyage.cur.turn),s=sin(voyage.cur.turn);
    const double whole=io(cut((pulled(px)-.80)/.20)),span=fmax(1.45,UW/(voyage.far*FAR_)*1.04);      // 船还伸在画外时先不点头，免得图边露出来；天铺满退到头的画面，长屏也不用镜像凑
    const double T=voyage.time,F=px*FAR_,heave=whole*px*.10*sin(T*1.15+1),roll=whole*(.0085*sin(T*.92)+.004*sin(T*1.7+2));y+=heave*.6;
    flatLook(0,0);const SeaLook L_={{F,EYE,FAR_,fmod(T,600)},{x,y,y-px*EYE,voyage.mist},{c,s,voyage.flow[0],voyage.flow[1]},{voyage.hull.stern,voyage.hull.bow,voyage.hull.half,.62},{as.x/K,as.y/K,as.px/K/px,voyage.run},{UW,UH,skyHigh*span,span}};
    [E setRenderPipelineState:pipes[SEA]];using_=SEA;[E setFragmentBytes:&L_ length:sizeof L_ atIndex:0];bind(0,Tsky);bind(1,Tsoft);bind(2,ship);quad(0,0,UW,UH,0,0,0,1,1);
    // 船：照画的时候那套镜头摆，差多少按比例放回来；跟着浪轻轻点头
    const double k=px*K/as.px,w=UW*k,h=UH*k,ax=as.x/K*k,ay=as.y/K*k,cx_=w/2-ax,cy_=h/2-ay,cr=cos(roll),sr=sin(roll);const double near_=1-io(cut(pulled(px)/.45));Mat m={0};m.a[0].w=voyage.mist;m.a[1].x=6;m.a[2]=(simd_float4){1+.065*near_,1+.035*near_,1,1};      // 屋里那块布亮一点、暖一点，刚换过来时照着它，退着退着回到日光下的颜色
    with(SPRITE,m);bind(0,ship);quad(x+cx_*cr-cy_*sr-w/2,y+cx_*sr+cy_*cr+heave*.4-h/2,w,h,roll,0,0,1,1);
    // 船头推开的浪脊，再是贴着水线那一圈白沫。都只画靠近看的人这一侧，从船头到船尾；沫子盖住船底的切边
    const double mid=(voyage.hull.stern+voyage.hull.bow)/2,half=(voyage.hull.bow-voyage.hull.stern)/2,wide_=voyage.hull.half;enum{N=56};
    for(int pass=0;pass<2;pass++){Vert *v=lend(N*6);if(!v)return;Pt lo[N+1],hi[N+1];float gone[N+1];
        for(int i=0;i<=N;i++){const double a=i/(double)N,g=cos(M_PI*a),run_=a*half*2.7,al=pass?mid+half*g*(1+.03*(a<.1)):voyage.hull.bow+.8-run_,z=pass?wide_*sqrt(fmax(0,1-g*g)):.10*wide_+.335*run_+.5*(1-exp(-run_/3));gone[i]=voyage.hull.bow-al;double best=-1e9,fz=1;Pt p={0};
            for(int sd=-1;sd<2;sd+=2){const double X=c*al-s*z*sd,Z=s*al+c*z*sd,f=Z+FAR_,py=F*EYE/f-px*EYE;if(py>best){best=py;p=(Pt){x+F*X/f,y+py};fz=F/f;}}
            const double wob_=1+.16*sin(a*30-T*2.6)+.10*sin(a*47-T*4.1),tall=fz*(pass?1.25*exp(-a*8)+.80:(2.5*exp(-run_/7)+.85*exp(-run_/26))*(1-exp(-run_/1.1)))*wob_;lo[i]=(Pt){p.x,p.y+fz*(pass?.50:.45)};hi[i]=(Pt){p.x-tall*.22*c,p.y-tall};}
        int n=0;for(int i=0;i<N;i++){const float a=i/(float)N,b=(i+1)/(float)N;const Vert q[4]={{{lo[i].x,lo[i].y,0},{gone[i],0,pass},{a,0}},{{hi[i].x,hi[i].y,0},{gone[i],0,pass},{a,1}},{{lo[i+1].x,lo[i+1].y,0},{gone[i+1],0,pass},{b,0}},{{hi[i+1].x,hi[i+1].y,0},{gone[i+1],0,pass},{b,1}}};const Vert t[6]={q[0],q[1],q[2],q[1],q[3],q[2]};memcpy(v+n,t,sizeof t);n+=6;}
        [E setRenderPipelineState:pipes[SPUME]];using_=SPUME;[E setFragmentBytes:&L_ length:sizeof L_ atIndex:0];spend(n);}
}
