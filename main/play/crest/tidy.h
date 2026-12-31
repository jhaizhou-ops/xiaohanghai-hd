// 校正：抹顺、扶正，和缝线要走的那道边。都是算出新的一笔，不改原来那笔。照 交接/试玩/纹章/paint.js。由 table.m 包含一次
#pragma once
#include "paint.h"
#include <math.h>
typedef struct{int n;CrestDot *p;}Dots;                    // 用完 free(p)
typedef struct{int kind,n;double c[13][2],x,y,rx,ry,a,d;}Guide;   // 认出来的样子，拿粉笔弹的底线：1 直线 2 多边 3 圆
static double tdClamp(double v,double a,double b){return fmin(b,fmax(a,v));}
static double tdMix(double a,double b,double t){return a+(b-a)*t;}
static double tdLen(const CrestDot *p,int n){double s=0;for(int i=1;i<n;i++)s+=hypot(p[i].x-p[i-1].x,p[i].y-p[i-1].y);return s;}
static Dots tdEven(const CrestDot *p,int m,int n){          // 沿着走，等距取 n 点
    double *L=malloc(sizeof(double)*m);L[0]=0;for(int i=1;i<m;i++)L[i]=L[i-1]+hypot(p[i].x-p[i-1].x,p[i].y-p[i-1].y);const double T=L[m-1]?:1;Dots o={n,malloc(sizeof(CrestDot)*n)};int j=0;
    for(int i=0;i<n;i++){const double s=n>1?T*i/(n-1):0;while(j<m-2&&L[j+1]<s)j++;const int k=j+1<m?j+1:j;const double t=tdClamp((s-L[j])/((k>j?L[k]-L[j]:0)?:1),0,1);o.p[i]=(CrestDot){tdMix(p[j].x,p[k].x,t),tdMix(p[j].y,p[k].y,t),tdMix(p[j].w,p[k].w,t)};}
    free(L);return o;
}
static NSData *tdRound(Dots q){for(int i=0;i<q.n;i++)q.p[i]=(CrestDot){round(q.p[i].x*10)/10,round(q.p[i].y*10)/10,round(q.p[i].w*100)/100};return [NSData dataWithBytesNoCopy:q.p length:sizeof(CrestDot)*q.n freeWhenDone:YES];}
static int tdClosed(const CrestDot *p,int n){const double L=tdLen(p,n);return L>120&&hypot(p[0].x-p[n-1].x,p[0].y-p[n-1].y)<fmax(46,L*.13);}
static NSData *tdSmooth(const CrestDot *p,int m){           // 太短的不动，还 nil
    const double L=tdLen(p,m);if(L<40)return nil;const int n=tdClamp(round(L/9),8,420),o=tdClosed(p,m)&&hypot(p[0].x-p[m-1].x,p[0].y-p[m-1].y)<40,R=tdClamp(round(n*.08),3,24);Dots e=tdEven(p,m,n),q={n+o,malloc(sizeof(CrestDot)*(n+1))};
    for(int i=0;i<n;i++){double x=0,y=0,w=0,s=0;const int r=o?R:MIN(R,MIN(i,n-1-i));for(int j=-r;j<=r;j++){const double k=exp(-j*j/(R*R*.42));const CrestDot v=e.p[o?(i+j+n)%n:i+j];x+=v.x*k;y+=v.y*k;w+=v.w*k;s+=k;}q.p[i]=(CrestDot){x/s,y/s,w/s};}
    if(o)q.p[n]=q.p[0];free(e.p);return tdRound(q);
}
static double tdSeg(double x,double y,const double *a,const double *b){const double dx=b[0]-a[0],dy=b[1]-a[1],t=tdClamp(((x-a[0])*dx+(y-a[1])*dy)/((dx*dx+dy*dy)?:1),0,1);return hypot(x-a[0]-dx*t,y-a[1]-dy*t);}
static double tdSnap(double a,double by,double tol){const double k=round(a/by)*by;return fabs(a-k)<tol?k:a;}
static int tdCorners(const CrestDot *p,int n,double e,int *to){   // 留下拐角，还回几个（头尾都算）
    if(n<3){for(int i=0;i<n;i++)to[i]=i;return n;}const double a[2]={p[0].x,p[0].y},b[2]={p[n-1].x,p[n-1].y},l=hypot(b[0]-a[0],b[1]-a[1]);double m=0;int k=0;
    for(int i=1;i<n-1;i++){const double d=l?fabs((b[0]-a[0])*(a[1]-p[i].y)-(a[0]-p[i].x)*(b[1]-a[1]))/l:hypot(p[i].x-a[0],p[i].y-a[1]);if(d>m){m=d;k=i;}}
    if(m<=e){to[0]=0;to[1]=n-1;return 2;}const int u=tdCorners(p,k+1,e,to)-1,v=tdCorners(p+k,n-k,e,to+u);for(int i=0;i<v;i++)to[u+i]+=k;return u+v;
}
static int tdUp(const void *a,const void *b){const double d=*(double*)a-*(double*)b;return d<0?-1:d>0;}
static NSData *tdAlong(const double (*c)[2],int n,int shut,const CrestDot *w){   // 沿着折线走一圈，粗细照原来那笔
    CrestDot *o=malloc(sizeof(CrestDot)*4000);int k=0;const int m=shut?n:n-1;
    for(int i=0;i<m;i++){const double *a=c[i],*b=c[(i+1)%n],d=hypot(b[0]-a[0],b[1]-a[1]);const int s=MAX(3,(int)round(d/10));for(int j=0;j<=s&&k<3990;j++){const double t=(double)j/s;o[k++]=(CrestDot){tdMix(a[0],b[0],t),tdMix(a[1],b[1],t),1};}if(i<m-1)k++,o[k-1]=o[k-2];}
    for(int i=0;i<k;i++)o[i].w=w[(int)round(i/(k-1.)*119)].w;return tdRound((Dots){k,o});
}
// 认出想画的是圆、方、多边还是直线。认不出还 nil，不动它
static NSData *tdTrue(const CrestDot *src,int m,Guide *g){
    memset(g,0,sizeof *g);const double L=tdLen(src,m);if(L<70)return nil;Dots e=tdEven(src,m,120);const CrestDot *p=e.p;NSData *out=nil;double B[4]={1e9,1e9,-1e9,-1e9};
    CrestDot w[120];for(int i=0;i<120;i++){w[i]=p[(int)tdClamp(i,0,119)];B[0]=fmin(B[0],p[i].x);B[1]=fmin(B[1],p[i].y);B[2]=fmax(B[2],p[i].x);B[3]=fmax(B[3],p[i].y);}const double S=fmax(B[2]-B[0],B[3]-B[1]);
    if(!tdClosed(src,m)){
        const double a[2]={p[0].x,p[0].y},b[2]={p[119].x,p[119].y},l=hypot(b[0]-a[0],b[1]-a[1]);double d=0;for(int i=0;i<120;i++)d=fmax(d,tdSeg(p[i].x,p[i].y,a,b));
        if(d<l*.13){const double A=tdSnap(atan2(b[1]-a[1],b[0]-a[0]),M_PI/4,.17),x=(a[0]+b[0])/2,y=(a[1]+b[1])/2,c[2][2]={{x-cos(A)*l/2,y-sin(A)*l/2},{x+cos(A)*l/2,y+sin(A)*l/2}};g->kind=1;g->n=2;memcpy(g->c,c,sizeof c);out=tdAlong(c,2,0,w);}
        free(e.p);return out;}
    double cx=0,cy=0;for(int i=0;i<120;i++){cx+=p[i].x/120;cy+=p[i].y/120;}cx=(cx+(B[0]+B[2])/2)/2;cy=(cy+(B[1]+B[3])/2)/2;double rx=(B[2]-B[0])/2,ry=(B[3]-B[1])/2;
    if(fmin(rx,ry)/fmax(rx,ry)>.72){double s=0;for(int i=0;i<120;i++)s+=hypot(p[i].x-cx,p[i].y-cy);rx=ry=s/120;}
    double eR=0,far=0;int f=0;for(int i=0;i<120;i++){eR+=pow(hypot((p[i].x-cx)/rx,(p[i].y-cy)/ry)-1,2);const double d=hypot(p[i].x-cx,p[i].y-cy);if(d>far){far=d;f=i;}}eR=sqrt(eR/120);
    CrestDot loop[241];int n=0;for(int i=f;i<120;i++)loop[n++]=p[i];for(int i=1;i<f;i++)loop[n++]=p[i];loop[n++]=p[f];int at[241];int k=tdCorners(loop,n,S*.105,at)-1;
    double q[241][2];int c=0;for(int i=0;i<k;i++){const CrestDot a=loop[at[i]],b=loop[at[(i+1)%k]];if(hypot(a.x-b.x,a.y-b.y)>S*.14){q[c][0]=a.x;q[c++][1]=a.y;}}
    double eP=9;if(c>2){eP=0;for(int i=0;i<120;i++){double d=1e9;for(int j=0;j<c;j++)d=fmin(d,tdSeg(p[i].x,p[i].y,q[j],q[(j+1)%c]));eP+=d*d;}eP=sqrt(eP/120)/(S/2);}
    if((c>=3&&c<=5&&eP<.12&&eP<eR*.8)||(c>5&&c<=12&&eP<.07&&eP<eR*.6)){
        if(c==4){double sx=0,sy=0;for(int i=0;i<4;i++){const double x=q[(i+1)%4][0]-q[i][0],y=q[(i+1)%4][1]-q[i][1],a=atan2(y,x)*4,l=hypot(x,y);sx+=cos(a)*l;sy+=sin(a)*l;}const double A=tdSnap(tdSnap(atan2(sy,sx)/4,M_PI/2,.26),M_PI/4,.12),u[2]={cos(A),sin(A)},v[2]={-u[1],u[0]};
            double U[120],V[120];for(int i=0;i<120;i++){U[i]=p[i].x*u[0]+p[i].y*u[1];V[i]=p[i].x*v[0]+p[i].y*v[1];}qsort(U,120,8,tdUp);qsort(V,120,8,tdUp);
            double a0=(U[2]+U[7])/2,a1=(U[112]+U[117])/2,b0=(V[2]+V[7])/2,b1=(V[112]+V[117])/2;const double M=a1-a0,N=b1-b0;if(fmin(M,N)/fmax(M,N)>.8){const double s=(M+N)/4,x=(a0+a1)/2,y=(b0+b1)/2;a0=x-s;a1=x+s;b0=y-s;b1=y+s;}
            const double k4[4][2]={{a0,b0},{a1,b0},{a1,b1},{a0,b1}};for(int i=0;i<4;i++){q[i][0]=u[0]*k4[i][0]+v[0]*k4[i][1];q[i][1]=u[1]*k4[i][0]+v[1]*k4[i][1];}}
        g->kind=2;g->n=c;memcpy(g->c,q,sizeof(double)*2*c);out=tdAlong(q,c,1,w);
    }else if(eR<.24){
        const double a0=atan2((src[0].y-cy)/ry,(src[0].x-cx)/rx);double s=0;for(int i=1;i<120;i++)s+=(p[i-1].x-cx)*(p[i].y-cy)-(p[i-1].y-cy)*(p[i].x-cx);const double d=s<0?-1:1;const int N=tdClamp(round(M_PI*2*fmax(rx,ry)/9),24,300);
        Dots o={N+3,malloc(sizeof(CrestDot)*(N+3))};for(int i=0;i<=N+2;i++){const double a=a0+d*i/N*M_PI*2;o.p[i]=(CrestDot){cx+cos(a)*rx,cy+sin(a)*ry,w[(int)round(i/(N+2.)*119)].w};}g->kind=3;g->x=cx;g->y=cy;g->rx=rx;g->ry=ry;g->a=a0;g->d=d;out=tdRound(o);}
    free(e.p);return out;
}
// ---------- 有颜料的地方 ----------
typedef struct{int n;double b[4];int left,right,top,low;uint8_t on[128*128];}Inked;   // n 是 128 见方里有几格；外框；四个半边各几格
static Inked tdInk(CGContextRef c){
    Inked k={.b={128,128,-1,-1}};const uint8_t *p=CGBitmapContextGetData(c);const size_t row=CGBitmapContextGetBytesPerRow(c);
    for(int y=0;y<128;y++)for(int x=0;x<128;x++){int s=0;for(int j=0;j<8;j++)for(int i=0;i<8;i++)s+=p[(y*8+j)*row+(x*8+i)*4+3];k.on[y*128+x]=s/64;if(s/64<=60)continue;k.n++;k.b[0]=fmin(k.b[0],x);k.b[1]=fmin(k.b[1],y);k.b[2]=fmax(k.b[2],x);k.b[3]=fmax(k.b[3],y);x>63?k.right++:k.left++;y>63?k.low++:k.top++;}
    if(k.n<6)k.n=0;for(int i=0;i<4;i++)k.b[i]=k.b[i]*8+(i>1?8:0);return k;
}
typedef struct{double x,y,nx,ny;int gap;}Hem;               // gap：它和前一点之间没有连着的颜料，不缝
enum{HEMS=260};
static double tdAt(const uint8_t *p,size_t row,double x,double y){   // 这一点颜料多浓，0–1
    x=tdClamp(x-.5,0,1022.99);y=tdClamp(y-.5,0,1022.99);const int i=x,j=y;const double a=x-i,b=y-j;const uint8_t *q=p+j*row+i*4+3;return tdMix(tdMix(q[0],q[4],a),tdMix(q[row],q[row+4],a),b)/255;
}
// 缝线沿着走的那道边：最大那一块颜料的外圈。先在 4 倍粗的格子上描一圈，轻轻抹匀，等距取点，再把每一点顶到真有颜料的边上；顶不着、或者里头颜料太薄缝不住的，断开
static int tdOutline(CGContextRef c,Hem to[HEMS]){
    enum{N=256};const uint8_t *px=CGBitmapContextGetData(c);const size_t row=CGBitmapContextGetBytesPerRow(c);uint8_t *on=calloc(1,N*N);int *lab=calloc(sizeof(int),N*N),*q=malloc(sizeof(int)*N*N);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){int s=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++)s+=px[(y*4+j)*row+(x*4+i)*4+3];on[y*N+x]=s/16>128;}
    int best=0,who=0,from=0,id=0;static const int D[8][2]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}};
    for(int i=0;i<N*N;i++){if(lab[i]||!on[i])continue;id++;int n=0,m=0;q[m++]=i;lab[i]=id;while(m){const int j=q[--m];n++;for(int d=0;d<8;d++){const int u=j%N+D[d][0],v=j/N+D[d][1];if(u>=0&&v>=0&&u<N&&v<N&&on[v*N+u]&&!lab[v*N+u]){lab[v*N+u]=id;q[m++]=v*N+u;}}}if(n>best){best=n;who=id;from=i;}}
    int n=0,w=0,x=from%N,y=from/N,dir=6,first=-1;CrestDot *p=malloc(sizeof(CrestDot)*20002);
    if(best)for(int g=0;g<20000;g++){int hit=0;for(int i=0;i<8;i++){const int d=(dir+6+i)%8,u=x+D[d][0],v=y+D[d][1];if(u>=0&&v>=0&&u<N&&v<N&&lab[v*N+u]==who){if(x==from%N&&y==from/N&&d==first)break;if(!g)first=d;p[n++]=(CrestDot){x*4+2,y*4+2,1};x=u;y=v;dir=d;hit=1;break;}}if(!hit)break;}   // 回到起点还要正往头一步那个方向走，才是走完一圈：起点落在一根细丝上时，描完细丝也会回来
    free(on);free(lab);free(q);if(n<12){free(p);return 0;}p[n++]=p[0];
    const double L=tdLen(p,n);const int m=tdClamp(L/5,24,4000);Dots e=tdEven(p,n,m+1);free(p);CrestDot *s=malloc(sizeof(CrestDot)*(m+1));for(int i=0;i<m;i++){double X=0,Y=0,W=0;for(int j=-3;j<=3;j++){const double k=exp(-j*j/4.);const CrestDot v=e.p[(i+j+m)%m];X+=v.x*k;Y+=v.y*k;W+=k;}s[i]=(CrestDot){X/W,Y/W,1};}s[m]=s[0];free(e.p);
    w=tdClamp(round(tdLen(s,m+1)/26),10,HEMS);e=tdEven(s,m+1,w+1);free(s);double ar=0;for(int i=0;i<w;i++){const CrestDot u=e.p[i],v=e.p[(i+1)%w];ar+=u.x*v.y-v.x*u.y;}const double o=ar>0?1:-1;
    for(int i=0;i<w;i++){const CrestDot u=e.p[(i+w-1)%w],v=e.p[(i+1)%w],a=e.p[i];const double l=hypot(v.x-u.x,v.y-u.y)?:1,nx=(v.y-u.y)/l*o,ny=-(v.x-u.x)/l*o;Hem h={a.x,a.y,nx,ny,1};
        for(int k=0;k<=36&&h.gap;k++)for(int z=0;z<2&&h.gap;z++){const double t=(z?-.5:.5)*k,A=tdAt(px,row,a.x+nx*(t-.8),a.y+ny*(t-.8)),B=tdAt(px,row,a.x+nx*(t+.8),a.y+ny*(t+.8));if(A>.5&&B<=.5){h.x=a.x+nx*t;h.y=a.y+ny*t;h.gap=0;}}   // 离得最近的那道边：里头有、外头没有
        if(!h.gap&&(tdAt(px,row,h.x-nx*8,h.y-ny*8)<.6||tdAt(px,row,h.x+nx*9,h.y+ny*9)>.4))h.gap=1;to[i]=h;}
    free(e.p);int bad[HEMS];for(int i=0;i<w;i++)bad[i]=to[i].gap;
    for(int i=0;i<w;i++){const Hem *a=to+(i+w-1)%w,*b=to+i;int solid=!bad[i]&&!bad[(i+w-1)%w];for(int k=1;k<5&&solid;k++){const double t=k/5.,X=tdMix(a->x-a->nx*5,b->x-b->nx*5,t),Y=tdMix(a->y-a->ny*5,b->y-b->ny*5,t);solid=tdAt(px,row,X,Y)>.45;}to[i].gap=!solid;}   // 两点之间的颜料也得连着
    return w;
}
