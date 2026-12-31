// 追人 14e80：+0x198 起四个木偶，两男两女；每个 +0xa0、+0xa8 在哪一格（0–7，往下变大），+0x98 第 0 位是捉住了。+0x17c 轮到谁，+0x178 动作还剩几拍
#include "cells.h"
#define DOLL(i) (*(uint8_t**)(denView+0x198+(i)*8))
void clock_read(ClockState *s){for(int i=0;i<4;i++){const uint8_t *d=DOLL(i);s->x[i]=*(int*)(d+0xa0);s->y[i]=*(int*)(d+0xa8);s->got[i]=*(int*)(d+0x98)&1;}s->turn=*(int*)(denView+0x17c);s->busy=*(int*)(denView+0x178)>=0;}
int clock_free(const ClockState *s,int cmd,int *x,int *y){ // 原程序只许走进盘内、同伴没占着的格子
    const int m=s->turn;if(m<0||m>1)return 0;*x=s->x[m]+(cmd==CLOCK_RIGHT)-(cmd==CLOCK_LEFT);*y=s->y[m]+(cmd==CLOCK_DOWN)-(cmd==CLOCK_UP);
    return *x>=0&&*x<8&&*y>=0&&*y<8&&!(*x==s->x[!m]&&*y==s->y[!m]);
}
void clock_spot(float x,float y,float *px,float *py,float *wide){   // 钟盘上第几格（可以是小数）→ 底图上哪里，那一处一格多宽。照画出来的横线量的
    const int r=y<0?0:y>=8?7:(int)y;*py=CLOCK_ROW[r]+(CLOCK_ROW[r+1]-CLOCK_ROW[r])*(y-r);const float t=(*py-CLOCK_ROW[0])/(CLOCK_ROW[8]-CLOCK_ROW[0]),l=CLOCK_SIDE[0]+(CLOCK_SIDE[2]-CLOCK_SIDE[0])*t,e=CLOCK_SIDE[1]+(CLOCK_SIDE[3]-CLOCK_SIDE[1])*t;*wide=(e-l)/8;*px=l+*wide*x;
}
static void clockShow(uint8_t *v){(void)v;denBeat=0x178;}
static void clockFrame(double now,float dt){
    static struct{float x,y,fx,fy,face,spin;int tx,ty,back;double at;}q[4];static int fresh;ClockState s;
    if(!denView){for(int i=0;i<4;i++)q[i].at=0;fresh=0;return;}clock_read(&s);
    for(int i=0;i<4;i++){typeof(q[0]) *p=q+i;
        if(!fresh){p->x=p->fx=p->tx=s.x[i];p->y=p->fy=p->ty=s.y[i];p->at=0;p->back=0;}
        if(p->tx!=s.x[i]||p->ty!=s.y[i]){p->fx=p->x;p->fy=p->y;p->at=now;p->back=s.y[i]<p->ty;p->tx=s.x[i];p->ty=s.y[i];den_sound(SND_SLIDE,.35f,(p->tx-3.5f)/6);}
        const float t=p->at?(now-p->at)/.42f:1,e=den_ease(t);p->x=p->fx+(p->tx-p->fx)*e;p->y=p->fy+(p->ty-p->fy)*e;p->spin=t<1?sinf(t*M_PI):0;}
    fresh=1;
    if(!s.busy)for(int c=0;c<4;c++){int x,y;if(clock_free(&s,c,&x,&y)){float a,b,u,w,k;DenCard *d=den.card+den.cards++;*d=(DenCard){.how=CARD_LIGHT,.alpha=den.focus==c?.9f:.62f+.12f*sinf(now*2.6)};   // 能走的四格，铜盘上亮一点
        clock_spot(x,y,&a,&b,&k);clock_spot(x+1,y,&u,&w,&k);d->a=a;d->b=u;d->y=b;clock_spot(x,y+1,&a,&b,&k);clock_spot(x+1,y+1,&u,&w,&k);d->c=a;d->d=u;d->h=b-d->y;d->x=fminf(d->a,d->c);d->w=fmaxf(d->b,d->d)-d->x;}}
    int row[4]={0,1,2,3};float side[4]={0};
    for(int m=0;m<2;m++)if(s.got[m])for(int f=2;f<4;f++)if(s.got[f]&&s.x[f]==s.x[m]&&s.y[f]==s.y[m]){const float t=fmodf(now*.75f+m*.4f,2),a=cosf(M_PI*(den_ease(t*2-.5f)+den_ease(t*2-2.5f)));side[m]=-.21f*a;side[f]=.21f*a;}   // 捉住的一对在同一格里换着边转，像钟点上的舞
    for(int i=0;i<4;i++)for(int j=i+1;j<4;j++)if(q[row[j]].y+fabsf(side[row[j]])*.2f*(row[j]>1)<q[row[i]].y+fabsf(side[row[i]])*.2f*(row[i]>1)){const int t=row[i];row[i]=row[j];row[j]=t;}
    for(int pass=0;pass<2;pass++)for(int j=0;j<4;j++){const int i=row[j];typeof(q[0]) *p=q+i;float px,py,k;clock_spot(p->x+.5f+side[i],p->y+.62f,&px,&py,&k);
        const DenCell *c=CLOCK_DOLL+(i<2?0:2)+p->back;const float z=k*.60f/CLOCK_DOLL[0].w,mine=s.turn==i&&!s.busy,w=c->w*z*(1-.55f*p->spin),h=c->h*z,up=2.2f*p->spin+(mine?4+3*sinf(now*3.4):0);
        if(!pass)den.card[den.cards++]=(DenCard){.x=px-k*.44f+k*.09f,.y=py-k*.23f,.w=k*.88f,.h=k*.42f,.how=CARD_SHADE,.alpha=.62f-.012f*up};
        else den.card[den.cards++]=(DenCard){.x=px-w/2,.y=py+k*.10f-h-up,.w=w,.h=h,.u=c->u,.v=c->v,.uw=side[i]>0?-c->w:c->w,.vh=c->h,.alpha=1,.turn=p->spin*.05f*sinf(now*31)};}
}
