// 帆和旗：真算出来的布。质点和拉线，风推着走；细分一倍再画，边缘才圆。照 交接/试玩/纹章/cloth.js。纯 C，由 table.m 包含一次
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
enum{CL_NX=23,CL_NY=17,CL_MOST=CL_NX*CL_NY,CL_LINKS=CL_MOST*6,CL_FINE=(CL_NX*2-1)*(CL_NY*2-1)};
typedef struct{float p[3],n[3],t[2];}Vert;
typedef struct{
    int nx,ny,flag,links,N,M;float w,h,ox,oy,wind,sheet,scale,t,acc;
    float x[CL_MOST],y[CL_MOST],z[CL_MOST],ax[CL_MOST],ay[CL_MOST],az[CL_MOST],q[3][CL_MOST];
    struct{uint16_t a,b;float len,pull;}link[CL_LINKS];Vert v[CL_FINE];
}Cloth;
static float clMix(float a,float b,float t){return a+(b-a)*t;}
static float clGust(float t){return sinf(t)*.5f+sinf(t*2.13f+1.7f)*.3f+sinf(t*4.31f+.4f)*.2f;}
static void clLink(Cloth *c,int a,int b,float len,float pull){c->link[c->links].a=a;c->link[c->links].b=b;c->link[c->links].len=len;c->link[c->links++].pull=pull;}
static void clNormals(const float *X,const float *Y,const float *Z,int nx,int ny,float *Q[3]){
    for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){const int p=j*nx+i,l=i?p-1:p,r=i<nx-1?p+1:p,u=j?p-nx:p,d=j<ny-1?p+nx:p;const float ax=X[r]-X[l],ay=Y[r]-Y[l],az=Z[r]-Z[l],bx=X[d]-X[u],by=Y[d]-Y[u],bz=Z[d]-Z[u],x=ay*bz-az*by,y=az*bx-ax*bz,z=ax*by-ay*bx,m=1/fmaxf(sqrtf(x*x+y*y+z*z),1e-6f);Q[0][p]=x*m;Q[1][p]=y*m;Q[2][p]=z*m;}
}
static void clHold(Cloth *c){
    const int nx=c->nx,ny=c->ny;if(c->flag){for(int j=0;j<ny;j++){const int p=j*nx;c->x[p]=c->ox;c->y[p]=c->oy+c->h*j/(ny-1);c->z[p]=0;}return;}
    for(int i=0;i<nx;i++){const float u=i/(nx-1.f);c->x[i]=c->ox+(u-.5f)*c->w*.95f;c->y[i]=c->oy+fabsf(sinf(u*M_PI*8))*c->h*.012f;c->z[i]=2;}
    if(c->sheet>0)for(int k=0;k<2;k++){const int p=(ny-1)*nx+(k?nx-1:0);const float s=.5f*c->sheet;c->x[p]+=(c->ox+(k?1:-1)*c->w*.52f-c->x[p])*s;c->y[p]+=(c->oy+c->h-c->y[p])*s;c->z[p]+=(c->h*.05f-c->z[p])*s;}   // 帆脚两角：帆脚索拽着，松了就由它去
}
static void clOne(Cloth *c,float H){
    const int nx=c->nx,ny=c->ny;const float S=c->scale,W=c->wind,g=(c->flag?430:760)*S,damp=c->flag?.992f:.984f,t=c->t+=H;clNormals(c->x,c->y,c->z,nx,ny,(float*[3]){c->q[0],c->q[1],c->q[2]});const float gust=1+.22f*clGust(t*.9f)+.10f*clGust(t*2.7f+4);
    for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
        const int p=j*nx+i;const float u=i/(nx-1.f),v=j/(ny-1.f),vx=(c->x[p]-c->ax[p])*damp,vy=(c->y[p]-c->ay[p])*damp,vz=(c->z[p]-c->az[p])*damp;float wx,wy,wz;
        if(c->flag){const float a=t*7.4f-u*5.2f,b=t*3.1f+v*2.4f;wx=(620+90*clGust(t*1.3f))*S*W;wy=70*S*clGust(b*1.7f+u*3)*W;wz=(250*sinf(a+clGust(b)*1.1f)+150*clGust(a*1.9f+v*3.1f))*S*W;}
        else{wx=(40+50*clGust(t*.6f+v))*S*W;wy=-60*S*W;wz=(430*gust+60*clGust(t*2.3f+u*3.4f-v*2.1f)+38*clGust(t*4.7f-u*7+v*4))*S*W;}
        const float rx=wx-vx/H,k=(rx*c->q[0][p]+(wy-vy/H)*c->q[1][p]+(wz-vz/H)*c->q[2][p])*(c->flag?5.2f:4.6f);c->ax[p]=c->x[p];c->ay[p]=c->y[p];c->az[p]=c->z[p];
        c->x[p]+=vx+k*c->q[0][p]*H*H+(c->flag?rx*.5f*H*H:0);c->y[p]+=vy+(k*c->q[1][p]+g)*H*H;c->z[p]+=vz+k*c->q[2][p]*H*H;}
    for(int k=0,N=c->flag?9:14;k<N;k++){clHold(c);for(int e=0;e<c->links;e++){const int a=c->link[e].a,b=c->link[e].b;const float X=c->x[b]-c->x[a],Y=c->y[b]-c->y[a],Z=c->z[b]-c->z[a],l=fmaxf(sqrtf(X*X+Y*Y+Z*Z),1e-6f),L=c->link[e].len,s=(l-L)/l*.5f*(l<L?c->link[e].pull*.55f:fmaxf(c->link[e].pull,.5f));c->x[a]+=X*s;c->y[a]+=Y*s;c->z[a]+=Z*s;c->x[b]-=X*s;c->y[b]-=Y*s;c->z[b]-=Z*s;}}clHold(c);
}
static void clStep(Cloth *c,float dt){enum{HZ=75};c->acc=fminf(.05f,c->acc+dt);while(c->acc>=1.f/HZ){c->acc-=1.f/HZ;clOne(c,1.f/HZ);}}
// 连布带挂点整个往下挪，布不晃
static void clShift(Cloth *c,float dy){c->oy+=dy;for(int i=0;i<c->nx*c->ny;i++)c->y[i]+=dy,c->ay[i]+=dy;for(int i=0;i<c->N*c->M;i++)c->v[i].p[1]+=dy;}
// 隔一个补一个，三次曲线；头尾照直线外推
static float clHalf(const float *A,int p,int s,int i,int n){
    #define G(k) ((k)<0?2*A[p]-A[p+s]:(k)>=n?2*A[p+(n-1)*s]-A[p+(n-2)*s]:A[p+(k)*s])
    return(-G(i-1)+9*G(i)+9*G(i+1)-G(i+2))/16;
}
static void clMesh(Cloth *c){
    static float D[3][CL_FINE],Q[3][CL_FINE];const int a=c->nx,b=c->ny,N=c->N,M=c->M;const float *S[3]={c->x,c->y,c->z};
    for(int k=0;k<3;k++){for(int j=0;j<b;j++)for(int i=0;i<N;i++)D[k][j*2*N+i]=i&1?clHalf(S[k],j*a,1,i>>1,a):S[k][j*a+(i>>1)];for(int j=1;j<M;j+=2)for(int i=0;i<N;i++)D[k][j*N+i]=clHalf(D[k],i,N*2,j>>1,b);}
    clNormals(D[0],D[1],D[2],N,M,(float*[3]){Q[0],Q[1],Q[2]});for(int j=0;j<M;j++)for(int i=0;i<N;i++){const int p=j*N+i;c->v[p]=(Vert){{D[0][p],D[1][p],D[2][p]},{Q[0][p],Q[1][p],Q[2][p]},{i/(N-1.f),j/(M-1.f)}};}
}
static void clAt(const Cloth *c,float u,float v,float *to){
    const float X=fminf(1,fmaxf(0,u))*(c->N-1),Y=fminf(1,fmaxf(0,v))*(c->M-1);const int i=fminf(c->N-2,X),j=fminf(c->M-2,Y),p=j*c->N+i;const float a=X-i,b=Y-j;for(int k=0;k<3;k++)to[k]=clMix(clMix(c->v[p].p[k],c->v[p+1].p[k],a),clMix(c->v[p+c->N].p[k],c->v[p+c->N+1].p[k],a),b);
}
static void clMake(Cloth *c,int nx,int ny,float w,float h,float ox,float oy,float scale,int flag){
    memset(c,0,sizeof *c);c->nx=nx;c->ny=ny;c->N=nx*2-1;c->M=ny*2-1;c->w=w;c->h=h;c->ox=ox;c->oy=oy;c->scale=scale;c->flag=flag;c->wind=c->sheet=1;const float dx=w/(nx-1),dy=h/(ny-1);
    for(int j=0;j<ny;j++){const float v=j/(ny-1.f),d=dx*(flag?1:clMix(.95f,1,v)*1.045f),e=dy*(flag?1:1.075f),g=hypotf(d,e);
        for(int i=0;i<nx;i++){const int p=j*nx+i;const float u=i/(nx-1.f);if(i<nx-1)clLink(c,p,p+1,d,1);if(j<ny-1)clLink(c,p,p+nx,e,1);if(i<nx-1&&j<ny-1){clLink(c,p,p+nx+1,g,.35f);clLink(c,p+1,p+nx,g,.35f);}if(i<nx-2)clLink(c,p,p+2,d*2,flag?.05f:.22f);if(j<ny-2)clLink(c,p,p+nx*2,e*2,flag?.05f:.22f);
            c->x[p]=c->ax[p]=flag?ox+u*w:ox+(u-.5f)*w*clMix(.95f,1,v);c->y[p]=c->ay[p]=oy+v*h+(flag?u*h*.10f:0);c->z[p]=c->az[p]=flag?sinf(u*7)*w*.05f*u:sinf(M_PI*u)*sinf(M_PI*fminf(1,v*1.1f))*h*.18f;}}
    for(int i=0;i<90;i++)clOne(c,1/75.f);clMesh(c);
}
