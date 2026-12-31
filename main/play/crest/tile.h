// 纹章存成一张小图：256 见方，每一格是空的、还是八种颜料里的哪一种。画得太满、一笔一笔装不进四块码的，晒图时改存这个。
// 压：一格一格猜它和左边、上边、右上、左上哪一格同色，猜中几乎不占地方（自适应的算术编码，和 LZMA 里那种一样，全是整数，哪台机器都一样）。
// 画：放大到画布时按周围几格的分量定边，边是顺的，不是方格。
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
enum{TILE=256,TILE_PASTE=9};                                  // 0 空，1–8 颜料
typedef struct{uint8_t *b;size_t n,room;uint64_t low;uint32_t range,held;uint8_t first;const uint8_t *in,*end;uint32_t code;int write,over;uint16_t p[64][4],lit[16];}TileBox;
static void tlOut(TileBox *t,uint8_t v){if(t->n==t->room)t->b=(uint8_t*)realloc(t->b,t->room=t->room*2+256);t->b[t->n++]=v;}
static void tlShift(TileBox *t){if((uint32_t)t->low<0xff000000u||t->low>>32){uint8_t c=t->first;do{tlOut(t,(uint8_t)(c+(t->low>>32)));c=0xff;}while(--t->held);t->first=(uint8_t)(t->low>>24);}t->held++;t->low=(t->low&0x00ffffffu)<<8;}
static int tlBit(TileBox *t,uint16_t *p,int v){               // 写：记 v；读：回读到的
    const uint32_t cut=(t->range>>12)**p;if(t->write?!v:t->code<cut){t->range=cut;*p+=(4096-*p)>>4;v=0;}else{if(t->write)t->low+=cut;else t->code-=cut;t->range-=cut;*p-=*p>>4;v=1;}
    while(t->range<1u<<24){t->range<<=8;if(t->write)tlShift(t);else{t->over+=t->in>=t->end;t->code=t->code<<8|(t->in<t->end?*t->in++:0);}}return v;
}
static void tlRun(TileBox *t,uint8_t *m,int g){
    for(int i=0;i<64;i++)for(int k=0;k<4;k++)t->p[i][k]=2048;for(int i=0;i<16;i++)t->lit[i]=2048;t->range=0xffffffffu;
    #define AT_(x,y) ((x)<0||(y)<0||(x)>=g?0:m[(y)*g+(x)])
    for(int y=0;y<g;y++)for(int x=0;x<g;x++){
        const int W=AT_(x-1,y),N=AT_(x,y-1),Q=AT_(x-1,y-1),E=AT_(x+1,y-1),WW=AT_(x-2,y),NN=AT_(x,y-2),c=(W==N)|(N==Q)<<1|(W==Q)<<2|(N==E)<<3|(WW==W)<<4|(NN==N)<<5,near_[4]={W,N,E,Q};int v=m[y*g+x],hit=0,seen=0;
        for(int k=0;k<4&&!hit;k++){if(seen>>near_[k]&1)continue;seen|=1<<near_[k];if(!tlBit(t,&t->p[c][k],t->write?v!=near_[k]:0))v=near_[k],hit=1;}
        if(!hit){int s=1;for(int k=3;k>=0;k--)s=s*2+tlBit(t,&t->lit[s],v>>k&1);v=s-16;if(v>8)v=0;}
        m[y*g+x]=(uint8_t)v;if(!t->write&&t->over>64)return;
    }
}
static uint8_t *tilePack(const uint8_t *m,int g,size_t *n){    // 头一个字节是边长除以 8，256 记 32
    TileBox t;memset(&t,0,sizeof t);t.write=1;t.held=1;tlOut(&t,(uint8_t)(g/8));uint8_t *c=(uint8_t*)malloc((size_t)g*g);memcpy(c,m,(size_t)g*g);tlRun(&t,c,g);free(c);for(int i=0;i<5;i++)tlShift(&t);
    while(t.n>2&&!t.b[t.n-1])t.n--;*n=t.n;return t.b;          // 末尾的零读的时候自己补上
}
static uint8_t *tileOpen(const uint8_t *b,size_t n,int *side){  // 摊成 g 见方；不对是 NULL。用完 free
    if(n<3)return NULL;const int g=b[0]*8;if(g<64||g>TILE)return NULL;TileBox t;memset(&t,0,sizeof t);t.in=b+2;t.end=b+n;for(int i=0;i<4;i++)t.code=t.code<<8|(t.in<t.end?*t.in++:0);uint8_t *m=(uint8_t*)calloc((size_t)g*g,1);tlRun(&t,m,g);*side=g;return m;
}
static void tileCalm(uint8_t *m,int g){                        // 抹掉零碎：一格周围九格里哪种多就归哪种，一样多不动
    uint8_t *o=(uint8_t*)malloc((size_t)g*g);for(int y=0;y<g;y++)for(int x=0;x<g;x++){int c[TILE_PASTE]={0},v=m[y*g+x];for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){const int X=x+i,Y=y+j;c[X<0||Y<0||X>=g||Y>=g?0:m[Y*g+X]]+=!i&&!j?2:1;}for(int k=0;k<TILE_PASTE;k++)if(c[k]>c[v])v=k;o[y*g+x]=(uint8_t)v;}memcpy(m,o,(size_t)g*g);free(o);
}
static void tileSee(const uint8_t *p,size_t row,int n,const uint8_t dye[8][3],uint8_t *m,int g){      // 从画好的画布（n 见方，预乘过的 RGBA）量：一格里盖住不到一半算空，盖住的归最多的那种颜料
    for(int y=0;y<g;y++)for(int x=0;x<g;x++){int c[TILE_PASTE]={0};const int x0=x*n/g,x1=(x+1)*n/g,y0=y*n/g,y1=(y+1)*n/g;for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++){const uint8_t *q=p+(size_t)j*row+i*4;const int a=q[3];if(a<128){c[0]++;continue;}int best=0,least=1<<30;for(int d=0;d<8;d++){int s=0;for(int k=0;k<3;k++){const int v=q[k]*255/a-dye[d][k];s+=v*v;}if(s<least)least=s,best=d;}c[best+1]++;}
        int v=1,all=(x1-x0)*(y1-y0);for(int k=2;k<TILE_PASTE;k++)if(c[k]>c[v])v=k;m[y*g+x]=(uint8_t)(c[0]*2>all?0:v);}
}
static float tileNoise(int i){uint32_t h=(uint32_t)i*374761393u+668265263u;h=(h^h>>13)*1274126177u;return (float)((h^h>>16)&1023)/1023.f;}
static float tileHair(float v){const float i=floorf(v),f=v-i,t=f*f*(3-2*f);return tileNoise((int)i)*(1-t)+tileNoise((int)i+1)*t;}
// 盖到画布上（n 见方，预乘过的 RGBA）。边：周围 5×5 格按远近加权，哪种颜料重就是哪种，交界处化开一点。
// 笔毛的细条没存：人是顺着一块颜色的边扫的，所以拿“离这块颜色的边多远”当条纹的位置，条子就跟着边走
static void tileShow(const uint8_t *m,int g,const uint8_t dye[8][3],uint8_t *p,size_t row,int n){
    const float s=(float)n/g;const size_t all=(size_t)g*g;float *d=(float*)malloc(all*sizeof *d),*e=(float*)malloc(all*sizeof *e);uint8_t *flat=(uint8_t*)calloc(all,1);
    for(int y=0;y<g;y++)for(int x=0;x<g;x++){const int v=m[y*g+x];int same=1;for(int j=-1;j<2;j++)for(int i=-1;i<2;i++)same&=x+i>=0&&y+j>=0&&x+i<g&&y+j<g&&m[(y+j)*g+x+i]==v;d[y*g+x]=same?1e6f:.5f;}
    for(int f=1;f>-2;f-=2)for(int b=0;b<g;b++)for(int a=0;a<g;a++){const int y=f>0?b:g-1-b,x=f>0?a:g-1-a;static const float W[4]={1,1,1.4142f,1.4142f};static const int S[4][2]={{-1,0},{0,-1},{-1,-1},{1,-1}};for(int k=0;k<4;k++){const int X=x+S[k][0]*f,Y=y+S[k][1]*f;if(X>=0&&Y>=0&&X<g&&Y<g)d[y*g+x]=fminf(d[y*g+x],d[Y*g+X]+W[k]);}}
    for(int k=0;k<3;k++){for(int y=0;y<g;y++)for(int x=0;x<g;x++){float t=0,w=0;for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){const int X=x+i,Y=y+j;if(X>=0&&Y>=0&&X<g&&Y<g&&m[Y*g+X]==m[y*g+x])t+=d[Y*g+X],w++;}e[y*g+x]=t/w;}float *z=d;d=e;e=z;}
    for(int y=2;y<g-2;y++)for(int x=2;x<g-2;x++){int same=1;for(int j=-2;j<3&&same;j++)same=!memcmp(m+(y+j)*g+x-2,m+y*g+x-2,5);for(int i=-2;i<3;i++)same&=m[y*g+x+i]==m[y*g+x];flat[y*g+x]=(uint8_t)same;}
    const float sharp=fmaxf(1.2f,s*.62f);
    for(int y=0;y<n;y++){const float v=(y+.5f)/s;const int Y=(int)v;float wy[5];for(int j=0;j<5;j++){const float q=Y+j-1.5f-v;wy[j]=expf(-q*q/2.1f);}
        for(int x=0;x<n;x++){
            const float u=(x+.5f)/s;const int X=(int)u;int A,B=0;float cover=1,mix_=1;
            if(flat[Y*g+X]){if(!(A=m[Y*g+X]))continue;}
            else{float c[TILE_PASTE]={0},w=0;for(int i=0;i<5;i++){const float q=X+i-1.5f-u,wx=expf(-q*q/2.1f);for(int j=0;j<5;j++){const int a=X+i-2,b=Y+j-2;c[a<0||b<0||a>=g||b>=g?0:m[b*g+a]]+=wx*wy[j];w+=wx*wy[j];}}
                A=1;for(int k=2;k<TILE_PASTE;k++)if(c[k]>c[A])A=k;if(c[A]<=0)continue;for(int k=1;k<TILE_PASTE;k++)if(k!=A&&(!B||c[k]>c[B]))B=k;cover=fminf(1,fmaxf(0,(1-2*c[0]/w)*2*sharp+.5f));if(c[B]>0)mix_=fminf(1,fmaxf(0,(c[A]-c[B])/w*2*sharp+.5f));if(cover<=0)continue;}
            const float a=fmaxf(0,fminf(g-1.001f,u-.5f)),b=fmaxf(0,fminf(g-1.001f,v-.5f));const int i=(int)a,j=(int)b;const float fa=a-i,fb=b-j,*q0=d+j*g+i,far_=((q0[0]*(1-fa)+q0[1]*fa)*(1-fb)+(q0[g]*(1-fa)+q0[g+1]*fa)*fb)*1024/g;
            const float soft=1/(1+far_/70),lit=1+.14f*soft*(tileHair(far_/3.6f+A*97)-.5f)+.08f*soft*(tileHair(far_/13+A*31)-.5f)-.10f*fmaxf(0,1-far_/7);uint8_t *q=p+(size_t)y*row+x*4;
            for(int k=0;k<3;k++){const float to=fminf(255,(dye[A-1][k]*mix_+dye[B?B-1:A-1][k]*(1-mix_))*lit);q[k]=(uint8_t)lroundf(q[k]*(1-cover)+to*cover);}q[3]=(uint8_t)lroundf(q[3]*(1-cover)+255*cover);
        }}
    free(d);free(e);free(flat);
}
