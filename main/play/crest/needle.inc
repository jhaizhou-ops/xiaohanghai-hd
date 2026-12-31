// 针和线：拍针。针先在布上落尖，从布底下顶过去，抽出来，兜一圈到下一针。由 drawn.inc 包含一次
typedef struct{double E_[2],D[2],a,h,ox,oy,ux,uy,gap,ln,u;int air;}Prick;
static P3 along(const Prick *q,double b){                  // 离针尖 b 的那一点在哪；z 是离布多高
    const double s=q->a-b,A=.17,B=.62;double l=q->h;if(!q->air||q->u<A){const double G=q->u>=B?0:q->gap;if(s<0)l+=-s*.36;else if(s>G)l+=(s-G)*.30;}else l+=mix(.30*fmax(0,s-q->gap*.5),b*.36,cut((q->u-B)/(1-B)));
    return (P3){q->E_[0]+q->ox+q->ux*s,q->E_[1]+q->oy+q->uy*s,l};
}
static Pt lifted(P3 q){return (Pt){q.x+q.z*.10,q.y-q.z*.55};}
static Pt cast_(P3 q){return (Pt){q.x+q.z*.42+4,q.y+q.z*.30+6};}
static double thickAt(double t,double wd){return wd/2*(t<.42?pow(t/.42,.75):t>.94?mix(1.06,.45,(t-.94)/.06):1+.10*(t-.42));}
static void blade(const Prick *q,Pt (*at)(P3),double b0,double b1,double wd,double s0,double s1,simd_float4 c,double softly){   // 针身的一条：s0、s1 是横着从几成到几成
    enum{N=16};Vert *v=lend(N*6);if(!v)return;Pt P[N+1][2];for(int j=0;j<=N;j++){const double b=mix(b0,b1,j/(double)N);const P3 o=along(q,b);const Pt p=at(o),e=at(along(q,fmin(q->ln,b+2))),f=at(along(q,fmax(0,b-2)));const double vx=e.x-f.x,vy=e.y-f.y,l=hypot(vx,vy)?:1,w=thickAt(b/q->ln,wd)*(1+o.z*.0016);
        for(int k=0;k<2;k++){const double t=1-2*(k?s1:s0);P[j][k]=(Pt){p.x-vy/l*w*t,p.y+vx/l*w*t};}}
    int n=0;for(int j=0;j<N;j++){const Vert A={{P[j][0].x,P[j][0].y,0},{0,0,1},{0,j}},B={{P[j][1].x,P[j][1].y,0},{0,0,1},{1,j}},C={{P[j+1][0].x,P[j+1][0].y,0},{0,0,1},{0,j+1}},D={{P[j+1][1].x,P[j+1][1].y,0},{0,0,1},{1,j+1}};const Vert t[6]={A,B,C,B,D,C};memcpy(v+n,t,sizeof t);n+=6;}
    Mat m={0};m.a[0]=c;m.a[1].x=softly;with(LINE,m);spend(n);
}
static void thread_(Pt p,Pt q,double bx,double by,double w){
    const double near__=cut((hypot(q.x-p.x,q.y-p.y)-w)/(w*5));bx*=near__;by*=near__;under(p.x,p.y,w*2.2,w*2.2,.7);   // 线短的时候少弯一点，不然拐角处叠起来
    enum{N=18};P3 a[N+1],s[N+1];const Pt m={(p.x+q.x)/2+bx,(p.y+q.y)/2+by};for(int i=0;i<=N;i++){const double t=i/(double)N,k=1-t,x=k*k*p.x+2*k*t*m.x+t*t*q.x,y=k*k*p.y+2*k*t*m.y+t*t*q.y,o=4*(k*k+2*k*t*2.2+t*t*1.6);a[i]=(P3){x,y};s[i]=(P3){x+o,y+o*1.3};}
    strand(LINE,s,N+1,w*1.9,(simd_float4){.094,.039,.008,.36},.9,0);strand(LINE,a,N+1,w*1.25,(simd_float4){.455,.345,.212,1},.2,0);strand(ROPE,a,N+1,w*1.05,(simd_float4){.84,.75,.56,1},0,0);
}
static void needleArt(void){
    fin.ridge=0;if(!fin.needle)return;flatLook(0,0);const int i=fin.i;const double u=fin.t,A=.17,B=.62;double p[3];Pt (^S)(Pt)=^(Pt q){double p[3];onSail(q.x,q.y,p);return toScreen(p);};(void)p;
    const Pt e=S(goesIn(i)),x=S(comesOut(i)),e2=S(goesIn(i+1)),x2=S(comesOut(i+1));const double gap=hypot(x.x-e.x,x.y-e.y)?:1,dx=(x.x-e.x)/gap,dy=(x.y-e.y)/gap,g2=hypot(x2.x-e2.x,x2.y-e2.y)?:1,ex=(x2.x-e2.x)/g2,ey=(x2.y-e2.y)/g2,ln=phone?205:290,wd=phone?10:14,full=gap+ln+16;
    Prick q={{e.x,e.y},{dx,dy},0,0,0,0,dx,dy,gap,ln,u,u>=B||u<A};    // a：针尖离进口多远；h：离布多高
    if(u<A){const double t=io(u/A);q.a=mix(-26,3,t);q.h=mix(30,0,t);}else if(u<B){const double t=(u-A)/(B-A);q.a=mix(3,full,t<.4?t*t*1.6:.256+(t-.4)*1.24);}
    else{const double t=(u-B)/(1-B),k=io(t),w=sin(M_PI*t);q.a=mix(full,-26,k);q.h=mix(8,30,k)+w*46;q.ox=(e2.x-e.x)*k+w*34;q.oy=(e2.y-e.y)*k-w*26;q.ux=mix(dx,ex,k);q.uy=mix(dy,ey,k);const double l=hypot(q.ux,q.uy)?:1;q.ux/=l;q.uy/=l;}
    if(fin.gone){q.h+=fin.gone*160;q.ox+=fin.gone*UW*.35;q.oy-=fin.gone*UH*.5;}
    if(!q.air&&q.a>0){const Pt a=goesIn(i),b=comesOut(i);const double t=cut(q.a/gap);fin.ridge=1;fin.under[0]=a.x/1024;fin.under[1]=a.y/1024;fin.under[2]=mix(a.x,b.x,t)/1024;fin.under[3]=mix(a.y,b.y,t)/1024;}
    double size;crestUV(0,0,&size);const double tw=5.2*fin.fz*size*L.sh/1024;const Pt eye=lifted(along(&q,ln*.93)),pr=i?S(comesOut(i-1)):(Pt){0};const int passed=(!q.air&&q.a>ln*.93)||u>=B;
    if(!passed){if(i)thread_(pr,eye,mix(30,14,u/B),mix(54,20,u/B),tw);}
    else{if(i&&u<.82){const double t=cut((u-B)/(.82-B)),k=u<B?1:1-io(t);thread_(pr,e,10*k,26*k,tw);}if(!(u<B&&q.a-ln*.93<gap))thread_(x,eye,mix(6,26,cut((u-B)*3)),mix(8,46,cut((u-B)*3)),tw);}
    double run_[2][2]={{0,ln},{0,0}};int n=1;if(!q.air){run_[0][1]=tdClamp(q.a-gap,0,ln);run_[1][0]=tdClamp(q.a,0,ln);run_[1][1]=ln;n=2;}
    static const struct{double s,e;unsigned c;}BAND[6]={{0,.16,0x3c4046},{.16,.34,0x8d949c},{.34,.50,0xf4f6f6},{.50,.68,0xb9c0c6},{.68,.86,0x6d747c},{.86,1,0x2c2f34}};const int fl=q.uy<0;
    for(int k=0;k<n;k++)if(run_[k][1]-run_[k][0]>1)blade(&q,cast_,run_[k][0],run_[k][1],wd*1.8,0,1,(simd_float4){.078,.031,.008,.42},.9);
    for(int k=0;k<n;k++){const double a=run_[k][0],b=run_[k][1];if(b-a<=1)continue;for(int j=0;j<6;j++){const unsigned c=BAND[j].c;const double s=BAND[j].s,t=fmin(1,BAND[j].e+.02);blade(&q,lifted,a,b,wd,fl?1-s:s,fl?1-t:t,(simd_float4){(c>>16)/255.f,(c>>8&255)/255.f,(c&255)/255.f,1},0);}
        if(b>=ln-1){P3 z[2]={0};for(int j=0;j<2;j++){const Pt o=lifted(along(&q,ln*(j?.965:.86)));z[j]=(P3){o.x,o.y};}strand(LINE,z,2,wd*.36,(simd_float4){.11,.082,.07,1},.2,0);const P3 y[2]={{eye.x-q.uy*wd*.5,eye.y+q.ux*wd*.5},{eye.x,eye.y}};strand(LINE,y,2,wd*.26,(simd_float4){.90,.84,.70,1},.2,0);}}
}
